// Simuladores: voo (3D) e foguete (mecanica orbital)
#include "os.h"
#define VH 140                              // altura da janela 3D

// ===================================================================== VOO
typedef struct { double x,y,z; } V3;        // x leste, y altura, z norte (metros)
static V3 cp,cr,cu,cf;                      // camera
#define FOV 200.0
static double dot(V3 a,V3 b){ return a.x*b.x+a.y*b.y+a.z*b.z; }
static V3 tocam(V3 p){ V3 d={p.x-cp.x,p.y-cp.y,p.z-cp.z}; return (V3){dot(d,cr),dot(d,cu),dot(d,cf)}; }
static void poly3(const V3 *w,int n,int c){
    V3 a[8],b[12]; int m=0; for(int i=0;i<n;i++) a[i]=tocam(w[i]);
    for(int i=0;i<n;i++){ V3 p=a[i],q=a[(i+1)%n]; if(p.z>1) b[m++]=p; if((p.z>1)!=(q.z>1)){ double t=(1-p.z)/(q.z-p.z); b[m++]=(V3){p.x+(q.x-p.x)*t,p.y+(q.y-p.y)*t,1}; } }
    if(m<3) return;
    double s[24]; for(int i=0;i<m;i++){ s[i*2]=160+b[i].x/b[i].z*FOV; s[i*2+1]=VH/2-b[i].y/b[i].z*FOV; }
    fpoly(s,m,c);
}
static void line3(V3 p,V3 q,int c){
    p=tocam(p); q=tocam(q); if(p.z<1&&q.z<1) return;
    if(p.z<1){ double t=(1-p.z)/(q.z-p.z); p=(V3){p.x+(q.x-p.x)*t,p.y+(q.y-p.y)*t,1}; }
    if(q.z<1){ double t=(1-q.z)/(p.z-q.z); q=(V3){q.x+(p.x-q.x)*t,q.y+(p.y-q.y)*t,1}; }
    double x0=160+p.x/p.z*FOV,y0=VH/2-p.y/p.z*FOV,x1=160+q.x/q.z*FOV,y1=VH/2-q.y/q.z*FOV;
    if(k_fabs(x0)>1e6||k_fabs(y0)>1e6||k_fabs(x1)>1e6||k_fabs(y1)>1e6) return;
    line((int)x0,(int)y0,(int)x1,(int)y1,c);
}
static void ground_quad(double x0,double z0,double x1,double z1,int c){ V3 q[4]={{x0,0,z0},{x1,0,z0},{x1,0,z1},{x0,0,z1}}; poly3(q,4,c); }

typedef struct { double x,z,r,h; } Mount;
static const Mount mts[]={{-4000,5000,1500,900},{-2600,6400,1300,650},{-5200,3200,1200,600},{5200,7000,1800,1200},{6800,5200,1400,800},{3000,-6000,1500,700},{-3500,-5000,1300,550},{7500,-2000,1600,950},{-7500,-1000,1500,800},{0,9500,2000,1300}};
typedef struct { double x,z,w,d,h; u8 c; } Bld;
static const Bld blds[]={{120,-300,40,60,18,LGREY},{120,-180,40,40,14,LRED},{130,-90,16,16,45,WHITE},{1500,2500,60,60,140,GREY},{1620,2480,50,50,90,LBLUE},{1540,2640,70,50,60,LRED},{1660,2620,45,60,180,LGREY},{1780,2540,60,60,110,CYAN},{1400,2600,50,70,75,ORANGE},{1720,2760,60,45,50,YELLOW},{1500,2780,55,55,120,PURPLE},{-1200,1500,20,20,30,WHITE}};
static const V3 bal[]={{0,250,2200},{900,350,3400},{2300,450,3600},{3200,500,1800},{2600,400,-400},{1200,300,-1900},{0,220,-2600}};
static double terrain(double x,double z){
    double h=0; for(int i=0;i<LEN(mts);i++){ double dx=k_fabs(x-mts[i].x),dz=k_fabs(z-mts[i].z),d=dx>dz?dx:dz; if(d<mts[i].r){ double t=mts[i].h*(1-d/mts[i].r); if(t>h) h=t; } }
    return h;
}
static int runway(double x,double z){ return k_fabs(x)<25&&z>-1000&&z<600; }

