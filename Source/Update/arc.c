/* ZIP y LHA */
#include "core.h"
static u32 le(const u8*p,int n){u32 v=0;while(n--)v=v<<8|p[n];return v;}
static u32 crct[256];
static u32 crc32(const u8*p,s32 n){u32 c=~0u;int i,k;if(!crct[1])for(i=0;i<256;i++){u32 v=i;for(k=0;k<8;k++)v=v&1?v>>1^0xEDB88320u:v>>1;crct[i]=v;}while(n--)c=crct[(c^*p++)&255]^c>>8;return~c;}
static u32 crc16(const u8*p,s32 n){static u16 t[256];u32 c=0;int i,k;if(!t[1])for(i=0;i<256;i++){u32 v=i;for(k=0;k<8;k++)v=v&1?v>>1^0xA001:v>>1;t[i]=v;}while(n--)c=t[(c^*p++)&255]^c>>8;return c;}
/* nombre relativo y seguro */
static int clean(char*d,const char*s,int n,int m){int o=0,i=0;while(i<n&&s[i]){int st=o,c;while(i<n&&(s[i]=='/'||s[i]=='\\'||(u8)s[i]==255))i++;
		while(i<n&&(c=s[i])&&c!='/'&&c!='\\'&&(u8)c!=255&&o<m-2){d[o++]=(c==':'||(u8)c<32)?'_':c;i++;}
		if(o>=m-2)break;
		if((o-st==1&&d[st]=='.')||(o-st==2&&d[st]=='.'&&d[st+1]=='.')){o=st;continue;}
		if(i<n&&s[i]&&o>st)d[o++]='/';}d[o]=0;return o&&d[o-1]!='/';}
static int zip(u8*d,s32 len,int(*cb)(const char*,u8*,s32)){s32 e=len-22,n,p;int cnt=0;
	while(e>=0&&le(d+e,4)!=0x06054b50)e--;if(e<0){scpy(err,"Damaged ZIP",256);return-1;}
	n=le(d+e+10,2);p=le(d+e+16,4);
	while(n--&&p>=0&&p+46<=len&&le(d+p,4)==0x02014b50){u32 m=le(d+p+10,2),crc=le(d+p+16,4),cs=le(d+p+20,4),us=le(d+p+24,4),nl=le(d+p+28,2),h=le(d+p+42,4);char nm[256];u8*o,*src;
		if(p+46+nl<=(u32)len&&clean(nm,(char*)d+p+46,nl,256)&&h+30<=(u32)len){h+=30+le(d+h+26,2)+le(d+h+28,2);src=d+h;
			if(h>(u32)len||cs>(u32)len-h||us>200000000u||(m!=0&&m!=8)||(m==0&&us!=cs)){scpy(err,"Unsupported or damaged ZIP",256);return-1;}
			if(!(o=mem(us+1))){scpy(err,"Out of memory",256);return-1;}
			if(m==0)copy(o,src,us);else if(us&&inflate_(o,us,src,cs)!=(s32)us){unmem(o);scpy(err,"Damaged ZIP",256);return-1;}
			if(crc32(o,us)!=crc){unmem(o);scpy(err,"Damaged ZIP (checksum)",256);return-1;}
			if(!cb(nm,o,us)){unmem(o);return-1;}unmem(o);cnt++;}
		p+=46+nl+le(d+p+30,2)+le(d+p+32,2);}
	return cnt;}
