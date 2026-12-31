#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#define MAPLEN 122
#define WIRELEN 128
void light_link(bool on);
void light_caps(bool on);
void light_status(uint8_t *out);
bool light_step(int delta);
void light_apply(void);
typedef struct {uint8_t v[MAPLEN];} Layout;
static inline uint8_t standard_media(unsigned k){
 switch(k){case 58:return 128;case 59:return 129;case 60:return 130;case 62:return 131;case 63:return 132;case 64:return 133;case 68:return 134;case 69:return 135;default:return 0;}
}
static inline void defaults(Layout *m){
 m->v[0]=3;
 memcpy(m->v+106,(uint8_t[]){3,1,255,90,0,3,3,155,60,255,40,255,110,40,110,255},16);m->v[1]=0;
 memcpy(m->v+100,(uint8_t[]){4,25,40,255,90,0},6);
 for(unsigned k=4;k<=101;k++){uint8_t a=standard_media(k);m->v[k-2]=a?a:k;}
}
static inline bool valid_map(const Layout *m){
 if(m->v[0]!=3 || m->v[106]>3 || m->v[107]>21 || m->v[111]>4 || !m->v[112] || m->v[112]>8 || m->v[100]>16 || m->v[101]>100 || m->v[105]>60 || m->v[1]>3)return false;
 for(int i=2;i<100;i++){
  unsigned k=m->v[i];
  if(k && !(k>=4 && k<=101) && !(k>=128 && k<=135))return false;
 }
 return true;
}
typedef struct {Layout map;unsigned pos;} Staging;
static inline int collect(Staging *s,const uint8_t *b,unsigned n){
 if(n<2 || n>20)return -1;
 if(!b[0])s->pos=0;
 if(b[0]!=s->pos || s->pos+n-1>MAPLEN)return -1;
 memcpy(s->map.v+s->pos,b+1,n-1);s->pos+=n-1;
 if(s->pos!=MAPLEN)return 0;
 s->pos=0;return valid_map(&s->map)?1:-1;
}
void layout_copy(Layout *out);
void config_poll(void);
void config_usb(void);
