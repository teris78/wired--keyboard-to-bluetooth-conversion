// Device control transfers and hotkeys run on core 0. Core 1 reads only status.
#include "chroma.h"
#include <stdatomic.h>
static atomic_uint hw_id,hw_state;
static atomic_bool reapply,linked,caps;
void light_link(bool on){atomic_store(&linked,on);}
void light_caps(bool on){atomic_store(&caps,on);}
static uint8_t opts[16],scene;
enum {NORMAL,STARTUP,CONNECTED,WAITING,CAPS};
static bool last_link,boot_pending;
static uint32_t boot_at,signal_at;
static bool signaling;
void light_apply(void){atomic_store(&reapply,true);}
static uint8_t lighting_addr,level,desired[6],previous[6],tx[90],rx[90];
static uint32_t last_activity,not_before,attempt_start,last_poll;
static unsigned dirty,phase,cmd,tries;
static bool initialized,sleeping,failed;
static tusb_control_request_t setup_l;
static tuh_xfer_t lx;
static uint32_t clock_ms(void){return to_ms_since_boot(get_absolute_time());}
static void publish(unsigned code){atomic_store(&hw_state,(code<<8)|level);}
void light_status(uint8_t *out){
 uint32_t id=atomic_load(&hw_id),st=atomic_load(&hw_state);
 out[0]=id>>24;out[1]=id>>16;out[2]=id>>8;out[3]=id;
 out[4]=st>>8;out[5]=st;
}
static void light_attach(uint8_t addr,uint16_t vid,uint16_t pid){
 if(lighting_addr)return;
 atomic_store(&hw_id,((uint32_t)vid<<16)|pid);
 if(!supported_light(vid,pid)){publish(1);return;}
 lighting_addr=addr;last_activity=clock_ms();not_before=last_activity+1800;
 boot_at=not_before;boot_pending=true;signaling=false;scene=NORMAL;
 initialized=false;sleeping=false;phase=dirty=tries=0;publish(2);
}
static unsigned pending_lights(void){return !desired[0]?3u:scene==CAPS||(scene==NORMAL&&desired[0]>=12)?255u:3u;}
static void light_activity(void){
 last_activity=clock_ms();
 if(sleeping){sleeping=false;dirty=pending_lights();publish(2);}
}
bool light_step(int delta){
 if(!lighting_addr||!initialized)return false;
 int next=(int)level+delta;
 level=next<0?0:next>100?100:next;
 desired[1]=level;
 if(level && desired[0]==0){desired[0]=4;dirty|=1;}
 dirty|=2;publish(2);return true;
}
static void light_result(bool ok){
 phase=0;not_before=clock_ms()+(ok?12:110);
 if(!ok && ++tries<3){dirty|=cmd;return;}
 if(!ok)failed=true;
 tries=0;
 if(!dirty){publish(failed?4:sleeping?5:3);failed=false;}
}
static void light_done(tuh_xfer_t *x){
 if(!lighting_addr || x->daddr!=lighting_addr)return;
 if(x->result!=XFER_RESULT_SUCCESS){light_result(false);return;}
 if(phase==1){phase=2;not_before=clock_ms()+3;attempt_start=clock_ms();return;}
 light_result(x->actual_len==90 && rx[0]==2 && rx[6]==3 && rx[7]==tx[7]);
}
// Short independent status scenes never change the stored base effect.
static void update_scene(uint32_t now){
 bool on=atomic_load(&linked);
 uint8_t next=NORMAL;
 if(boot_pending && ((int32_t)(now-boot_at)<0 ||
     (opts[5] && now-boot_at<1000u*opts[6]))){
    next=STARTUP;
 }else{
    if(boot_pending||on!=last_link){
      signaling=(opts[0]&2)!=0 && !sleeping;signal_at=now;
      last_link=on;boot_pending=false;
    }
    if(now-signal_at>=1500 || !(opts[0]&2)||sleeping)signaling=false;
    if(signaling)next=on?CONNECTED:WAITING;
    else if(on && (opts[0]&1) && atomic_load(&caps))next=CAPS;
 }
 if(next!=scene){
    scene=next;
    if(!sleeping){dirty=pending_lights();publish(2);}
 }
}
static void scene_packet(uint8_t *cfg,unsigned rows){
 if(sleeping||!cfg[0]){cfg[0]=0;light_packet(tx,cfg,cmd==2);return;}
 if(scene==STARTUP){
    const uint8_t modes[]={0,3,5,2,4};
    cfg[0]=modes[opts[5]];memcpy(cfg+2,opts+7,3);
 }else if(scene==CONNECTED||scene==WAITING){
    cfg[0]=1;memcpy(cfg+2,opts+(scene==CONNECTED?10:13),3);
 }else if(scene==CAPS){
    bool pattern=cfg[0]>=12;
    cfg[0]=12;
    if(rows){
      unsigned y=__builtin_ctz(cmd)-2;
      paint_row(tx,desired,y);
      if(!pattern){
        memset(tx+12,30,66);
        if(desired[0]==1)for(int j=0;j<22;j++)memcpy(tx+12+3*j,desired+2,3);
      }
      if(y==3)memcpy(tx+12+3*opts[1],opts+2,3);
      tx[88]=0;for(int j=2;j<88;j++)tx[88]^=tx[j];
      return;
    }
 }
 if(rows)paint_row(tx,cfg,__builtin_ctz(cmd)-2);
 else light_packet(tx,cfg,cmd==2);
}
static void light_task(void){
 if(!lighting_addr || !tuh_mounted(lighting_addr))return;
 uint32_t now=clock_ms();
 if(!initialized || now-last_poll>=40){
   last_poll=now;
   Layout m;layout_copy(&m);
   if(atomic_exchange(&reapply,false)||!initialized||memcmp(previous,m.v+100,6)){
     memcpy(opts,m.v+106,16);memcpy(previous,m.v+100,6);memcpy(desired,previous,6);level=desired[1];
     initialized=true;last_activity=now;sleeping=failed=false;dirty=pending_lights();publish(2);
   }
   update_scene(now);
   if(!sleeping && desired[0] && desired[5] && now-last_activity>=60000u*desired[5]){
     sleeping=true;dirty=1;publish(2);
   }
 }
 if(phase==1||phase==3||set_idle_busy||(int32_t)(now-not_before)<0)return;
 bool read=phase==2;
 if(!read){
   if(!dirty)return;
   unsigned rows=dirty&252u;
   cmd=rows?(rows & -rows):(dirty&1)?1:2;
   uint8_t cfg[6];memcpy(cfg,desired,6);if(sleeping)cfg[0]=0;
   scene_packet(cfg,rows);
   dirty&=~cmd;attempt_start=now;
 }else memset(rx,0,sizeof rx);
 setup_l=(tusb_control_request_t){.bmRequestType=read?0xa1:0x21,.bRequest=read?1:9,
  .wValue=0x300,.wIndex=1,.wLength=90};
 lx=(tuh_xfer_t){.daddr=lighting_addr,.ep_addr=0,.setup=&setup_l,.buffer=read?rx:tx,.complete_cb=light_done};
 phase=read?3:1;
 if(!tuh_control_xfer(&lx)){
   if(read && now-attempt_start<150){phase=2;not_before=now+5;}
   else light_result(false);
 }
}
