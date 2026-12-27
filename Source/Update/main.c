/* AmiSnipUpdate - looks for a newer AmiSnip and installs it.
   First the latest GitHub Release (needs AmiSSL), then Aminet over plain HTTP.
   Started by AmiSnipPrefs ("Check for updates..."). Isra Ortuno - Amigatronics */
#include "stub/stdlib.h"
#include <exec/types.h>
#include <exec/memory.h>
#include <exec/execbase.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <dos/dostags.h>
#include <workbench/startup.h>
#include <intuition/intuition.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/bsdsocket.h>
#include "core.h"
#include "ssl.h"
#define S(x) ((ULONG)(x))
#define AGENT "AmiSnipUpdate/" UPD_VERSION " (AmigaOS 3; amigatronics.com)"
#ifdef NOGH
#define GH "https://api.github.com/repos/Amigatronics/NoSuchRepo/releases/latest"
#else
#define GH "https://api.github.com/repos/Amigatronics/AmiSnip/releases/latest"
#endif
#define AMI_README "http://aminet.net/util/cdity/AmiSnip.readme"
#define AMI_LHA "http://aminet.net/util/cdity/AmiSnip.lha"
static const char ver[] __attribute__((used))="$VER: AmiSnipUpdate " UPD_VERSION " (" UPD_DATE ") by Amigatronics";
struct ExecBase*SysBase;struct DosLibrary*DOSBase;struct IntuitionBase*IntuitionBase;struct GfxBase*GfxBase;
struct Library*SocketBase,*AmiSSLMasterBase,*AmiSSLBase,*AmiSSLExtBase;static void*ctx;static int sslopen,sslerrno;
static struct WBStartup*wbmsg;static volatile int quitting;
extern LONG callonstack(struct StackSwapStruct*,LONG(*)(void));

void*memcpy(void*d,const void*s,unsigned long n){char*a=d;const char*b=s;if(n>32)CopyMem((APTR)s,d,n);else while(n--)*a++=*b++;return d;}
void*memmove(void*d,const void*s,unsigned long n){char*a=d;const char*b=s;if(a<=b||a>=b+n)return memcpy(d,s,n);while(n--)a[n]=b[n];return d;}
void*memset(void*d,int c,unsigned long n){char*a=d;while(n--)*a++=c;return d;}
void*mem(u32 n){return AllocVec(n,MEMF_ANY);}void unmem(void*p){if(p)FreeVec(p);}void copy(void*d,const void*s,u32 n){memmove(d,s,n);}
int inflate_(u8*o,s32 ol,const u8*in,s32 il){return -1;} /* ZIP is not used */
int savefile(const char*p,const void*d,s32 l){BPTR f=Open((STRPTR)p,MODE_NEWFILE);int ok;if(!f)return 0;ok=Write(f,(APTR)d,l)==l;Close(f);if(!ok)DeleteFile((STRPTR)p);return ok;}
int fexists(const char*p){BPTR l=Lock((STRPTR)p,ACCESS_READ);if(l)UnLock(l);return l!=0;}

/* ---------- small status window ---------- */
static struct Window*win;
static void showst(const char*t){struct RastPort*rp;int y;if(!win)return;rp=win->RPort;
	SetAPen(rp,0);RectFill(rp,win->BorderLeft,win->BorderTop,win->Width-win->BorderRight-1,win->Height-win->BorderBottom-1);
	SetAPen(rp,1);y=win->BorderTop+(win->Height-win->BorderTop-win->BorderBottom-rp->TxHeight)/2+rp->TxBaseline;
	Move(rp,win->BorderLeft+10,y);Text(rp,(STRPTR)t,slen(t));}
