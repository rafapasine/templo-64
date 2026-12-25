// Jogos retro
#include "os.h"
enum { G_SNAKE, G_BLOCKS, G_INV, G_PONG, G_BRICKS, G_MAZE };

static int pausekey(int k){             // P pausa; devolve 1 se ESC
    if(k==K_ESC) return 1;
    if(k=='p'||k=='P'){ sound(0); textc(96," PAUSA ",WHITE); if(waitkey()==K_ESC) return 1; }
    return 0;
}

// -------------------------------------------------------------------- cobra
void app_snake(const char *a){
    (void)a;
    static u16 q[1000]; static u8 g[1000];
again:;
    int head=2,tail=0,dx=1,dy=0,score=0,t=0,food,grow=3; int turn[4],nt=0;
    memset(g,0,1000); border=GREEN;
    for(int i=0;i<3;i++){ q[i]=12*40+10+i; g[q[i]]=1; }
    do food=40*(2+rndi(22))+1+rndi(38); while(g[food]);
    for(;;){
        int k; while((k=kbhit())){ if(pausekey(k)) return; if(k>=K_UP&&k<=K_RIGHT&&nt<4) turn[nt++]=k;
            int u=k<256?upch(k):0; if(nt<4&&(u=='W'||u=='S'||u=='A'||u=='D')) turn[nt++]=u=='W'?K_UP:u=='S'?K_DOWN:u=='A'?K_LEFT:K_RIGHT; }
        int sp=8-score/50; if(sp<3) sp=3;
        if(++t>=sp){
            t=0;
            if(nt){ int d=turn[0]; for(int i=1;i<nt;i++) turn[i-1]=turn[i]; nt--;
                if(d==K_UP&&!dy){dx=0;dy=-1;} else if(d==K_DOWN&&!dy){dx=0;dy=1;} else if(d==K_LEFT&&!dx){dx=-1;dy=0;} else if(d==K_RIGHT&&!dx){dx=1;dy=0;} }
            int h=q[head%1000],x=h%40+dx,y=h/40+dy,n=y*40+x;
            if(!grow){ g[q[tail%1000]]=0; tail++; } else grow--;
            if(x<1||x>38||y<2||y>23||g[n]){ sfx(400,60,500); if(ui_gameover("FIM DE JOGO",score,hiscore(G_SNAKE,score))) goto again; return; }
            q[++head%1000]=n; g[n]=1;
            if(n==food){ score+=10; grow+=3; sfx(600,1200,60); do food=40*(2+rndi(22))+1+rndi(38); while(g[food]); }
        }
        cls(BLACK); textf(8,0,WHITE,"PONTOS %d",score); text(240,0,"P PAUSA",GREY);
        rect(4,12,312,184,LGREEN);
        for(int i=0;i<1000;i++) if(g[i]) frect(i%40*8,i/40*8,7,7,i==q[head%1000]?YELLOW:GREEN);
        glyph(food%40*8,food/40*8,0xA5,LRED,-1);
        frame();
    }
}

// ------------------------------------------------------------------- blocos
static const u16 shp[7][4]={{0x0F00,0x2222,0x00F0,0x4444},{0x8E00,0x6440,0x0E20,0x44C0},{0x2E00,0x4460,0x0E80,0xC440},{0x6600,0x6600,0x6600,0x6600},
                            {0x6C00,0x4620,0x06C0,0x8C40},{0x4E00,0x4640,0x0E40,0x4C40},{0xC600,0x2640,0x0C60,0x4C80}};
