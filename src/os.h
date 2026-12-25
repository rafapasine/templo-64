// TEMPLO-64 - definicoes comuns do sistema
#pragma once
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned long long u64;
typedef __builtin_va_list va_list;
#define va_start __builtin_va_start
#define va_end __builtin_va_end
#define va_arg __builtin_va_arg
#define NULL ((void*)0)
#define LEN(a) ((int)(sizeof(a)/sizeof((a)[0])))
#define PI 3.14159265358979323846

// sonda usada so pelo teste automatico (teste/)
#ifdef HOSTTEST
void probe_(const double *v);
#define PROBE(...) probe_((const double[]){__VA_ARGS__})
#else
#define PROBE(...) ((void)0)
#endif
#define OS_NAME "TEMPLO-64"
#define W 320
#define H 200

// paleta do Commodore 64
enum { BLACK, WHITE, RED, CYAN, PURPLE, GREEN, BLUE, YELLOW, ORANGE, BROWN,
       LRED, DGREY, GREY, LGREEN, LBLUE, LGREY };

typedef struct { u32 drive, fb, pitch, w, h, bpp, memkb; } BootInfo;
#define BOOT ((volatile BootInfo*)0x9400)

// ---- portas
static inline void outb(u16 p, u8 v){ __asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p)); }
static inline void outw(u16 p, u16 v){ __asm__ volatile("outw %0,%1"::"a"(v),"Nd"(p)); }
static inline u8 inb(u16 p){ u8 v; __asm__ volatile("inb %1,%0":"=a"(v):"Nd"(p)); return v; }
static inline u16 inw(u16 p){ u16 v; __asm__ volatile("inw %1,%0":"=a"(v):"Nd"(p)); return v; }
static inline void hlt(void){ __asm__ volatile("hlt"); }

// ---- lib.c
void *memcpy(void*, const void*, u64);
void *memmove(void*, const void*, u64);
void *memset(void*, int, u64);
int memcmp(const void*, const void*, u64);
int slen(const char*);
int scmp(const char*, const char*);
void scpy(char *d, const char *s, int max);
int kvsnprintf(char*, int, const char*, va_list);
int ksnprintf(char*, int, const char*, ...);
void fmt_num(double, char*);
int upch(int c);
double k_sin(double), k_cos(double), k_tan(double), k_atan2(double,double);
double k_sqrt(double), k_log(double), k_exp(double), k_pow(double,double), k_floor(double), k_fabs(double);
void srnd(u32);
u32 rnd(void);
int rndi(int n);
double rndf(void);
typedef struct { u64 r[30]; } JmpBuf;
int k_setjmp(JmpBuf*) __attribute__((returns_twice));
void k_longjmp(JmpBuf*, int) __attribute__((noreturn));

// ---- kernel.c
extern volatile u32 ms;             // milissegundos desde o boot
extern volatile u8 down[256];       // teclas pressionadas (scancode; +0x80 = estendida)
extern volatile int brk;            // ESC / CTRL+C
extern volatile int mx, my, mb;     // mouse
extern int kb_layout;               // 0 = ABNT2, 1 = US
enum { K_BS=8, K_TAB=9, K_ENTER=10, K_ESC=27,
       K_UP=0x100, K_DOWN, K_LEFT, K_RIGHT, K_HOME, K_END, K_PGUP, K_PGDN, K_INS, K_DEL,
       K_F1=0x110, K_F2, K_F3, K_F4, K_F5, K_F6, K_F7, K_F8, K_F9, K_F10,
       K_CTRL=0x200, K_ALT=0x400 };
enum { SC_ESC=1, SC_CTRL=0x1D, SC_LSHIFT=0x2A, SC_RSHIFT=0x36, SC_SPACE=0x39, SC_W=0x11, SC_A=0x1E, SC_S=0x1F, SC_D=0x20,
       SC_Q=0x10, SC_E=0x12, SC_UP=0xC8, SC_DOWN=0xD0, SC_LEFT=0xCB, SC_RIGHT=0xCD, SC_PGUP=0xC9, SC_PGDN=0xD1 };
int kbhit(void);                    // 0 se nao ha tecla
int waitkey(void);                  // atualiza a tela e espera
void kbflush(void);
void delay(int t);
void frame(void);                   // present() + sincroniza em 50 quadros/s
void sfx(int f0, int f1, int t);    // som com deslize de frequencia
void sound(int f);                  // som continuo (0 = para)
typedef struct { short f, t; } Note;
void rtc(int *h, int *m, int *s, int *d, int *mo, int *y);
void reboot(void);
void poweroff(void);

// ---- gfx.c
extern u8 scr[W*H];
extern u8 border;
extern u8 font[256][8];
void gfx_init(void);
void present(void);
void border_stripes(void);
void cls(int c);
void pset(int x, int y, int c);
void line(int x0, int y0, int x1, int y1, int c);
void rect(int x, int y, int w, int h, int c);
void frect(int x, int y, int w, int h, int c);
void circle(int x, int y, int r, int c);
void fcircle(int x, int y, int r, int c);
void glyph(int x, int y, int ch, int c, int bg);    // bg = -1: transparente
void text(int x, int y, const char *s, int c);
void textc(int y, const char *s, int c);            // centralizado
void textf(int x, int y, int c, const char *f, ...);
void bigtext(int x, int y, const char *s, int c, int k);
void clip_set(int x0, int y0, int x1, int y1);      // x1,y1 exclusivos
void fpoly(const double *xy, int n, int c);         // poligono convexo
void bitmap(int x, int y, const char *rows, int w, int h, int c);

// ---- disk.c
#define FS_FILES 64
#define FS_MAX 65536
enum { FT_NONE, FT_PRG, FT_SEQ, FT_IMG, FT_CFG };
typedef struct { char name[17]; u8 type; u16 pad; u32 size; u32 pad2; } DirEnt;   // 32 bytes
extern DirEnt dir[FS_FILES];
extern int disk_ok;
void fs_init(void);
int fs_find(const char *name);
int fs_save(const char *name, int type, const void *data, int len);
int fs_load(const char *name, void *buf, int max, int *type);   // tamanho ou -1
int fs_delete(const char *name);
const char *fs_tname(int type);
int hiscore(int game, int score);

// ---- console.c
extern u8 c_ch[1000], c_col[1000];
extern int c_x, c_y, c_color, c_bg;
void con_reset(void);
void con_render(int cursor);
void con_putc(int c);
void con_print(const char *s);
void con_printf(const char *f, ...);
int con_readline(char *buf, int max, int fkeys);    // <0: interrompido; >=256: tecla F

// ---- basic.c
void basic_main(void);
void basic_command(const char *s);
int basic_eval(const char *s, double *out);         // 1 = ok

// ---- apps
typedef struct { const char *name; void (*fn)(const char *arg); const char *desc; int menu; } App;
extern const App apps[];
int app_launch(const char *line);
void app_run(const App *a, const char *arg);
void app_menu(const char*), app_help(const char*);
int ui_prompt(const char *label, char *buf, int max);
int ui_pick(int type, char *name);
int ui_gameover(const char *title, int score, int hi);  // 1 = jogar de novo
void app_snake(const char*), app_blocks(const char*), app_invaders(const char*), app_pong(const char*), app_bricks(const char*);
void app_maze(const char*), app_calc(const char*), app_paint(const char*), app_editor(const char*);
void app_flight(const char*), app_rocket(const char*), app_piano(const char*);