/* --- LHA --- */
static const u8*bp,*be;static u32 bb;static int bn;
static u32 bits(int k){u32 v;while(bn<k){bb=bb<<8|(bp<be?*bp:0);bp++;bn+=8;}bn-=k;v=bb>>bn&((1u<<k)-1);return v;}
struct Huf{u16 cnt[20],sym[512];int one;};
static void hmk(struct Huf*h,const u8*l,int n){int i,o[20];for(i=0;i<20;i++)h->cnt[i]=0;for(i=0;i<n;i++)h->cnt[l[i]]++;h->cnt[0]=0;o[1]=0;for(i=1;i<19;i++)o[i+1]=o[i]+h->cnt[i];for(i=0;i<n;i++)if(l[i])h->sym[o[l[i]]++]=i;h->one=-1;}
static int hdc(struct Huf*h){int code=0,first=0,idx=0,l;if(h->one>=0)return h->one;for(l=1;l<18;l++){int c=h->cnt[l];code|=bits(1);if(code-first<c)return h->sym[idx+code-first];idx+=c;first=(first+c)<<1;code<<=1;}return-1;}
static struct Huf H1,H2,H3;
static int rdpt(struct Huf*h,int nn,int nb,int sp){u8 l[32];int i=0,n=bits(nb),c;for(c=0;c<32;c++)l[c]=0;if(!n){h->one=bits(nb);return 1;}if(n>nn)return 0;
	while(i<n){c=bits(3);if(c==7)while(bits(1))if(++c>17)return 0;l[i++]=c;if(i==sp){c=bits(2);i+=c;}}hmk(h,l,nn);return 1;}
static int lh(u8*o,u32 ol,const u8*in,u32 il,int np,int pb){u32 n=0;bp=in;be=in+il;bn=0;bb=0;
	while(n<ol){int blk=bits(16),k;static u8 l[512];if(bp>be+4)return 0;if(!blk)blk=65536;
		if(!rdpt(&H1,19,5,3))return 0;k=bits(9);if(!k)H2.one=bits(9);else{int i=0;if(k>510)return 0;for(i=0;i<512;i++)l[i]=0;i=0;while(i<k){int c=hdc(&H1);if(c<0)return 0;if(c<=2){i+=c==0?1:c==1?(int)bits(4)+3:(int)bits(9)+20;}else l[i++]=c-2;}hmk(&H2,l,510);}
		if(!rdpt(&H3,np,pb,-1))return 0;
		while(blk--&&n<ol){int c=hdc(&H2);if(c<0)return 0;if(c<256)o[n++]=c;else{u32 p;int ln=c-253,q=hdc(&H3);if(q<0)return 0;p=q>1?(1u<<(q-1))+bits(q-1):q;if(p>=n){/* antes del principio: espacios */while(ln--&&n<ol){o[n]=p<n?o[n-p-1]:' ';n++;}}else while(ln--&&n<ol){o[n]=o[n-p-1];n++;}}}}
	return 1;}
