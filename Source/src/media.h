#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

// Six independent consumer controls, in the order printed on the BlackWidow TE.
static const uint8_t media_descriptor[] = {
  0x05,0x0c,0x09,1,0xa1,1,0x85,0,  // replace byte 7 with free report ID
  0x15,0,0x25,1,0x75,1,0x95,6,
  0x09,0xe2,0x09,0xea,0x09,0xe9,0x09,0xb6,0x09,0xcd,0x09,0xb5,
  0x81,2,0x95,2,0x81,3,0xc0
};
#include "settings.h"
typedef struct {uint8_t latched[102],last;} media_layout;
static void forward_keys(media_layout *m,uint8_t *buf,unsigned len,uint8_t original_id){
 if(len!=9 || original_id!=1)return;
 Layout map;layout_copy(&map);
 uint8_t keys[6]={0}, seen[102]={0}, now=0, mods=buf[1];
 unsigned used=0;
 bool layer=mods&16;
 for(int i=3;i<9;i++){
   unsigned k=buf[i];
   if(k<4 || k>101){keys[used++]=k;continue;}
   seen[k]=1;
   bool fn=k>=58 && k<=69;
   if(layer && fn)mods&=~16;
   if(!m->latched[k]){
      unsigned a=map.v[k-2];
      if(layer && fn)a=(a==k && standard_media(k))?standard_media(k):k;
      if(a==134 || a==135){a=light_step(a==134?-10:10)?0:k;}
      m->latched[k]=a?a:255;
   }
   unsigned a=m->latched[k];
   if(a>=128 && a<=133)now|=1u<<(a-128);
   else if(a!=255 && !memchr(keys,a,used))keys[used++]=a;
 }
 for(int i=4;i<=101;i++)if(!seen[i])m->latched[i]=0;
 if(map.v[1]&1)mods=(mods&~12)|((mods&4)<<1)|((mods&8)>>1);
 if(map.v[1]&2)mods&=~0x88;
 buf[1]=mods;memcpy(buf+3,keys,6);
 uint8_t media[]={2,now};
 if(!now && m->last)ble_hid_periph_send_raw_report(media,2);
 ble_hid_periph_send_raw_report(buf,len);
 if(now && now!=m->last)ble_hid_periph_send_raw_report(media,2);
 m->last=now;
}
