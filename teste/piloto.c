// Teste no PC: roda os simuladores sem tela, com um piloto automatico simples.
#include "../src/os.h"
int printf(const char*,...); void exit(int); int atoi(const char*);
volatile u32 ms; volatile u8 down[256]; volatile int brk,mx,my,mb; static int mode,n,key,phase; 
int kbhit(void){ int k=key; key=0; return k; }
int waitkey(void){ return K_ENTER; }
void kbflush(void){} void delay(int t){ ms+=t; } void sfx(int a,int b,int c){(void)a;(void)b;(void)c;} void sound(int f){(void)f;}
void frame(void){ ms+=20; if(++n>3000000){ printf("TEMPO ESGOTADO fase %d\n",phase); exit(1); } }
static void ctl(int neg,int pos,double e,double db){ down[neg]=e<-db; down[pos]=e>db; }
static double wrap(double a){ while(a>PI)a-=2*PI; while(a<-PI)a+=2*PI; return a; }
static void ph(int p,const char*s,const double*v){ phase=p; printf("%6.0fs fase %d %s | ",n*0.02,p,s); for(int i=0;i<(mode?16:12);i++) printf("%.3g ",v[i]); printf("\n"); }

static void fly(const double*v){        // decola, da a volta e pousa na pista
    double x=v[0],y=v[1],z=v[2],yaw=v[3],pit=v[4],rol=v[5],sp=v[6],vs=v[7]; int gnd=v[8]; static double thr;
    if(n%1500==0) ph(phase,"",v);
    if(v[9]){ ph(phase,"BATEU",v); exit(1); }
    double alt=300,hdg=0,want=55; static int leg;
    static const double wx[]={0,-1500,-1500,0,0},wz[]={2500,2500,-9000,-9000,-1000};
    if(phase==0){ alt=300; if(z>1500) { ph(1,"NO AR",v); } }
    else { double dx=wx[leg]-x,dz=wz[leg]-z; if(leg<4&&dx*dx+dz*dz<500*500){ leg++; ph(phase,"PERNA",v); } hdg=k_atan2(dx,dz);
        if(leg==4){ double tx=-x*1.0, d=-1000-z; hdg=k_atan2(tx,900); want=38; alt=d>0?d*0.06+5:0; } }
    if(gnd&&phase>=1){ thr=0; down[SC_SPACE]=1; down[SC_S]=1; down[SC_W]=0; down[SC_UP]=down[SC_DOWN]=0; if(phase==1){ ph(2,"TOCOU O CHAO",v);} if(sp<0.5){ ph(3,k_fabs(x)<25?"PAROU NA PISTA: OK":"FORA DA PISTA",v); exit(k_fabs(x)<25?0:1);} return; }
    double e=wrap(hdg-yaw), wr=e*1.2; if(wr>0.5) wr=0.5; if(wr<-0.5) wr=-0.5; if(gnd) wr=0; ctl(SC_LEFT,SC_RIGHT,wr-rol,0.04);
    double wv=(alt-y)*0.1; if(wv>6) wv=6; if(wv<-5) wv=-5; if(leg==4&&y<12) wv=-1.2;
    double wp=wv/(sp>20?sp:20)+(k_fabs(rol)>0.2?0.03:0); if(gnd) wp=sp>36?0.15:0; (void)vs; ctl(SC_UP,SC_DOWN,wp-pit,0.01);
    double wt=gnd?1:0.45+(want-sp)*0.05; if(wt>1)wt=1; if(wt<0)wt=0; thr+=(down[SC_W]-down[SC_S])*0.012; if(thr<0)thr=0; if(thr>1)thr=1; ctl(SC_S,SC_W,wt-thr,0.02);
}
static double tgt(double a,double want,double om){ double e=wrap(want-a); ctl(SC_LEFT,SC_RIGHT,e-om*8,0.03); return e; }
static void rocket(const double*v){     // orbita, reentrada e pouso com paraquedas
    double alt=v[0],vr=v[2],a=wrap(v[3]),ap=v[4],pe=v[5]; int st=v[6],mis=v[8],land=v[10]; static double la; double om=wrap(a-la); la=a; static int cool; if(cool) cool--;
    if(n%2000==0) ph(phase,"",v);
    if(v[9]){ ph(phase,"DESTRUIDO",v); exit(1); }
    down[SC_UP]=down[SC_DOWN]=0;
    if(st<2&&v[7]<=0&&!cool&&phase<4){ key=' '; cool=50; ph(phase,"SEPARA",v); return; }
    switch(phase){
    case 0: key='z'; ph(1,"LANCA",v); break;
    case 1: { double w=alt<1?0:alt>45?1.45:1.45*k_sqrt((alt-1)/44); tgt(a,w,om); if(ap>85){ key='x'; ph(2,"CORTA MOTOR",v); } break; }
    case 2: tgt(a,PI/2,om); if(alt>70&&vr<0.12){ key='z'; ph(3,"CIRCULARIZA",v); } break;
    case 3: tgt(a,PI/2-(vr<0?-vr*2:0),om); if(pe>75){ key='x'; ph(4,(mis&2)?"EM ORBITA: OK":"FALHOU",v); if(!(mis&2)) exit(1); } break;
    case 4: tgt(a,-PI/2,om); if(k_fabs(wrap(a+PI/2))<0.1){ key='z'; phase=5; } break;
    case 5: tgt(a,-PI/2,om); if(pe<25||v[7]<=0){ key='x'; ph(6,"REENTRADA",v); cool=60; } break;
    case 6: if(!cool){ if(st<2){ key=' '; cool=60; } else if((int)v[15]==0){ key=' '; cool=60; ph(7,"PARAQUEDAS",v); } } break;
    case 7: if(cool==0&&alt>75){ key='.'; cool=500; } if(land){ ph(8,(mis&8)?"POUSO SEGURO: OK":"FALHOU",v); exit((mis&8)?0:1); } break;
    }
}
void probe_(const double*v){ if(mode) rocket(v); else fly(v); }
int main(int c,char**a){ mode=c>1&&atoi(a[1]); if(mode) app_rocket(""); else app_flight(""); return 0; }
