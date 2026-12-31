#include "settings.h"
#include "diagnostic.h"
#include "tusb.h"
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

static tusb_desc_device_t const device = {
 .bLength=sizeof(tusb_desc_device_t),.bDescriptorType=TUSB_DESC_DEVICE,.bcdUSB=0x0200,
 .bDeviceClass=TUSB_CLASS_MISC,.bDeviceSubClass=MISC_SUBCLASS_COMMON,.bDeviceProtocol=MISC_PROTOCOL_IAD,
 .bMaxPacketSize0=64,.idVendor=0x2e8a,.idProduct=0x000a,.bcdDevice=0x0100,
 .iManufacturer=1,.iProduct=2,.iSerialNumber=3,.bNumConfigurations=1
};
static uint8_t const config[]={
 TUD_CONFIG_DESCRIPTOR(1,2,0,TUD_CONFIG_DESC_LEN+TUD_CDC_DESC_LEN,0,500),
 TUD_CDC_DESCRIPTOR(0,0,0x81,8,0x02,0x82,64)
};
uint8_t const *tud_descriptor_device_cb(void){return (uint8_t const *)&device;}
uint8_t const *tud_descriptor_configuration_cb(uint8_t idx){return idx?NULL:config;}
uint16_t const *tud_descriptor_string_cb(uint8_t idx,uint16_t lang){
 (void)lang;
 static char const *const strings[]={"","Pico","BlackWidow K4 diagnostic","BWK4"};
 static uint16_t desc[32];
 if(idx>=4)return NULL;
 unsigned n=idx?strlen(strings[idx]):1;
 if(!idx)desc[1]=0x0409;
 else for(unsigned i=0;i<n;i++)desc[i+1]=strings[idx][i];
 desc[0]=(TUSB_DESC_STRING<<8)|(2*n+2);
 return desc;
}
// Single producer on BTstack core. Store only status codes in volatile RAM.
static atomic_uint events[64],count;
void trace_evt(enum stage event,unsigned value){
 unsigned i=atomic_load(&count);
 atomic_store(&events[i%64],((unsigned)event<<16)|(value&65535u));
 atomic_store(&count,i+1);
}
void diagnostic_task(void){
 static char const *const names[]={"advertising","link up","security requested","waiting for passkey","unsupported mode","display requested","pair status","pair reason","encryption status","encryption enabled","reconnect status","notification on index","notification off index","disconnect reason","pair started"};
 static bool opened;
 static unsigned next;
 if(!tud_cdc_connected()){opened=false;return;}
 config_usb();
 if(tud_cdc_write_available()<96)return;
 unsigned end=atomic_load(&count);
 if(!opened){
   opened=true;next=0;
   tud_cdc_write_str("K4 diagnostic - recent events since power on\r\n");
 }
 if(end-next>64)next=end-64;
 if(next!=end){
    unsigned event=atomic_load(&events[next%64]);
    char line[80];
    snprintf(line,sizeof line,"%u %s 0x%02X\r\n",++next,names[event>>16],event&65535u);
    tud_cdc_write_str(line);
 }
 tud_cdc_write_flush();
}
