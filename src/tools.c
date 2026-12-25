// Calculadora, paint, editor de texto e piano
#include "os.h"

static const char arrow_out[]="#......" "##....." "#.#...." "#..#..." "#...#.." "#....#." "#..####" "#.#...." "##....." "#......";
static const char arrow_in[]= "......." "......." ".#....." ".##...." ".###..." ".####.." ".##...." ".#....." "......." ".......";
_Static_assert(sizeof arrow_out==71&&sizeof arrow_in==71,"seta 7x10");
static void mouse_arrow(int x,int y){ bitmap(x,y,arrow_in,7,10,WHITE); bitmap(x,y,arrow_out,7,10,BLACK); }
// -------------------------------------------------------------- calculadora
void app_calc(const char *arg){
    static const char *bt[5][7]={{"7","8","9","/","(","SIN(","SQR("},{"4","5","6","*",")","COS(","LOG("},{"1","2","3","-","^","TAN(","EXP("},{"0",".","E","+","PI","ATN(","ABS("},{"C","\xB9","ANS","=","","INT(",""}};
    char ex[80]=""; char hist[4][84]={"","","",""}; double ans=0; char res[40]="0"; int bad=0,omb=1,sel=-1; scpy(ex,arg,80); (void)arg;
    border=DGREY;
    for(;;){
        cls(GREY); frect(12,4,296,14,DGREY); text(18,7,"CALCULADORA",YELLOW); text(210,7,"RADIANOS",LGREY);
        frect(12,20,296,72,BLACK); rect(12,20,296,72,LGREEN);
        for(int i=0;i<4;i++) text(18,24+i*9,hist[i],GREEN);
        int l=slen(ex); const char *s=l>34?ex+l-34:ex; text(18,64,s,LGREEN); frect(18+slen(s)*8,64,8,8,LGREEN);
        text(300-slen(bad?"ERRO":res)*8,78,bad?"ERRO":res,bad?LRED:WHITE);
        for(int r=0;r<5;r++) for(int c=0;c<7;c++){
            if(!bt[r][c][0]) continue;
            int x=12+c*43,y=98+r*19,in=mx>=x&&mx<x+38&&my>=y&&my<y+16, d=c<3?LBLUE:c<5?ORANGE:GREEN;
            if(r==4) d=c==0?RED:c==3?LRED:BLUE;
            frect(x+2,y+2,38,16,DGREY); frect(x,y,38,16,d); rect(x,y,38,16,in?WHITE:BLACK);
            text(x+19-slen(bt[r][c])*4,y+4,bt[r][c],WHITE);
            if(in&&(mb&1)&&!omb) sel=r*7+c;
        }
        omb=mb&1; mouse_arrow(mx,my);
        int k=kbhit(); const char *add=0; char one[2]={0,0}; int eq=0;
        if(sel>=0){ const char *b=bt[sel/7][sel%7]; sel=-1; sfx(900,900,20);
            if(b[0]=='C'&&!b[1]) k='\1'; else if(b[0]=='=') eq=1; else if((u8)b[0]==0xB9) k=K_BS; else add=b; }
        if(k==K_ESC) return;
        if(k=='\1'||k==K_DEL){ ex[0]=0; bad=0; scpy(res,"0",40); }
        else if(k==K_BS){ if(ex[0]) ex[slen(ex)-1]=0; }
        else if(k==K_ENTER||k=='=') eq=1;
        else if(k>=32&&k<127){ one[0]=k==','?'.':upch(k); add=one; }
        if(add&&slen(ex)+slen(add)<79){
            if(!ex[0]&&(*add=='+'||*add=='*'||*add=='/'||*add=='^')) scpy(ex,"ANS",80);
            scpy(ex+slen(ex),add,80-slen(ex));
        }
        if(eq&&ex[0]){
            char t[256]; int n=0; for(int i=0;ex[i]&&n<220;i++){          // troca ANS pelo ultimo valor
                if(!memcmp(ex+i,"ANS",3)){ t[n++]='('; char v[40]; fmt_num(ans,v); for(char *q=v;*q;q++) t[n++]=*q; t[n++]=')'; i+=2; } else t[n++]=ex[i]; }
            t[n]=0; double v; bad=!basic_eval(t,&v);
            if(!bad){ ans=v; fmt_num(v,res); memmove(hist[0],hist[1],3*84); ksnprintf(hist[3],36,"%s=%s",ex,res); ex[0]=0; sfx(800,1200,40); } else sfx(200,150,150);
        }
        frame();
    }
}

