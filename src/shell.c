// Menu, ajuda, comandos do sistema e pecas de interface usadas pelos programas
#include "os.h"

static void c_dir(const char *a){
    (void)a; con_printf("\n\x12\"%-16s\" 64 2A\n",OS_NAME); int n=0;
    for(int i=0;i<FS_FILES;i++) if(dir[i].type){ n++; char q[20]; ksnprintf(q,20,"\"%s\"",dir[i].name);
        con_printf("%-4d %-18s %s\n",(dir[i].size+253)/254,q,fs_tname(dir[i].type)); }
    con_printf("%d ARQUIVOS. %s\n",n,disk_ok?"DISCO OK.":"SO NA MEMORIA.");
}
static void c_del(const char *a){
    char n[17]; int k=0; for(;*a&&k<16;a++) if(*a!='"') n[k++]=*a; n[k]=0;
    con_print(fs_delete(n)?"\nAPAGADO.\n":"\n?FILE NOT FOUND  ERROR\n");
}
static void c_time(const char *a){ (void)a; int h,m,s,d,o,y; rtc(&h,&m,&s,&d,&o,&y); con_printf("\n%02d/%02d/%d  %02d:%02d:%02d\n",d,o,y,h,m,s); }
static void c_kb(const char *a){
    if(!scmp(a,"US")) kb_layout=1; else if(!scmp(a,"BR")||!scmp(a,"ABNT2")) kb_layout=0; else kb_layout=!kb_layout;
    con_printf("\nTECLADO %s\n",kb_layout?"US":"ABNT2");
}
static void c_reboot(const char *a){ (void)a; reboot(); }
static void c_off(const char *a){ (void)a; poweroff(); }

// Homenagem ao gerador de palavras aleatorias do TempleOS
static void c_oracle(const char *a){
    static const char *w[]={"LUZ","TEMPLO","PEDRA","RIO","AURORA","SILENCIO","FOGO","PASTOR","ESTRELA","CAMINHO","MONTANHA","VENTO","SEMENTE",
     "TROMBETA","AGUA","DESERTO","REI","CORDEIRO","TORRE","MAR","ALIANCA","COLHEITA","NOITE","ARCA","POMBA","OLIVEIRA","LAMPADA","PAO","VINHO",
     "SOL","LUA","TEMPESTADE","JARDIM","CHAVE","PORTA","VERBO","CORAGEM","PERDAO","SORRISO","CODIGO","BIT","COMPILADOR","PONTEIRO","MEMORIA",
     "PACIENCIA","SABEDORIA","ELEFANTE","FOGUETE","HARPA","CANTICO","PROMESSA","ESPERANCA","RAIO","NUVEM","CARVALHO","LEAO","OURO","BARRO",
     "ESPADA","ESCUDO","MANHA","SONHO","TEMPO","INFINITO","NUMERO","SIMPLES","ALEGRIA","TRABALHO","DESCANSO","CEU","TERRA","ABISMO"};
    (void)a; srnd(rnd()^ms*2654435761u); con_print("\n\x9E");
    for(int i=0;i<12;i++){ const char *s=w[rndi(LEN(w))]; if(c_x+slen(s)>38) con_putc('\n'); con_print(s); con_putc(' ');
        con_render(0); present(); sfx(500+rndi(700),500,40); delay(90); }
    con_print("\x9A\n");
}
// Hino aleatorio, tambem no espirito do TempleOS
static void c_hymn(const char *a){
    (void)a; static const short n[]={262,294,330,349,392,440,494,523,587,659,698,784};
    con_print("\nHINO GERADO AO ACASO. ESC PARA.\n\n"); brk=0; int i=4;
    static const u8 rit[5][5]={{4,4,0},{2,2,4,0},{3,1,4,0},{2,2,2,2,0},{8,0}};
    for(int m=0;m<16&&!brk;m++){
        const u8 *r=rit[m%4==3?4:rndi(4)];
        for(;*r&&!brk;r++){
            i+=rndi(5)-2; if(i<0) i=1; if(i>11) i=9;
            if(m==15) i=7;
            static const u8 cc[]={5,158,153,159,154,156,150}; con_putc(cc[i%7]); con_putc(0xBC); con_putc(' ');
            con_render(0); present();
            sfx(n[i],n[i],*r*130-25); delay(*r*130);
        }
    }
    sound(0); brk=0; kbflush(); con_print("\x9A\n");
}

