// Interpretador BASIC no estilo Commodore BASIC V2, com extensoes graficas e de som.
// Assim como no TempleOS, PEEK e POKE alcancam a memoria fisica de verdade (ring 0).
#include "os.h"

enum { T_END=128,T_FOR,T_NEXT,T_DATA,T_INPUT,T_READ,T_LET,T_GOTO,T_RUN,T_IF,T_RESTORE,T_GOSUB,T_RETURN,T_REM,T_STOP,
 T_ON,T_POKE,T_PRINT,T_CONT,T_LIST,T_CLR,T_NEW,T_GET,T_DIM,T_LOAD,T_SAVE,T_THEN,T_TO,T_STEP,T_TAB,T_SPC,T_AND,T_OR,T_NOT,
 T_DEF,T_FN,T_SYS,T_ELSE,T_GRAPHIC,T_PLOT,T_LINE,T_CIRCLE,T_BOX,T_TEXT,T_SOUND,T_PAUSE,T_COLOR,
 T_SGN,T_INT,T_ABS,T_PEEK,T_SQR,T_RND,T_SIN,T_COS,T_TAN,T_ATN,T_LOG,T_EXP,T_LEN,T_STR,T_VAL,T_ASC,T_CHR,T_LEFT,T_RIGHT,T_MID,
 T_FRE,T_POS,T_JOY,T_LAST };
static const char *kw[]={"END","FOR","NEXT","DATA","INPUT","READ","LET","GOTO","RUN","IF","RESTORE","GOSUB","RETURN","REM","STOP",
 "ON","POKE","PRINT","CONT","LIST","CLR","NEW","GET","DIM","LOAD","SAVE","THEN","TO","STEP","TAB(","SPC(","AND","OR","NOT",
 "DEF","FN","SYS","ELSE","GRAPHIC","PLOT","LINE","CIRCLE","BOX","TEXT","SOUND","PAUSE","COLOR",
 "SGN","INT","ABS","PEEK","SQR","RND","SIN","COS","TAN","ATN","LOG","EXP","LEN","STR$","VAL","ASC","CHR$","LEFT$","RIGHT$","MID$",
 "FRE","POS","JOY"};

#define MAXL 4000
typedef struct { int num; u8 t[164]; } Line;
static Line prog[MAXL]; static int nl;
typedef struct { u8 *p; int l; } Str;
typedef struct { int str; double n; Str s; } Val;
typedef struct { char name[16]; double n; Str s; } Var;
typedef struct { char name[16]; int nd, dim[4], tot, off; } Arr;
typedef struct { Var *v; double lim, step; int cl; u8 *p; } For;
typedef struct { int cl; u8 *p; } Pos;
typedef struct { char name[16]; Pos at; } Fn;
static Var vars[1024]; static int nv;
static Arr arrs[128]; static int na;
#define ARENA 200000
static union { double n; Str s; } arena[ARENA]; static int au;
#define HEAP 1048576
static u8 heap[2][HEAP]; static int hs, hp;
static For fst[64]; static int nf;
static Pos gst[256]; static int ng;
static Fn fns[32]; static int nfn;
static int cl; static u8 *p; static u8 dbuf[256];
static int dl; static u8 *dp;                       // ponteiro de DATA
static Pos cont_at; static int can_cont;
static JmpBuf jb; static int gmode, exprdepth;
static u8 ram[65536];
static u32 lastp;

static void err(const char *m){
    if(gmode){ gmode=0; }
    if(c_x) con_putc('\n');
    con_printf("?%s  ERROR",m);
    if(cl>=0&&cl<nl) con_printf(" IN %d",prog[cl].num);
    con_putc('\n');
    k_longjmp(&jb,1);
}
#define SYNTAX() err("SYNTAX")
#define ILLEGAL() err("ILLEGAL QUANTITY")

static void clear_vars(void){ nv=na=au=nf=ng=nfn=hp=0; dl=0; dp=0; can_cont=0; exprdepth=0; }

// ------------------------------------------------------------- tokens
static void tokenize(const char *s, u8 *o, int max){
    int n=0, q=0, data=0;
    while(*s&&n<max-1){
        int c=(u8)*s;
        if(c=='"') q=!q;
        if(q||c=='"'){ o[n++]=c; s++; continue; }
        if(data){ if(c==':') data=0; o[n++]=c; s++; continue; }
        if(c=='?'){ o[n++]=T_PRINT; s++; continue; }
        if(c>='a'&&c<='z') c-=32;
        int k=-1;
        if(c>='A'&&c<='Z') for(int i=0;i<LEN(kw)&&k<0;i++){
            int j=0; while(kw[i][j]&&upch((u8)s[j])==kw[i][j]) j++;
            if(!kw[i][j]){ k=i; s+=j; }
        }
        if(k>=0){
            o[n++]=128+k;
            if(128+k==T_REM){ while(*s&&n<max-1) o[n++]=*s++; }
            if(128+k==T_DATA) data=1;
            continue;
        }
        if(c>=128) c='?';
        o[n++]=c; s++;
    }
    o[n]=0;
}
static void detok(const u8 *t, char *o, int max){
    int n=0,q=0,raw=0;
    for(;*t&&n<max-12;t++){
        if(*t=='"') q=!q;
        if(!q&&raw==1&&*t==':') raw=0;
        if(*t>=128&&*t<T_LAST&&!q&&!raw){
            const char *k=kw[*t-128]; while(*k) o[n++]=*k++;
            if(*t==T_DATA) raw=1; if(*t==T_REM) raw=2;
        } else o[n++]=*t;
    }
    o[n]=0;
}

