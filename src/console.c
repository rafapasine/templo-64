// Tela de texto 40x25 com editor de tela inteira, como no C64
#include "os.h"

u8 c_ch[1000], c_col[1000];         // caractere e cor (bit 4 da cor = invertido)
int c_x, c_y, c_color=LBLUE, c_bg=BLUE;
static u8 link[26];                 // linha e continuacao da anterior
static int rev, in_y;

static void clr_row(int y){ memset(c_ch+y*40,' ',40); memset(c_col+y*40,c_color,40); link[y]=0; }
static void clear(void){ for(int y=0;y<25;y++) clr_row(y); c_x=c_y=0; }
void con_reset(void){ c_color=LBLUE; c_bg=BLUE; border=LBLUE; rev=0; clear(); }

static void scroll(void){
    memmove(c_ch,c_ch+40,960); memmove(c_col,c_col+40,960); memmove(link,link+1,24);
    clr_row(24); link[0]=0; in_y--; c_y--;
}
static void newline(void){ c_x=0; rev=0; c_y++; if(c_y>24) scroll(); link[c_y]=0; }

void con_render(int cursor){
    for(int i=0;i<1000;i++){
        int x=i%40*8,y=i/40*8,a=c_col[i],r=(a>>4)&1;
        if(cursor&&i==c_y*40+c_x) r^=1;
        glyph(x,y,c_ch[i],r?c_bg:a&15,r?a&15:c_bg);
    }
}
static const u8 ctl_col[32]={0};
static int color_code(int c){
    switch(c){
    case 5:return WHITE; case 28:return RED; case 30:return GREEN; case 31:return BLUE; case 129:return ORANGE;
    case 144:return BLACK; case 149:return BROWN; case 150:return LRED; case 151:return DGREY; case 152:return GREY;
    case 153:return LGREEN; case 154:return LBLUE; case 155:return LGREY; case 156:return PURPLE; case 158:return YELLOW; case 159:return CYAN;
    }
    return -1;
}
void con_putc(int c){
    c&=255; (void)ctl_col;
    int k=color_code(c);
    if(k>=0){ c_color=k; return; }
    switch(c){
    case 10: case 13: newline(); return;
    case 147: clear(); return;
    case 19: c_x=c_y=0; return;
    case 17: c_y++; if(c_y>24) scroll(); return;
    case 145: if(c_y) c_y--; return;
    case 29: if(++c_x>39){ c_x=0; c_y++; if(c_y>24) scroll(); } return;
    case 157: if(c_x) c_x--; else if(c_y){ c_y--; c_x=39; } return;
    case 18: rev=1; return;
    case 146: rev=0; return;
    }
    if(c<32||(c>=128&&c<160)) return;
    c_ch[c_y*40+c_x]=c; c_col[c_y*40+c_x]=c_color|(rev<<4);
    if(++c_x>39){ c_x=0; c_y++; if(c_y>24) scroll(); link[c_y]=1; }
}
void con_print(const char *s){ while(*s) con_putc((u8)*s++); }
void con_printf(const char *f, ...){
    char b[256]; va_list ap; va_start(ap,f); kvsnprintf(b,sizeof b,f,ap); va_end(ap); con_print(b);
}

static int cursor_key(void){
    int k; u32 t=ms; int last=-1;
    for(;;){
        if((k=kbhit())) break;
        int on=!(((ms-t)/330)&1);
        if(on!=last){ con_render(on); present(); last=on; }
        hlt();
    }
    con_render(0);
    return k;
}
static int top(int y){ while(y>0&&link[y]) y--; return y; }
static int bot(int y){ while(y<24&&link[y+1]) y++; return y; }

int con_readline(char *buf, int max, int fkeys){
    int in_x=c_x; in_y=c_y;
    static const u8 ck[8]={BLACK,WHITE,RED,CYAN,PURPLE,GREEN,BLUE,YELLOW};
    for(;;){
        int k=cursor_key();
        if(k==K_ENTER){
            int t=top(c_y), b=bot(c_y), s=t*40;
            if(in_y>=t&&in_y<=b) s=in_y*40+in_x;
            int e=b*40+40, n=0;
            while(e>s&&c_ch[e-1]==' ') e--;
            for(;s<e&&n<max-1;s++) buf[n++]=c_ch[s];
            buf[n]=0; c_y=b; newline();
            return n;
        }
        if(k==K_ESC||k==(K_CTRL|'C')){ if(!fkeys) return -1; brk=0; newline(); buf[0]=0; return 0; }
        if(k>=K_F1&&k<=K_F8){ if(fkeys) return k; continue; }
        if(k>=(K_CTRL|'1')&&k<=(K_CTRL|'8')){ c_color=ck[k-(K_CTRL|'1')]; continue; }
        if(k>=(K_ALT|'1')&&k<=(K_ALT|'8')){ c_color=8+k-(K_ALT|'1'); continue; }
        switch(k){
        case K_UP: if(c_y) c_y--; continue;
        case K_DOWN: c_y++; if(c_y>24) scroll(); continue;
        case K_LEFT: con_putc(157); continue;
        case K_RIGHT: con_putc(29); continue;
        case K_HOME: if(down[SC_LSHIFT]||down[SC_RSHIFT]) clear(); else c_x=c_y=0; continue;
        case K_END: { int b=bot(c_y),e=b*40+39,s=top(c_y)*40; while(e>=s&&c_ch[e]==' ') e--; e++; if(e>b*40+39) e=b*40+39; c_y=e/40; c_x=e%40; continue; }
        case K_BS:
            if(c_x==0&&!link[c_y]) continue;
            con_putc(157);          // recua e apaga
        case K_DEL: {
            int i=c_y*40+c_x,e=bot(c_y)*40+39;
            for(;i<e;i++){ c_ch[i]=c_ch[i+1]; c_col[i]=c_col[i+1]; }
            c_ch[e]=' '; continue; }
        case K_INS: {
            int i=c_y*40+c_x,e=bot(c_y)*40+39;
            for(;e>i;e--){ c_ch[e]=c_ch[e-1]; c_col[e]=c_col[e-1]; }
            c_ch[i]=' '; continue; }
        }
        if(k>=32&&k<256&&k!=127){
            if(bot(c_y)-top(c_y)>=3&&c_x==39&&c_y==bot(c_y)) continue;   // limite de 160 caracteres
            // preserva a ligacao ao digitar no meio de uma linha longa
            rev=0; con_putc(upch(k));
        }
    }
}