static void pollwin(void){struct IntuiMessage*m;if(!win)return;while((m=(APTR)GetMsg(win->UserPort))){if(m->Class==IDCMP_CLOSEWINDOW)pcancel=1;ReplyMsg((APTR)m);}}
static void tick(void){static s32 last;char t[80];pollwin();if(pgot-last<16384&&pgot>=last)return;last=pgot;
	scpy(t,"Downloading... ",80);scatn(t,pgot>>10,80);scat(t," KB",80);if(ptotal>0){scat(t," of ",80);scatn(t,ptotal>>10,80);scat(t," KB",80);}showst(t);}
#include "net.inc"

static LONG ask(const char*body,const char*gads){struct EasyStruct es={sizeof(struct EasyStruct),0,(UBYTE*)"AmiSnip update",(UBYTE*)body,(UBYTE*)gads};return EasyRequestArgs(win,&es,0,0);}

/* ---------- versions ---------- */
static char newver[16],url[600],src[16];
static int vcmp(const char*a,const char*b){while(*a||*b){int x=num(a),y=num(b);if(x!=y)return x-y;while(*a>='0'&&*a<='9')a++;while(*b>='0'&&*b<='9')b++;while(*a&&(*a<'0'||*a>'9'))a++;while(*b&&(*b<'0'||*b>'9'))b++;}return 0;}
static void jstr(const char*p,char*o,int m){int i=0;while(*p&&*p!=':')p++;while(*p&&*p!='"')p++;if(*p)p++;while(*p&&*p!='"'&&i<m-1){if(*p=='\\'&&p[1])p++;o[i++]=*p++;}o[i]=0;}
static void digits(char*d,const char*s){while(*s&&(*s<'0'||*s>'9'))s++;{int i=0;while(i<15&&((*s>='0'&&*s<='9')||*s=='.'))d[i++]=*s++;d[i]=0;while(i&&d[i-1]=='.')d[--i]=0;}}
/* 1 found, 0 nothing usable */
static int github(void){s32 l;char*b,*q,v[24];url[0]=0;b=fetch(GH,&l);if(!b)return 0;
	if((q=sfind(b,"\"tag_name\""))){jstr(q,v,24);digits(newver,v);
		for(q=b;(q=sfind(q,"\"browser_download_url\""));q++){char u[600];jstr(q,u,600);if(shas(u,".lha")&&seq(u,"https://",8)){scpy(url,u,600);break;}}}
	unmem(b);if(!newver[0]||!url[0])return 0;scpy(src,"GitHub",16);return 1;}
static int aminet(void){s32 l;char*b,*q;b=fetch(AMI_README,&l);if(!b)return 0;
	for(q=b;*q;){if(seq(q,"Version:",8)){digits(newver,q+8);break;}while(*q&&*q!='\n')q++;if(*q)q++;}
	unmem(b);if(!newver[0])return 0;scpy(url,AMI_LHA,600);scpy(src,"Aminet",16);return 1;}

/* ---------- where AmiSnip lives ---------- */
#define MAXT 6
static char targ[MAXT][256];static int nt,runidx=-1;
static int addt(const char*p){int i;char full[256];BPTR l=Lock((STRPTR)p,ACCESS_READ);if(!l)return -1;if(!NameFromLock(l,full,256))scpy(full,p,256);UnLock(l);
	for(i=0;i<nt;i++)if(seq(targ[i],full,256))return i;if(nt>=MAXT)return -1;scpy(targ[nt],full,256);return nt++;}
/* the running copy has a public port called "AmiSnip"; its process knows its own drawer */
static struct Task*cxtask(void){struct MsgPort*mp;struct Task*t=0;Forbid();if((mp=FindPort((STRPTR)"AmiSnip")))t=mp->mp_SigTask;Permit();return t;}
static void findsnip(void){static const char*known[]={"SYS:WBStartup/AmiSnip","SYS:Tools/Commodities/AmiSnip","SYS:AmiSnip/AmiSnip","SYS:Utilities/AmiSnip","SYS:Tools/AmiSnip",0};
	struct Task*t;BPTR hd=0;char p[256];int i;
	Forbid();if((t=cxtask())&&t->tc_Node.ln_Type==NT_PROCESS)hd=((struct Process*)t)->pr_HomeDir;Permit();
	if(hd&&NameFromLock(hd,p,240)&&AddPart(p,(STRPTR)"AmiSnip",256))runidx=addt(p);
	for(i=0;known[i];i++)addt(known[i]);}