static int find_line(int num){              // primeira linha com numero >= num
    int a=0,b=nl; while(a<b){ int m=(a+b)/2; if(prog[m].num<num) a=m+1; else b=m; } return a;
}
static int store_line(int num, const char *s){
    int i=find_line(num), ex=i<nl&&prog[i].num==num;
    while(*s==' ') s++;
    if(!*s){ if(ex){ memmove(&prog[i],&prog[i+1],(u64)(nl-i-1)*sizeof(Line)); nl--; } return 1; }
    if(!ex){ if(nl>=MAXL) return 0; memmove(&prog[i+1],&prog[i],(u64)(nl-i)*sizeof(Line)); nl++; }
    prog[i].num=num; tokenize(s,prog[i].t,sizeof prog[i].t);
    return 1;
}
static int parse_num(const char **s){ int n=0,g=0; while(**s>='0'&&**s<='9'&&g++<6) n=n*10+*(*s)++-'0'; return n; }
static void enter_text(const char *b, int n){   // carrega um programa em texto
    char ln[256]; int i=0;
    while(i<n){
        int k=0; while(i<n&&b[i]!='\n'&&b[i]!='\r'){ if(k<255) ln[k++]=b[i]; i++; } i++;
        ln[k]=0; const char *s=ln; while(*s==' ') s++;
        if(*s>='0'&&*s<='9'){ int num=parse_num(&s); store_line(num,s); }
    }
}

// ------------------------------------------------------------- strings
static u8 *salloc(int n){ if(hp+n>HEAP) err("OUT OF MEMORY"); u8 *r=heap[hs]+hp; hp+=n; return r; }
static void move_str(Str *s, u8 *to, int *n){ if(s->l){ memcpy(to+*n,s->p,s->l); s->p=to+*n; *n+=s->l; } }
static int isstr(const char *nm){ return nm[slen(nm)-1]=='$'; }
static void gc(void){                       // so entre comandos: nao ha temporarios vivos
    if(hp<HEAP/2) return;
    u8 *to=heap[1-hs]; int n=0;
    for(int i=0;i<nv;i++) if(isstr(vars[i].name)) move_str(&vars[i].s,to,&n);
    for(int i=0;i<na;i++) if(isstr(arrs[i].name)) for(int j=0;j<arrs[i].tot;j++) move_str(&arena[arrs[i].off+j].s,to,&n);
    hs=1-hs; hp=n;
}

// ------------------------------------------------------------- expressoes
static void sp(void){ while(*p==' ') p++; }
static int acc(int c){ sp(); if(*p==c){ p++; return 1; } return 0; }
static void need(int c){ if(!acc(c)) SYNTAX(); }
static Val expr(void);
static double num(void){ Val v=expr(); if(v.str) err("TYPE MISMATCH"); return v.n; }
static Str str(void){ Val v=expr(); if(!v.str) err("TYPE MISMATCH"); return v.s; }
static int integer(void){ double d=num(); if(k_fabs(d)>2147483000.0) ILLEGAL(); return (int)k_floor(d); }
static int isal(int c){ return c>='A'&&c<='Z'; }
static int isdg(int c){ return c>='0'&&c<='9'; }

static void getname(char *nm){
    sp(); int n=0; if(!isal(*p)) SYNTAX();
    while(isal(*p)||isdg(*p)){ if(n<13) nm[n++]=*p; p++; }
    if(*p=='$'||*p=='%') nm[n++]=*p++;
    nm[n]=0;
}
static Var *getvar(const char *nm){
    for(int i=0;i<nv;i++) if(vars[i].name[0]==nm[0]&&!scmp(vars[i].name,nm)) return &vars[i];
    if(nv>=LEN(vars)) err("OUT OF MEMORY");
    Var *v=&vars[nv++]; memset(v,0,sizeof *v); scpy(v->name,nm,16); return v;
}
static Arr *findarr(const char *nm){ for(int i=0;i<na;i++) if(!scmp(arrs[i].name,nm)) return &arrs[i]; return 0; }
static Arr *mkarr(const char *nm, int nd, const int *d){
    if(findarr(nm)) err("REDIM'D ARRAY");
    if(na>=LEN(arrs)) err("OUT OF MEMORY");
    long long tot=1; for(int i=0;i<nd;i++){ if(d[i]<0) ILLEGAL(); tot*=d[i]+1; if(tot>ARENA) err("OUT OF MEMORY"); }
    if(au+tot>ARENA) err("OUT OF MEMORY");
    Arr *a=&arrs[na++]; scpy(a->name,nm,16); a->nd=nd; a->tot=(int)tot; a->off=au; au+=(int)tot;
    for(int i=0;i<nd;i++) a->dim[i]=d[i];
    memset(&arena[a->off],0,(u64)tot*sizeof arena[0]);
    return a;
}
static int subs(int *ix){ int n=0; do{ if(n>=4) err("BAD SUBSCRIPT"); ix[n++]=integer(); }while(acc(',')); need(')'); return n; }