static const u8 bcol[8]={0,CYAN,BLUE,ORANGE,YELLOW,GREEN,PURPLE,RED};
static u8 well[20][10];
static int fits(int s,int r,int x,int y){
    for(int i=0;i<16;i++) if(shp[s][r]&(0x8000>>i)){ int cx=x+i%4,cy=y+i/4; if(cx<0||cx>9||cy>19||(cy>=0&&well[cy][cx])) return 0; } return 1;
}
static void cell(int x,int y,int c){ frect(x,y,8,8,c); line(x,y,x+7,y,WHITE); line(x,y,x,y+7,WHITE); line(x,y+7,x+7,y+7,BLACK); }
void app_blocks(const char *a){
    (void)a;
again:;
    memset(well,0,sizeof well); border=DGREY;
    int s=rndi(7),n=rndi(7),r=0,x=3,y=-1,t=0,score=0,lines=0,over=0;
    while(!over){
        int k,drop=0,lv=lines/10;
        while((k=kbhit())){
            if(pausekey(k)) return;
            int u=k<256?upch(k):k;
            if((k==K_LEFT||u=='A')&&fits(s,r,x-1,y)) x--;
            if((k==K_RIGHT||u=='D')&&fits(s,r,x+1,y)) x++;
            if(k==K_UP||u=='W'){ int q=(r+1)&3; static const int kx[]={0,-1,1,-2,2}; for(int i=0;i<5;i++) if(fits(s,q,x+kx[i],y)){ r=q; x+=kx[i]; sfx(900,900,15); break; } }
            if(k==K_DOWN||u=='S'){ if(fits(s,r,x,y+1)){ y++; score++; } }
            if(k==' '){ while(fits(s,r,x,y+1)){ y++; score+=2; } drop=1; }
        }
        int sp=40-lv*4; if(sp<4) sp=4;
        if(++t>=sp||drop){
            t=0;
            if(!drop&&fits(s,r,x,y+1)) y++;
            else {
                for(int i=0;i<16;i++) if(shp[s][r]&(0x8000>>i)){ int cy=y+i/4; if(cy<0) over=1; else well[cy][x+i%4]=s+1; }
                int c=0;
                for(int j=19;j>=0;j--){ int f=1; for(int i=0;i<10;i++) f&=!!well[j][i]; if(f){ c++; memmove(well[1],well[0],j*10); memset(well[0],0,10); j++; } }
                static const int pt[]={0,100,300,500,800}; score+=pt[c]*(lv+1); lines+=c;
                if(c) sfx(400,1000+c*300,150); else sfx(120,80,40);
                s=n; n=rndi(7); r=0; x=3; y=-1; if(!fits(s,r,x,y)) over=1;
            }
        }
        cls(BLACK);
        for(int j=0;j<25;j++) for(int i=0;i<40;i++) if(i<14||i>25) glyph(i*8,j*8,0xAB,(i+j)&1?BLUE:BLACK,BLACK);
        frect(116,18,88,168,LGREY); frect(120,20,80,160,BLACK);
        for(int j=0;j<20;j++) for(int i=0;i<10;i++) if(well[j][i]) cell(120+i*8,20+j*8,bcol[well[j][i]]);
        int gy=y; while(fits(s,r,x,gy+1)) gy++;
        for(int i=0;i<16;i++) if(shp[s][r]&(0x8000>>i)){ if(gy+i/4>=0) rect(120+(x+i%4)*8,20+(gy+i/4)*8,8,8,DGREY); }
        for(int i=0;i<16;i++) if(shp[s][r]&(0x8000>>i)){ if(y+i/4>=0) cell(120+(x+i%4)*8,20+(y+i/4)*8,bcol[s+1]); }
        frect(216,20,96,84,BLACK); rect(216,20,96,84,LBLUE); text(222,26,"PONTOS",LBLUE); textf(222,36,WHITE,"%d",score);
        text(222,50,"LINHAS",LBLUE); textf(222,60,WHITE,"%d",lines); text(222,74,"NIVEL",LBLUE); textf(222,84,WHITE,"%d",lv+1);
        frect(216,112,96,48,BLACK); rect(216,112,96,48,LBLUE); text(222,117,"PROXIMA",LBLUE);
        for(int i=0;i<16;i++) if(shp[n][0]&(0x8000>>i)) cell(240+i%4*8,132+i/4*8,bcol[n+1]);
        frect(4,20,104,76,BLACK); rect(4,20,104,76,LBLUE); text(8,26,"SETAS MOVEM",LGREY); text(8,38,"\xB7 GIRA",LGREY); text(8,50,"\xB8 DESCE",LGREY); text(8,62,"ESPACO CAI",LGREY); text(8,74,"P PAUSA",LGREY);
        frame();
    }
    sfx(500,60,600); if(ui_gameover("FIM DE JOGO",score,hiscore(G_BLOCKS,score))) goto again;
}

