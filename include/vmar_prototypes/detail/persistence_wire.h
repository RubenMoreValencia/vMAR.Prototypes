#ifndef VMAR_PERSISTENCE_WIRE_H
#define VMAR_PERSISTENCE_WIRE_H
/* Internal wire utilities shared with ecosystem snapshot consumers. Not stable API.
 * Canonical little-endian uint64 and IEEE binary64; FNV-1a detects accidental
 * corruption, NOT authentication or cryptographic tamper resistance. */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <float.h>
#include <limits.h>
#include <stdlib.h>
#include <unistd.h>
#include <math.h>
_Static_assert(CHAR_BIT==8 && sizeof(double)==8 && DBL_MANT_DIG==53 && DBL_MAX_EXP==1024,"snapshot requires binary64");
typedef struct {FILE *f; uint64_t hash; int failed;} vmar_wire;
static inline vmar_wire vw_init(FILE *f){return (vmar_wire){f,UINT64_C(14695981039346656037),0};}
static inline void vw_hash(vmar_wire *w,const unsigned char *p,size_t n){for(size_t i=0;i<n;i++){w->hash^=p[i];w->hash*=UINT64_C(1099511628211);}}
static inline void vw_put(vmar_wire *w,const void *p,size_t n){if(w->failed)return;if(w->f&&fwrite(p,1,n,w->f)!=n){w->failed=1;return;}vw_hash(w,p,n);}
static inline void vw_get(vmar_wire *w,void *p,size_t n){if(w->failed)return;if(!w->f||fread(p,1,n,w->f)!=n){w->failed=1;return;}vw_hash(w,p,n);}
static inline void vw_u(vmar_wire *w,uint64_t x){unsigned char b[8];for(unsigned i=0;i<8;i++){b[i]=(unsigned char)x;x>>=8;}vw_put(w,b,8);}
static inline uint64_t vw_read_u(vmar_wire *w){unsigned char b[8]={0};vw_get(w,b,8);uint64_t x=0;for(unsigned i=0;i<8;i++)x|=(uint64_t)b[i]<<(8*i);return x;}
static inline void vw_d(vmar_wire *w,double x){uint64_t b;memcpy(&b,&x,8);vw_u(w,b);}
static inline double vw_read_d(vmar_wire *w){uint64_t b=vw_read_u(w);double x;memcpy(&x,&b,8);return x;}
static inline void vw_s(vmar_wire *w,const char *s){size_t n=strlen(s);vw_u(w,n);vw_put(w,s,n);}
static inline int vw_read_s(vmar_wire *w,char *s,size_t cap){uint64_t n=vw_read_u(w);if(w->failed||n>=cap){w->failed=1;return 0;}vw_get(w,s,(size_t)n);if(w->failed||memchr(s,0,(size_t)n)){w->failed=1;return 0;}s[n]=0;return 1;}
static inline int vw_magic(vmar_wire *w,const char *s,size_t n){char b[16]={0};if(n>sizeof(b)){w->failed=1;return 0;}vw_get(w,b,n);return !w->failed&&!memcmp(b,s,n);}
static inline void vw_finish(vmar_wire *w){uint64_t h=w->hash;vw_u(w,h);}
static inline int vw_check(vmar_wire *w){uint64_t h=w->hash,x=vw_read_u(w);return !w->failed&&x==h;}
/* Publish complete file atomically, without overwrite, on POSIX filesystems
 * supporting hard links. fsync(file) precedes publication; directory durability
 * after power loss is not guaranteed. Never expose a partial destination. */
static inline FILE *vw_open_atomic(const char *path,char **tmp){*tmp=NULL;if(!path||!*path)return NULL;size_t n=strlen(path);if(n>SIZE_MAX-16)return NULL;char *p=malloc(n+16);if(!p)return NULL;snprintf(p,n+16,"%s.tmp.XXXXXX",path);int fd=mkstemp(p);if(fd<0){free(p);return NULL;}FILE *f=fdopen(fd,"wb");if(!f){close(fd);unlink(p);free(p);return NULL;}*tmp=p;return f;}
static inline int vw_close_atomic(FILE *f,char *tmp,const char *path,int success){int ok=success;if(fflush(f)!=0)ok=0;if(ok&&fsync(fileno(f))!=0)ok=0;if(fclose(f)!=0)ok=0;if(ok&&link(tmp,path)!=0)ok=0;unlink(tmp);free(tmp);return ok;}
#endif
