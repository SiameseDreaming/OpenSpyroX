#include <assert.h>
#include <stdio.h>
#include "../startup/launch.h"

int main(void){
    for(unsigned prior=GAME_start;prior<=MANUAL_start;prior++){
        for(unsigned right=0;right<=1;right++){
            for(unsigned back=0;back<=1;back++){
                enum Boot_start mode=boot_start(prior,right,back);
#ifdef OPENSPYROX_DEV
                if(right && back)assert(mode==MANUAL_start);
                else if(right || prior)assert(mode==QUICK_start);
                else assert(mode==GAME_start);
#else
                assert(mode==GAME_start);
#endif
            }
        }
    }
#ifdef OPENSPYROX_DEV
    puts("PASS developer launch shortcuts and latch");
#else
    puts("PASS release always selects normal startup");
#endif
}
