// Nucleo: interrupcoes, relogio, teclado, mouse, som, RTC
#include "os.h"

volatile u32 ms;
volatile u8 down[256];
volatile int brk, mx=160, my=100, mb;
int kb_layout;

// ------------------------------------------------------------------ teclado
static volatile int kq[128]; static volatile u32 kr, kw;
static int ext, dead, caps, skip;
static void kpush(int k){ if(kw-kr<127) kq[kw++&127]=k; }

//                              0123456789ABCDEF
static const char lo_us[]=  "\0\x1b" "1234567890-=\b\tqwertyuiop[]\n\0asdfghjkl;'`\0\\zxcvbnm,./";
static const char up_us[]=  "\0\x1b" "!@#$%^&*()_+\b\tQWERTYUIOP{}\n\0ASDFGHJKL:\"~\0|ZXCVBNM<>?";
// 1 = acento agudo/grave, 2 = til/circunflexo, 3 = trema (teclas mortas)
static const char lo_br[]=  "\0\x1b" "1234567890-=\b\tqwertyuiop\1[\n\0asdfghjkl\xE7\2'\0]zxcvbnm,.;";
static const char up_br[]=  "\0\x1b" "!@#$%\3&*()_+\b\tQWERTYUIOP\4{\n\0ASDFGHJKL\xC7\5\"\0}ZXCVBNM<>:";

static int compose(int d, int c){
    static const char *base="aeiouAEIOU";
    static const u8 tab[5][10]={
        {0xE1,0xE9,0xED,0xF3,0xFA,0xC1,0xC9,0xCD,0xD3,0xDA},   // 1 agudo
        {0xE3,0,0,0xF5,0,0xC3,0,0,0xD5,0},                     // 2 til
        {0xE4,0xEB,0xEF,0xF6,0xFC,0xC4,0xCB,0xCF,0xD6,0xDC},   // 3 trema
        {0xE0,0xE8,0xEC,0xF2,0xF9,0xC0,0xC8,0xCC,0xD2,0xD9},   // 4 grave
        {0xE2,0xEA,0xEE,0xF4,0xFB,0xC2,0xCA,0xCE,0xD4,0xDB}};  // 5 circunflexo
    for(int i=0;i<10;i++) if(base[i]==c) return tab[d-1][i];
    if(d==2&&c=='n') return 0xF1;
    if(d==2&&c=='N') return 0xD1;
    return 0;
}

