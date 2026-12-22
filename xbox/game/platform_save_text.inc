/* The little dragon-platform dialogs use fixed guest string slots.
 * Check every source including the terminator before changing any.
 * SAVE NOT READY keeps the original twelve animated non-space glyphs. */
static const struct SaveLabel_live { unsigned offset; const char *was,*now; } save_labels_live[]={
    {0xbe0,"PLEASE RESTART WITH","RESTART AND CREATE"},
    {0xbf4,"A MEMORY CARD TO","A SAVE FILE TO"},
    {0xc28,"NO MEMORY CARD","SAVE NOT READY"},
    {0xc38,"PLEASE INSERT THE","COULD NOT ACCESS"},
    {0xc4c,"MEMORY CARD WITH","YOUR SAVED GAME."},
    {0xc60,"THIS GAME SAVE FILE","PLEASE TRY AGAIN."},
    {0xc80,"PLEASE CHECK THAT","CHECK FREE SPACE"},
    {0xc94,"THE MEMORY CARD","ON THE XBOX"},
    {0xca4,"IS STILL IN PLACE.","HARD DISK."}
};
static int save_text_live(uint8_t *src,unsigned size){
    unsigned count=sizeof save_labels_live/sizeof *save_labels_live;
    for(unsigned i=0;i<count;i++){
        const struct SaveLabel_live *s=save_labels_live+i;
        unsigned n=strlen(s->was)+1;
        if(s->offset>=size || n>size-s->offset || strlen(s->now)>=n ||
           memcmp(src+s->offset,s->was,n))return 0;
    }
    for(unsigned i=0;i<count;i++){
        const struct SaveLabel_live *s=save_labels_live+i;
        memset(src+s->offset,0,strlen(s->was)+1);
        memcpy(src+s->offset,s->now,strlen(s->now));
    }
    return 1;
}