static int stopsnip(void){int i;Forbid();{struct Task*t=cxtask();if(t)Signal(t,SIGBREAKF_CTRL_C);}Permit();
	for(i=0;i<50;i++){if(!cxtask())return 1;Delay(10);}return 0;}

/* ---------- unpacking ---------- */
static u8*bin_snip,*bin_prefs,*bin_upd;static s32 len_snip,len_prefs,len_upd;
static int hunk(u8*d,s32 l){return l>1000&&!d[0]&&!d[1]&&d[2]==3&&d[3]==0xf3;}
/* unarc frees each buffer after the callback: keep a copy */
static int keep(u8**to,s32*tl,u8*d,s32 l){u8*c;if(*to)return 1;if(!(c=mem(l))){scpy(err,"Out of memory",256);return 0;}CopyMem(d,c,l);*to=c;*tl=l;return 1;}
static int takefile(const char*n,u8*d,s32 l){const char*b=n,*q;for(q=n;*q;q++)if(*q=='/')b=q+1;
	if(!hunk(d,l))return 1;
	if(seq(b,"AmiSnip",8))return keep(&bin_snip,&len_snip,d,l);
	if(seq(b,"AmiSnipPrefs",13))return keep(&bin_prefs,&len_prefs,d,l);
	if(seq(b,"AmiSnipUpdate",14))return keep(&bin_upd,&len_upd,d,l);
	return 1;}
static void freebins(void){unmem(bin_snip);unmem(bin_prefs);unmem(bin_upd);bin_snip=bin_prefs=bin_upd=0;}
/* replace file a with data: write a.new, a -> a.old, a.new -> a */
static int replace(const char*a,u8*d,s32 l){char n[270],o[270];scpy(n,a,260);scat(n,".new",270);scpy(o,a,260);scat(o,".old",270);
	if(!savefile(n,d,l))return 0;DeleteFile((STRPTR)o);
	if(fexists(a)&&!Rename((STRPTR)a,(STRPTR)o)){DeleteFile((STRPTR)n);return 0;}
	if(!Rename((STRPTR)n,(STRPTR)a)){Rename((STRPTR)o,(STRPTR)a);return 0;}
	DeleteFile((STRPTR)o);return 1;}
static void run(const char*cmd,int async){BPTR nil=Open((STRPTR)"NIL:",MODE_NEWFILE);ULONG t[]={SYS_Input,S(nil),SYS_Output,0,SYS_Asynch,async,NP_StackSize,16384,TAG_DONE};
	if(SystemTagList((STRPTR)cmd,(struct TagItem*)t)==-1||!async)Close(nil);}

static int install(void){s32 l;u8*b;char cmd[300];int i,r,ok=1,was=cxtask()!=0;
	showst("Downloading...");ontick=tick;b=(u8*)fetch(url,&l);ontick=0;if(!b)return 0;
	showst("Checking the package...");r=unarc(b,l,"",takefile);
	unmem(b);if(!bin_snip||!bin_prefs||(r<=0)){freebins();if(!pcancel)scpy(err,"The update is damaged: nothing was changed",256);return 0;}
	if(was){showst("Stopping AmiSnip...");if(!stopsnip()){freebins();scpy(err,"AmiSnip did not stop: nothing was changed",256);return 0;}}
	showst("Installing...");
	if(!nt)scpy(targ[nt++],"SYS:WBStartup/AmiSnip",256);
	for(i=0;i<nt;i++)if(!replace(targ[i],bin_snip,len_snip)){scpy(err,"Cannot write ",256);scat(err,targ[i],256);ok=0;}
	if(ok&&!replace("PROGDIR:AmiSnipPrefs",bin_prefs,len_prefs)){scpy(err,"Cannot write AmiSnipPrefs",256);ok=0;}
	if(ok&&bin_upd)replace("PROGDIR:AmiSnipUpdate",bin_upd,len_upd);
	freebins();
	if(was){scpy(cmd,"\"",300);scat(cmd,targ[runidx>=0?runidx:0],300);scat(cmd,"\"",300);run(cmd,1);}
	return ok;}