static void key_event(u8 sc){
    if(skip){ skip--; return; }
    if(sc==0xE1){ skip=2; return; }
    if(sc==0xE0){ ext=0x80; return; }
    int e=ext; ext=0;
    int code=(sc&0x7F)|e, press=!(sc&0x80);
    if(e&&((sc&0x7F)==0x2A||(sc&0x7F)==0x36)) return;
    down[code]=press;
    if(!press) return;
    int shift=down[SC_LSHIFT]||down[SC_RSHIFT], ctrl=down[SC_CTRL]||down[SC_CTRL|0x80], alt=down[0x38], gr=down[0xB8];
    int k=0;
    if(e){
        switch(sc){
        case 0x48:k=K_UP;break; case 0x50:k=K_DOWN;break; case 0x4B:k=K_LEFT;break; case 0x4D:k=K_RIGHT;break;
        case 0x47:k=K_HOME;break; case 0x4F:k=K_END;break; case 0x49:k=K_PGUP;break; case 0x51:k=K_PGDN;break;
        case 0x52:k=K_INS;break; case 0x53:k=K_DEL;break; case 0x1C:k=K_ENTER;break; case 0x35:k='/';break;
        }
        if(k) kpush(k);
        return;
    }
    if(sc==0x3A){ caps=!caps; return; }
    if(sc>=0x3B&&sc<=0x44){ kpush(K_F1+sc-0x3B); return; }
    if(sc>=0x47&&sc<=0x53){ kpush("789-456+1230."[sc-0x47]); return; }
    if(sc==0x37){ kpush('*'); return; }
    if(sc==SC_SPACE) k=' ';
    else if(sc==0x73) k=shift?'?':'/';
    else if(sc==0x7E) k='.';
    else if(sc==0x56) k=shift?'|':'\\';
    else if(sc<0x36){
        if(kb_layout) k=(u8)(shift?up_us:lo_us)[sc]; else k=(u8)(shift?up_br:lo_br)[sc];
        if(gr&&!kb_layout){ if(sc==0x10) k='/'; if(sc==0x11) k='?'; }
        if(!kb_layout&&k>=1&&k<=5){
            if(!dead){ dead=k; return; }
            k=0; dead=0; return;
        }
        if(caps&&((k>='a'&&k<='z')||k==0xE7)) k-=32;
        else if(caps&&((k>='A'&&k<='Z')||k==0xC7)) k+=32;
    }
    if(!k) return;
    if(k==K_ESC) brk=1;
    if(ctrl){ if(upch(k)=='C') brk=1; kpush(K_CTRL|upch(k)); return; }
    if(alt){ kpush(K_ALT|upch(k)); return; }
    if(dead){
        int d=dead; dead=0;
        if(k==' '){ kpush("'~\"`^"[d-1]); return; }
        int c=compose(d,k); if(c) k=c;
    }
    kpush(k);
}
int kbhit(void){ if(kr==kw) return 0; return kq[kr++&127]; }
void kbflush(void){ kr=kw; }
int waitkey(void){ int k; present(); while(!(k=kbhit())) hlt(); return k; }
void delay(int t){ u32 e=ms+t; while((int)(e-ms)>0) hlt(); }
void frame(void){
    static u32 next;
    present();
    if((int)(ms-next)>100||(int)(next-ms)>100) next=ms;
    next+=20;
    while((int)(next-ms)>0) hlt();
}

// -------------------------------------------------------------------- mouse
static u8 mp[3]; static int mi;
static void mouse_event(u8 b){
    if(mi==0&&!(b&8)) return;
    mp[mi++]=b;
    if(mi<3) return;
    mi=0;
    if(mp[0]&0xC0) return;
    int dx=mp[1]-((mp[0]&0x10)?256:0), dy=mp[2]-((mp[0]&0x20)?256:0);
    static int ax=320, ay=200;
    ax+=dx; ay-=dy;
    if(ax<0) ax=0; if(ax>639) ax=639; if(ay<0) ay=0; if(ay>399) ay=399;
    mx=ax/2; my=ay/2; mb=mp[0]&7;
}
static void ps2w(void){ for(int i=0;i<100000&&(inb(0x64)&2);i++); }
static int ps2r(void){ for(int i=0;i<100000;i++) if(inb(0x64)&1) return inb(0x60); return -1; }
static void ps2_poll(void){
    for(int i=0;i<16;i++){
        u8 s=inb(0x64); if(!(s&1)||s==0xFF) return;
        u8 b=inb(0x60); if(s&0x20) mouse_event(b); else key_event(b);
    }
}
static void ps2_init(void){
    ps2w(); outb(0x64,0xAD); ps2w(); outb(0x64,0xA7);
    for(int i=0;i<32&&(inb(0x64)&1);i++) inb(0x60);
    ps2w(); outb(0x64,0x20); int c=ps2r(); if(c<0) c=0x45;
    c|=0x43; c&=~0x30;
    ps2w(); outb(0x64,0x60); ps2w(); outb(0x60,c);
    ps2w(); outb(0x64,0xAE); ps2w(); outb(0x64,0xA8);
    ps2w(); outb(0x64,0xD4); ps2w(); outb(0x60,0xF6); ps2r();
    ps2w(); outb(0x64,0xD4); ps2w(); outb(0x60,0xF4); ps2r();
}