static int lha(u8*d,s32 len,int(*cb)(const char*,u8*,s32)){s32 p=0;int cnt=0;
	while(p+21<len&&d[p]){int lev=d[p+20],m=d[p+5],k,ok=0;u32 cs=le(d+p+7,4),us=le(d+p+11,4),q,ex,crc;char raw[512],nm[256];int nl=0,dl=0;char dir[256];u8*o;
		if(d[p+2]!='-'||d[p+3]!='l')break;
		if(lev<=1){nl=d[p+21];if(p+22+nl+2>len)break;copy(raw,d+p+22,nl);raw[nl]=0;crc=le(d+p+22+nl,2);q=p+d[p]+2;
			if(lev==1){ex=le(d+q-2,2);while(ex>=3&&q+ex<=(u32)len){int t=d[q];if(t==1&&ex<250){nl=ex-3;copy(raw,d+q+1,nl);raw[nl]=0;}if(t==2&&ex<250){dl=ex-3;copy(dir,d+q+1,dl);}cs-=ex;q+=ex;ex=le(d+q-2,2);}}
		}else if(lev==2){crc=le(d+p+21,2);q=p+26;ex=le(d+p+24,2);while(ex>=3&&q+ex<=(u32)len){int t=d[q];if(t==1&&ex<250){nl=ex-3;copy(raw,d+q+1,nl);raw[nl]=0;}if(t==2&&ex<250){dl=ex-3;copy(dir,d+q+1,dl);}q+=ex;ex=le(d+q-2,2);}q=p+le(d+p,2);}
		else{scpy(err,"Unsupported LHA header",256);return-1;}
		if(dl){char t[512];copy(t,dir,dl);t[dl]='/';copy(t+dl+1,raw,nl+1);nl+=dl+1;copy(raw,t,nl+1);}
		for(k=0;k<nl&&raw[k];k++);nl=k; /* comentario tras el 0 */
		if(q>(u32)len||cs>(u32)len-q||us>200000000u){scpy(err,"Damaged LHA",256);return-1;}
		if(m!='d'&&clean(nm,raw,nl,256)){
			if(!(o=mem(us+1))){scpy(err,"Out of memory",256);return-1;}
			if(m=='0'){if(cs==us){copy(o,d+q,us);ok=1;}}else if(m=='4'||m=='5')ok=lh(o,us,d+q,cs,14,4);else if(m=='6')ok=lh(o,us,d+q,cs,16,5);else if(m=='7')ok=lh(o,us,d+q,cs,17,5);
			else{unmem(o);scpy(err,"Old LHA method not supported yet",256);return-1;}
			if(!ok||crc16(o,us)!=crc){unmem(o);scpy(err,"Damaged LHA (checksum)",256);return-1;}
			if(!cb(nm,o,us)){unmem(o);return-1;}unmem(o);cnt++;}
		p=q+cs;}
	return cnt;}
int unarc(u8*d,s32 len,const char*dir,int(*cb)(const char*,u8*,s32)){(void)dir;
	if(len>22&&d[0]=='P'&&d[1]=='K')return zip(d,len,cb);
	if(len>22&&d[2]=='-'&&d[3]=='l'&&d[4]=='h'&&d[6]=='-')return lha(d,len,cb);
	return 0;}

/* --- disco ADF de AmigaDOS (OFS y FFS) --- */
static u32 bl(const u8*p){return p[0]<<24|p[1]<<16|p[2]<<8|p[3];}
static int adir(u8*d,u32 b,char*path,int depth,int*left,int(*cb)(const char*,u8*,s32)){int i,l=slen(path);
	for(i=0;i<72;i++){u32 n=bl(d+b*512+24+i*4);while(n>1&&n<1760&&(*left)-->0){u8*h=d+n*512;int nl=h[432]>30?30:h[432],k;u32 t=bl(h+508);
			if(l+nl+2>200)return 1;for(k=0;k<nl;k++){int c=h[433+k];path[l+k]=(c=='/'||c==':'||c<32)?'_':c;}path[l+nl]=0;
			if(t==2&&depth<8){path[l+nl]='/';path[l+nl+1]=0;if(!adir(d,n,path,depth+1,left,cb))return 0;}
			else if(t==0xfffffffdu&&nl){u32 sz=bl(h+324),got=0,x=n,guard=0;u8*o;int ffs=d[3]&1,r;if(sz<=901120&&(o=mem(sz+1))){
					while(got<sz&&x>1&&x<1760&&guard++<200){for(k=71;k>=0&&got<sz;k--){u32 q=bl(d+x*512+24+k*4),m=ffs?512:488;if(q<2||q>=1760){x=0;break;}if(m>sz-got)m=sz-got;copy(o+got,d+q*512+(ffs?0:24),m);got+=m;}if(x)x=bl(d+x*512+504);}
					r=got==sz?cb(path,o,sz):1;unmem(o);if(!r)return 0;}}
			path[l]=0;n=bl(h+496);}}
	return 1;}
int adf(u8*d,int(*cb)(const char*,u8*,s32)){char p[240];int left=1760;if(bl(d+880*512)!=2||bl(d+880*512+508)!=1)return 1;scpy(p,"Disk/",240);return adir(d,880,p,0,&left,cb);}