// ---------------------------------------------------------------- invasores
static const u8 inv_spr[3][2][8]={
 {{0x18,0x3C,0x7E,0xDB,0xFF,0x24,0x5A,0xA5},{0x18,0x3C,0x7E,0xDB,0xFF,0x5A,0x81,0x42}},
 {{0x24,0x24,0x7E,0xDB,0xFF,0xBD,0xA5,0x24},{0x24,0xA5,0xBD,0xDB,0xFF,0x7E,0x24,0x42}},
 {{0x3C,0x7E,0xFF,0xDB,0xFF,0x24,0x5A,0x81},{0x3C,0x7E,0xFF,0xDB,0xFF,0x66,0x5A,0x24}}};
static const u8 ship_spr[8]={0x18,0x18,0x3C,0x7E,0xFF,0xFF,0xFF,0xDB};
static void bmp_scale(int x,int y,const u8 *r,int c){ for(int j=0;j<8;j++) for(int i=0;i<8;i++) if(r[j]&(128>>i)) pset(x+i,y+j,c); }
void app_invaders(const char *a){
    (void)a;
    int score,lives,wave;
again:
    score=0; lives=3; wave=0; border=BLACK;
next:;
    u8 al[5][11]; memset(al,1,sizeof al); u8 sh[4][6][20]; memset(sh,1,sizeof sh);
    for(int s=0;s<4;s++) for(int i=0;i<20;i++){ if(i<2||i>17) sh[s][0][i]=0; if(i>6&&i<13) sh[s][4][i]=sh[s][5][i]=0; }
    double px=156; int ax=20,ay=28+(wave%4)*8,dir_=1,tick=0,anim=0,left=55,bx=0,by=-1,ux=-1,inv=0; int ex[4],ey[4]; for(int i=0;i<4;i++) ey[i]=-1;
    static u8 stx[40],sty[40]; for(int i=0;i<40;i++){ stx[i]=rndi(256); sty[i]=rndi(190); }
    int boom=0,bmx=0,bmy=0,step=0;
    for(;;){
        int k; while((k=kbhit())) if(pausekey(k)) return;
        if(down[SC_LEFT]||down[SC_A]) px-=2; if(down[SC_RIGHT]||down[SC_D]) px+=2;
        if(px<4) px=4; if(px>308) px=308;
        if(down[SC_SPACE]&&by<0){ bx=(int)px+4; by=178; sfx(1800,400,120); }
        for(int m=0;m<2&&by>=0;m++){
            by-=2; if(by<14){ by=-1; break; }
            int c=(bx-ax)/16,r=(by-ay)/14;
            if(bx>=ax&&by>=ay&&c<11&&r<5&&al[r][c]&&(bx-ax)%16<10&&(by-ay)%14<9){ al[r][c]=0; left--; score+=(r==0?30:r<3?20:10); by=-1; boom=8; bmx=ax+c*16; bmy=ay+r*14; sfx(300,80,100); break; }
            if(ux>=0&&by<24&&bx>=ux&&bx<ux+16){ score+=100; boom=16; bmx=ux; bmy=16; ux=-1; by=-1; sfx(1500,200,300); break; }
            for(int s=0;s<4;s++){ int sx=38+s*72; if(bx>=sx&&bx<sx+20&&by>=152&&by<164&&sh[s][(by-152)/2][bx-sx]){ for(int i=-1;i<2;i++) if(bx-sx+i>=0&&bx-sx+i<20) sh[s][(by-152)/2][bx-sx+i]=0; by=-1; break; } }
        }
        int spd=left/2+2-wave*2; if(spd<1) spd=1;
        if(++tick>=spd){
            tick=0; anim^=1; int l=99,r=-1; for(int j=0;j<5;j++) for(int i=0;i<11;i++) if(al[j][i]){ if(i<l) l=i; if(i>r) r=i; }
            int v=left<4?4:2;
            if((dir_>0&&ax+r*16+10+v>316)||(dir_<0&&ax+l*16-v<2)){ dir_=-dir_; ay+=6; } else ax+=dir_*v;
            static const short bt[]={98,87,82,73}; if(by<0) sfx(bt[step&3],bt[step&3],30); step++;
        }
        for(int i=0;i<4;i++){
            if(ey[i]<0){ if(left&&rndi(140-wave*10>40?140-wave*10:40)==0){ int c=rndi(11); for(int r=4;r>=0;r--) if(al[r][c]){ ex[i]=ax+c*16+4; ey[i]=ay+r*14+8; break; } } continue; }
            ey[i]+=2; if(ey[i]>192){ ey[i]=-1; continue; }
            for(int s=0;s<4;s++){ int sx=38+s*72; if(ex[i]>=sx&&ex[i]<sx+20&&ey[i]>=152&&ey[i]<164&&sh[s][(ey[i]-152)/2][ex[i]-sx]){ for(int d=-1;d<2;d++) if(ex[i]-sx+d>=0&&ex[i]-sx+d<20) sh[s][(ey[i]-152)/2][ex[i]-sx+d]=0; ey[i]=-1; break; } }
            if(ey[i]>=180&&ey[i]<190&&ex[i]>=px&&ex[i]<px+8&&!inv){ lives--; ey[i]=-1; inv=100; sfx(500,50,500); }
        }
        if(inv) inv--;
        if(ux<0&&rndi(900)==0) ux=0; else if(ux>=0&&++ux>304) ux=-1;
        int low=0; for(int r=0;r<5;r++) for(int c=0;c<11;c++) if(al[r][c]) low=ay+r*14+8;
        cls(BLACK); for(int i=0;i<40;i++) pset(stx[i]+32,sty[i],i&1?DGREY:GREY);
        textf(4,2,WHITE,"PONTOS %d",score); textf(136,2,LBLUE,"ONDA %d",wave+1); for(int i=0;i<lives;i++) bmp_scale(280+i*12,2,ship_spr,LGREEN);
        for(int r=0;r<5;r++) for(int c=0;c<11;c++) if(al[r][c]) bmp_scale(ax+c*16,ay+r*14,inv_spr[r==0?0:r<3?1:2][anim],r==0?LRED:r<3?YELLOW:CYAN);
        for(int s=0;s<4;s++) for(int j=0;j<6;j++) for(int i=0;i<20;i++) if(sh[s][j][i]) frect(38+s*72+i,152+j*2,1,2,GREEN);
        if(ux>=0){ fcircle(ux+8,20,3,PURPLE); frect(ux,20,16,2,LRED); }
        if(!inv||(inv&4)) bmp_scale((int)px,182,ship_spr,LGREEN);
        if(by>=0) frect(bx,by,1,5,WHITE);
        for(int i=0;i<4;i++) if(ey[i]>=0) line(ex[i]+((ey[i]/4)&1),ey[i],ex[i]+((ey[i]/4+1)&1),ey[i]+5,ORANGE);
        if(boom){ boom--; glyph(bmx,bmy,0xAF,YELLOW,-1); }
        frect(0,193,W,1,GREEN); frame();
        if(!left){ wave++; sfx(400,1600,400); delay(600); goto next; }
        if(lives<=0||low>176){ sfx(300,40,800); if(ui_gameover("A TERRA CAIU",score,hiscore(G_INV,score))) goto again; return; }
    }
}

