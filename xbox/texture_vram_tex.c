/* Include this only AFTER xbox_vram_vram.c in the imports TU.
 * Reuse the existing 1 MiB PS1 VRAM and preserve the source texture STP bit.
 */
#include <stdint.h>
void xbox_texture_vram_write555(int32_t x,int32_t y,uint16_t raw){
    if(x<0 || y<0 || x>=1024 || y>=512)return;
    vram14_pixels[(uint32_t)y*1024u+(uint32_t)x]=raw;
}
