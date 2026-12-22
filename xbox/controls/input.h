#pragma once
/* Call once per parked physical sample, before matching the film shortcut.
 * title_sample disarms on disconnect or Back, and the film disarms on exit.
 * The first connected sample consumes held controls. Each bit becomes usable
 * as soon as it has been released, even if an unrelated axis never centres. */
static inline unsigned filter313j(const TitlePad *pad,unsigned *held,unsigned buttons){
    *held=pad->released?(*held & buttons):buttons;
    return buttons & ~*held;
}