static void world(void){
    // ceu e chao separados pelo horizonte inclinado
    for(int y=0;y<VH;y++){ double a=cr.y,b=cf.y*FOV+cu.y*(VH/2-y)-a*160; u8 *d=scr+y*W; int alt=(int)(b*0);(void)alt;
        for(int x=0;x<W;x++,b+=a) d[x]=b>0?(b>75&&((x+y)&1)?BLUE:LBLUE):(b>-5?LGREEN:GREEN); }
    ground_quad(-9000,1700,9000,1800,BLUE); ground_quad(-700,-9000,-600,1700,BLUE);     // rios
    ground_quad(1380,2440,1860,2840,DGREY);                                             // cidade
    double g=cp.y<400?200:cp.y<1500?500:1000, gx=k_floor(cp.x/g)*g, gz=k_floor(cp.z/g)*g;
    for(int i=-12;i<=12;i++) for(int j=-12;j<=12;j++){                                  // pontos do terreno
        V3 p=tocam((V3){gx+i*g,0,gz+j*g}); if(p.z<2) continue; int x=(int)(160+p.x/p.z*FOV),y=(int)(VH/2-p.y/p.z*FOV); if(x>=0&&x<W&&y>=0&&y<VH) frect(x,y,p.z<g*3?2:1,1,LGREEN); }
    ground_quad(25,-420,170,-40,GREY); ground_quad(-25,-1000,25,600,DGREY);
    for(double z=-960;z<580;z+=80) ground_quad(-1.5,z,1.5,z+40,WHITE);
    for(int i=-3;i<=3;i++) if(i){ ground_quad(i*6-2,-990,i*6+2,-960,WHITE); ground_quad(i*6-2,560,i*6+2,590,WHITE); }
}
typedef struct { double d; int kind,i; } Item;
static void objects(u32 got){
    Item it[48]; int n=0;
    for(int i=0;i<LEN(mts);i++) it[n++]=(Item){k_fabs(mts[i].x-cp.x)+k_fabs(mts[i].z-cp.z),0,i};
    for(int i=0;i<LEN(blds);i++) it[n++]=(Item){k_fabs(blds[i].x-cp.x)+k_fabs(blds[i].z-cp.z),1,i};
    for(int i=0;i<LEN(bal);i++) if(!(got&(1u<<i))) it[n++]=(Item){k_fabs(bal[i].x-cp.x)+k_fabs(bal[i].z-cp.z),2,i};
    for(int i=1;i<n;i++) for(int j=i;j>0&&it[j].d>it[j-1].d;j--){ Item t=it[j]; it[j]=it[j-1]; it[j-1]=t; }
    for(int q=0;q<n;q++){
        int i=it[q].i;
        if(it[q].kind==0){
            const Mount *m=&mts[i]; double x=m->x,z=m->z,r=m->r; V3 t={x,m->h,z},c[4]={{x-r,0,z-r},{x+r,0,z-r},{x+r,0,z+r},{x-r,0,z+r}}; static const u8 cc[4]={BROWN,ORANGE,ORANGE,BROWN};
            int vis[4]={cp.z<z,cp.x>x,cp.z>z,cp.x<x};
            for(int p=0;p<2;p++) for(int f=0;f<4;f++) if(vis[f]==p){ V3 a[3]={c[f],c[(f+1)&3],t}; poly3(a,3,cc[f]);
                if(m->h>700){ double k=0.72; V3 s[3]={{c[f].x+(x-c[f].x)*k,m->h*k,c[f].z+(z-c[f].z)*k},{c[(f+1)&3].x+(x-c[(f+1)&3].x)*k,m->h*k,c[(f+1)&3].z+(z-c[(f+1)&3].z)*k},t}; poly3(s,3,(f==1||f==2)?WHITE:LGREY); } }
        } else if(it[q].kind==1){
            const Bld *b=&blds[i]; double x0=b->x-b->w/2,x1=b->x+b->w/2,z0=b->z-b->d/2,z1=b->z+b->d/2,h=b->h; V3 v[8]={{x0,0,z0},{x1,0,z0},{x1,0,z1},{x0,0,z1},{x0,h,z0},{x1,h,z0},{x1,h,z1},{x0,h,z1}};
            static const u8 fc[4][4]={{0,1,5,4},{1,2,6,5},{2,3,7,6},{3,0,4,7}}; int vis[4]={cp.z<z0,cp.x>x1,cp.z>z1,cp.x<x0};
            for(int f=0;f<4;f++) if(vis[f]){ V3 a[4]; for(int k=0;k<4;k++) a[k]=v[fc[f][k]]; poly3(a,4,f&1?b->c:DGREY); if(it[q].d<2500) for(double y=8;y<h-4;y+=12) line3((V3){a[0].x,y,a[0].z},(V3){a[1].x,y,a[1].z},f&1?DGREY:YELLOW); }
            if(cp.y>h) poly3(v+4,4,LGREY);
        } else {
            V3 p=tocam(bal[i]); if(p.z<3) continue; double k=FOV/p.z; if(k>20) k=20; int x=(int)(160+p.x/p.z*FOV),y=(int)(VH/2-p.y/p.z*FOV),r=(int)(18*k); if(r<1) r=1;
            if(x<-200||x>520||y<-200||y>340) continue; line(x-r/2,y+r,x-r/4,y+r+r/2,BROWN); line(x+r/2,y+r,x+r/4,y+r+r/2,BROWN); fcircle(x,y,r,RED); if(r>2){ frect(x-r/4,y-r+1,r/2+1,r*2-1,YELLOW); frect(x-r/4,y+r+r/2,r/2+1,r/3+1,BROWN); }
        }
    }
}
static void gauge(int x,int y,double v,double max,const char *l,int c){
    fcircle(x,y,16,BLACK); circle(x,y,16,LGREY); for(int i=0;i<10;i++){ double a=-2.4+i*0.533; pset(x+(int)(14*k_sin(a)),y-(int)(14*k_cos(a)),WHITE); }
    if(v<0) v=0; if(v>max) v=max; double a=-2.4+v/max*4.8; line(x,y,x+(int)(12*k_sin(a)),y-(int)(12*k_cos(a)),c); textf(x-slen(l)*4,y+19,LGREY,"%s",l);
}
void app_flight(const char *arg){
    (void)arg; border=DGREY;
    cls(BLUE); bigtext(48,10,"SIMULADOR DE VOO",YELLOW,1); frect(0,24,W,1,LBLUE);
    static const char *h[]={"\xB7 \xB8     NARIZ DESCE / SOBE","\xB9 \xBA     INCLINA AS ASAS","A  D    LEME","W  S    MAIS / MENOS MOTOR","F       FLAPS","ESPACO  FREIOS (NO CHAO)","V       VISAO EXTERNA","R       RECOMECA","ESC     SAI"};
    for(int i=0;i<LEN(h);i++) text(24,36+i*12,h[i],WHITE);
    text(12,150,"DECOLE: MOTOR 100%, PASSE DE 110 KM/H",LGREEN); text(12,160,"E PUXE O NARIZ COM A SETA \xB8.",LGREEN); text(12,170,"ESTOURE OS 7 BALOES E POUSE NA PISTA!",LGREEN); textc(188,"TECLE ENTER",YELLOW);
    for(;;){ int k=waitkey(); if(k==K_ESC) return; if(k==K_ENTER||k==' ') break; }
start:;
    double x=0,y=1.5,z=-950,yaw=0,pit=0,rol=0,v=0,vs=0,thr=0,pr=0,rr=0; int gnd=1,flap=0,ext=0,crash=0,flown=0,msgt=150,done=0; u32 got=0; char msg[48]="PISTA 36 LIVRE PARA DECOLAGEM"; double dt=0.02;
    for(;;){
        int k; while((k=kbhit())){ if(k==K_ESC) return; int u=k<256?upch(k):0; if(u=='R') goto start; if(u=='F'){ flap=(flap+1)%3; sfx(200,260,200); } if(u=='V') ext=!ext; if(u=='P'){ textc(60,"PAUSA",WHITE); if(waitkey()==K_ESC) return; } }
        if(!crash){
            if(down[SC_W]||down[SC_PGUP]) thr+=0.012; if(down[SC_S]||down[SC_PGDN]) thr-=0.012; if(thr<0) thr=0; if(thr>1) thr=1;
            double auth=v/45; if(auth>1) auth=1;
            double tp=((down[SC_DOWN]?1:0)-(down[SC_UP]?1:0))*0.55*auth, tr=((down[SC_RIGHT]?1:0)-(down[SC_LEFT]?1:0))*1.3*auth;
            pr+=(tp-pr)*0.08; rr+=(tr-rr)*0.1;
            double stall=(flap==0?30:flap==1?26:23)/k_sqrt(k_cos(rol)>0.3?k_cos(rol):0.3);   // m/s
            pit+=pr*k_cos(rol)*dt; rol+=rr*dt; if(!tr&&k_fabs(rol)<0.6) rol-=rol*0.4*dt;
            if(pit>1.3) pit=1.3; if(pit<-1.3) pit=-1.3; if(rol>PI) rol-=2*PI; if(rol<-PI) rol+=2*PI;
            double rud=((down[SC_D]?1:0)-(down[SC_A]?1:0));
            double acc=thr*5.2*(1-v/130)-0.00065*v*v*(1+flap*0.45)-9.81*k_sin(pit);
            if(gnd){ acc-=v>0.1?0.25:0; if(down[SC_SPACE]) acc-=v>0.2?6:0; if(!runway(x,z)&&v>1) acc-=0.9; }
            v+=acc*dt; if(v<0) v=0;
            if(gnd){
                yaw+=rud*0.5*(v>8?8/v:v/8)*dt*1.5; rol=0; if(pit<0) pit=0; if(pit>0.25) pit=0.25; if(v<stall*0.8) pit-=pit*2*dt; vs=0; y=1.5+terrain(x,z);
                if(v>stall&&pit>0.05){ gnd=0; vs=1; flown=1; scpy(msg,"DECOLOU!",48); msgt=100; }
            } else {
                if(v>8) yaw+=(9.81*k_sin(rol)/(k_cos(rol)>0.35?k_cos(rol):0.35)*0.9/v+rud*0.12)*dt;
                double t=v*k_sin(pit); if(v<stall){ t-=(stall-v)*2.2; pit-=(stall-v)*0.03*dt*3; }
                if(k_cos(rol)<0.5) t-=(0.5-k_cos(rol))*25;
                vs+=(t-vs)*1.6*dt; y+=vs*dt;
                double gh=terrain(x,z);
                if(y<=gh+1.5){
                    if(vs<-4.5||k_fabs(rol)>0.3||gh>1||pit<-0.15){ crash=1; thr=0; sfx(400,30,1200); scpy(msg,vs<-4.5?"CAIU: DESCIDA RAPIDA DEMAIS":gh>1?"BATEU NA MONTANHA":"CAIU: ASA OU NARIZ TORTO",48); }
                    else { gnd=1; sfx(900,300,120); scpy(msg,runway(x,z)?"POUSO NA PISTA! MUITO BOM":"POUSOU FORA DA PISTA",48); msgt=250; if(runway(x,z)&&got==(1u<<LEN(bal))-1) done=1; }
                    y=gh+1.5;
                }
                for(int i=0;i<LEN(blds);i++) if(k_fabs(x-blds[i].x)<blds[i].w/2+4&&k_fabs(z-blds[i].z)<blds[i].d/2+4&&y<blds[i].h+2){ crash=1; thr=0; sfx(400,30,1200); scpy(msg,"BATEU EM UM PREDIO",48); }
            }
            double hv=v*(gnd?1:k_cos(pit)); x+=k_sin(yaw)*hv*dt; z+=k_cos(yaw)*hv*dt;
            for(int i=0;i<LEN(bal);i++) if(!(got&(1u<<i))){ double a=x-bal[i].x,b=y-bal[i].y,c=z-bal[i].z; if(a*a+b*b+c*c<45*45){ got|=1u<<i; sfx(1800,300,200); int n=0; for(int j=0;j<LEN(bal);j++) n+=(got>>j)&1; ksnprintf(msg,48,n==LEN(bal)?"TODOS! AGORA POUSE NA PISTA":"BALAO %d DE %d",n,LEN(bal)); msgt=150; } }
            static int eng; if(++eng>=6&&thr>0.02){ eng=0; int f=45+(int)(thr*60+v*0.3); if(!msgt||msgt<130) sfx(f,f+4,130); }
        }
        PROBE(x,y,z,yaw,pit,rol,v,vs,gnd,crash,got,done);
        // camera
        double cy=k_cos(yaw),sy=k_sin(yaw),cpt=k_cos(pit),sp=k_sin(pit); V3 r0={cy,0,-sy}; cf=(V3){sy*cpt,sp,cy*cpt};
        V3 u0={cf.y*r0.z-cf.z*r0.y,cf.z*r0.x-cf.x*r0.z,cf.x*r0.y-cf.y*r0.x}; double c=k_cos(rol),s=k_sin(rol);
        V3 ar={r0.x*c-u0.x*s,r0.y*c-u0.y*s,r0.z*c-u0.z*s},au={u0.x*c+r0.x*s,u0.y*c+r0.y*s,u0.z*c+r0.z*s},af=cf;
        cp=(V3){x,y+1.5,z}; cr=ar; cu=au;
        if(ext){ cr=r0; cf=(V3){sy,0,cy}; cu=(V3){0,1,0}; double gh=terrain(x-sy*26,z-cy*26); cp=(V3){x-sy*26,(y+7>gh+3?y+7:gh+3),z-cy*26}; }
        clip_set(0,0,W,VH); world(); objects(got);
        if(ext){
#define AP(a,b,d) ((V3){x+ar.x*(a)+au.x*(b)+af.x*(d),y+ar.y*(a)+au.y*(b)+af.y*(d),z+ar.z*(a)+au.z*(b)+af.z*(d)})
            V3 fus[4]={AP(-0.7,0,5),AP(0.7,0,5),AP(0.4,0.3,-5),AP(-0.4,0.3,-5)},top_[4]={AP(-0.7,1.3,3),AP(0.7,1.3,3),AP(0.3,0.8,-5),AP(-0.3,0.8,-5)},wing[4]={AP(-7,1.2,2),AP(7,1.2,2),AP(7,1.2,0.4),AP(-7,1.2,0.4)},tail[4]={AP(-2.4,0.6,-4),AP(2.4,0.6,-4),AP(2.4,0.6,-5.2),AP(-2.4,0.6,-5.2)},fin[3]={AP(0,0.6,-3.6),AP(0,2.6,-5.2),AP(0,0.6,-5.2)},back[4]={AP(-0.7,0,0),AP(0.7,0,0),AP(0.7,1.3,0),AP(-0.7,1.3,0)};
            poly3(fus,4,GREY); poly3(back,4,LGREY); poly3(top_,4,WHITE); poly3(wing,4,RED); poly3(tail,4,RED); poly3(fin,3,LRED);
        } else { line(150,70,157,70,YELLOW); line(163,70,170,70,YELLOW); pset(160,70,YELLOW); }
        clip_set(0,0,W,H);
        // painel
        frect(0,VH,W,60,GREY); frect(0,VH,W,2,LGREY); int kmh=(int)(v*3.6+0.5), hd=((int)(yaw*180/PI)%360+360)%360;
        gauge(24,162,kmh,360,"KM/H",v<30&&!gnd?LRED:WHITE); gauge(66,162,y,2000,"ALT",WHITE); gauge(108,162,vs+15,30,"SOBE",WHITE);
        clip_set(136,146,176,178); { double k=k_tan(pit); for(int j=146;j<178;j++) for(int i=136;i<176;i++){ double b=(j-162)*c-(i-156)*s; scr[j*W+i]=b<k*30?LBLUE:BROWN; } } line(146,162,166,162,YELLOW); clip_set(0,0,W,H); rect(136,146,40,32,BLACK); text(136,181,"HORIZ",LGREY);
        frect(184,146,8,36,BLACK); frect(185,181-(int)(thr*34),6,(int)(thr*34),LGREEN); text(184,185,"M",LGREY);
        textf(200,146,WHITE,"VEL %d",kmh); textf(200,156,WHITE,"ALT %d M",(int)(y-1.5)); textf(200,166,WHITE,"RUMO %03d",hd); textf(200,176,YELLOW,"FLAPS %d",flap);
        { int n=0; for(int j=0;j<LEN(bal);j++) n+=(got>>j)&1; textf(200,186,LRED,"BALOES %d/%d",n,LEN(bal)); }
        // seta para o proximo balao (ou pista)
        { double tx=0,tz=-900; for(int i=0;i<LEN(bal);i++) if(!(got&(1u<<i))){ tx=bal[i].x; tz=bal[i].z; break; } double a=k_atan2(tx-x,tz-z)-yaw; int X=304,Y=160; circle(X,Y,11,BLACK); line(X,Y,X+(int)(10*k_sin(a)),Y-(int)(10*k_cos(a)),YELLOW); frect(X-1,Y-1,3,3,WHITE); }
        if(!gnd&&!crash&&v<32&&(ms/200)&1) textc(24,"PERDA DE SUSTENTACAO!",LRED);
        if(msgt||crash||done){ if(msgt) msgt--; if(done&&gnd&&v<1) scpy(msg,"MISSAO CUMPRIDA!",48); frect(156-slen(msg)*4,6,slen(msg)*8+8,12,BLACK); textc(8,msg,YELLOW); }
        if(crash) textc(60,"R RECOMECA   ESC SAI",WHITE);
        (void)flown; frame();
    }
}