static LONG app(void){char m[700];int found=0,r;
	if(!(IntuitionBase=(APTR)OpenLibrary((STRPTR)"intuition.library",37)))return 20;
	if(!(GfxBase=(APTR)OpenLibrary((STRPTR)"graphics.library",37))){CloseLibrary((APTR)IntuitionBase);return 20;}
	{struct Screen*s=LockPubScreen(0);int w=360,h=s?s->Font->ta_YSize+s->WBorTop+s->Font->ta_YSize+1+24:60;
		win=OpenWindowTags(0,WA_Title,S("AmiSnip update"),WA_InnerWidth,w,WA_Height,h,WA_Left,s?(s->Width-w)/2:0,WA_Top,s?(s->Height-h)/3:0,
			WA_DragBar,1,WA_DepthGadget,1,WA_CloseGadget,1,WA_Activate,1,WA_IDCMP,IDCMP_CLOSEWINDOW,WA_PubScreen,S(s),TAG_DONE);if(s)UnlockPubScreen(0,s);}
	showst("Looking for updates on GitHub...");ontick=pollwin;
	found=github();
	if(!found&&!pcancel){char gerr[256];scpy(gerr,err,256);showst("Looking for updates on Aminet...");found=aminet();if(!found&&gerr[0]&&!err[0])scpy(err,gerr,256);}
	ontick=0;
	if(pcancel){}
	else if(!found){scpy(m,"Could not check for updates.\n\n",700);scat(m,err[0]?err:"Network error",700);ask(m,"OK");}
	else if(vcmp(newver,UPD_VERSION)<=0){scpy(m,"AmiSnip is up to date.\n\nYou have version " UPD_VERSION ".",700);ask(m,"OK");}
	else{scpy(m,"AmiSnip ",700);scat(m,newver,700);scat(m," is available on ",700);scat(m,src,700);scat(m,".\nYou have version " UPD_VERSION ".\n\nInstall it now?",700);
		if(ask(m,"Install|Later")){findsnip();
			if(install()){scpy(m,"AmiSnip ",700);scat(m,newver,700);scat(m," is installed.\n\nClose and open AmiSnip Preferences\nagain to use the new version.",700);ask(m,"OK");}
			else if(!pcancel){scpy(m,"The update failed.\n\n",700);scat(m,err,700);ask(m,"OK");}}}
	netexit();
	if(win)CloseWindow(win);CloseLibrary((APTR)GfxBase);CloseLibrary((APTR)IntuitionBase);return 0;}

LONG cstart(void){struct StackSwapStruct ss;LONG rc=20;char*st;struct Process*me;SysBase=*(struct ExecBase**)4;me=(struct Process*)FindTask(0);if(!me->pr_CLI){WaitPort(&me->pr_MsgPort);wbmsg=(APTR)GetMsg(&me->pr_MsgPort);}
	if((DOSBase=(APTR)OpenLibrary((STRPTR)"dos.library",37))){if((st=AllocVec(32768,MEMF_ANY))){ss.stk_Lower=st;ss.stk_Upper=(ULONG)(st+32768);ss.stk_Pointer=(APTR)(st+32752);rc=callonstack(&ss,app);FreeVec(st);}CloseLibrary((APTR)DOSBase);}
	if(wbmsg){Forbid();ReplyMsg((APTR)wbmsg);}return rc;}
