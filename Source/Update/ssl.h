#include <libraries/amisslmaster.h>
#include <amissl/tags.h>
#include <inline/amisslmaster.h>
typedef void SSL;typedef void SSL_CTX;typedef void SSL_METHOD;
#define AMISSL_BASE_NAME AmiSSLBase
#define NewList_(l) ({struct List*_l=(l);_l->lh_Head=(struct Node*)&_l->lh_Tail;_l->lh_Tail=0;_l->lh_TailPred=(struct Node*)&_l->lh_Head;})
#define SSL_CTX_set_verify_(c,m,f) LP3NR(0x194a,SSL_CTX_set_verify_,void*,c,a0,int,m,d0,void*,f,a1,,AMISSL_BASE_NAME)
#define TLS_client_method() \
      LP0(0x46d4, const SSL_METHOD *, TLS_client_method ,\
      , AMISSL_BASE_NAME)

#define SSL_CTX_new(___meth) \
      LP1(0x17b8, SSL_CTX *, SSL_CTX_new , const SSL_METHOD *, ___meth, a0,\
      , AMISSL_BASE_NAME)

#define SSL_CTX_free(___a) \
      LP1NR(0x17be, SSL_CTX_free , SSL_CTX *, ___a, a0,\
      , AMISSL_BASE_NAME)

#define SSL_new(___ctx) \
      LP1(0x1992, SSL *, SSL_new , SSL_CTX *, ___ctx, a0,\
      , AMISSL_BASE_NAME)

#define SSL_free(___ssl) \
      LP1NR(0x19b6, SSL_free , SSL *, ___ssl, a0,\
      , AMISSL_BASE_NAME)

#define SSL_set_fd(___s, ___fd) \
      LP2(0x182a, int, SSL_set_fd , SSL *, ___s, a0, int, ___fd, d0,\
      , AMISSL_BASE_NAME)

#define SSL_connect(___ssl) \
      LP1(0x19c2, int, SSL_connect , SSL *, ___ssl, a0,\
      , AMISSL_BASE_NAME)

#define SSL_read(___ssl, ___buf, ___num) \
      LP3(0x19c8, int, SSL_read , SSL *, ___ssl, a0, void *, ___buf, a1, int, ___num, d0,\
      , AMISSL_BASE_NAME)

#define SSL_write(___ssl, ___buf, ___num) \
      LP3(0x19d4, int, SSL_write , SSL *, ___ssl, a0, const void *, ___buf, a1, int, ___num, d0,\
      , AMISSL_BASE_NAME)

#define SSL_shutdown(___s) \
      LP1(0x1a16, int, SSL_shutdown , SSL *, ___s, a0,\
      , AMISSL_BASE_NAME)

#define SSL_ctrl(___ssl, ___cmd, ___larg, ___parg) \
      LP4(0x19da, long, SSL_ctrl , SSL *, ___ssl, a0, int, ___cmd, d0, long, ___larg, d1, void *, ___parg, a1,\
      , AMISSL_BASE_NAME)

#define SSL_CTX_set_default_verify_paths(___ctx) \
      LP1(0x1abe, int, SSL_CTX_set_default_verify_paths , SSL_CTX *, ___ctx, a0,\
      , AMISSL_BASE_NAME)

#define SSL_set1_dnsname(___s, ___dnsname) \
      LP2(0x7b72, int, SSL_set1_dnsname , SSL *, ___s, a0, const char *, ___dnsname, a1,\
      , AMISSL_BASE_NAME)

#define ERR_get_error() \
      LP0(0xa9e, unsigned long, ERR_get_error ,\
      , AMISSL_BASE_NAME)

#define ERR_error_string_n(___e, ___buf, ___len) \
      LP3NR(0xac8, ERR_error_string_n , unsigned long, ___e, d0, char *, ___buf, a0, size_t, ___len, d1,\
      , AMISSL_BASE_NAME)

#define SSL_get_verify_result(___ssl) \
      LP1(0x1aee, long, SSL_get_verify_result , const SSL *, ___ssl, a0,\
      , AMISSL_BASE_NAME)

#define X509_verify_cert_error_string(___n) \
      LP1(0x1ce6, const char *, X509_verify_cert_error_string , long, ___n, d0,\
      , AMISSL_BASE_NAME)

#define SSL_pending(___s) \
      LP1(0x1824, int, SSL_pending , const SSL *, ___s, a0,\
      , AMISSL_BASE_NAME)