typedef struct { double *n; Str *s; int in; } Ref;
static Ref lval(void){
    char nm[16]; getname(nm); Ref r={0,0,nm[slen(nm)-1]=='%'}; int st=isstr(nm); sp();
    if(*p=='('){
        p++; int ix[4], n=subs(ix); Arr *a=findarr(nm);
        if(!a){ int d[4]={10,10,10,10}; a=mkarr(nm,n,d); }
        if(n!=a->nd) err("BAD SUBSCRIPT");
        int o=0; for(int i=0;i<n;i++){ if(ix[i]<0||ix[i]>a->dim[i]) err("BAD SUBSCRIPT"); o=o*(a->dim[i]+1)+ix[i]; }
        if(st) r.s=&arena[a->off+o].s; else r.n=&arena[a->off+o].n;
    } else { Var *v=getvar(nm); if(st) r.s=&v->s; else r.n=&v->n; }
    return r;
}
static void assign(Ref r, Val v){
    if(r.s){ if(!v.str) err("TYPE MISMATCH"); *r.s=v.s; }
    else { if(v.str) err("TYPE MISMATCH"); *r.n=r.in?k_floor(v.n):v.n; }
}
static Val vn(double n){ Val v={0,n,{0,0}}; return v; }
static Val vs(u8 *q, int l){ Val v={1,0,{q,l}}; return v; }
static Val vsz(const char *s){ int l=slen(s); u8 *q=salloc(l); memcpy(q,s,l); return vs(q,l); }

static double parse_float(u8 **q){
    u8 *s=*q; long double v=0; int e=0;
    while(isdg(*s)||*s==' '){ if(*s!=' ') v=v*10+(*s-'0'); s++; }
    if(*s=='.'){ s++; while(isdg(*s)){ v=v*10+(*s++-'0'); e--; } }
    if(*s=='E'&&(isdg(s[1])||((s[1]=='-'||s[1]=='+')&&isdg(s[2])))){
        s++; int neg=*s=='-', x=0; if(*s=='-'||*s=='+') s++;
        while(isdg(*s)){ x=x*10+(*s++-'0'); if(x>400) x=400; }
        e+=neg?-x:x;
    }
    while(e>0){ v*=10; e--; } while(e<0){ v/=10; e++; }
    *q=s; return (double)v;
}

// memoria emulada do C64 + memoria fisica acima de 64K
static int scr2asc(int c){ int r=c&128; c&=127; int a=c<32?c+64:c; if(c==32&&r) return 32|256; if(c>=64) a=c==77?0xAD:c==78?0xAE:c==81?0xA5:c==83?0xA2:c==102?0xAB:0xA7; return a|(r?256:0); }
static void do_poke(double ad, int v){
    if(ad<0||ad>4294967295.0||v<0||v>255) ILLEGAL();
    u32 a=(u32)ad;
    if(a>=65536){ *(volatile u8*)(u64)a=v; return; }
    ram[a]=v;
    if(a>=1024&&a<2024){ int c=scr2asc(v); c_ch[a-1024]=c&255; c_col[a-1024]=(c_col[a-1024]&15)|((c&256)?16:0); }
    else if(a>=55296&&a<56296) c_col[a-55296]=(c_col[a-55296]&16)|(v&15);
    else if(a==53280) border=v&15;
    else if(a==53281) c_bg=v&15;
    else if(a==646) c_color=v&15;
    else if(a>=54272&&a<=54276){
        if(ram[54276]&1) sound((int)((ram[54272]|ram[54273]<<8)*0.0587)); else sound(0);
    }
}
static int do_peek(double ad){
    if(ad<0||ad>4294967295.0) ILLEGAL();
    u32 a=(u32)ad;
    if(a>=65536) return *(volatile u8*)(u64)a;
    if(a>=1024&&a<2024){ int c=c_ch[a-1024], r=(c_col[a-1024]&16)?128:0; if(c>=64&&c<96) c-=64; return (c&127)|r; }
    if(a>=55296&&a<56296) return c_col[a-55296]&15;
    if(a==53280) return border|240;
    if(a==53281) return c_bg|240;
    if(a==646) return c_color;
    if(a>=160&&a<=162){ u32 j=(u32)((u64)ms*60/1000); return (j>>(8*(162-a)))&255; }
    if(a==56320) return 127&~(down[SC_UP]|down[SC_DOWN]<<1|down[SC_LEFT]<<2|down[SC_RIGHT]<<3|down[SC_SPACE]<<4);
    return ram[a];
}