// -------------------------------------------------------------------- paint
#define PH 168
static u8 pic[W*PH], undo[W*PH], ptmp[W*PH];
static void fill(int x,int y,int c){
    static u16 st[W*PH][2]; int n=0,o=pic[y*W+x]; if(o==c) return;
    pic[y*W+x]=c; st[n][0]=x; st[n++][1]=y;
    while(n){ n--; x=st[n][0]; y=st[n][1];
        static const int d[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
        for(int i=0;i<4;i++){ int a=x+d[i][0],b=y+d[i][1]; if(a>=0&&b>=0&&a<W&&b<PH&&pic[b*W+a]==o){ pic[b*W+a]=c; st[n][0]=a; st[n++][1]=b; } } }
}
static void thick(int x0,int y0,int x1,int y1,int s,int c){
    int dx=x1-x0,dy=y1-y0,n=(int)k_sqrt(dx*dx+dy*dy)+1;
    for(int i=0;i<=n;i++){ int x=x0+dx*i/n,y=y0+dy*i/n; if(s<=1) pset(x,y,c); else if(s==2) frect(x,y,2,2,c); else fcircle(x,y,s/2,c); }
}
enum { P_PEN,P_LINE,P_RECT,P_FRECT,P_CIRC,P_FILL,P_SPRAY,P_ERASE,P_TEXT,P_N };
void app_paint(const char *arg){
    static const char *tn[P_N]={"LAPIS","LINHA","CAIXA","BLOCO","CIRCULO","BALDE","SPRAY","BORRACHA","TEXTO"};
    static const char tk[]="LNRBCDSEX"; static const char *ic[P_N]={"L","N","R","B","C","D","S","E","X"};
    static int init; int tool=0,col=BLACK,size=2,cx=160,cy=80,omx=mx,omy=my,drag=0,sx=0,sy=0,lx=0,ly=0,dirty=0,kdraw=0,msgt=0; char name[17]="",msg[40]="";
    if(!init){ init=1; memset(pic,WHITE,sizeof pic); }
    if(arg[0]){ scpy(name,arg,17); int t=0; int n=fs_load(name,ptmp,sizeof ptmp,&t); if(n==sizeof pic&&t==FT_IMG) memcpy(pic,ptmp,n); else memset(pic,WHITE,sizeof pic); }
    memcpy(undo,pic,sizeof pic); border=GREY;
    for(;;){
        if(mx!=omx||my!=omy){ cx=mx; cy=my; omx=mx; omy=my; }
        int sp=down[SC_LSHIFT]||down[SC_RSHIFT]?4:1;
        if(down[SC_LEFT]) cx-=sp; if(down[SC_RIGHT]) cx+=sp; if(down[SC_UP]) cy-=sp; if(down[SC_DOWN]) cy+=sp;
        if(cx<0) cx=0; if(cx>319) cx=319; if(cy<0) cy=0; if(cy>199) cy=199;
        kdraw=down[SC_SPACE]; int b=(mb&1)||kdraw, rb=mb&2, k=kbhit();
        if(k==K_ESC){ if(drag){ drag=0; memcpy(pic,undo,sizeof pic); while(mb||down[SC_SPACE]) hlt(); continue; }
            if(!dirty) return;
            frect(40,80,240,32,BLUE); rect(40,80,240,32,LBLUE); textc(86,"SAIR SEM SALVAR?",WHITE); textc(98,"S = SIM   N = NAO",YELLOW); int q; do q=upch(waitkey()&255); while(q!='S'&&q!='N'&&q!=K_ESC); if(q=='S') return; continue; }
        if(k==K_F2||k==(K_CTRL|'S')){ if(ui_prompt("SALVAR DESENHO COMO:",name,17)){ int i=fs_find(name); int ok=(i<0||dir[i].type==FT_IMG)&&fs_save(name,FT_IMG,pic,sizeof pic); scpy(msg,ok?(disk_ok?"SALVO!":"SALVO SO NA MEMORIA"):"ERRO: NOME EM USO OU DISCO CHEIO",40); if(ok) dirty=0; msgt=100; } continue; }
        if(k==K_F3||k==(K_CTRL|'O')){ if(ui_pick(FT_IMG,name)){ if(fs_load(name,ptmp,sizeof ptmp,0)==sizeof pic){ memcpy(undo,pic,sizeof pic); memcpy(pic,ptmp,sizeof pic); dirty=0; } } continue; }
        if(k==K_F4||k==(K_CTRL|'N')){ memcpy(undo,pic,sizeof pic); memset(pic,col,sizeof pic); dirty=1; }
        if((k==(K_CTRL|'Z')||(k<256&&upch(k)=='U'))&&!drag){ memcpy(ptmp,pic,sizeof pic); memcpy(pic,undo,sizeof pic); memcpy(undo,ptmp,sizeof pic); }
        if(k=='+'&&size<16) size++; if(k=='-'&&size>1) size--;
        if(k>0&&k<256&&k!=' ') for(int i=0;i<P_N;i++) if(tk[i]==upch(k)) tool=i;
        if(k=='.') col=(col+1)&15; if(k==',') col=(col+15)&15;
        if(b&&!drag){
            if(cy>=PH){
                if(cx<160) col=(cy-PH-2)/10>0?8+cx/20:cx/20; else if(cy<PH+16){ int t=(cx-164)/16; if(t>=0&&t<P_N) tool=t; }
                while((mb&1)||down[SC_SPACE]) hlt();
                col&=15; continue;
            }
            memcpy(undo,pic,sizeof pic); drag=1; dirty=1; sx=lx=cx; sy=ly=cy;
            if(tool==P_FILL){ fill(cx,cy,col); }
            if(tool==P_TEXT){
                char t[34]=""; while(mb&1) hlt(); kbflush();
                if(ui_prompt("TEXTO:",t,33)){ memcpy(scr,pic,sizeof pic); clip_set(0,0,W,PH); text(sx,sy,t,col); memcpy(pic,scr,sizeof pic); clip_set(0,0,W,H); }
                drag=0; continue;
            }
        }
        if(rb&&cy<PH) col=pic[cy*W+cx];
        memcpy(scr,pic,sizeof pic); clip_set(0,0,W,PH);
        if(drag){
            int c=tool==P_ERASE?WHITE:col;
            if(tool==P_PEN||tool==P_ERASE){ thick(lx,ly,cx,cy,tool==P_ERASE?size*3:size,c); memcpy(pic,scr,sizeof pic); }
            else if(tool==P_SPRAY){ for(int i=0;i<size*4;i++){ double a=rndf()*2*PI,r=rndf()*size*3; pset(cx+(int)(r*k_cos(a)),cy+(int)(r*k_sin(a)),c); } memcpy(pic,scr,sizeof pic); }
            else if(tool==P_LINE) thick(sx,sy,cx,cy,size,c);
            else if(tool==P_RECT||tool==P_FRECT){ int x0=sx<cx?sx:cx,y0=sy<cy?sy:cy,w=sx<cx?cx-sx:sx-cx,h=sy<cy?cy-sy:sy-cy; if(tool==P_FRECT) frect(x0,y0,w+1,h+1,c); else for(int i=0;i<size&&w-2*i>=0&&h-2*i>=0;i++) rect(x0+i,y0+i,w+1-2*i,h+1-2*i,c); }
            else if(tool==P_CIRC){ int r=(int)k_sqrt((cx-sx)*(cx-sx)+(cy-sy)*(cy-sy)); for(int i=0;i<size&&r-i>=0;i++){ circle(sx,sy,r-i,c); if(i) circle(sx+1,sy,r-i,c); } }
            lx=cx; ly=cy;
            if(!b){ memcpy(pic,scr,sizeof pic); drag=0; }
        }
        clip_set(0,0,W,H);
        frect(0,PH,W,H-PH,DGREY); frect(0,PH,W,1,BLACK);
        for(int i=0;i<16;i++){ int x=i%8*20,y=PH+2+i/8*10; frect(x+1,y,18,9,i); if(i==col) rect(x,y-1,20,11,i==WHITE?RED:WHITE); }
        for(int i=0;i<P_N;i++){ frect(164+i*16,PH+3,14,12,i==tool?YELLOW:LBLUE); text(167+i*16,PH+5,ic[i],i==tool?BLACK:WHITE); }
        textf(164,PH+16,WHITE,"%s %d",tn[tool],size); textf(256,PH+16,LGREY,"%d,%d",cx,cy);
        if(msgt){ msgt--; text(2,PH+24,msg,LGREEN); } else text(2,PH+24,"F2 SALVA F3 ABRE F4 LIMPA U DESFAZ +-",LGREY);
        if(cy<PH){ int c=scr[cy*W+cx]==BLACK?WHITE:BLACK; line(cx-4,cy,cx-2,cy,c); line(cx+2,cy,cx+4,cy,c); line(cx,cy-4,cx,cy-2,c); line(cx,cy+2,cx,cy+4,c); } else mouse_arrow(cx,cy);
        frame();
    }
}

// ------------------------------------------------------------------- editor
#define EMAX 60000
static char eb[EMAX+1], clipb[EMAX+1]; static int en, vl[EMAX+2], nvl, clipn;
static void layout(void){                   // quebra de linha por palavra, 40 colunas
    int i=0; nvl=0; vl[nvl++]=0;
    while(i<en){
        int s=i,sp=-1;
        while(i<en&&eb[i]!='\n'&&i-s<39){ if(eb[i]==' ') sp=i; i++; }
        if(i<en&&eb[i]=='\n'){ i++; vl[nvl++]=i; }
        else if(i<en){ if(eb[i]==' ') i++; else if(sp>s) i=sp+1; vl[nvl++]=i; }
    }
}
static void ins(int at,const char *s,int n){ if(en+n>EMAX) return; memmove(eb+at+n,eb+at,en-at); memcpy(eb+at,s,n); en+=n; }
static void del(int at,int n){ if(at<0||at+n>en) return; memmove(eb+at,eb+at+n,en-at-n); en-=n; }
static int e_type;
static int e_load(const char *n){ int t=FT_SEQ; int l=fs_load(n,eb,EMAX,&t); if(l<0||(t!=FT_SEQ&&t!=FT_PRG)){ en=0; e_type=FT_SEQ; return 0; } en=l; e_type=t; return 1; }
void app_editor(const char *arg){
    char name[17]="",msg[40]=""; int cur=0,topl=0,goal=-1,dirty=0,sel=-1; static int blink;
    en=0; e_type=FT_SEQ; border=LBLUE;
    if(arg[0]){ char a[17]; int j=0; for(const char *s=arg;*s&&j<16;s++) if(*s!='"') a[j++]=*s; a[j]=0; scpy(name,a,17); int i=fs_find(a); if(i>=0&&dir[i].type!=FT_SEQ&&dir[i].type!=FT_PRG) name[0]=0; else if(!e_load(a)) scpy(msg,"ARQUIVO NOVO",40); }
    layout();
    for(;;){
        int l=0; { int a=0,b=nvl-1; while(a<b){ int m=(a+b+1)/2; if(vl[m]<=cur) a=m; else b=m-1; } l=a; }
        int c=cur-vl[l]; if(l<topl) topl=l; if(l>topl+21) topl=l-21;
        int s0=sel<0?-1:sel<cur?sel:cur, s1=sel<0?-1:sel<cur?cur:sel;
        cls(BLUE); frect(0,0,W,10,LBLUE); textf(2,1,BLUE,"%s%s",name[0]?name:"SEM NOME",dirty?" *":""); textf(200,1,BLUE,"LIN %d COL %d",l+1,c+1);
        for(int r=0;r<22&&topl+r<nvl;r++){ int a=vl[topl+r],b=topl+r+1<nvl?vl[topl+r+1]:en;
            for(int i=a;i<b;i++){ int in=i>=s0&&i<s1; if(eb[i]!='\n') glyph((i-a)*8,13+r*8,(u8)eb[i],in?BLUE:WHITE,in?LBLUE:-1); else if(in) frect((i-a)*8,13+r*8,4,8,LBLUE); } }
        if((ms/400)&1||blink>0){ if(blink) blink--; frect(c*8,13+(l-topl)*8,2,8,YELLOW); }
        frect(0,190,W,10,LBLUE); text(2,191,msg[0]?msg:"^S SALVA ^O ABRE ^N NOVO ^C^X^V ESC SAI",BLUE);
        present();
        int k=kbhit(); if(!k){ hlt(); u32 t=ms; while(!(k=kbhit())&&ms-t<200) hlt(); if(!k) continue; }
        msg[0]=0; blink=1; int sh=down[SC_LSHIFT]||down[SC_RSHIFT], mv=k>=K_UP&&k<=K_PGDN;
        if(mv){ if(sh){ if(sel<0) sel=cur; } else sel=-1; }
        if(k!=K_UP&&k!=K_DOWN&&k!=K_PGUP&&k!=K_PGDN) goal=-1; else if(goal<0) goal=c;
        int go=-1;
        if(k==K_LEFT&&cur) cur--; else if(k==K_RIGHT&&cur<en) cur++;
        else if(k==K_UP) go=l-1; else if(k==K_DOWN) go=l+1; else if(k==K_PGUP) go=l>20?l-20:0; else if(k==K_PGDN) go=l+20<nvl?l+20:nvl-1;
        else if(k==K_HOME) cur=vl[l]; else if(k==K_END) cur=l+1<nvl?vl[l+1]-1:en;
        if(go>=0&&go<nvl){ int e=go+1<nvl?vl[go+1]-1:en; cur=vl[go]+goal; if(cur>e) cur=e; }
        if(mv) continue;
        int has=sel>=0&&s0!=s1;
        if(k==(K_CTRL|'A')){ sel=0; cur=en; continue; }
        if(k==(K_CTRL|'C')||k==(K_CTRL|'X')){ if(has){ clipn=s1-s0; memcpy(clipb,eb+s0,clipn); if(k==(K_CTRL|'X')){ del(s0,clipn); cur=s0; sel=-1; dirty=1; layout(); } else scpy(msg,"COPIADO",40); } continue; }
        if(k==K_ESC){
            if(!dirty) return;
            frect(40,80,240,32,BLACK); rect(40,80,240,32,LBLUE); textc(86,"SALVAR ANTES DE SAIR?",WHITE); textc(98,"S SIM  N NAO  ESC VOLTA",YELLOW);
            int q; do q=upch(waitkey()&255); while(q!='S'&&q!='N'&&q!=K_ESC); if(q=='N') return; if(q==K_ESC) continue; k=K_CTRL|'S'|0x10000;
        }
        if(k==K_F2||(k&0xFFFF)==(K_CTRL|'S')){
            if((name[0]&&k!=K_F2)||ui_prompt("SALVAR COMO:",name,17)){ int i=fs_find(name);
                if(i>=0&&dir[i].type!=FT_SEQ&&dir[i].type!=FT_PRG){ scpy(msg,"NOME USADO POR OUTRO TIPO",40); name[0]=0; }
                else if(fs_save(name,i>=0?dir[i].type:e_type,eb,en)){ dirty=0; scpy(msg,disk_ok?"SALVO!":"SALVO SO NA MEMORIA",40); if(k&0x10000) return; } else scpy(msg,"ERRO AO SALVAR",40); }
            continue; }
        if((k==K_F3||k==(K_CTRL|'O')||k==(K_CTRL|'N'))){
            if(dirty){ frect(40,80,240,32,BLACK); rect(40,80,240,32,LRED); textc(86,"DESCARTAR MUDANCAS?",WHITE); textc(98,"S SIM   N NAO",YELLOW); int q; do q=upch(waitkey()&255); while(q!='S'&&q!='N'&&q!=K_ESC); if(q!='S') continue; }
            if(k==(K_CTRL|'N')){ en=0; name[0]=0; e_type=FT_SEQ; cur=topl=0; sel=-1; dirty=0; }
            else if(ui_pick(FT_SEQ,name)){ e_load(name); cur=topl=0; sel=-1; dirty=0; }
            layout(); continue; }
        int ed=0;
        if(has&&(k==K_BS||k==K_DEL||k==K_ENTER||k==K_TAB||(k>=32&&k<256)||k==(K_CTRL|'V'))){ del(s0,s1-s0); cur=s0; ed=1; if(k==K_BS||k==K_DEL) k=0; }
        sel=-1;
        if(k==K_BS&&cur){ del(--cur,1); ed=1; } else if(k==K_DEL&&cur<en){ del(cur,1); ed=1; }
        else if(k==(K_CTRL|'V')){ if(en+clipn<=EMAX){ ins(cur,clipb,clipn); cur+=clipn; ed=1; } }
        else if(en<EMAX-4){ char ch=k; if(k==K_TAB){ ins(cur,"    ",4); cur+=4; ed=1; } else if(k==K_ENTER||(k>=32&&k<256)){ ins(cur,&ch,1); cur++; ed=1; } }
        if(ed){ dirty=1; layout(); }
    }
}

// -------------------------------------------------------------------- piano
void app_piano(const char *arg){
    (void)arg; border=BLACK; int oct=1;
    static const u8 sc[]={0x2C,0x1F,0x2D,0x20,0x2E,0x2F,0x22,0x30,0x23,0x31,0x24,0x32,0x10,0x03,0x11,0x04,0x12,0x13,0x06,0x14,0x07,0x15,0x08,0x16,0x17};
    static const char nm[]="ZSXDCVGBHNJMQ2W3ER5T6Y7UI"; static const u8 blk[12]={0,1,0,1,0,0,1,0,1,0,1,0};
    static const char *nn[]={"DO","DO#","RE","RE#","MI","FA","FA#","SOL","SOL#","LA","LA#","SI"}; int last=-1; u8 bars[40]; memset(bars,0,40);
    for(;;){
        int k; while((k=kbhit())){ if(k==K_ESC){ sound(0); return; } if(k==K_UP&&oct<4) oct++; if(k==K_DOWN&&oct>0) oct--; }
        int n=-1; for(int i=0;i<25;i++) if(down[sc[i]]) n=i;
        if(n!=last){ sound(n<0?0:(int)(130.81*k_pow(2,oct+n/12.0)+0.5)); last=n; }
        memmove(bars,bars+1,39); bars[39]=n<0?0:n+1;
        cls(BLACK); bigtext(12,6,"PIANO",LBLUE,2); textf(130,10,WHITE,"OITAVA %d (\xB7\xB8)  %s",oct+1,n<0?"":nn[n%12]);
        for(int i=0;i<40;i++) if(bars[i]) frect(i*8,92-bars[i]*2,8,4,2+bars[i]%13);
        int w=0; for(int i=0;i<25;i++) if(!blk[i%12]){ int x=10+w*20; frect(x,100,19,80,i==n?YELLOW:WHITE); glyph(x+6,168,nm[i],BLACK,-1); w++; }
        w=0; for(int i=0;i<25;i++) if(!blk[i%12]) w++; else { int x=10+w*20-6; frect(x,100,12,46,i==n?ORANGE:DGREY); rect(x,100,12,46,BLACK); glyph(x+2,134,nm[i],WHITE,-1); }
        textc(188,"ESC SAI",GREY); frame();
    }
}
