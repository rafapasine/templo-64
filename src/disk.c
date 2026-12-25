// Disco ATA (PIO) e sistema de arquivos simples.
// Seguranca: so grava em um disco cujo setor 2047 tenha a assinatura do TEMPLO-64.
// Sem esse disco (ex.: boot por USB), os arquivos ficam so na memoria.
#include "os.h"

#define SIG_LBA 2047
#define DIR_LBA 2048
#define DATA_LBA 4096
#define SLOT 128                    // setores por arquivo (64KB)

DirEnt dir[FS_FILES];
int disk_ok;
static u8 store[FS_FILES][FS_MAX];  // copia em memoria
static u8 loaded[FS_FILES];
static int io, slave;

static int ata_wait(int drq){
    for(int i=0;i<4;i++) inb(io+0x206);
    u32 t=ms;
    while(ms-t<3000){
        u8 s=inb(io+7);
        if(s==0xFF) return 0;
        if(s&0x80) continue;
        if(s&0x21) return 0;
        if(!drq||(s&8)) return 1;
    }
    return 0;
}
static int ata_rw(u32 lba, void *buf, int n, int write){
    u16 *p=buf;
    for(;n>0;n--,lba++){
        if(!ata_wait(0)) return 0;
        outb(io+6,0xE0|(slave<<4)|((lba>>24)&15));
        if(!ata_wait(0)) return 0;
        outb(io+2,1); outb(io+3,lba); outb(io+4,lba>>8); outb(io+5,lba>>16);
        outb(io+7,write?0x30:0x20);
        if(!ata_wait(1)) return 0;
        if(write) for(int i=0;i<256;i++) outw(io,*p++);
        else for(int i=0;i<256;i++) *p++=inw(io);
    }
    if(write){ outb(io+7,0xE7); if(!ata_wait(0)) return 0; }
    return 1;
}
static int probe(void){
    static u8 s[512];
    static const int ports[2]={0x1F0,0x170};
    for(int i=0;i<4;i++){
        io=ports[i/2]; slave=i&1;
        if(inb(io+7)==0xFF) continue;
        outb(io+0x206,2);           // sem IRQ
        outb(io+6,0xE0|(slave<<4));
        for(int k=0;k<4;k++) inb(io+0x206);
        if(inb(io+7)==0) continue;
        if(ata_rw(SIG_LBA,s,1,0)&&!memcmp(s,"TEMPLO64FS",10)) return s[15]=='N'?2:1;
    }
    return 0;
}

int fs_find(const char *name){
    for(int i=0;i<FS_FILES;i++) if(dir[i].type&&!scmp(dir[i].name,name)) return i;
    return -1;
}
static int flush_dir(void){
    if(!disk_ok) return 1;
    return ata_rw(DIR_LBA,dir,sizeof dir/512,1);
}
int fs_save(const char *name, int type, const void *data, int len){
    if(!name[0]||len<0||len>FS_MAX) return 0;
    char nm[17]; scpy(nm,name,17);
    int i=fs_find(nm);
    if(i<0){ for(i=0;i<FS_FILES&&dir[i].type;i++); if(i==FS_FILES) return 0; }
    memcpy(store[i],data,len); memset(store[i]+len,0,FS_MAX-len); loaded[i]=1;
    if(disk_ok&&!ata_rw(DATA_LBA+i*SLOT,store[i],(len+511)/512,1)) return 0;
    memset(&dir[i],0,sizeof dir[i]);
    scpy(dir[i].name,nm,17); dir[i].type=type; dir[i].size=len;
    return flush_dir();
}
int fs_load(const char *name, void *buf, int max, int *type){
    char nm[17]; scpy(nm,name,17);
    int i=fs_find(nm); if(i<0) return -1;
    int n=dir[i].size; if(n>FS_MAX) return -1;
    if(!loaded[i]){
        if(!ata_rw(DATA_LBA+i*SLOT,store[i],(n+511)/512,0)) return -1;
        loaded[i]=1;
    }
    if(n>max) n=max;
    memcpy(buf,store[i],n);
    if(type) *type=dir[i].type;
    return n;
}
int fs_delete(const char *name){
    int i=fs_find(name); if(i<0) return 0;
    memset(&dir[i],0,sizeof dir[i]); loaded[i]=0;
    return flush_dir();
}
const char *fs_tname(int t){ static const char *n[]={"DEL","PRG","SEQ","IMG","CFG"}; return n[t<5?t:0]; }