static Val prim(void){
    sp(); int c=*p;
    if(isdg(c)||c=='.') return vn(parse_float(&p));
    if(c=='"'){ u8 *s=++p; while(*p&&*p!='"') p++; int l=(int)(p-s); if(*p) p++;
        if(cl>=0) return vs(s,l);
        u8 *q=salloc(l); memcpy(q,s,l); return vs(q,l); }
    if(c=='('){ p++; Val v=expr(); need(')'); return v; }
    if(c=='-'){ p++; Val v=prim(); if(v.str) err("TYPE MISMATCH"); if(acc('^')){ Val w=prim(); v.n=k_pow(v.n,w.n); } v.n=-v.n; return v; }
    if(c=='+'){ p++; return prim(); }
    if(isal(c)){
        u8 *q=p; char nm[16]; getname(nm); sp();
        if(*p!='('){
            if(!scmp(nm,"PI")) return vn(PI);
            if(!scmp(nm,"TI")) return vn(k_floor(ms*0.06));
            if(!scmp(nm,"TI$")){ int h,m,s,d,o,y; char b[8]; rtc(&h,&m,&s,&d,&o,&y); ksnprintf(b,8,"%02d%02d%02d",h,m,s); return vsz(b); }
        }
        p=q; Ref r=lval();
        if(r.s) return vs(r.s->p,r.s->l);
        return vn(*r.n);
    }
    if(c==T_FN){
        p++; char nm[16]; getname(nm); need('('); double a=num(); need(')');
        for(int i=0;i<nfn;i++) if(!scmp(fns[i].name,nm)){
            if(++exprdepth>40) err("FORMULA TOO COMPLEX");
            u8 *sv=p; int scl=cl; p=fns[i].at.p; cl=fns[i].at.cl;
            char an[16]; getname(an); need(')'); need('=');
            Var *v=getvar(an); double old=v->n; v->n=a; double r=num();
            v->n=old; p=sv; cl=scl; exprdepth--; return vn(r);
        }
        err("UNDEF'D FUNCTION");
    }
    if(c>=T_SGN&&c<T_LAST){
        p++; need('('); Val r=vn(0); double x;
        switch(c){
        case T_SGN: x=num(); r.n=x>0?1:x<0?-1:0; break;
        case T_INT: r.n=k_floor(num()); break;
        case T_ABS: r.n=k_fabs(num()); break;
        case T_PEEK: r.n=do_peek(k_floor(num())); break;
        case T_SQR: x=num(); if(x<0) ILLEGAL(); r.n=k_sqrt(x); break;
        case T_RND: x=num(); if(x<0) srnd((u32)(-x*7919)+1); r.n=rndf(); break;
        case T_SIN: r.n=k_sin(num()); break;
        case T_COS: r.n=k_cos(num()); break;
        case T_TAN: r.n=k_tan(num()); break;
        case T_ATN: r.n=k_atan2(num(),1); break;
        case T_LOG: x=num(); if(x<=0) ILLEGAL(); r.n=k_log(x); break;
        case T_EXP: r.n=k_exp(num()); if(r.n>1.7e308) err("OVERFLOW"); break;
        case T_LEN: r.n=str().l; break;
        case T_STR: { x=num(); char b[40]; b[0]=' '; fmt_num(x,x<0?b:b+1); r=vsz(b); break; }
        case T_VAL: { Str s=str(); u8 b[256]; memcpy(b,s.p,s.l); b[s.l]=0; u8 *q=b; while(*q==' ') q++;
            int neg=*q=='-'; if(*q=='-'||*q=='+') q++; r.n=parse_float(&q); if(neg) r.n=-r.n; break; }
        case T_ASC: { Str s=str(); if(!s.l) ILLEGAL(); r.n=s.p[0]; break; }
        case T_CHR: { int v=integer(); if(v<0||v>255) ILLEGAL();
            if(v==205||v==109) v=v==109?v:0xAD; else if(v==206) v=0xAE; else if(v==209) v=0xA5; else if(v==211) v=0xA2; else if(v==215) v=0xA6;
            else if(v==193) v=0xA1; else if(v==216) v=0xA3; else if(v==218) v=0xA4; else if(v==214) v=0xAF; else if(v==255) v=0xBB;
            u8 *q=salloc(1); q[0]=v; r=vs(q,1); break; }
        case T_LEFT: { Str s=str(); need(','); int n=integer(); if(n<0) ILLEGAL(); r=vs(s.p,n<s.l?n:s.l); break; }
        case T_RIGHT: { Str s=str(); need(','); int n=integer(); if(n<0) ILLEGAL(); if(n>s.l) n=s.l; r=vs(s.p+s.l-n,n); break; }
        case T_MID: { Str s=str(); need(','); int a=integer(), n=255; if(acc(',')) n=integer(); if(a<1||n<0) ILLEGAL();
            if(a>s.l) r=vs(s.p,0); else { a--; if(n>s.l-a) n=s.l-a; r=vs(s.p+a,n); } break; }
        case T_FRE: expr(); r.n=(MAXL-nl)*(double)sizeof(Line)+(ARENA-au)*16.0+HEAP-hp; break;
        case T_POS: expr(); r.n=c_x; break;
        case T_JOY: expr(); r.n=down[SC_UP]|down[SC_DOWN]<<1|down[SC_LEFT]<<2|down[SC_RIGHT]<<3|down[SC_SPACE]<<4; break;
        }
        need(')'); return r;
    }
    SYNTAX(); return vn(0);
}
static void numv(Val *v){ if(v->str) err("TYPE MISMATCH"); }
static Val e_pow(void){ Val a=prim(); while(acc('^')){ Val b=prim(); numv(&a); numv(&b); if(a.n<0&&b.n!=k_floor(b.n)) ILLEGAL(); a.n=k_pow(a.n,b.n); if(k_fabs(a.n)>1.7e308) err("OVERFLOW"); } return a; }
static Val e_mul(void){
    Val a=e_pow();
    for(;;){ sp(); int c=*p; if(c!='*'&&c!='/') return a; p++; Val b=e_pow(); numv(&a); numv(&b);
        if(c=='*') a.n*=b.n; else { if(b.n==0) err("DIVISION BY ZERO"); a.n/=b.n; } }
}
static Val e_add(void){
    Val a=e_mul();
    for(;;){ sp(); int c=*p; if(c!='+'&&c!='-') return a; p++; Val b=e_mul();
        if(a.str&&b.str&&c=='+'){ int l=a.s.l+b.s.l; if(l>255) err("STRING TOO LONG"); u8 *q=salloc(l); memcpy(q,a.s.p,a.s.l); memcpy(q+a.s.l,b.s.p,b.s.l); a=vs(q,l); }
        else { numv(&a); numv(&b); if(c=='+') a.n+=b.n; else a.n-=b.n; } }
}
static Val e_cmp(void){
    Val a=e_add();
    for(;;){
        int m=0; for(;;){ sp(); if(*p=='<') m|=1; else if(*p=='=') m|=2; else if(*p=='>') m|=4; else break; p++; }
        if(!m) return a;
        Val b=e_add(); if(a.str!=b.str) err("TYPE MISMATCH");
        int c;
        if(a.str){ int l=a.s.l<b.s.l?a.s.l:b.s.l; c=l?memcmp(a.s.p,b.s.p,l):0; if(!c) c=a.s.l-b.s.l; }
        else c=a.n<b.n?-1:a.n>b.n;
        a=vn(((c<0&&(m&1))||(c==0&&(m&2))||(c>0&&(m&4)))?-1:0);
    }
}
static int toi(Val v){ numv(&v); if(k_fabs(v.n)>2147483647.0) ILLEGAL(); return (int)k_floor(v.n); }
static Val e_not(void){ if(acc(T_NOT)){ Val v=e_not(); return vn(~toi(v)); } return e_cmp(); }
static Val e_and(void){ Val a=e_not(); while(acc(T_AND)){ Val b=e_not(); a=vn(toi(a)&toi(b)); } return a; }
static Val expr(void){
    if(++exprdepth>60) err("FORMULA TOO COMPLEX");
    Val a=e_and(); while(acc(T_OR)){ Val b=e_and(); a=vn(toi(a)|toi(b)); }
    exprdepth--; return a;
}

