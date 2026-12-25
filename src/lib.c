// Biblioteca basica: memoria, textos, matematica (x87), numeros aleatorios
#include "os.h"

void *memcpy(void *d, const void *s, u64 n){ void *r=d; __asm__ volatile("rep movsb":"+D"(d),"+S"(s),"+c"(n)::"memory"); return r; }
void *memset(void *d, int c, u64 n){ void *r=d; __asm__ volatile("rep stosb":"+D"(d),"+c"(n):"a"(c):"memory"); return r; }
void *memmove(void *d, const void *s, u64 n){
    if((u64)d <= (u64)s || (u64)d >= (u64)s+n) return memcpy(d,s,n);
    u8 *a=(u8*)d+n-1; const u8 *b=(const u8*)s+n-1;
    __asm__ volatile("std; rep movsb; cld":"+D"(a),"+S"(b),"+c"(n)::"memory");
    return d;
}
int memcmp(const void *a, const void *b, u64 n){
    const u8 *x=a,*y=b; for(;n;n--,x++,y++) if(*x!=*y) return *x-*y; return 0;
}
int slen(const char *s){ int n=0; while(s[n]) n++; return n; }
int scmp(const char *a, const char *b){ while(*a && *a==*b){a++;b++;} return (u8)*a-(u8)*b; }
void scpy(char *d, const char *s, int max){ int i=0; for(;i<max-1&&s[i];i++) d[i]=s[i]; d[i]=0; }
int upch(int c){
    if(c>='a'&&c<='z') return c-32;
    if(c>=0xE0&&c<=0xFE&&c!=0xF7) return c-32;
    return c;
}

int kvsnprintf(char *o, int max, const char *f, va_list ap){
    int n=0; char t[40];
#define PUT(c) do{ if(n<max-1) o[n++]=(c); }while(0)
    for(;*f;f++){
        if(*f!='%'){ PUT(*f); continue; }
        f++;
        int zero=0, w=0, prec=-1, left=0;
        if(*f=='-'){ left=1; f++; }
        if(*f=='0'){ zero=1; f++; }
        while(*f>='0'&&*f<='9') w=w*10+*f++-'0';
        if(*f=='.'){ f++; prec=0; while(*f>='0'&&*f<='9') prec=prec*10+*f++-'0'; }
        const char *s=t; int neg=0;
        switch(*f){
        case 'c': t[0]=(char)va_arg(ap,int); t[1]=0; break;
        case 's': s=va_arg(ap,const char*); break;
        case 'd': case 'x': {
            long long v; unsigned b=*f=='x'?16:10;
            if(b==16) v=va_arg(ap,unsigned); else v=va_arg(ap,int);
            if(v<0){ neg=1; v=-v; }
            char *p=t+39; *p=0;
            do{ *--p="0123456789ABCDEF"[v%b]; v/=b; }while(v);
            s=p; break; }
        case 'f': {
            double v=va_arg(ap,double); if(prec<0) prec=2;
            if(v<0){ neg=1; v=-v; }
            if(v>1e15) v=1e15;
            u64 m=1; for(int i=0;i<prec;i++) m*=10;
            u64 q=(u64)(v*(double)m+0.5);
            char *p=t+39; *p=0;
            for(int i=0;i<prec;i++){ *--p='0'+q%10; q/=10; }
            if(prec) *--p='.';
            do{ *--p='0'+q%10; q/=10; }while(q);
            s=p; break; }
        default: t[0]=*f; t[1]=0;
        }
        int l=slen(s)+neg;
        if(neg&&zero) PUT('-');
        if(!left) for(int i=l;i<w;i++) PUT(zero?'0':' ');
        if(neg&&!zero) PUT('-');
        while(*s){ PUT(*s); s++; }
        if(left) for(int i=l;i<w;i++) PUT(' ');
    }
    o[n]=0; return n;
}
int ksnprintf(char *o, int max, const char *f, ...){
    va_list ap; va_start(ap,f); int n=kvsnprintf(o,max,f,ap); va_end(ap); return n;
}

