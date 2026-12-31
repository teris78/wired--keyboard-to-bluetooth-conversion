#include <stdio.h>
#include <assert.h>
#include "src/settings.h"
static Layout map;
static int steps;
bool light_step(int delta){steps+=delta;return true;}
void layout_copy(Layout *out){*out=map;}
static unsigned n;static unsigned char sent[4096][9];
void ble_hid_periph_send_raw_report(const uint8_t *p,uint16_t len){assert(n<4096);memcpy(sent[n++],p,len);}
#include "src/media.h"
int main(void){
 defaults(&map);assert(valid_map(&map));media_layout state={0};
 Staging s={0};
 for(int i=0;i<MAPLEN;i+=16){
    uint8_t b[17]={i};unsigned count=i==112?10:16;memcpy(b+1,map.v+i,count);
    assert(collect(&s,b,count+1)==(i==112?1:0));
 }
 assert(!memcmp(&s.map,&map,sizeof map));
 uint8_t bad[]={3,4};assert(collect(&s,bad,2)<0);
 for(int key=4;key<=101;key++)for(int ctrl=0;ctrl<=1;ctrl++)for(int rev=0;rev<=1;rev++){
   steps=0;n=0;uint8_t mod=ctrl?16:0,expected=ctrl?0:standard_media(key);
   for(int i=0;i<2;i++){
    uint8_t a[]={1,mod,0,key,0,0,0,0,0};forward_keys(&state,a,9,1);
    assert(a[3]==(expected?0:key));assert(a[1]==(key>=58&&key<=69?0:mod));
   }
   if(expected && expected<134)assert(sent[1][0]==2&&sent[1][1]==(1<<(expected-128)));
   uint8_t b[9]={1,rev?0:mod,0,rev?key:0};forward_keys(&state,b,9,1);
   assert(b[3]==(rev&&!expected?key:0));
   uint8_t up[9]={1};forward_keys(&state,up,9,1);
   assert(!state.last && n==4+2*(expected&&expected<134));assert(steps==(expected==134?-10:expected==135?10:0));
 }
 map.v[1]=1;map.v[2]=5;map.v[3]=0;
 uint8_t a[9]={1,4,0,4,5};forward_keys(&state,a,9,1);assert(a[1]==8&&a[3]==5&&!a[4]);
 map.v[1]=3;uint8_t b[9]={1,4};forward_keys(&state,b,9,1);assert(b[1]==0);
 map.v[2]=255;assert(!valid_map(&map));
 puts("392 key cases, remap, disable, swap, lock, validation and staging passed");
}