// ------------------------------------------------------------- comandos
static void show(void){ if(!gmode) con_render(0); present(); lastp=ms; }
static void poll(void){
    if(ms-lastp>=20) show();
    if(brk){
        brk=0; kbflush(); sound(0); gmode=0;
        if(c_x) con_putc('\n');
        if(cl>=0){ con_printf("BREAK IN %d\n",prog[cl].num); cont_at.cl=cl; cont_at.p=p; can_cont=1; } else con_print("BREAK\n");
        k_longjmp(&jb,2);
    }
}
static int eos(void){ sp(); return !*p||*p==':'||*p==T_ELSE; }
static void jump(int n){ int i=find_line(n); if(i>=nl||prog[i].num!=n) err("UNDEF'D STATEMENT"); cl=i; p=prog[i].t; }
static int linenum(void){ sp(); if(!isdg(*p)) SYNTAX(); int n=0; while(isdg(*p)){ n=n*10+*p++-'0'; if(n>99999999) SYNTAX(); } return n; }
static void skip_stmt(void){ int q=0; while(*p&&(q||*p!=':')){ if(*p=='"') q=!q; p++; } }

static void out(Str s){ for(int i=0;i<s.l;i++) con_putc(s.p[i]); }
static void do_print(void){
    int nlq=1;
    while(!eos()){
        if(*p==';'){ p++; nlq=0; continue; }
        if(*p==','){ p++; int t=(c_x/10+1)*10; if(t>=40) con_putc('\n'); else while(c_x<t) con_putc(29); nlq=0; continue; }
        if(*p==T_TAB||*p==T_SPC){ int k=*p++; int n=integer(); need(')'); if(n<0||n>255) ILLEGAL();
            if(k==T_TAB){ while(c_x<n&&c_x<39) con_putc(29); } else while(n--) con_putc(29);
            nlq=0; continue; }
        Val v=expr(); nlq=1;
        if(v.str) out(v.s);
        else { char b[40]; b[0]=' '; fmt_num(v.n,v.n<0?b:b+1); con_print(b); con_putc(29); }
    }
    if(nlq) con_putc('\n');
}
static void do_input(void){
    sp(); if(*p=='"'){ Val v=prim(); out(v.s); need(';'); }
    u8 *start=p; char b[256];
again:
    p=start; con_print("? ");
    int pos=0; b[0]=0; int have=0;
    do{
        Ref r=lval();
        if(!have){
            show(); if(con_readline(b,256,0)<0){ brk=1; poll(); }
            have=1; pos=0;
        } else if(!b[pos]){ con_print("?? "); if(con_readline(b,256,0)<0){ brk=1; poll(); } pos=0; }
        else if(b[pos]==',') pos++;
        while(b[pos]==' ') pos++;
        int s=pos,e; if(b[pos]=='"'){ s=++pos; while(b[pos]&&b[pos]!='"') pos++; e=pos; if(b[pos]) pos++; while(b[pos]&&b[pos]!=',') pos++; }
        else { while(b[pos]&&b[pos]!=',') pos++; e=pos; }
        if(r.s){ u8 *q=salloc(e-s); memcpy(q,b+s,e-s); assign(r,vs(q,e-s)); }
        else {
            u8 t[256]; memcpy(t,b+s,e-s); t[e-s]=0; u8 *q=t; int neg=*q=='-'; if(*q=='-'||*q=='+') q++;
            u8 *q0=q; double v=parse_float(&q); while(*q==' ') q++;
            if(*q||(q0==q&&e>s)){ con_print("?REDO FROM START\n"); goto again; }
            if(e>s) assign(r,vn(neg?-v:v));
        }
    }while(acc(','));
    brk=0;
}
static void do_read(void){
    do{
        Ref r=lval();
        if(!dp){                            // procura o proximo DATA
            for(;dl<nl;dl++){
                u8 *q=prog[dl].t; int inq=0;
                for(;*q&&(inq||(*q!=T_DATA&&*q!=T_REM));q++) if(*q=='"') inq=!inq;
                if(*q==T_DATA){ dp=q+1; break; }
            }
            if(!dp) err("OUT OF DATA");
        }
        while(*dp==' ') dp++;
        u8 *s=dp,*e;
        if(*dp=='"'){ s=++dp; while(*dp&&*dp!='"') dp++; e=dp; if(*dp) dp++; while(*dp==' ') dp++; }
        else { while(*dp&&*dp!=','&&*dp!=':') dp++; e=dp; }
        if(r.s) assign(r,vs(s,(int)(e-s)));
        else { u8 *q=s; int neg=*q=='-'; if(*q=='-'||*q=='+') q++; double v=parse_float(&q); if(q<e) SYNTAX(); assign(r,vn(neg?-v:v)); }
        if(*dp==',') dp++;
        else if(*dp==':'){
            u8 *q=dp; while(*q&&*q!=T_DATA) q++;
            if(*q) dp=q+1; else { dp=0; dl++; }
        } else { dp=0; dl++; }
    }while(acc(','));
}
static void do_list(void){
    int a=0,b=0x7fffffff; sp();
    if(isdg(*p)){ a=b=linenum(); }
    if(acc('-')){ sp(); b=isdg(*p)?linenum():0x7fffffff; }
    con_putc('\n'); static char t[1024];
    for(int i=find_line(a);i<nl&&prog[i].num<=b;i++){
        detok(prog[i].t,t,sizeof t); con_printf("%d ",prog[i].num); con_print(t); con_putc('\n');
        show(); delay(20); poll();
    }
}
static void fname(char *nm){ Str s=str(); int l=s.l<16?s.l:16; memcpy(nm,s.p,l); nm[l]=0; if(acc(',')){ integer(); if(acc(',')) integer(); } }
static void loading(int t){ u32 e=ms+t; int b=border; while((int)(e-ms)>0){ border_stripes(); delay(20); } border=b; present(); }