// --------------------------------------------------------------------- pong
void app_pong(const char *a){
    (void)a;
again:;
    double y1=84,y2=84,bx=160,by=100,vx=2.4,vy=1; int s1=0,s2=0,wait=50,rally=0,best=0; border=DGREY;
    for(;;){
        int k; while((k=kbhit())) if(pausekey(k)) return;
        if(down[SC_UP]||down[SC_W]) y1-=3; if(down[SC_DOWN]||down[SC_S]) y1+=3;
        double tgt=vx>0?by-16:84, d=tgt-y2, m=1.75+s1*0.13; if(d>m) d=m; if(d<-m) d=-m; y2+=d;
        if(y1<0) y1=0; if(y1>168) y1=168; if(y2<0) y2=0; if(y2>168) y2=168;
        if(wait) wait--; else {
            bx+=vx; by+=vy;
            if(by<2){ by=2; vy=-vy; sfx(300,300,20); } if(by>194){ by=194; vy=-vy; sfx(300,300,20); }
            if(vx<0&&bx<16&&bx>8&&by>y1-4&&by<y1+32){ vx=-vx*1.05; vy=(by-y1-14)/7; bx=16; rally++; sfx(600,600,30); }
            if(vx>0&&bx>300&&bx<310&&by>y2-4&&by<y2+32){ vx=-vx*1.05; vy=(by-y2-14)/7+(rndf()-0.5); bx=300; sfx(500,500,30); }
            if(vx>6) vx=6; if(vx<-6) vx=-6;
            if(rally>best) best=rally;
            if(bx<-6||bx>326){ if(bx<0) s2++; else s1++; vx=bx<0?2.4:-2.4; vy=rndf()*2-1; bx=160; by=100; wait=50; rally=0; sfx(200,100,300); }
        }
        cls(BLACK); for(int i=0;i<200;i+=12) frect(159,i,2,6,GREY);
        char t[8]; ksnprintf(t,8,"%d",s1); bigtext(110,8,t,LBLUE,3); ksnprintf(t,8,"%d",s2); bigtext(186,8,t,LRED,3);
        frect(8,(int)y1,6,32,LBLUE); frect(306,(int)y2,6,32,LRED); frect((int)bx,(int)by,5,5,WHITE); frame();
        if(s1==9||s2==9){ if(ui_gameover(s1==9?"VOCE VENCEU!":"A CPU VENCEU",s1*10+best,hiscore(G_PONG,s1*10+best))) goto again; return; }
    }
}