// numero no formato do BASIC V2 (9 digitos significativos)
void fmt_num(double x, char *o){
    if(x!=x){ scpy(o,"NAN",8); return; }
    if(x<0){ *o++='-'; x=-x; }
    if(x==0){ o[0]='0'; o[1]=0; return; }
    if(x>1.7e308){ scpy(o,"INF",8); return; }
    long double a=x; int e=0;
    while(a>=1e16L){ a/=1e16L; e+=16; }
    while(a>=10){ a/=10; e++; }
    while(a<1e-15L){ a*=1e16L; e-=16; }
    while(a<1){ a*=10; e--; }
    u64 n=(u64)(a*1e8L+0.5L);
    if(n>=1000000000ULL){ n/=10; e++; }
    char d[10]; for(int i=8;i>=0;i--){ d[i]='0'+n%10; n/=10; }
    int nd=9; while(nd>1&&d[nd-1]=='0') nd--;
    if(e>=0&&e<9){
        for(int i=0;i<=e;i++) *o++=i<nd?d[i]:'0';
        if(nd>e+1){ *o++='.'; for(int i=e+1;i<nd;i++) *o++=d[i]; }
    } else if(e<0&&e>=-2){
        *o++='.'; for(int i=-1;i>e;i--) *o++='0';
        for(int i=0;i<nd;i++) *o++=d[i];
    } else {
        *o++=d[0]; if(nd>1){ *o++='.'; for(int i=1;i<nd;i++) *o++=d[i]; }
        *o++='E'; *o++=e<0?'-':'+'; if(e<0) e=-e;
        if(e>99){ *o++='0'+e/100; e%=100; }
        *o++='0'+e/10; *o++='0'+e%10;
    }
    *o=0;
}

double k_fabs(double x){ return x<0?-x:x; }
double k_sqrt(double x){ __asm__("sqrtsd %0,%0":"+x"(x)); return x; }
double k_floor(double x){
    if(k_fabs(x)>=4503599627370496.0) return x;
    double t=(double)(long long)x; return t>x?t-1:t;
}
double k_sin(double x){ long double r=x; __asm__("fsin":"+t"(r)::"cc"); return (double)r; }
double k_cos(double x){ long double r=x; __asm__("fcos":"+t"(r)::"cc"); return (double)r; }
double k_tan(double x){ return k_sin(x)/k_cos(x); }
double k_atan2(double y, double x){
    long double r; __asm__("fpatan":"=t"(r):"0"((long double)x),"u"((long double)y):"st(1)"); return (double)r;
}
double k_log(double x){
    long double r; __asm__("fldln2; fxch; fyl2x":"=t"(r):"0"((long double)x)); return (double)r;
}
double k_exp(double x){
    if(x>709.7) return 1e308*10; if(x<-745) return 0;
    long double r;
    __asm__("fldl2e; fmulp; fld %%st(0); frndint; fsubr %%st(0),%%st(1); fxch; f2xm1; fld1; faddp; fscale; fstp %%st(1)"
        :"=t"(r):"0"((long double)x):"st(7)","st(6)");
    return (double)r;
}
double k_pow(double x, double y){
    if(y==0) return 1;
    if(x==0) return 0;
    if(y==k_floor(y)&&k_fabs(y)<=1024){
        int n=(int)k_fabs(y); long double r=1,b=x;
        while(n){ if(n&1) r*=b; b*=b; n>>=1; }
        return (double)(y<0?1/r:r);
    }
    return k_exp(y*k_log(x));
}

static u32 seed=0x1234567;
void srnd(u32 s){ seed=s?s:1; }
u32 rnd(void){ seed^=seed<<13; seed^=seed>>17; seed^=seed<<5; return seed; }
int rndi(int n){ return (int)(rnd()%(u32)n); }
double rndf(void){ return rnd()/4294967296.0; }