const App apps[]={
    {"COBRA",app_snake,"JOGO DA COBRINHA",1},
    {"BLOCOS",app_blocks,"PECAS QUE CAEM",1},
    {"INVASORES",app_invaders,"DEFENDA A TERRA",1},
    {"PONG",app_pong,"TENIS CONTRA A CPU",1},
    {"TIJOLOS",app_bricks,"QUEBRE A PAREDE",1},
    {"LABIRINTO",app_maze,"TIRO 3D EM LABIRINTO",1},
    {"VOO",app_flight,"SIMULADOR DE VOO",1},
    {"FOGUETE",app_rocket,"SIMULADOR ESPACIAL",1},
    {"CALC",app_calc,"CALCULADORA",1},
    {"PAINT",app_paint,"DESENHO",1},
    {"EDITOR",app_editor,"EDITOR DE TEXTO",1},
    {"PIANO",app_piano,"TOQUE MUSICA",1},
    {"MENU",app_menu,0,0},
    {"AJUDA",app_help,"MANUAL DO SISTEMA",1},
    {"HELP",app_help,0,0},
    {"DIR",c_dir,0,0},{"APAGAR",c_del,0,0},{"HORA",c_time,0,0},{"TECLADO",c_kb,0,0},
    {"ORACULO",c_oracle,0,0},{"HINO",c_hymn,0,0},{"REINICIAR",c_reboot,0,0},{"DESLIGAR",c_off,0,0},
};

void app_run(const App *a, const char *arg){
    int b=border; kbflush(); clip_set(0,0,W,H);
    a->fn(arg);
    clip_set(0,0,W,H); sound(0); border=b; brk=0; kbflush();
}
int app_launch(const char *l){
    for(int i=0;i<LEN(apps);i++){
        int n=slen(apps[i].name), j=0; while(j<n&&l[j]==apps[i].name[j]) j++;
        if(j<n||(l[n]&&l[n]!=' ')) continue;
        l+=n; while(*l==' ') l++;
        app_run(&apps[i],l); return 1;
    }
    return 0;
}

void app_menu(const char *arg){
    (void)arg; int sel=0, n=0; const App *m[24];
    for(int i=0;i<LEN(apps);i++) if(apps[i].menu) m[n++]=&apps[i];
    for(;;){
        border=LBLUE; cls(BLUE); frect(0,0,W,24,LBLUE);
        bigtext(88,4,OS_NAME,BLUE,2);
        for(int i=0;i<n;i++){
            int y=36+i*11, s=i==sel;
            if(s) frect(16,y-2,288,11,LBLUE);
            glyph(20,y,s?0xBA:0xA8,s?BLUE:LBLUE,-1);
            text(36,y,m[i]->name,s?BLUE:WHITE); text(124,y,m[i]->desc,s?BLUE:LBLUE);
        }
        textc(188,"\xB7\xB8 ESCOLHE  ENTER ABRE  ESC BASIC",YELLOW);
        int k=waitkey();
        if(k==K_UP){ sel=(sel+n-1)%n; sfx(700,700,15); }
        else if(k==K_DOWN){ sel=(sel+1)%n; sfx(700,700,15); }
        else if(k==K_ENTER||k==' '){ sfx(500,1200,60); app_run(m[sel],""); }
        else if(k==K_ESC){ brk=0; return; }
        else if(k<256) for(int i=1;i<=n;i++) if(m[(sel+i)%n]->name[0]==upch(k)){ sel=(sel+i)%n; break; }
    }
}