// ------------------------------------------------------------------ tijolos
void app_bricks(const char *a){
    (void)a; int score,lives,lv;
again: score=0; lives=3; lv=0; border=BLACK;
next:;
    u8 b[7][16]; int left=0; for(int j=0;j<7;j++) for(int i=0;i<16;i++){ b[j][i]=(lv%3==0||(lv%3==1&&(i+j)&1)||(lv%3==2&&(i/2+j/2)&1)); left+=b[j][i]; }
    double px=140,bx=0,by=0,vx=0,vy=0; int stuck=1,lastm=mx; static const u8 rc[]={RED,LRED,ORANGE,YELLOW,GREEN,CYAN,PURPLE};
    double sp=2.4+lv*0.3; if(sp>4) sp=4;
    for(;;){
        int k,go=0; while((k=kbhit())){ if(pausekey(k)) return; if(k==' ') go=1; }
        if(down[SC_LEFT]||down[SC_A]) px-=4; if(down[SC_RIGHT]||down[SC_D]) px+=4;
        if(mx!=lastm){ px=mx-20; lastm=mx; } if(mb&1) go=1;
        if(px<0) px=0; if(px>280) px=280;
        if(stuck){ bx=px+18; by=179; if(go){ stuck=0; vx=(rndf()-0.5)*2; vy=-sp; } }
        else for(int st=0;st<2;st++){
            bx+=vx/2; if(bx<0){ bx=0; vx=-vx; } if(bx>316){ bx=316; vx=-vx; }
            int i=(int)(bx+2)/20,j=((int)by+2-28)/9; int in=by+2>=28;
            if(in&&j<7&&i<16&&b[j][i]){ b[j][i]=0; left--; vx=-vx; score+=(7-j)*10; sfx(500+(7-j)*90,900,30); }
            by+=vy/2; if(by<14){ by=14; vy=-vy; }
            i=(int)(bx+2)/20; j=((int)by+2-28)/9; in=by+2>=28;
            if(in&&j<7&&i<16&&b[j][i]){ b[j][i]=0; left--; vy=-vy; score+=(7-j)*10; sfx(500+(7-j)*90,900,30); }
            if(vy>0&&by>=179&&by<187&&bx>px-4&&bx<px+40){ vx=(bx+2-px-20)/20*sp*1.1; vy=-k_sqrt(sp*sp*1.4-vx*vx*0.8); by=179; sfx(300,400,30); }
            if(by>200){ lives--; stuck=1; sfx(300,60,400); break; }
        }
        cls(BLACK); frect(0,12,W,2,GREY); textf(4,2,WHITE,"PONTOS %d",score); textf(136,2,LBLUE,"NIVEL %d",lv+1); textf(256,2,LRED,"VIDAS %d",lives);
        for(int j=0;j<7;j++) for(int i=0;i<16;i++) if(b[j][i]){ frect(i*20,28+j*9,19,8,rc[j]); frect(i*20,28+j*9,19,1,WHITE); }
        frect((int)px,184,40,5,LBLUE); frect((int)px+2,184,36,1,WHITE); frect((int)bx,(int)by,4,4,YELLOW);
        if(stuck) textc(130,"ESPACO LANCA A BOLA",LGREY);
        frame();
        if(!left){ lv++; sfx(400,1800,500); delay(600); goto next; }
        if(lives<=0){ if(ui_gameover("FIM DE JOGO",score,hiscore(G_BRICKS,score))) goto again; return; }
    }
}

