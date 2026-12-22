#pragma once
// Only a fresh, completed world draw can replace an empty guest packet list.
// VSync-only yields keep the existing stall checks.
static inline int worldOnly_scene(unsigned fresh,unsigned live,unsigned records,unsigned bad,unsigned drops){
    return fresh && live && !records && !bad && !drops;
}
