#include <assert.h>
#include "src/pair_input.h"
int main(void){
    code_entry e={0};
    uint8_t keys[6]={0};
    for(int k=0;k<1000000;k++){
        memset(&e,0,sizeof e);
        for(int d=100000;d;d/=10){
            int digit=k/d%10;
            keys[0]=digit?digit+29:39;
            assert(enter_digits(&e,keys)==WAIT_DIGIT);
            assert(enter_digits(&e,keys)==WAIT_DIGIT);
            keys[0]=0;enter_digits(&e,keys);
        }
        keys[0]=40;
        assert(enter_digits(&e,keys)==SUBMIT_CODE && e.number==k);
    }
    keys[0]=42;enter_digits(&e,keys);assert(e.count==5);
    keys[0]=40;assert(enter_digits(&e,keys)==WAIT_DIGIT);
    keys[0]=41;assert(enter_digits(&e,keys)==CANCEL_CODE);
}