// ---------------------------------------------------------------- labirinto
#define MZ 17
static u8 mz[MZ][MZ];
static void mz_gen(void){
    memset(mz,1,sizeof mz); static u8 st[MZ*MZ][2]; int n=0,x=1,y=1; mz[1][1]=0; st[n][0]=1; st[n++][1]=1;
    static const int d[4][2]={{0,-2},{0,2},{-2,0},{2,0}};
    while(n){
        x=st[n-1][0]; y=st[n-1][1]; int o[4],c=0;
        for(int i=0;i<4;i++){ int a=x+d[i][0],b=y+d[i][1]; if(a>0&&b>0&&a<MZ-1&&b<MZ-1&&mz[b][a]) o[c++]=i; }
        if(!c){ n--; continue; }
        int i=o[rndi(c)]; mz[y+d[i][1]/2][x+d[i][0]/2]=0; x+=d[i][0]; y+=d[i][1]; mz[y][x]=0; st[n][0]=x; st[n++][1]=y;
    }
    for(int i=0;i<30;i++){ int a=1+rndi(MZ-2),b=1+rndi(MZ-2); if((a+b)&1) mz[b][a]=0; }
    for(int j=0;j<MZ;j++) for(int i=0;i<MZ;i++) if(mz[j][i]) mz[j][i]=1+((i/5+j/5)%3);
}
typedef struct { double x,y; int type,hp; } Ent;      // 1 fantasma, 2 cristal, 3 saida, 4 vida
static const char ghost[]=
 "....####...." "..########.." ".##########." ".##..##..##." ".##..##..##." "############"
 "############" "############" "############" "############" "##.##..##.##" "#...#..#...#";
static const char gem[]=
 ".....##....." "....####...." "...######..." "..########.." ".##########." "############"
 ".##########." "..########.." "...######..." "....####...." ".....##....." "............";
