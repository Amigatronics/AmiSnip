#ifndef CORE_H
#define CORE_H
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32; typedef int s32;
#define VERSION UPD_VERSION
/* util */
void *mem(u32 n); void *memz(u32 n); void unmem(void *p);
u32 slen(const char*); int seq(const char*,const char*,int n); void scpy(char*d,const char*s,int max); void scat(char*d,const char*s,int max);
void scatn(char*d,s32 n,int max); char *sfind(const char*h,const char*n); int shas(const char*h,const char*n); s32 num(const char*p);
void copy(void*d,const void*s,u32 n);
/* dibujo */
struct Glyph{u32 off;signed char ox,oy;u8 w,h,adv;};
struct Font{const struct Glyph*g;const u8*d;int h,last;};
extern u32*fb;extern int fbw,fbh; extern int cx0,cy0,cx1,cy1;
void clip(int x,int y,int w,int h); void noclip(void);
void rect(int x,int y,int w,int h,u32 c); void grad(int x,int y,int w,int h,u32 a,u32 b); void arect(int x,int y,int w,int h,u32 c,int a);
void rrect(int x,int y,int w,int h,int r,u32 c); void disc(int cx,int cy,int r,u32 c); void rmask(int x,int y,int w,int h,int r,u32 c); void tri(int x,int y,int w,int h,u32 c);
int tw(const struct Font*f,const char*s); int text(const struct Font*f,int x,int y,const char*s,u32 c); int textw(const struct Font*f,int x,int y,const char*s,u32 c,int maxw);
void image(int x,int y,const u32*p,int w,int h); u32 mix(u32 a,u32 b,int t);
u32*rescale(const u32*s,int sw,int sh,int dw,int dh,int crop);
/* datos */
struct Item{struct Item*next;s32 id;char title[80],group[80],type[40],plat[40],date[14],shot[120];u32*thumb;u8 tstate;char dir[200],exe[120];u8 kind;u16 ord;/* orden de descarga: la mas nueva, el mayor */};
#define TW 80
#define TH 60
enum{K_NONE,K_EXE,K_DISK,K_FILE,K_PPC,K_ELF};
int hasppc(void); /* plataforma: 1 WarpOS, 2 PowerUP, 4 tarjeta */
struct Credit{char name[40],role[40];};
struct Detail{s32 id;char title[100],group[120],type[40],plat[60],date[14],party[3][90],dl[500],tube[80],shot[120];s32 up,pig,down;int np,nc;struct Credit cr[24];};
struct Pic{int w,h;u32*p;};
extern char err[256]; extern volatile s32 pgot,ptotal; extern volatile int pstage,pcancel;
char *fetch(const char*url,s32*len); /* plataforma */
char *loadfile(const char*path,s32*len); int savefile(const char*path,const void*d,s32 len); void mkdirp(const char*path); void drawericon(const char*path);
struct Item*getnews(void); struct Item*getsearch(const char*what,int mode,int y0,int y1); int yearof(const char*date); int thisyear(void); /* plataforma */ struct Item*getlist(const char*path); void putlist(const char*path,struct Item*l);
#define INDEX "PROGDIR:Demos/DemoScout.index"
#define PLAYLIST "PROGDIR:Playlist"
#define FAVS "PROGDIR:Favorites"
#define SITE "https://en.amigatronics.com"
#define KOFI "https://ko-fi.com/amigatronics"
#ifndef UPDATES
#define UPDATES "https://api.github.com/repos/Amigatronics/DemoScout/releases/latest"
#endif
extern char upver[16]; int fexists(const char*p); /* plataforma */ int ahihave(void); int ahiinstall(void); int xpkhave(void); int xpkinstall(void); int xpkuses(const char*exe); int upcheck(void); int upinstall(void); int renfile(const char*a,const char*b); /* plataforma */
 void freeitems(struct Item*);