// ---------------------------------------------------------------------- som
// Sound Blaster 16 (DMA circular, 8 bits, 22050 Hz); sem placa, usa o alto-falante
#define SBUF 8192
static u8 sbuf[SBUF] __attribute__((aligned(8192)));
static int sb_ok; static volatile int s_freq; static u32 s_wp, s_phase; static int s_vol;
static int dsp_w(int v){ for(int i=0;i<100000;i++) if(!(inb(0x22C)&0x80)){ outb(0x22C,v); return 1; } return 0; }
static void sb_init(void){
    outb(0x226,1); for(int i=0;i<200;i++) inb(0x80);
    outb(0x226,0);
    int ok=0; for(int i=0;i<20000&&!ok;i++) if((inb(0x22E)&0x80)&&inb(0x22A)==0xAA) ok=1;
    if(!ok) return;
    memset(sbuf,128,SBUF);
    u32 a=(u32)(u64)sbuf, n=SBUF-1;
    outb(0x224,0x22); outb(0x225,0xCC);             // volume principal
    outb(0x0A,5); outb(0x0C,0); outb(0x0B,0x59);    // canal 1, auto-init
    outb(0x02,a); outb(0x02,a>>8); outb(0x83,a>>16);
    outb(0x0C,0); outb(0x03,n); outb(0x03,n>>8); outb(0x0A,1);
    dsp_w(0xD1); dsp_w(0x41); dsp_w(22050>>8); dsp_w(22050&255);
    dsp_w(0xC6); dsp_w(0x00); dsp_w((SBUF/2-1)&255); dsp_w((SBUF/2-1)>>8);
    sb_ok=1; s_wp=1024;
}
static void sb_tick(void){                          // onda quadrada com envelope suave
    if(!sb_ok) return;
    inb(0x22E);
    outb(0x0C,0); int c=inb(3); c|=inb(3)<<8;
    u32 pos=(SBUF-1-c)&(SBUF-1), lead=(s_wp-pos)&(SBUF-1);
    if(lead>4096){ s_wp=pos; lead=0; }
    static int cur;
    for(;lead<1100;lead++){
        if(s_freq){ cur=s_freq; if(s_vol<2560) s_vol+=40; } else if(s_vol>0) s_vol-=20;
        s_phase+=(u32)cur*194783u;                  // 2^32 / 22050
        int v=s_vol>>6; sbuf[s_wp]=(s_phase>>31)?128+v:128-v;
        s_wp=(s_wp+1)&(SBUF-1);
    }
}
static volatile int s_f0,s_f1,s_len,s_t;
static void tone(int f){
    if(f<20) f=0;
    s_freq=f;
    if(sb_ok) return;
    if(!f){ outb(0x61,inb(0x61)&~3); return; }
    u32 d=1193182/f; if(d>65535) d=65535; if(d<2) d=2;
    outb(0x43,0xB6); outb(0x42,d&255); outb(0x42,d>>8);
    outb(0x61,inb(0x61)|3);
}
void sound(int f){ s_len=0; tone(f); }
void sfx(int f0, int f1, int t){ if(t<1) t=1; s_len=0; s_f0=f0; s_f1=f1; s_t=0; s_len=t; }
static void sound_tick(void){
    static u32 last; u32 dt=ms-last; last=ms;
    if(!s_len||!dt) return;
    int l=s_len;
    if(s_t>=l){ s_len=0; tone(0); return; }
    tone(s_f0+(s_f1-s_f0)*s_t/l);
    s_t+=dt;
}

// Relogio pelo TSC, calibrado com o PIT: nao atrasa se a VM perder interrupcoes
static u64 tsc0, tsc_khz;
static u64 rdtsc(void){ u32 a,d; __asm__ volatile("lfence; rdtsc":"=a"(a),"=d"(d)); return ((u64)d<<32)|a; }
static void tsc_init(void){
    u8 p=inb(0x61);
    outb(0x61,(p&~2)|1); outb(0x43,0xB0);
    outb(0x42,59659&255); outb(0x42,59659>>8);      // 50 ms
    u64 a=rdtsc(); int n=0;
    while(!(inb(0x61)&0x20)&&n<20000000) n++;
    u64 k=(rdtsc()-a)/50; outb(0x61,p&~3);
    if(k>50000&&k<20000000&&n>10) tsc_khz=k;
    tsc0=rdtsc();
}

// ------------------------------------------------------------ interrupcoes
typedef struct { u16 lo, sel; u8 ist, type; u16 mid; u32 hi, z; } __attribute__((packed)) Gate;
static Gate idt[256] __attribute__((aligned(16)));
extern void *isr_table[48];