_Static_assert(sizeof ghost==145&&sizeof gem==145,"sprites 12x12");void app_maze(const char *arg){
    (void)arg; int score,lvl,hp;
again: score=0; lvl=1; hp=100;
next:;
    mz_gen(); border=BLACK; static Ent e[40]; int n=0,need=3+lvl/2,open=0; if(need>8) need=8; int left=need;
    double px=1.5,py=1.5,an=mz[1][2]?PI/2:0; int fire=0,hurt=0,cool=0,bob=0;
    int tot=need+4+lvl*2+2; if(tot>38) tot=38;
    while(n<tot){ int x=1+rndi(MZ-2),y=1+rndi(MZ-2); if(mz[y][x]||(x<5&&y<5)) continue; e[n].x=x+0.5; e[n].y=y+0.5; e[n].type=n<need?2:n<need+2?4:1; e[n].hp=2; n++; }
    e[n++]=(Ent){MZ-1.5,MZ-1.5,3,1};
    static double zb[W];
    for(;;){
        int k; while((k=kbhit())) if(pausekey(k)) return;
        double sp=0.055,f=0,s=0;
        if(down[SC_LEFT]) an-=0.05; if(down[SC_RIGHT]) an+=0.05;
        if(down[SC_UP]||down[SC_W]) f+=sp; if(down[SC_DOWN]||down[SC_S]) f-=sp; if(down[SC_A]) s-=sp; if(down[SC_D]) s+=sp;
        double ca=k_cos(an),sa=k_sin(an),nx=px+ca*f-sa*s,ny=py+sa*f+ca*s,r=0.2;
        if(!mz[(int)py][(int)(nx+(nx>px?r:-r))]) px=nx; if(!mz[(int)(ny+(ny>py?r:-r))][(int)px]) py=ny;
        if(f||s) bob++;
        if(cool) cool--; if(fire) fire--; if(hurt) hurt--;
        int shot=0; if(down[SC_SPACE]&&!cool){ cool=16; fire=5; shot=1; sfx(1200,100,120); }
        frect(0,0,W,80,DGREY); frect(0,80,W,80,BROWN);
        for(int y=0;y<160;y+=2) for(int x=(y/2)&1;x<W;x+=4) if(y<50) scr[y*W+x]=BLACK; else if(y>116) scr[y*W+x]=ORANGE;
        for(int x=0;x<W;x+=2){
            double c=(x-160)/190.0,rx=ca-sa*c,ry=sa+ca*c; int ix=(int)px,iy=(int)py,sx=rx>0?1:-1,sy=ry>0?1:-1,side=0;
            double dx=rx?k_fabs(1/rx):1e9,dy=ry?k_fabs(1/ry):1e9,tx=(rx>0?ix+1-px:px-ix)*dx,ty=(ry>0?iy+1-py:py-iy)*dy;
            for(int g=0;g<64;g++){ if(tx<ty){ tx+=dx; ix+=sx; side=0; } else { ty+=dy; iy+=sy; side=1; } if(mz[iy][ix]) break; }
            double z=side?ty-dy:tx-dx; if(z<0.05) z=0.05; zb[x]=zb[x+1]=z;
            double u=side?px+rx*z:py+ry*z; u-=k_floor(u); int h=(int)(150/z), y0=80-h/2;
            static const u8 wc[3][3]={{RED,LRED,DGREY},{BLUE,LBLUE,BLACK},{GREEN,LGREEN,DGREY}}; const u8 *w=wc[mz[iy][ix]-1];
            int tu=(int)(u*32); double vs=32.0/h,v=y0<0?-y0*vs:0;
            for(int y=y0<0?0:y0;y<160&&y<y0+h;y++,v+=vs){
                int tv=(int)v,row=tv>>2,bu=(tu+((row&1)?4:0))&7, c2=((tv&3)==0||bu==0)?w[2]:w[side?0:1];
                if(z>4&&((x/2+y)&1)) c2=z>8?BLACK:(c2==w[1]?w[0]:c2); else if(z>8) c2=w[0];
                scr[y*W+x]=scr[y*W+x+1]=c2;
            }
        }
        int ord[40]; double ez[40]; for(int i=0;i<n;i++){ ord[i]=i; ez[i]=(e[i].x-px)*ca+(e[i].y-py)*sa; }
        for(int i=1;i<n;i++) for(int j=i;j>0&&ez[ord[j]]>ez[ord[j-1]];j--){ int t=ord[j]; ord[j]=ord[j-1]; ord[j-1]=t; }
        int hit=-1;
        for(int q=0;q<n;q++){
            Ent *o=&e[ord[q]]; if(!o->type) continue; double z=ez[ord[q]],dx=o->x-px,dy=o->y-py,d=k_sqrt(dx*dx+dy*dy);
            if(o->type==1){
                double v=0.014+lvl*0.002; if(d<7&&d>0.4){ double ax=o->x-dx/d*v,ay=o->y-dy/d*v; if(!mz[(int)o->y][(int)ax]) o->x=ax; if(!mz[(int)ay][(int)o->x]) o->y=ay; }
                if(d<0.6&&!hurt){ hp-=8+lvl; hurt=25; sfx(200,60,150); }
            } else if(d<0.5){
                if(o->type==2){ o->type=0; score+=50; sfx(700,1700,150); if(!--left) open=1; continue; }
                if(o->type==4){ if(hp<100){ hp+=30; if(hp>100) hp=100; o->type=0; sfx(500,900,150); continue; } }
                if(o->type==3&&open){ score+=200; lvl++; sfx(400,2000,600); delay(700); goto next; }
            }
            if(z<0.2) continue;
            double cxs=160+(-dx*sa+dy*ca)/z*190; int h=(int)(100/z); if(h>400) h=400; int x0=(int)cxs-h/2,yb=80+(int)(70/z)-h;
            if(o->type==3){ h=(int)(150/z); if(h>500) h=500; x0=(int)cxs-h/3; for(int x=x0;x<x0+h*2/3;x++) if(x>=0&&x<W&&zb[x]>z) for(int y=80-h/2<0?0:80-h/2;y<80+h/2&&y<160;y++) if(open?((x+y+ms/60)&3)!=0:((x^y)&2)) scr[y*W+x]=open?LGREEN:GREY; continue; }
            if(o->type==4){ for(int j=0;j<h/2;j++) for(int i=0;i<h/2;i++){ int x=x0+h/4+i,y=yb+h/2+j; int a=i*6/(h/2+1),b=j*6/(h/2+1); if(x>=0&&x<W&&y>=0&&y<160&&zb[x]>z) scr[y*W+x]=((a==2||a==3)&&b>0&&b<5)||((b==2||b==3)&&a>0&&a<5)?RED:WHITE; } continue; }
            const char *b=o->type==1?ghost:gem; int col=o->type==1?(o->hp<2?LRED:LGREY):CYAN;
            int gs=o->type==2?h/2:h, gx=x0+(h-gs)/2, gy=yb+h-gs;
            for(int i=0;i<gs;i++){ int x=gx+i; if(x<0||x>=W||zb[x]<z) continue; int tx=i*12/gs; for(int j=0;j<gs;j++){ int y=gy+j; if(y<0||y>=160) continue; if(b[(j*12/gs)*12+tx]=='#') scr[y*W+x]=col; } }
            if(o->type==1&&shot&&k_fabs(cxs-160)<h*0.4&&zb[160]>z) hit=ord[q];
        }
        if(hit>=0){ if(--e[hit].hp<=0){ e[hit].type=0; score+=25; sfx(900,100,250); } else { double d=ez[hit]; if(d>0.1&&!mz[(int)e[hit].y][(int)(e[hit].x+ca*0.4)]) e[hit].x+=ca*0.4; } }
        int by=(int)(k_sin(bob*0.2)*3); frect(152,136+by,16,24,GREY); frect(156,128+by,8,16,LGREY); frect(158,126+by,4,6,DGREY); if(fire) fcircle(160,122+by,4+fire,YELLOW);
        line(156,80,164,80,WHITE); line(160,76,160,84,WHITE);
        if(hurt>18) for(int i=0;i<W*160;i+=3) scr[i]=RED;
        frect(0,160,W,40,BLACK); frect(0,160,W,2,LGREY); textf(6,168,hp<30?LRED:LGREEN,"VIDA %d",hp); textf(6,182,WHITE,"PONTOS %d",score); textf(110,168,CYAN,"CRISTAIS %d/%d",need-left,need);
        textf(110,182,open?LGREEN:GREY,open?"ACHE A SAIDA!":"SAIDA FECHADA"); textf(224,168,YELLOW,"F%d",lvl);
        for(int j=0;j<MZ;j++) for(int i=0;i<MZ;i++) frect(276+i*2,163+j*2,2,2,mz[j][i]?DGREY:BLACK);
        for(int i=0;i<n;i++) if(e[i].type==2||e[i].type==3) frect(276+(int)(e[i].x)*2,163+(int)(e[i].y)*2,2,2,e[i].type==2?CYAN:LGREEN);
        frect(276+(int)px*2,163+(int)py*2,2,2,YELLOW);
        frame();
        if(hp<=0){ sfx(300,40,900); if(ui_gameover("OS FANTASMAS VENCERAM",score,hiscore(G_MAZE,score))) goto again; return; }
    }
}