static const struct { const char *name; int type; const char *txt; } demos[]={
{"LABIRINTO10",FT_PRG,
 "10 PRINT CHR$(205.5+RND(1));\n20 GOTO 10\n"},
{"CORES",FT_PRG,
 "10 REM BARRAS DE CORES\n20 PRINT CHR$(147);\n30 FOR C=0 TO 15\n40 FOR X=0 TO 39\n50 POKE 1024+C*40+X,160\n60 POKE 55296+C*40+X,C\n70 NEXT X\n80 NEXT C\n90 PRINT CHR$(19);\n100 FOR I=1 TO 17:PRINT:NEXT\n"},
{"ADIVINHA",FT_PRG,
 "10 N=INT(RND(1)*100)+1:T=0\n20 PRINT \"PENSEI EM UM NUMERO DE 1 A 100\"\n30 INPUT \"SEU PALPITE\";P\n40 T=T+1\n50 IF P<N THEN PRINT \"MAIOR!\":GOTO 30\n60 IF P>N THEN PRINT \"MENOR!\":GOTO 30\n70 PRINT \"ACERTOU EM\";T;\"TENTATIVAS\"\n"},
{"ESPIRAL",FT_PRG,
 "10 REM GRAFICOS EM BASIC\n20 GRAPHIC 1\n30 FOR A=0 TO 60 STEP .02\n40 R=A*1.6\n50 PLOT 160+R*COS(A),100+R*SIN(A),1+INT(A/4)\n60 NEXT\n70 TEXT 8,8,\"ESPIRAL\",7\n"},
{"SENOIDE",FT_PRG,
 "10 FOR I=0 TO 80\n20 PRINT TAB(18+16*SIN(I/4));\"*\"\n30 PAUSE 30\n40 NEXT\n"},
{"MUSICA",FT_PRG,
 "10 REM ODE A ALEGRIA\n20 READ F,D\n30 IF F=0 THEN END\n40 SOUND F,D*170:PAUSE D*190\n50 GOTO 20\n60 DATA 330,2,330,2,349,2,392,2,392,2,349,2,330,2,294,2\n70 DATA 262,2,262,2,294,2,330,2,330,3,294,1,294,4\n80 DATA 330,2,330,2,349,2,392,2,392,2,349,2,330,2,294,2\n90 DATA 262,2,262,2,294,2,330,2,294,3,262,1,262,4,0,0\n"},
{"LEIAME",FT_SEQ,
 "Bem-vindo ao TEMPLO-64!\n\nEste \xE9 o editor de textos. Escreva \xE0 vontade: acentos e \xE7 funcionam.\n\nCTRL+S salva, CTRL+O abre, ESC sai.\n\nO sistema roda inteiro em ring 0, sem rede e sem mem\xF3ria protegida, no esp\xEDrito do TempleOS de Terry A. Davis, com a cara de um Commodore 64.\n\nBom proveito!\n"}};

void fs_init(void){
    int r=probe();
    disk_ok=r>0;
    if(r==1&&ata_rw(DIR_LBA,dir,sizeof dir/512,0)){
        for(int i=0;i<FS_FILES;i++) dir[i].name[16]=0;
        return;
    }
    if(r==1){ disk_ok=0; memset(dir,0,sizeof dir); }
    for(int i=0;i<LEN(demos);i++) fs_save(demos[i].name,demos[i].type,demos[i].txt,slen(demos[i].txt));
    if(r==2){                       // primeira vez: marca como formatado
        static u8 s[512]; memcpy(s,"TEMPLO64FS",10); s[15]='F';
        ata_rw(SIG_LBA,s,1,1);
    }
}

int hiscore(int g, int score){      // guarda e devolve o recorde
    static int t[16]; static int init;
    if(!init){ init=1; fs_load("RECORDES",t,sizeof t,0); }
    if(score>t[g]){ t[g]=score; fs_save("RECORDES",FT_CFG,t,sizeof t); }
    return t[g];
}