static int is_prog(const char *n){ int i=fs_find(n); return i>=0&&dir[i].type==FT_PRG; }
static void load_prog(const char *nm0){
    static char b[FS_MAX+1]; char nm[17]; scpy(nm,nm0,17);
    con_printf("\nSEARCHING FOR %s\n",nm); show();
    if(!scmp(nm,"$")){
        nl=0; clear_vars();
        prog[0].num=0; ksnprintf((char*)prog[0].t,164,"\x12\"%-16s\" 64 2A",OS_NAME); nl=1; int used=0;
        for(int i=0;i<FS_FILES;i++) if(dir[i].type){
            int bl=(dir[i].size+253)/254; used+=258; char q[20]; ksnprintf(q,20,"\"%s\"",dir[i].name);
            prog[nl].num=bl; ksnprintf((char*)prog[nl].t,164,"%s%-18s %s",bl<10?"  ":bl<100?" ":"",q,fs_tname(dir[i].type)); nl++;
        }
        prog[nl].num=FS_FILES*258-used; scpy((char*)prog[nl].t,"BLOCKS FREE.",164); nl++;
        con_print("LOADING\n"); return;
    }
    if(!scmp(nm,"*")) for(int i=0;i<FS_FILES;i++) if(dir[i].type==FT_PRG){ scpy(nm,dir[i].name,17); break; }
    if(!is_prog(nm)) err("FILE NOT FOUND");
    con_print("LOADING\n"); show(); loading(350);
    int n=fs_load(nm,b,FS_MAX,0); if(n<0) err("LOAD");
    nl=0; clear_vars(); enter_text(b,n);
}
static void save_prog(const char *nm){
    static char b[FS_MAX+1200]; int n=0;
    if(!nm[0]) err("MISSING FILE NAME");
    int i=fs_find(nm); if(i>=0&&dir[i].type!=FT_PRG) err("FILE EXISTS");
    for(i=0;i<nl;i++){ n+=ksnprintf(b+n,12,"%d ",prog[i].num); detok(prog[i].t,b+n,1024); n+=slen(b+n); b[n++]='\n'; if(n>FS_MAX) err("OUT OF MEMORY"); }
    con_printf("\nSAVING %s\n",nm); show(); loading(250);
    if(!fs_save(nm,FT_PRG,b,n)) err("SAVE");
    if(!disk_ok) con_print("(SO NA MEMORIA: DISCO AUSENTE)\n");
}
static int gcol(void){ return acc(',')?integer()&15:c_color; }

