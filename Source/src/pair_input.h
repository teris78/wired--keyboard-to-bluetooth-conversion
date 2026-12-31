#pragma once
#include <stdint.h>
#include <string.h>
// Standard HID boot keyboard usages. Process only during a BTstack passkey request.
typedef struct { uint8_t prev[6], count; uint32_t number; } code_entry;
enum { WAIT_DIGIT, SUBMIT_CODE, CANCEL_CODE };
static int enter_digits(code_entry *e,const uint8_t *keys){
  int result=WAIT_DIGIT;
  for(unsigned i=0;i<6;i++){
    uint8_t k=keys[i];
    if(!k || memchr(e->prev,k,6))continue;
    if(k==41){result=CANCEL_CODE;break;}
    if(k==40||k==88){if(e->count==6)result=SUBMIT_CODE;break;}
    if(k==42){if(e->count){e->count--; e->number/=10;}continue;}
    if(k>=30 && k<=39 && e->count<6){
        e->number=e->number*10+(k-29)%10;
        e->count++;
    }
  }
  memcpy(e->prev,keys,6);
  return result;
}
