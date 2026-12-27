static int netinit(void){
	if(!SocketBase&&!(SocketBase=OpenLibrary("bsdsocket.library",4))){scpy(err,"No TCP/IP stack (bsdsocket.library)",256);return 0;}
	return 1;
}
static int sslinit(void){
	if(ctx)return 1;
	if(!(AmiSSLMasterBase=OpenLibrary("amisslmaster.library",5))){scpy(err,"AmiSSL 6 is not installed",256);return 0;}
	if(OpenAmiSSLTags(AMISSL_V41x,AmiSSL_UsesOpenSSLStructs,FALSE,AmiSSL_GetAmiSSLBase,S(&AmiSSLBase),
		AmiSSL_GetAmiSSLExtBase,S(&AmiSSLExtBase),AmiSSL_SocketBase,S(SocketBase),AmiSSL_ErrNoPtr,S(&sslerrno),TAG_DONE)!=0){
		scpy(err,"AmiSSL 6.1 or newer is needed",256);return 0;}
	sslopen=1;
	if(!(ctx=SSL_CTX_new(TLS_client_method()))){scpy(err,"AmiSSL: no context",256);return 0;}
	SSL_CTX_set_default_verify_paths(ctx);
	SSL_CTX_set_verify_(ctx,1,0);
	return 1;
}
static void netexit(void){
	if(ctx)SSL_CTX_free(ctx);
	if(sslopen)CloseAmiSSL();
	if(AmiSSLMasterBase)CloseLibrary(AmiSSLMasterBase);
	if(SocketBase)CloseLibrary(SocketBase);
}
static LONG hexn(const char*p){LONG v=0;for(;;p++){int c=*p;if(c>=48&&c<=57)c-=48;else if(c>=97&&c<=102)c-=87;else if(c>=65&&c<=70)c-=55;else break;v=v*16+c;}return v;}
static char *header(char*h,const char*name){int l=slen(name);while(*h){if(seq(h,name,l)){h+=l;while(*h==' ')h++;return h;}while(*h&&*h!='\n')h++;if(*h)h++;}return 0;}
/* baja una URL a memoria (AllocVec, terminada en 0) */
char lasturl[2048];static void(*ontick)(void);
char *fetch(const char *url0,s32 *outlen){
	static char url[2048],host[200],req[2600]; int hops;
	scpy(url,url0,sizeof url); err[0]=0;
	if(!netinit())return 0;
	for(hops=0;hops<6;hops++){
		int https,port,i,s=-1,got=0,ok=0,eof=0; char*p=url,*buf=0,*res=0; LONG cap=65536,len=0,code=0,lastk=0; void*ssl=0;
		struct hostent*he; struct sockaddr_in sa;
		if(seq(p,"https://",8)){https=1;port=443;p+=8;}else if(seq(p,"http://",7)){https=0;port=80;p+=7;}
		else{scpy(err,"Unsupported link: ",256);scat(err,url,256);return 0;}
		for(i=0;*p&&*p!='/'&&*p!='?'&&*p!=':'&&i<199;)host[i++]=*p++; host[i]=0;
		if(*p==':'){port=num(p+1);while(*p&&*p!='/')p++;}
		if(https&&!sslinit())return 0;
		pgot=ptotal=0;
		if(!(he=gethostbyname(host))){scpy(err,"Host not found: ",256);scat(err,host,256);return 0;}
		memset(&sa,0,sizeof sa);sa.sin_len=sizeof sa;sa.sin_family=AF_INET;sa.sin_port=port;memcpy(&sa.sin_addr,he->h_addr_list[0],4);
		if((s=socket(AF_INET,SOCK_STREAM,0))<0){scpy(err,"No socket",256);return 0;}
		if(connect(s,(APTR)&sa,sizeof sa)<0){scpy(err,"Cannot connect to ",256);scat(err,host,256);goto done;}
		if(https){
			if(!(ssl=SSL_new(ctx)))goto done;
			SSL_ctrl(ssl,55,0,host); SSL_set1_dnsname(ssl,host); SSL_set_fd(ssl,s);
			if(SSL_connect(ssl)<=0){long v=SSL_get_verify_result(ssl);
				scpy(err,"Secure connection failed: ",256);
				if(v)scat(err,X509_verify_cert_error_string(v),256);else{char e[160];ERR_error_string_n(ERR_get_error(),e,160);scat(err,e,256);}
				goto done;}
		}
		scpy(req,"GET ",sizeof req); if(*p!='/')scat(req,"/",sizeof req);
		{int l=slen(req);char*q=p;while(*q&&*q!='#'&&l<2100){if(*q==' '){req[l++]='%';req[l++]='2';req[l++]='0';}else req[l++]=*q;q++;}req[l]=0;}
		scat(req," HTTP/1.0\r\nHost: ",sizeof req);scat(req,host,sizeof req);
		scat(req,"\r\nUser-Agent: " AGENT "\r\nAccept: */*\r\nConnection: close\r\n\r\n",sizeof req);
		i=slen(req); if((https?SSL_write(ssl,req,i):send(s,req,i,0))!=i){scpy(err,"Send failed",256);goto done;}
		if(!(buf=mem(cap+1))){scpy(err,"Out of memory",256);goto done;}
		while(!eof){
			if(cap-len<8192){char*n;if(cap>=536870912||!(n=mem(cap*2+1))){scpy(err,"File too big for memory",256);goto done;}
				CopyMem(buf,n,len);unmem(buf);buf=n;cap*=2;}
			if(!https||!SSL_pending(ssl)){int idle=0,rd;for(;;){fd_set fs;struct timeval tv;FD_ZERO(&fs);FD_SET(s,&fs);tv.tv_secs=0;tv.tv_micro=500000;rd=WaitSelect(s+1,&fs,0,0,&tv,0);if(quitting||pcancel){scpy(err,"Cancelled",256);goto done;}if(rd)break;if(++idle>60){scpy(err,"The server stopped answering",256);goto done;}}}
			got=https?SSL_read(ssl,buf+len,8192):recv(s,buf+len,8192,0);
			if(got<=0){eof=1;if(!https&&got<0){scpy(err,"Connection lost",256);goto done;}}
			else{len+=got;pgot=len;if(ontick)ontick();if(quitting||pcancel){scpy(err,"Cancelled",256);goto done;}if(!ptotal&&lastk==0){char*z;lastk=1;buf[len]=0;if((z=sfind(buf,"\r\n\r\n"))){char*h;*z=0;if((h=header(buf,"Content-Length:")))ptotal=num(h);*z='\r';if(ptotal>0&&(ptotal>1000000000||(z-buf)+ptotal+8300>cap)){char*n;LONG nc=(z-buf)+ptotal+8300;if(ptotal>1000000000||!(n=mem(nc+1))){scpy(err,"Too big for this Amiga: the download is ",256);scatn(err,ptotal>>20,256);scat(err," MB",256);goto done;}CopyMem(buf,n,len);unmem(buf);buf=n;cap=nc;}}}}
		}
		buf[len]=0;
		{char*b=sfind(buf,"\r\n\r\n"),*h,loc[2048];LONG bl;
			if(!b||!seq(buf,"HTTP/",5)){scpy(err,"Bad answer from server",256);goto done;}
			b[2]=0;b+=4;bl=len-(b-buf);code=num(buf+9);
			if(code>=301&&code<=308&&(h=header(buf,"Location:"))){
				for(i=0;h[i]&&h[i]!='\r'&&i<2047;i++)loc[i]=h[i];loc[i]=0;
				if(loc[0]=='/'){char t[2048];scpy(t,https?"https://":"http://",2048);scat(t,host,2048);scat(t,loc,2048);scpy(url,t,2048);}else scpy(url,loc,2048);
				ok=2;goto done;}
			if(code!=200){scpy(err,"Server answered with error ",256);scatn(err,code,256);goto done;}
			if((h=header(buf,"Content-Length:"))&&num(h)!=bl){scpy(err,"Incomplete download",256);goto done;}
			if((h=header(buf,"Transfer-Encoding:"))&&seq(h,"chunked",7)){char*r=b,*w=b,*e=b+bl;LONG n=1;
				while(r<e&&(n=hexn(r))>0){while(r<e&&*r!='\n')r++;r++;if(r+n>e)break;CopyMem(r,w,n);w+=n;r+=n+2;}
				if(n){scpy(err,"Incomplete download",256);goto done;} bl=w-b;}
			memmove(buf,b,bl);buf[bl]=0;res=buf;buf=0;*outlen=bl;ok=1;
		}
done:
		if(ssl){if(ok==1)SSL_shutdown(ssl);SSL_free(ssl);}
		if(s>=0)CloseSocket(s);
		if(buf)unmem(buf);
		if(ok==1){scpy(lasturl,url,2048);return res;}
		if(ok!=2){if(!err[0])scpy(err,"Network error",256);return 0;}
	}
	scpy(err,"Too many redirections",256);return 0;
}