static int stmt(void){                      // devolve 1 se nao exige ':' em seguida
    sp(); int c=*p;
    if(isal(c)) goto let;
    p++;
    switch(c){
    case T_LET: let: { sp(); Ref r=lval(); need('='); assign(r,expr()); return 0; }
    case T_PRINT: do_print(); return 0;
    case T_IF: {
        Val v=expr(); int t=v.str?v.s.l>0:v.n!=0; sp();
        if(*p==T_THEN) p++; else if(*p!=T_GOTO) SYNTAX();
        if(t){ sp(); if(*p==T_GOTO) p++; sp(); if(isdg(*p)) jump(linenum()); return 1; }
        int q=0; while(*p&&(q||*p!=T_ELSE)){ if(*p=='"') q=!q; if(*p==T_REM&&!q){ while(*p) p++; break; } p++; }
        if(*p==T_ELSE){ p++; sp(); if(isdg(*p)) jump(linenum()); }
        return 1; }
    case T_ELSE: case T_REM: while(*p) p++; return 1;
    case T_DATA: skip_stmt(); return 0;
    case T_GOTO: jump(linenum()); return 1;
    case T_GOSUB: { int n=linenum(); if(ng>=LEN(gst)) err("OUT OF MEMORY"); gst[ng++]=(Pos){cl,p}; jump(n); return 1; }
    case T_RETURN: if(!ng) err("RETURN WITHOUT GOSUB"); ng--; cl=gst[ng].cl; p=gst[ng].p; return 0;
    case T_ON: {
        int n=integer(); sp(); int k=*p++; if(k!=T_GOTO&&k!=T_GOSUB) SYNTAX();
        int t=-1,i=1; do{ int l=linenum(); if(i++==n) t=l; }while(acc(','));
        if(t<0) return 0;
        if(k==T_GOSUB){ if(ng>=LEN(gst)) err("OUT OF MEMORY"); gst[ng++]=(Pos){cl,p}; }
        jump(t); return 1; }
    case T_FOR: {
        char nm[16]; getname(nm); if(isstr(nm)) err("TYPE MISMATCH"); Var *v=getvar(nm); need('='); double a=num(); need(T_TO); double l=num(), s=1; if(acc(T_STEP)) s=num();
        v->n=a; for(int i=0;i<nf;i++) if(fst[i].v==v) nf=i;
        if(nf>=LEN(fst)) err("OUT OF MEMORY");
        fst[nf++]=(For){v,l,s,cl,p}; return 0; }
    case T_NEXT:
        do{
            sp(); Var *v=0; if(isal(*p)){ char nm[16]; getname(nm); v=getvar(nm); }
            while(nf&&v&&fst[nf-1].v!=v) nf--;
            if(!nf) err("NEXT WITHOUT FOR");
            For *f=&fst[nf-1]; f->v->n+=f->step;
            double e=k_fabs(f->step)*1e-9;
            if(f->step>=0?f->v->n<=f->lim+e:f->v->n>=f->lim-e){ cl=f->cl; p=f->p; return 0; }
            nf--;
        }while(acc(','));
        return 0;
    case T_DIM: do{ char nm[16]; getname(nm); need('('); int d[4],n=subs(d); mkarr(nm,n,d); }while(acc(',')); return 0;
    case T_INPUT: if(cl<0) err("ILLEGAL DIRECT"); do_input(); return 0;
    case T_GET: { Ref r=lval(); int k=kbhit(); u8 *q=salloc(1); int l=0;
        if(k){ l=1; q[0]=k==K_UP?145:k==K_DOWN?17:k==K_LEFT?157:k==K_RIGHT?29:k==K_ENTER?13:k==K_BS?20:k==K_HOME?19:upch(k&255); if(k>=256&&!(k<=K_HOME)) l=0; }
        if(r.s) assign(r,vs(q,l)); else assign(r,vn(l&&isdg(q[0])?q[0]-'0':0)); return 0; }
    case T_READ: do_read(); return 0;
    case T_RESTORE: dl=0; dp=0; return 0;
    case T_POKE: { double a=k_floor(num()); need(','); do_poke(a,integer()); return 0; }
    case T_SYS: { int a=integer(); if(a==64738) reboot(); return 0; }
    case T_DEF: { need(T_FN); char nm[16]; getname(nm); need('('); int i; for(i=0;i<nfn&&scmp(fns[i].name,nm);i++);
        if(i==nfn){ if(nfn>=LEN(fns)) err("OUT OF MEMORY"); nfn++; }
        if(cl<0) err("ILLEGAL DIRECT");
        scpy(fns[i].name,nm,16); fns[i].at=(Pos){cl,p}; skip_stmt(); return 0; }
    case T_END: k_longjmp(&jb,3);
    case T_STOP: brk=1; poll(); return 0;
    case T_CONT: if(!can_cont) err("CAN'T CONTINUE"); cl=cont_at.cl; p=cont_at.p; can_cont=0; return 1;
    case T_RUN: { int l=-1; sp(); if(isdg(*p)) l=linenum(); else if(*p=='"'){ char nm[17]; fname(nm); load_prog(nm); }
        clear_vars(); if(!nl) k_longjmp(&jb,3); if(l>=0) jump(l); else { cl=0; p=prog[0].t; } return 1; }
    case T_LIST: do_list(); return 0;
    case T_CLR: clear_vars(); return 0;
    case T_NEW: nl=0; clear_vars(); k_longjmp(&jb,3);
    case T_LOAD: { char nm[17]="*"; if(!eos()) fname(nm); load_prog(nm); k_longjmp(&jb,3); }
    case T_SAVE: { char nm[17]=""; if(!eos()) fname(nm); save_prog(nm); return 0; }
    case T_GRAPHIC: { int m=integer(); int bc=acc(',')?integer()&15:BLACK; if(m){ gmode=1; cls(bc); } else gmode=0; return 0; }
    case T_PLOT: { int x=integer(); need(','); int y=integer(); pset(x,y,gcol()); return 0; }
    case T_LINE: { int a=integer(); need(','); int b=integer(); need(','); int d=integer(); need(','); int e=integer(); line(a,b,d,e,gcol()); return 0; }
    case T_BOX: { int a=integer(); need(','); int b=integer(); need(','); int d=integer(); need(','); int e=integer(); frect(a<d?a:d,b<e?b:e,(d>a?d-a:a-d)+1,(e>b?e-b:b-e)+1,gcol()); return 0; }
    case T_CIRCLE: { int a=integer(); need(','); int b=integer(); need(','); int r=integer(); if(r<0||r>10000) ILLEGAL(); circle(a,b,r,gcol()); return 0; }
    case T_TEXT: { int x=integer(); need(','); int y=integer(); need(','); Str s=str(); int k=gcol(); for(int i=0;i<s.l;i++) glyph(x+i*8,y,s.p[i],k,-1); return 0; }
    case T_SOUND: { int f=integer(); need(','); int t=integer(); sfx(f,f,t); return 0; }
    case T_PAUSE: { u32 e=ms+(u32)integer(); show(); while((int)(e-ms)>0){ poll(); hlt(); } return 0; }
    case T_COLOR: { c_color=integer()&15; if(acc(',')) c_bg=integer()&15; if(acc(',')) border=integer()&15; return 0; }
    }
    SYNTAX(); return 0;
}

