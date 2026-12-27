#include "core.h"
char err[256];volatile s32 pgot,ptotal;volatile int pstage,pcancel;
u32 slen(const char*s){const char*p=s;while(*p)p++;return p-s;}
static int low(int c){return c>='A'&&c<='Z'?c+32:c;}
int seq(const char*a,const char*b,int n){while(n--){if(low(*a)!=low(*b))return 0;if(!*a)return 1;a++;b++;}return 1;}
void scpy(char*d,const char*s,int m){while(--m>0&&*s)*d++=*s++;*d=0;}
void scat(char*d,const char*s,int m){int l=slen(d);if(l<m)scpy(d+l,s,m-l);}
void scatn(char*d,s32 n,int m){char b[14];int i=13;u32 v=n<0?-n:n;b[i]=0;do b[--i]='0'+v%10;while(v/=10);if(n<0)b[--i]='-';scat(d,b+i,m);}
char*sfind(const char*h,const char*n){int l=slen(n);for(;*h;h++)if(*h==*n){int i=0;while(i<l&&h[i]==n[i])i++;if(i==l)return(char*)h;}return 0;}
int shas(const char*h,const char*n){int l=slen(n);for(;*h;h++)if(seq(h,n,l))return 1;return 0;}
s32 num(const char*p){s32 v=0;while(*p==' ')p++;while(*p>='0'&&*p<='9')v=v*10+*p++-'0';return v;}
void*memz(u32 n){u8*p=mem(n);u32 i;if(p)for(i=0;i<n;i++)p[i]=0;return p;}
