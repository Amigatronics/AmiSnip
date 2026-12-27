/* 32-bit division and multiplication for the 68000 (no libgcc here) */
static unsigned long udm(unsigned long n,unsigned long d,unsigned long*r){unsigned long q=0,b=1;if(!d){*r=0;return 0;}
	while(d<n&&!(d&0x80000000UL)){d<<=1;b<<=1;}while(b){if(n>=d){n-=d;q|=b;}d>>=1;b>>=1;}*r=n;return q;}
unsigned long __udivsi3(unsigned long a,unsigned long b){unsigned long r;return udm(a,b,&r);}
unsigned long __umodsi3(unsigned long a,unsigned long b){unsigned long r;udm(a,b,&r);return r;}
long __divsi3(long a,long b){int s=0;unsigned long r,q;if(a<0){a=-a;s^=1;}if(b<0){b=-b;s^=1;}q=udm(a,b,&r);return s?-(long)q:(long)q;}
long __modsi3(long a,long b){int s=a<0;unsigned long r;if(a<0)a=-a;if(b<0)b=-b;udm(a,b,&r);return s?-(long)r:(long)r;}
long __mulsi3(long a,long b){unsigned long x=a,y=b,r=0;while(y){if(y&1)r+=x;x<<=1;y>>=1;}return r;}