// ================================================================= FOGUETE
// Planeta em escala reduzida (raio 600 km) para voos rapidos; unidades: km, s, t
#define RP 600.0
#define MU 3531.6
#define RM 200.0
#define MUM 65.138
#define DM 12000.0
#define ATM 70.0
static double sim_t;
static double moon_a(double t){ return 1.9+t*k_sqrt(MU/(DM*DM*DM)); }
static void moon(double t,double *x,double *y){ double a=moon_a(t); *x=DM*k_cos(a); *y=DM*k_sin(a); }
static void moonv(double t,double *vx,double *vy){ double a=moon_a(t),v=k_sqrt(MU/DM); *vx=-v*k_sin(a); *vy=v*k_cos(a); }
static void grav(double x,double y,double t,double *ax,double *ay){
    double r2=x*x+y*y,r=k_sqrt(r2),k=-MU/(r2*r); *ax=x*k; *ay=y*k;
    double lx,ly; moon(t,&lx,&ly); double dx=x-lx,dy=y-ly; r2=dx*dx+dy*dy; r=k_sqrt(r2); if(r<1) r=1; k=-MUM/(r*r*r); *ax+=dx*k; *ay+=dy*k;
}
static double rho(double h){ return h<0?1:h>ATM?0:k_exp(-h/5.6); }
typedef struct { double dry,fuel,thr,isp,cap; } Stage;
static double cs,cc,ccx,ccy,csc;            // transformacao da camera
static void tr(double x,double y,double *o){ double a=x*cc-y*cs,b=x*cs+y*cc; o[0]=ccx+a*csc; o[1]=ccy-b*csc; }
static void part(const double *p,int n,int c){ double s[16]; for(int i=0;i<n;i++) tr(p[i*2],p[i*2+1],s+i*2); fpoly(s,n,c); }
static void draw_rocket(int st,double flame,int chute,double chd){
    if(chute){ double p[8]; for(int i=0;i<7;i++){ double a0=PI*i/7,a1=PI*(i+1)/7; double q[6]={0,16,9*k_cos(a0),16+6*k_sin(a0),9*k_cos(a1),16+6*k_sin(a1)}; part(q,3,i&1?WHITE:ORANGE); } (void)p; double a[2],b[2]; tr(-9,16,a); tr(-0.8,2,b); line((int)a[0],(int)a[1],(int)b[0],(int)b[1],LGREY); tr(9,16,a); tr(0.8,2,b); line((int)a[0],(int)a[1],(int)b[0],(int)b[1],LGREY); (void)chd; }
    double cap[8]={-1.2,0,1.2,0,0.5,2.4,-0.5,2.4},nose[6]={-0.5,2.4,0.5,2.4,0,3.2}; double base=0;
    part(cap,4,LGREY); part(nose,3,RED);
    if(st<=1){ double b[8]={-1.2,-6,1.2,-6,1.2,0,-1.2,0},w[8]={-1.2,-2,1.2,-2,1.2,-1.4,-1.2,-1.4},n[8]={-0.8,-7,0.8,-7,0.4,-6,-0.4,-6}; part(n,4,DGREY); part(b,4,WHITE); part(w,4,BLUE); base=-7; }
    if(st==0){ double b[8]={-1.6,-20,1.6,-20,1.6,-6.5,-1.6,-6.5},w[8]={-1.6,-12,1.6,-12,1.6,-10.5,-1.6,-10.5},f1[6]={-1.6,-20,-3.4,-20.5,-1.6,-16},f2[6]={1.6,-20,3.4,-20.5,1.6,-16},n[8]={-1.1,-21,1.1,-21,0.6,-20,-0.6,-20}; part(n,4,DGREY); part(b,4,LGREY); part(w,4,RED); part(f1,3,RED); part(f2,3,RED); base=-21; }
    if(flame>0){ double l=(st?5:11)*flame*(0.8+rndf()*0.4),w=st?0.7:1.2; double f[6]={-w,base,w,base,0,base-l},g[6]={-w/2,base,w/2,base,0,base-l*0.6}; part(f,3,ORANGE); part(g,3,YELLOW); }
}
void app_rocket(const char *arg){
    (void)arg; border=BLACK; cls(BLACK); for(int i=0;i<90;i++) pset(rndi(W),rndi(H),i&1?GREY:WHITE);
    textc(6,"SIMULADOR ESPACIAL",YELLOW);
    static const char *h[]={"\xB9 \xBA     GIRA O FOGUETE","\xB7 \xB8     MAIS / MENOS MOTOR","Z  X    MOTOR 100% / 0%","ESPACO  SEPARA ESTAGIO / PARAQUEDAS","M       MAPA DA ORBITA","T       TRAVA: SEGUE O MOVIMENTO","G       TRAVA: CONTRA O MOVIMENTO",", .     TEMPO MAIS LENTO / RAPIDO","R       RECOMECA     ESC SAI"};
    for(int i=0;i<LEN(h);i++) text(20,24+i*12,h[i],WHITE);
    static const char *t[]={"PARA ENTRAR EM ORBITA:","1 Z E SUBA RETO ATE 10 KM","2 INCLINE AOS POUCOS PARA A DIREITA","3 CORTE (X) COM APOGEU EM 80 KM","4 NO APOGEU, ACELERE NA HORIZONTAL","  ATE O PERIGEU PASSAR DE 70 KM"};
    for(int i=0;i<LEN(t);i++) text(20,136+i*9,t[i],LGREEN);
    textc(191,"ENTER LANCA",YELLOW);
    for(;;){ int k=waitkey(); if(k==K_ESC) return; if(k==K_ENTER||k==' ') break; }
start:;
    static const Stage S[3]={{4,26,600,290,0},{1.2,8,110,345,0},{2,0,0,0,0}};
    static const int warps[]={1,2,5,10,50,200,1000};
    double x=0,y=RP,vx=0,vy=0,ang=0,om=0,thr=0,fuel[3]={26,8,0}; int st=0,chute=0,map=0,wi=0,lock=0,dead=0,land=1,msgt=200; u32 mis=0; double maxh=0; char msg[48]="PRONTO PARA O LANCAMENTO"; sim_t=0;
    double dbx=0,dby=0,dbvx=0,dbvy=0,dba=0; int deb=0; static u8 sx_[80],sy_[80]; for(int i=0;i<80;i++){ sx_[i]=rndi(256); sy_[i]=rndi(200); }
    static double tx[600],ty[600]; int tn=0; u32 tlast=0; double zoom=0; int hit=0;
    for(;;){
        int k; while((k=kbhit())){
            if(k==K_ESC) return; int u=k<256?upch(k):0;
            if(u=='R') goto start; if(u=='M') map=!map; if(u=='Z') thr=1; if(u=='X') thr=0; if(u=='T') lock=lock==1?0:1; if(u=='G') lock=lock==2?0:2;
            if(u=='P'){ sound(0); textc(60,"PAUSA",WHITE); if(waitkey()==K_ESC) return; }
            if(k=='.'&&wi<6) wi++; if(k==','&&wi>0) wi--; if(k=='+'&&zoom<4) zoom+=0.5; if(k=='-'&&zoom>-3) zoom-=0.5;
            if(k==' '&&!dead){ if(st<2){ deb=200; dbx=0; dby=0; dbvx=-0.1; dbvy=-3; dba=0; st++; land=0; if(k_sqrt(x*x+y*y)<RP+0.02&&st==1&&k_fabs(vx)+k_fabs(vy)<1e-6) land=1; sfx(300,60,250); scpy(msg,st==1?"ESTAGIO 2 ATIVO":"CAPSULA SOLTA",48); msgt=120; } else if(!chute){ chute=1; scpy(msg,"PARAQUEDAS ARMADO",48); msgt=120; } }
        }
        if(down[SC_UP]) thr+=0.02; if(down[SC_DOWN]) thr-=0.02; if(thr<0) thr=0; if(thr>1) thr=1;
        if(fuel[st]<=0||st==2) thr=st==2?0:thr;
        double lx,ly,lvx,lvy; moon(sim_t,&lx,&ly); moonv(sim_t,&lvx,&lvy);
        double dmoon=k_sqrt((x-lx)*(x-lx)+(y-ly)*(y-ly)); int inm=dmoon<2400; double burn=(fuel[st]>0&&st<2)?thr:0;
        double r=k_sqrt(x*x+y*y),alt=inm?dmoon-RM:r-RP;
        if(burn>0&&wi>1) wi=1;
        if(!inm&&alt<ATM&&!land&&wi>2) wi=2; if(alt<20&&wi>3) wi=3; if(alt<500&&wi>5) wi=5;
        double bx=inm?x-lx:x,by=inm?y-ly:y,br=k_sqrt(bx*bx+by*by),ux=bx/br,uy=by/br, rvx=inm?vx-lvx:vx,rvy=inm?vy-lvy:vy;
        // rotacao
        int turn=(down[SC_RIGHT]?1:0)-(down[SC_LEFT]?1:0); if(turn) lock=0;
        if(lock&&k_fabs(rvx)+k_fabs(rvy)>0.001){ double want=k_atan2(rvx,rvy)+(lock==2?PI:0),d=want-ang; while(d>PI) d-=2*PI; while(d<-PI) d+=2*PI; double m=wi>2?9:0.03; if(d>m) d=m; if(d<-m) d=-m; ang+=d; om=0; }
        else { om+=(turn*1.1-om)*0.12; if(!land) ang+=om*0.02; }
        while(ang>PI) ang-=2*PI; while(ang<-PI) ang+=2*PI;
        if(!dead){
            double dt=0.02*warps[wi]; int n=1; while(dt/n>0.25) n++; if(alt>ATM&&dt/n<0.5&&n>1) n=n/2+1; dt/=n;
            for(int q=0;q<n&&!dead;q++){
                double m=S[2].dry; for(int i=st;i<2;i++) m+=S[i].dry+fuel[i];
                double ax,ay; grav(x,y,sim_t,&ax,&ay); double g0x=ax,g0y=ay;
                if(burn>0&&fuel[st]>0){ double a=S[st].thr*burn/m/1000; ax+=k_sin(ang)*a; ay+=k_cos(ang)*a; fuel[st]-=S[st].thr*burn/(S[st].isp*9.81)*dt; if(fuel[st]<=0){ fuel[st]=0; scpy(msg,"SEM COMBUSTIVEL: ESPACO SEPARA",48); msgt=250; } }
                double R=k_sqrt(x*x+y*y),H_=R-RP,sp=k_sqrt(vx*vx+vy*vy);
                if(H_<ATM&&sp>0){ int open=chute&&H_<8&&sp<0.6; if(open) chute=2; else if(chute==2&&sp>0.7) chute=1; double cd=chute==2?0.9:0.008*(st==0?1.2:st==1?1:5); double v=sp*1000,F=0.5*1.2*rho(H_)*v*v*cd*(chute==2?650:9)/1000, a=F/m/1000; if(a*dt>sp*0.5) a=sp*0.5/dt; ax-=vx/sp*a; ay-=vy/sp*a; }
                if(land){
                    double nx=x/R,ny=y/R; if(dmoon<RM+5){ moon(sim_t,&lx,&ly); nx=(x-lx); ny=(y-ly); double d=k_sqrt(nx*nx+ny*ny); nx/=d; ny/=d; }
                    double tax=ax-g0x,tay=ay-g0y,up=tax*nx+tay*ny,g=k_sqrt(g0x*g0x+g0y*g0y);
                    if(up<=g){ if(dmoon<RM+5){ double ox=x-lx,oy=y-ly; moon(sim_t+dt,&lx,&ly); moonv(sim_t+dt,&vx,&vy); x=lx+ox; y=ly+oy; } else vx=vy=0; sim_t+=dt; continue; }
                    land=0; if(msgt<150){ scpy(msg,"DECOLAGEM!",48); msgt=100; }
                }
                x+=vx*dt+0.5*ax*dt*dt; y+=vy*dt+0.5*ay*dt*dt; sim_t+=dt; double bx2,by2; grav(x,y,sim_t,&bx2,&by2); vx+=0.5*(ax+bx2+(ax-g0x))*dt; vy+=0.5*(ay+by2+(ay-g0y))*dt;
                R=k_sqrt(x*x+y*y); moon(sim_t,&lx,&ly); double D=k_sqrt((x-lx)*(x-lx)+(y-ly)*(y-ly));
                if(R<RP||D<RM){
                    int L=D<RM; double nx=L?(x-lx)/D:x/R,ny=L?(y-ly)/D:y/R; moonv(sim_t,&lvx,&lvy); double wx=L?vx-lvx:vx,wy=L?vy-lvy:vy,imp=k_sqrt(wx*wx+wy*wy)*1000,tilt=k_sin(ang)*nx+k_cos(ang)*ny;
                    if(L){ x=lx+nx*RM; y=ly+ny*RM; } else { x=nx*RP; y=ny*RP; }
                    if(imp>12||(tilt<0.8&&st<2)){ dead=1; hit=60; thr=0; sfx(500,30,1500); ksnprintf(msg,48,imp>12?"IMPACTO A %d M/S":"TOMBOU NO POUSO",(int)imp); }
                    else { land=1; thr=0; burn=0; ang=k_atan2(nx,ny); vx=L?lvx:0; vy=L?lvy:0; wi=0; if(L){ scpy(msg,"POUSOU NA LUA!",48); if(!(mis&4)){ mis|=4; sfx(400,1800,800); } } else { scpy(msg,(mis&2)?"DE VOLTA EM CASA! MISSAO COMPLETA":(mis&1)?"POUSO SEGURO":"POUSOU",48); if(mis&1) mis|=8; } msgt=400; }
                }
            }
        }
        if(alt>maxh) maxh=alt;
        // elementos orbitais do corpo dominante
        double mu=inm?MUM:MU,RR=inm?RM:RP,v2=rvx*rvx+rvy*rvy,en=v2/2-mu/br,hh=bx*rvy-by*rvx,e2=1+2*en*hh*hh/(mu*mu),ec=k_sqrt(e2>0?e2:0),pe,ap; pe=hh*hh/mu/(1+ec)-RR; ap=en<0?-mu/(2*en)*(1+ec)-RR:-1; double vr=(bx*rvx+by*rvy)/br;
        if(!dead&&!land){ if(!(mis&1)&&!inm&&alt>ATM){ mis|=1; scpy(msg,"VOCE CHEGOU AO ESPACO!",48); msgt=250; sfx(600,1500,400); } if(!(mis&2)&&!inm&&pe>ATM&&ap>0){ mis|=2; scpy(msg,"ORBITA ALCANCADA!",48); msgt=300; sfx(500,2000,700); } }
        static int eng; if(++eng>=5&&burn>0&&!dead){ eng=0; int f=40+rndi(50); sfx(f,40+rndi(50),110); }
        PROBE(alt,inm,vr,ang-k_atan2(ux,uy),ap,pe,st,fuel[st],mis,dead,land,k_sqrt(v2),rvx*uy-rvy*ux,sim_t,moon_a(sim_t)-k_atan2(y,x),chute);
        // ------------------------------------------------ desenho
        double dens=inm?0:rho(alt); int sky=dens>0.35?LBLUE:dens>0.04?BLUE:BLACK; cls(map?BLACK:sky);
        if(sky==BLACK||map) for(int i=0;i<80;i++) pset(sx_[i]+(i&1)*64,sy_[i],i%3?DGREY:LGREY);
        if(map){
            // previsao da trajetoria por integracao
            if(ms-tlast>250||!tn){ tlast=ms; tn=0; double X=x,Y=y,VX=vx,VY=vy,T=sim_t,ax,ay; double acc_=0,step=0; int rel=inm; double a0=k_atan2(by,bx),sw=0;
                for(int i=0;i<6000&&tn<600&&!land;i++){ double L1,L2; moon(T,&L1,&L2); double d1=k_sqrt(X*X+Y*Y),d2=k_sqrt((X-L1)*(X-L1)+(Y-L2)*(Y-L2)); if(d1<RP||d2<RM) break; double sp=k_sqrt((VX)*(VX)+VY*VY)+0.05,d=d1/2>d2?d2:d1/2; if(d2<d) d=d2; double h_=d*0.03/sp; if(h_>200) h_=200;
                    grav(X,Y,T,&ax,&ay); X+=VX*h_+ax*h_*h_/2; Y+=VY*h_+ay*h_*h_/2; T+=h_; double qx,qy; grav(X,Y,T,&qx,&qy); VX+=(ax+qx)*h_/2; VY+=(ay+qy)*h_/2; moon(T,&L1,&L2);
                    double PX=rel?X-L1:X,PY=rel?Y-L2:Y; acc_+=1; if(acc_>step){ acc_=0; tx[tn]=PX; ty[tn++]=PY; } double a1=k_atan2(PY,PX),da=a1-a0; if(da>PI) da-=2*PI; if(da<-PI) da+=2*PI; sw+=da; a0=a1; if(k_fabs(sw)>2*PI) break; if(tn>=300&&step==0) step=1; } }
            double ext=br*1.3; if(ap>0&&(ap+RR)*1.1>ext) ext=(ap+RR)*1.1; if(ext>DM*1.4) ext=DM*1.4; if(ext<RR*1.4) ext=RR*1.4; double sc=88/ext*k_pow(2,zoom); int ox=160,oy=100;
            int pr=(int)(RR*sc); if(!inm){ int ar=(int)((RP+ATM)*sc); if(ar<600) circle(ox,oy,ar,BLUE); } fcircle(ox,oy,pr<1?1:pr>1000?1000:pr,inm?GREY:GREEN);
            if(!inm){ int X=ox+(int)(lx*sc),Y=oy-(int)(ly*sc),mr=(int)(RM*sc); fcircle(X,Y,mr<2?2:mr,LGREY); if(DM*sc<400) circle(ox,oy,(int)(DM*sc),DGREY); if(X>8&&X<296&&Y>8&&Y<180) text(X+5,Y-4,"LUA",LGREY); }
            int px=ox+(int)(bx*sc),py=oy-(int)(by*sc); for(int i=0;i<tn;i++){ int X=ox+(int)(tx[i]*sc),Y=oy-(int)(ty[i]*sc); line(px,py,X,Y,CYAN); px=X; py=Y; }
            px=ox+(int)(bx*sc); py=oy-(int)(by*sc); fcircle(px,py,2,YELLOW); line(px,py,px+(int)(9*k_sin(ang)),py-(int)(9*k_cos(ang)),WHITE);
        } else {
            double a=k_atan2(ux,uy); csc=(alt<0.3?3:2.4)*k_pow(2,zoom>1?1:zoom<-2?-2:zoom); cc=k_cos(a); cs=k_sin(a);
            double foot=st==0?21:st==1?7:0, hm=alt*1000; // metros por pixel = 1/csc
            ccx=160; ccy=100; double gy=ccy+(hm+foot)*csc, far=0;
            if(gy<200){ frect(0,(int)gy,W,200-(int)gy,inm?GREY:GREEN); double gs=k_floor((a*RR*1000)*csc); for(int i=0;i<24;i++){ int X=(int)(((long long)(i*16-gs)%384+384)%384)-16; frect(X,(int)gy+3+(i*7)%17,4,1,inm?DGREY:LGREEN); }
                if(!inm){ int X=160-(int)(a*RP*1000*csc); if(X>-60&&X<380){ frect(X-20,(int)gy-2,40,4,GREY); frect(X-24,(int)gy-(int)(24*csc),4,(int)(24*csc),RED); for(int q=0;q<(int)(24*csc);q+=8) line(X-24,(int)gy-q,X-21,(int)gy-q-6,WHITE); } } }
            else if(alt>5){ double dip=k_sqrt(2*alt/RR); if(dip<2){ int Y=150+(int)(dip*60); if(Y<200){ for(int X=0;X<W;X++){ int q=Y+(int)((X-160)*(X-160)*(0.0004+dip*0.0012)); if(q<200) frect(X,q,1,200-q,inm?GREY:GREEN); if(!inm&&q-2<200) frect(X,q-2,1,2,LBLUE); } } } }
            // nuvens passando dao nocao de velocidade
            if(sky!=BLACK) for(int i=0;i<9;i++){ long long Yb=(long long)(hm*0.5+i*37)%240; double tang=a*RR*200; int X=(int)(((long long)(i*83-tang)%400+400)%400)-40, Yc=(int)Yb-20; if(Yc<gy-14&&alt>0.4){ fcircle(X,Yc,5,sky==BLUE?LBLUE:LGREY); fcircle(X+7,Yc+1,4,sky==BLUE?LBLUE:LGREY); fcircle(X-7,Yc+2,3,sky==BLUE?LBLUE:LGREY); } } (void)far;
            double b=ang-a; cc=k_cos(b); cs=-k_sin(b);
            if(!dead) { if(deb){ deb--; dbx+=dbvx*0.02; dby+=dbvy*0.02; dbvy-=(burn>0?14:0)*0.02; dba+=0.01; double q[8]={-1.4+dbx,-14+dby,1.4+dbx,-14+dby,1.4+dbx+dba,-7+dby,-1.4+dbx+dba,-7+dby}; part(q,4,GREY); } draw_rocket(st,burn>0?burn:0,chute==2,0); }
            else if(hit){ hit--; for(int i=0;i<14;i++) fcircle(160+rndi(60)-30,100+rndi(40)-20,rndi(12),i&1?ORANGE:YELLOW); } else textc(100,"* * *",ORANGE);
        }
        // painel
        frect(0,0,112,58,BLACK); rect(0,0,112,58,LBLUE); char u1[24],u2[24];
#define KM(b,v) do{ if((v)<10&&(v)>-10) ksnprintf(b,24,"%d M",(int)((v)*1000)); else if((v)<100000) ksnprintf(b,24,"%d KM",(int)(v)); else scpy(b,"---",24); }while(0)
        KM(u1,alt); textf(4,4,WHITE,"ALT %s",u1); textf(4,14,WHITE,"VEL %d M/S",(int)(k_sqrt(v2)*1000)); textf(4,24,vr<0?LRED:LGREEN,"VERT %d",(int)(vr*1000));
        if(ap>=0) KM(u1,ap); else scpy(u1,"ESCAPE",24); textf(4,36,CYAN,"APO %s",u1); if(pe>0) KM(u2,pe); else scpy(u2,"---",24); textf(4,46,pe>(inm?0:ATM)?LGREEN:CYAN,"PER %s",u2);
        frect(224,0,96,58,BLACK); rect(224,0,96,58,LBLUE); textf(228,4,YELLOW,"ESTAGIO %d",st+1); textf(228,14,WHITE,"MOTOR %d",(int)(thr*100+0.5)); text(228,26,"COMB",LGREY); frect(264,26,50,7,DGREY); if(st<2) frect(264,26,(int)(fuel[st]/S[st].fuel*50),7,fuel[st]<S[st].fuel*0.2?RED:GREEN);
        textf(228,36,wi?YELLOW:LGREY,"TEMPO %dX",warps[wi]); textf(228,46,LGREY,"%s",lock==1?"TRAVA: PRO":lock==2?"TRAVA: RETRO":inm?"PERTO DA LUA":"T/G TRAVA");
        // indicador de atitude: cima = para longe do planeta
        { int X=168,Y=22; fcircle(X,Y,18,BLACK); circle(X,Y,18,LGREY); double a=ang-k_atan2(ux,uy); line(X,Y,X+(int)(15*k_sin(a)),Y-(int)(15*k_cos(a)),YELLOW); if(v2>1e-6){ double w=k_atan2(rvx,rvy)-k_atan2(ux,uy); int qx=X+(int)(15*k_sin(w)),qy=Y-(int)(15*k_cos(w)); circle(qx,qy,2,LGREEN); } line(X-18,Y,X-14,Y,GREEN); line(X+14,Y,X+18,Y,GREEN); }
        frect(0,188,W,12,BLACK); static const char *mn[]={"ESPACO","ORBITA","LUA","RETORNO"}; for(int i=0;i<4;i++) text(4+i*80,190,mn[i],mis&(1<<i)?LGREEN:GREY);
        if(msgt||dead){ if(msgt) msgt--; frect(156-slen(msg)*4,62,slen(msg)*8+8,12,BLACK); textc(64,msg,YELLOW); }
        if(dead) textc(80,"R RECOMECA   ESC SAI",WHITE);
        frame();
    }
}
