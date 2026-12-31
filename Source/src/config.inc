// Configuration storage and all BLE operations run on the BTstack core.
#include "settings.h"
#include "pico/critical_section.h"
#include "class/cdc/cdc_device.h"
#define MAPTAG 0x4b334d34u
static critical_section_t maplock;
static Layout current, pending;
static atomic_uint request;
static Staging ble_stage;
static uint16_t config_handle;
void layout_copy(Layout *out){
 critical_section_enter_blocking(&maplock);*out=current;critical_section_exit(&maplock);
}
static void config_init(void){
 critical_section_init(&maplock);
 if(bank->get_tag(&btstack_tlv_flash_bank_context,MAPTAG,current.v,MAPLEN)!=MAPLEN || !valid_map(&current)){
    for(unsigned tag=0x4b334d33u;tag>=0x4b334d32u;--tag){
      defaults(&current);
      if(bank->get_tag(&btstack_tlv_flash_bank_context,tag,current.v,106)==106 && current.v[0]==2){
        current.v[0]=3;if(valid_map(&current))return;
      }
    }
    defaults(&current);
    Layout old=current;
    if(bank->get_tag(&btstack_tlv_flash_bank_context,0x4b334d31u,old.v,100)==100 && old.v[0]==1){
      old.v[0]=3;
      if(old.v[66]==68)old.v[66]=134;
      if(old.v[67]==69)old.v[67]=135;
      if(valid_map(&old))current=old;
    }
 }
}
static bool persist(const Layout *m){
 if(!valid_map(m) || kb_waiting())return false;
 if(!memcmp(current.v,m->v,MAPLEN)){light_apply();return true;}
 Layout verify;
 if(bank->store_tag(&btstack_tlv_flash_bank_context,MAPTAG,m->v,MAPLEN)!=0 ||
    bank->get_tag(&btstack_tlv_flash_bank_context,MAPTAG,verify.v,MAPLEN)!=MAPLEN ||
    memcmp(m->v,verify.v,MAPLEN))return false;
 critical_section_enter_blocking(&maplock);current=*m;critical_section_exit(&maplock);light_apply();
 return true;
}
void config_poll(void){
 if(atomic_load(&request)==1)atomic_store(&request,persist(&pending)?2:3);
}
static const uint8_t k4_uuid[]={0x56,0x2a,0x00,0x01,0x22,0x54,0x4e,0x20,0xa1,0x15,0x0b,0x77,0x13,0x58,0xd1,0x00};
static void config_gatt(void){
 uint8_t attr[16];memcpy(attr,k4_uuid,16);attr[3]=2;
 att_db_util_add_service_uuid128(k4_uuid);
 config_handle=att_db_util_add_characteristic_uuid128(attr,ATT_PROPERTY_READ|ATT_PROPERTY_WRITE|ATT_PROPERTY_DYNAMIC,
 ATT_SECURITY_AUTHENTICATED,ATT_SECURITY_AUTHENTICATED,current.v,MAPLEN);
}
static int hexval(char c){return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:-1;}
static void reply_map(void){
 uint8_t raw[WIRELEN]; Layout m;layout_copy(&m);memcpy(raw,m.v,MAPLEN);light_status(raw+MAPLEN);
 static const char digits[]="0123456789abcdef";
 char out[8+2*WIRELEN]="K3MAP ";
 for(int i=0;i<WIRELEN;i++){out[6+2*i]=digits[raw[i]>>4];out[7+2*i]=digits[raw[i]&15];}
 out[6+2*WIRELEN]='\n';out[7+2*WIRELEN]=0;tud_cdc_write_str(out);
}
// Only accept fixed-length mapping records. No keystrokes or macros on this interface.
void config_usb(void){
 static char line[8+2*MAPLEN];static unsigned pos;
 if(tud_cdc_write_available()<300)return;
 unsigned state=atomic_load(&request);
 if(state==1)return;
 if(state){
   if(state==2)reply_map();else tud_cdc_write_str("K3ERR save\n");
   atomic_store(&request,0);return;
 }
 for(int j=0;j<64 && tud_cdc_available();j++){
   int c=tud_cdc_read_char();
   if(c=='\r')continue;
   if(c!='\n'){if(pos<7+2*MAPLEN)line[pos++]=c;continue;}
   unsigned len=pos;line[pos]=0;pos=0;
   if(!len)continue;
   if(len==5 && !memcmp(line,"K3GET",5)){reply_map();return;}
   if(len==6+2*MAPLEN && !memcmp(line,"K3SET ",6)){
     bool ok=true;
     for(int i=0;i<MAPLEN;i++){
       int a=hexval(line[6+2*i]),b=hexval(line[7+2*i]);
       if(a<0||b<0){ok=false;break;}pending.v[i]=16*a+b;
     }
     if(ok && valid_map(&pending)){atomic_store(&request,1);return;}
   }
   tud_cdc_write_str("K3ERR format\n");return;
 }
}