static void execute(const char *s){
    tokenize(s,dbuf,sizeof dbuf);
    brk=0; exprdepth=0; clip_set(0,0,W,H);
    int r=k_setjmp(&jb);
    if(!r){
        cl=-1; p=dbuf;
        for(;;){
            poll(); gc(); sp();
            if(*p==':'){ p++; continue; }
            if(!*p){ if(cl<0) break; if(++cl>=nl) break; p=prog[cl].t; continue; }
            if(!stmt()){ sp(); if(*p&&*p!=':'&&*p!=T_ELSE) SYNTAX(); }
        }
    }
    if(gmode){ present(); kbflush(); while(!kbhit()) hlt(); gmode=0; }
    if(ram[54276]&1){ ram[54276]=0; sound(0); }
    brk=0;
}
int basic_eval(const char *s, double *o){       // usado pela calculadora
    static u8 sv[25*40*2]; int x=c_x,y=c_y; memcpy(sv,c_ch,1000); memcpy(sv+1000,c_col,1000);
    tokenize(s,dbuf,sizeof dbuf); exprdepth=0; hp=0; clear_vars();
    volatile int ok=0;
    if(!k_setjmp(&jb)){ cl=-1; p=dbuf; double v=num(); sp(); if(!*p){ *o=v; ok=1; } }
    c_x=x; c_y=y; memcpy(c_ch,sv,1000); memcpy(c_col,sv+1000,1000);
    return ok;
}
void basic_command(const char *s){
    while(*s==' ') s++;
    if(!*s) return;
    if(isdg(*s)){ int n=parse_num(&s); clear_vars(); if(!store_line(n,s)) con_print("?OUT OF MEMORY  ERROR\nREADY.\n"); return; }
    if(!app_launch(s)) execute(s);
    if(c_x) con_putc('\n');
    con_print("\nREADY.\n");
}
void basic_main(void){
    static const char *fk[]={"MENU","AJUDA","EDITOR","PAINT","CALC","VOO","FOGUETE","LOAD\"$\",8:"};
    con_reset(); clear_vars();
    con_printf("\n    **** " OS_NAME " BASIC V2 ****\n\n %dM RAM   %d BASIC BYTES FREE\n\nREADY.\n",
        (int)((BOOT->memkb+512)/1024),(int)(MAXL*sizeof(Line)+ARENA*16+HEAP));
    if(!disk_ok) con_print("?DISCO AUSENTE: ARQUIVOS SO NA MEMORIA\n");
    con_print("F1 OU MENU: PROGRAMAS   F2: AJUDA\n");
    char b[256];
    for(;;){
        int k=con_readline(b,sizeof b,1);
        if(k>=K_F1){
            if(k==K_F8){ con_print("LIST\n"); execute("LOAD\"$\""); execute("LIST"); con_print("\nREADY.\n"); }
            else { con_print(fk[k-K_F1]); con_putc('\n'); basic_command(fk[k-K_F1]); }
        } else basic_command(b);
    }
}