int getdetail(s32 id,struct Detail*d); int getshot(s32 id,char*shot,struct Pic*pic); int getdemo(struct Item*it,struct Detail*d);
int unarc(u8*d,s32 len,const char*dir,int(*cb)(const char*name,u8*data,s32 len));
int inflate_(u8*out,s32 olen,const u8*in,s32 ilen); u32*decode(const u8*d,s32 len,int*w,int*h);
/* interfaz */
enum{TAB_NEWS,TAB_SEARCH,TAB_MINE,TAB_LIST,TAB_FAV}; enum{J_NONE,J_NEWS,J_SEARCH,J_THUMB,J_DETAIL,J_GET,J_CHECK,J_UPD,J_BOOT,J_AHI,J_XPK,J_QUIT};
struct Job{int type,mode,y0,y1;s32 id;int ok;char arg[120];char shot[120];struct Item*items;struct Item item;struct Detail det;struct Pic pic;char err[256];};
extern int tab,filter,want_play; extern struct Item*lists[5]; extern struct Item*sel; extern struct Detail det; extern int detok; extern char query[64];
void ui_init(void); void ui_size(int w,int h); void ui_draw(void); void ui_header(int t); void ui_transport(void);
int ui_click(int x,int y); int ui_move(int x,int y); void ui_release(void); int ui_wheel(int d,int x,int y); int ui_key(int c); /* devuelven 1 si hay que redibujar */
int ui_nextjob(struct Job*j); void ui_done(struct Job*j); void ui_status(const char*s);
int listdir(const char*dir,char(*out)[32],int max); void delfile(const char*p); /* plataforma */
#define PLDIR "PROGDIR:Playlists/"
#define RW 7 /* filas con esquina recortada; inset[] = pixeles que faltan a cada lado */
extern const u8 inset[RW];
#define HDR 60
enum{A_LAUNCH=1,A_FOLDER,A_CLOSE,A_DEPTH,A_MINI,A_EMU,A_EMUSTOP,A_SITE,A_FULL,A_FOLD,A_KOFI,A_RESTART,A_REBOOT}; extern int action; extern char lang[32]; const char*T(const char*s); void setlang(const char*n); int syslang(char*b,int max); /* plataforma: idioma del sistema */ /* lo ejecuta la plataforma */
extern int busyjob; extern int trx,try_,trw,trh,lcx,lcy,lcw,lch,running; void ui_lcd(int t); int ui_tick(void); void ui_started(int ok); void ui_power(int v); extern int power; void ui_ended(void); extern int grab,scan,mini,mpic,mfold; /* mpic: el mini lleva imagen; mfold: el usuario la quiere plegada */
/* emulador en ventana */
enum{M_AUTO,M_NATIVE,M_WINDOW}; extern int mode,emu,limit,full; void ui_scale(const u32*src,int w,int h,u32*dst,int mod,int dw,int dh); extern int rom13,rom3; /* los rellena la plataforma */
int finddisk(const char*dir,char*out,int max); /* plataforma: primer ADF o DMS de una carpeta */
int undms(u8*in,u32 n,u8*out,u32 max); int ui_wantaga(struct Item*i); extern int emumodel; /* 1 = A1200, mientras se emula */
int mkadf(const char*exe,const char*out); /* disco de arranque con un solo programa */
void walk(const char*dir,void(*cb)(const char*name,s32 size)); s32 filesize(const char*p); /* plataforma; size -1 = cajon */ int hdextras(const char*exe); extern int hdmiss; extern int ebusy,esecs; /* la demo emulada: 1 cargando, 2 descomprimiendo; segundos que lleva */ u8*mkhd(const char*exe,int model,u32*blocks); /* disco duro virtual */
void sortmine(void); void ui_frame(const u32*src,int w,int h); int ui_inscreen(int x,int y); int ui_over(void); extern int order,dlg,hdrnew,logon,ahi_,ahion,romtold,emx,emy,emw,emh; const char*ui_emudisk(void);
#define MINIW 400
#define MINIH 34 /* la tira */
#define MINIP 330 /* la tira con la ventanita de la demo */
#endif
