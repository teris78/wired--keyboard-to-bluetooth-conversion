#include <stdio.h>
#include <assert.h>
#include "src/settings.h"
static Layout lm;
void layout_copy(Layout *out){*out=lm;}
static unsigned ms;
static unsigned get_absolute_time(void){return ms;}
static unsigned to_ms_since_boot(unsigned v){return v;}
typedef struct {unsigned bmRequestType,bRequest,wValue,wIndex,wLength;} tusb_control_request_t;
typedef struct xfer {unsigned daddr,ep_addr,result,actual_len;tusb_control_request_t *setup;uint8_t *buffer;void(*complete_cb)(struct xfer *);} tuh_xfer_t;
#define XFER_RESULT_SUCCESS 0
static bool set_idle_busy;
static bool tuh_mounted(unsigned a){return a==1;}
static unsigned count;
static bool tuh_control_xfer(tuh_xfer_t *x){
 assert(x->setup->wIndex==1 && x->setup->wValue==768 && x->setup->wLength==90);count++;return true;
}
#include "src/lighting.inc"
static void finish(unsigned command,bool success){
 ms+=200;light_task();assert(phase==1 && lx.setup->bmRequestType==33 && tx[7]==command);
 uint8_t sum=0;for(int i=2;i<=88;i++)sum^=tx[i];assert(!sum);
 lx.complete_cb(&lx);ms+=4;light_task();assert(phase==3 && lx.setup->bmRequestType==161);
 rx[0]=success?2:3;rx[6]=3;rx[7]=command;lx.actual_len=90;lx.complete_cb(&lx);
}
int main(void){
 defaults(&lm);lm.v[105]=1;lm.v[106]=lm.v[111]=0;
 light_attach(1,0x1532,0x011c);ms+=2000;light_task();assert(!count);
 light_attach(1,0x1532,0x0209);ms+=2000;
 finish(10,true);assert(tx[8]==4);finish(3,true);assert(tx[9]==5&&tx[10]==64);
 uint8_t a[6];light_status(a);assert(a[4]==3 && a[5]==25);
 light_step(10);finish(3,true);assert(tx[10]==89);
 ms+=61000;finish(10,true);assert(tx[8]==0);light_activity();finish(10,true);finish(3,true);
 for(int i=0;i<6;i++){
   lm.v[100]=i;light_apply();finish(10,true);
   const unsigned effect[]={0,6,3,1,4,1};assert(tx[8]==effect[i]);finish(3,true);
 }
 for(int i=6;i<=16;i++){
   lm.v[100]=i;lm.v[102]=0xf0;lm.v[103]=0;lm.v[104]=15;assert(valid_map(&lm));light_apply();
   if(i>=12)for(int y=0;y<6;y++){
     finish(11,true);assert(tx[9]==y && tx[11]==21 && tx[5]==70);
     if(!y)assert(tx[12]==255&&tx[14]==0);
     if(i==12)assert(tx[75]==0&&tx[77]==255);
   }
   finish(10,true);
   if(i<10)assert(tx[8]==2&&tx[9]==i-5);
   if(i==10)assert(tx[9]==3);
   if(i==11)assert(tx[9]==2&&tx[10]==255&&tx[15]==255);
   if(i>=12)assert(tx[8]==5);
   finish(3,true);
 }
 ms+=61000;finish(10,true);light_activity();
 for(int y=0;y<6;y++)finish(11,true);
 finish(10,true);finish(3,true);
 light_step(-10);for(int i=0;i<3;i++)finish(3,false);
 light_status(a);assert(a[4]==4);
 lighting_addr=0;defaults(&lm);light_attach(1,0x1532,0x0209);ms+=1800;
 finish(10,true);assert(tx[8]==3 && tx[10]==155);finish(3,true);
 ms+=3000;finish(10,true);assert(tx[8]==6&&tx[9]==40&&tx[11]==255);finish(3,true);
 light_link(true);finish(10,true);assert(tx[10]==255);finish(3,true);
 ms+=1600;finish(10,true);assert(tx[8]==4);finish(3,true);
 light_caps(true);for(int y=0;y<6;y++){finish(11,true);if(y==3)assert(tx[15]==255&&tx[16]==90);}
 finish(10,true);assert(tx[8]==5);finish(3,true);
 light_caps(false);finish(10,true);assert(tx[8]==4);finish(3,true);
 light_link(false);finish(10,true);assert(tx[11]==255);finish(3,true);
 puts("Boot, link transitions, Caps Lock and restoration passed");
 puts("ID gate, effects, brightness, reply validation, failure, sleep and wake passed");
}