static void panic(u64 v, u64 *f){
    __asm__ volatile("cli");
    sound(0); border=RED; cls(BLACK);
    rect(4,4,312,60,RED); rect(5,5,310,58,RED);
    textc(14,"?SYSTEM  ERROR",LRED);
    textf(24,30,LRED,"EXCECAO %d  CODIGO %x",(int)v,(u32)f[1]);
    textf(24,42,LRED,"RIP %x  CR2 %x",(u32)f[2],({u64 c; __asm__ volatile("mov %%cr2,%0":"=r"(c)); (u32)c;}));
    textc(80,"O SISTEMA PAROU. REINICIE O COMPUTADOR.",LGREY);
    present();
    for(;;) hlt();
}
void isr_handler(u64 v, u64 *f){
    if(v<32) panic(v,f);
    if(v==32){ if(tsc_khz) ms=(u32)((rdtsc()-tsc0)/tsc_khz); else ms++; sound_tick(); sb_tick(); }

    if(v==32||v==33||v==44) ps2_poll();    // o timer tambem le: recupera IRQ perdida
    if(v==39||v==47) return;        // IRQs espurias
    if(v>=40) outb(0xA0,0x20);
    outb(0x20,0x20);
}
static void irq_init(void){
    for(int i=0;i<48;i++){
        u64 a=(u64)isr_table[i];
        idt[i]=(Gate){(u16)a,0x18,0,0x8E,(u16)(a>>16),(u32)(a>>32),0};
    }
    struct { u16 l; u64 b; } __attribute__((packed)) d={sizeof idt-1,(u64)idt};
    __asm__ volatile("lidt %0"::"m"(d));
    outb(0x20,0x11); outb(0xA0,0x11); outb(0x21,32); outb(0xA1,40);
    outb(0x21,4); outb(0xA1,2); outb(0x21,1); outb(0xA1,1);
    outb(0x21,0xF8); outb(0xA1,0xEF);
    outb(0x43,0x36); outb(0x40,1193&255); outb(0x40,1193>>8);
}

// ------------------------------------------------------------------ relogio
static u8 cmos(int r){ outb(0x70,r); return inb(0x71); }
void rtc(int *h, int *m, int *s, int *d, int *mo, int *y){
    for(int i=0;i<1000000&&(cmos(10)&0x80);i++);
    int v[6]={cmos(4),cmos(2),cmos(0),cmos(7),cmos(8),cmos(9)}, b=cmos(11), pm=v[0]&0x80;
    v[0]&=0x7F;
    if(!(b&4)) for(int i=0;i<6;i++) v[i]=(v[i]>>4)*10+(v[i]&15);
    if(!(b&2)){ v[0]%=12; if(pm) v[0]+=12; }
    *h=v[0]; *m=v[1]; *s=v[2]; *d=v[3]; *mo=v[4]; *y=2000+v[5];
}
void reboot(void){
    __asm__ volatile("cli");
    ps2w(); outb(0x64,0xFE);
    for(volatile int i=0;i<10000000;i++);
    struct { u16 l; u64 b; } __attribute__((packed)) d={0,0};
    __asm__ volatile("lidt %0; int3"::"m"(d));
    for(;;) hlt();
}
void poweroff(void){
    sound(0);
    outw(0x604,0x2000);     // QEMU
    outw(0xB004,0x2000);    // Bochs / QEMU antigo
    outw(0x4004,0x3400);    // VirtualBox
    border=BLACK; cls(BLACK);
    textc(96,"JA PODE DESLIGAR O COMPUTADOR",LGREY); present();
    __asm__ volatile("cli");
    for(;;) hlt();
}

void kmain(void){
    irq_init();
    tsc_init();
    gfx_init();
    ps2_init();
    sb_init();
    __asm__ volatile("sti");
    int h,m,s,d,mo,y; rtc(&h,&m,&s,&d,&mo,&y);
    srnd((u32)(y*372+mo*31+d)*86400u+h*3600+m*60+s+7);
    fs_init();
    basic_main();
}
