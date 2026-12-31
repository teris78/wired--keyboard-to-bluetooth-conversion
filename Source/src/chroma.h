#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
// BlackWidow TE Chroma USB HID feature report. Standard matrix effects.
// Protocol reference: OpenRazer driver/razerchromacommon.c and razerkbd_driver.c.
static inline bool supported_light(uint16_t vid,uint16_t pid){return vid==0x1532&&pid==0x0209;}
// Six RGB444 channels share the original three color bytes.
static inline void unpack_pair(const uint8_t *cfg,uint8_t *p){
 for(int i=0;i<6;i++)p[i]=17*((cfg[2+i/2]>>(i%2?0:4))&15);
}
static inline void paint_row(uint8_t *r,const uint8_t *cfg,unsigned y){
 uint8_t p[6];unpack_pair(cfg,p);
 memset(r,0,90);r[1]=255;r[5]=70;r[6]=3;r[7]=11;r[8]=255;r[9]=y;r[11]=21;
 for(unsigned x=0;x<22;x++){
   unsigned t=x*5;
   switch(cfg[0]){
    case 13:t=y*21;break;
    case 14:t=(x*5+y*21)/2;break;
    case 15:t=(y%2)*105;break;
    case 16:t=((x+y)%2)*105;break;
   }
   for(int c=0;c<3;c++)r[12+x*3+c]=(p[c]*(105-t)+p[c+3]*t+52)/105;
 }
 for(int i=2;i<88;i++)r[88]^=r[i];
}
static inline void light_packet(uint8_t *r,const uint8_t *cfg,bool brightness){
 memset(r,0,90);r[1]=255;r[6]=3;
 if(brightness){
   r[5]=3;r[7]=3;r[8]=1;r[9]=5;r[10]=(cfg[1]*255u+50)/100;
 }else{
   r[5]=1;r[7]=10;
   switch(cfg[0]){
    case 1:r[5]=4;r[8]=6;memcpy(r+9,cfg+2,3);break;
    case 2:r[5]=8;r[8]=3;r[9]=1;memcpy(r+10,cfg+2,3);break;
    case 3:case 5:r[5]=2;r[8]=1;r[9]=cfg[0]==3?1:2;break;
    case 4:r[8]=4;break;
    case 6:case 7:case 8:case 9:
     r[5]=5;r[8]=2;r[9]=cfg[0]-5;memcpy(r+10,cfg+2,3);break;
    case 10:r[5]=8;r[8]=3;r[9]=3;break;
    case 11:r[5]=8;r[8]=3;r[9]=2;unpack_pair(cfg,r+10);break;
    case 12:case 13:case 14:case 15:case 16:r[5]=2;r[8]=5;break;
    default:break;
   }
 }
 for(int i=2;i<88;i++)r[88]^=r[i];
}