void app_help(const char *arg){
    (void)arg;
    static const char *pg[]={
    "COMECO\n\n"
    "Digite MENU ou tecle F1 para ver todos\nos programas. Cada um tambem abre pelo\nnome: COBRA, VOO, PAINT...\n\n"
    "F1 Menu        F2 Ajuda\nF3 Editor      F4 Paint\nF5 Calculadora F6 Voo\nF7 Foguete     F8 Lista o disco\n\n"
    "ESC sai de qualquer programa e tambem\ninterrompe um programa em BASIC.",
    "COMANDOS\n\n"
    "DIR            lista os arquivos\nAPAGAR NOME    apaga um arquivo\nEDITOR NOME    edita um texto ou BASIC\nPAINT NOME     abre um desenho\n"
    "HORA           data e hora\nTECLADO US/BR  troca o teclado\nORACULO        palavras ao acaso\nHINO           musica ao acaso\nREINICIAR      reinicia\nDESLIGAR       desliga",
    "BASIC\n\n"
    "Digite linhas numeradas e depois RUN:\n\n10 PRINT \"OLA\"\n20 GOTO 10\n\n"
    "LIST mostra, NEW apaga, SAVE\"NOME\" salva\nLOAD\"NOME\" abre, LOAD\"$\" e LIST mostram\no disco. Suba com as setas, corrija a\nlinha e tecle ENTER.\n\n"
    "Exemplos: CORES, ADIVINHA, ESPIRAL,\nMUSICA, SENOIDE, LABIRINTO10\nTente: RUN\"ESPIRAL\"",
    "BASIC: COMANDOS\n\n"
    "PRINT INPUT GET IF THEN ELSE FOR NEXT\nGOTO GOSUB RETURN ON DIM READ DATA\nRESTORE DEF FN POKE SYS STOP CONT CLR\n\n"
    "Funcoes: SIN COS TAN ATN LOG EXP SQR\nABS INT SGN RND LEN VAL STR$ CHR$ ASC\nLEFT$ RIGHT$ MID$ PEEK POS FRE TI TI$",
    "BASIC: GRAFICOS E SOM\n\n"
    "GRAPHIC 1,fundo    liga (0 desliga)\nPLOT x,y,cor\nLINE x1,y1,x2,y2,cor\nBOX x1,y1,x2,y2,cor\nCIRCLE x,y,raio,cor\nTEXT x,y,\"TXT\",cor\n"
    "SOUND freq,ms      toca uma nota\nPAUSE ms           espera\nCOLOR letra,fundo,borda\nJOY(0)             setas e espaco",
    "POKES DO C64\n\n"
    "POKE 53280,cor   borda\nPOKE 53281,cor   fundo\nPOKE 646,cor     cor da letra\nPOKE 1024+n,c    caractere na tela\nPOKE 55296+n,cor cor na tela\nSYS 64738        reinicia\n\n"
    "CTRL+1 a 8 e ALT+1 a 8 mudam a cor.\n\nAcima de 65535, PEEK e POKE mexem na\nmemoria real da maquina. Cuidado!"};
    int p=0;
    for(;;){
        border=GREEN; cls(BLACK); frect(0,0,W,12,GREEN); textf(4,2,BLACK,"AJUDA  %d/%d",p+1,LEN(pg));
        int x=4,y=20,first=1; for(const char *s=pg[p];*s;s++){ if(*s=='\n'){ x=4; y+=10; first=0; continue; } glyph(x,y,(u8)*s,first?YELLOW:LGREEN,-1); x+=8; }
        text(4,190,"SETAS: PAGINA   ESC: SAIR",GREY);
        int k=waitkey();
        if(k==K_ESC) return;
        if(k==K_LEFT||k==K_UP||k==K_PGUP) p=(p+LEN(pg)-1)%LEN(pg); else p=(p+1)%LEN(pg);
    }
}

int ui_prompt(const char *label, char *buf, int max){
    int n=slen(buf);
    for(;;){
        frect(24,80,272,40,BLUE); rect(24,80,272,40,LBLUE); text(32,86,label,WHITE);
        frect(32,100,max*8+8,12,BLACK); text(34,102,buf,YELLOW); frect(34+n*8,102,8,8,YELLOW);
        int k=waitkey();
        if(k==K_ESC){ brk=0; return 0; }
        if(k==K_ENTER) return n>0;
        if(k==K_BS&&n) buf[--n]=0;
        else if(k>=32&&k<256&&k!='"'&&k!=127&&n<max-1){ buf[n++]=upch(k); buf[n]=0; }
    }
}
int ui_pick(int type, char *name){
    int id[FS_FILES],n=0,s=0;
    for(int i=0;i<FS_FILES;i++) if(dir[i].type==type||(type==FT_SEQ&&dir[i].type==FT_PRG)) id[n++]=i;
    for(;;){
        frect(60,20,200,160,BLUE); rect(60,20,200,160,LBLUE); text(68,26,n?"ABRIR ARQUIVO":"NENHUM ARQUIVO",YELLOW);
        int o=s>12?s-12:0;
        for(int i=0;i<13&&i+o<n;i++){ int y=40+i*10; if(i+o==s) frect(64,y-1,192,10,LBLUE);
            textf(68,y,i+o==s?BLUE:WHITE,"%-16s %s",dir[id[i+o]].name,fs_tname(dir[id[i+o]].type)); }
        int k=waitkey();
        if(k==K_ESC){ brk=0; return 0; }
        if(k==K_UP&&s) s--;
        if(k==K_DOWN&&s<n-1) s++;
        if(k==K_ENTER&&n){ scpy(name,dir[id[s]].name,17); return 1; }
    }
}
int ui_gameover(const char *t, int score, int hi){
    sound(0); frect(56,64,208,72,BLACK); rect(56,64,208,72,WHITE); rect(58,66,204,68,LBLUE);
    textc(74,t,YELLOW);
    char b[48]; ksnprintf(b,48,"PONTOS %d",score); textc(90,b,WHITE); ksnprintf(b,48,"RECORDE %d",hi); textc(102,b,LGREEN);
    textc(120,"ENTER JOGA  ESC SAI",LGREY); present(); delay(500); kbflush();
    for(;;){ int k=waitkey(); if(k==K_ENTER) return 1; if(k==K_ESC) return 0; }
}
