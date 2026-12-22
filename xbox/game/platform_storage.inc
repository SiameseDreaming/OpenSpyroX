/* The title screen uses baked, 4-bit text rows. Read glyphs from the
 * player's unmodified title page. Only replace message pixels in the
 * uploaded copy, inside the original rectangles and dirty region. */
static const struct StorageLine_live { uint8_t row; const char *text; } storage_lines_live[]={
    {24,"CHECKING SAVED GAMES..."},
    {25,"SAVING UNAVAILABLE"},
    {26,"CANNOT READ SAVED GAMES"},
    /* The first line is at y=30. The existing y=46 and y=62 lines
     * now form a centered group inside the black y=22..85 panel. */
    {31,"XBOX HARD DISK"},{32,"XBOX HARD DISK"},
    {33,"SAVING UNAVAILABLE"},{34,"PLEASE TRY AGAIN"},
    {35,"CANNOT ACCESS SAVED GAMES"},{36,"PLEASE TRY AGAIN"},
    {37,"CHECKING SAVED GAMES..."},{38,"CHECK COMPLETE"},
    {39,"CANNOT ACCESS SAVED GAMES"},
    {40,"NO SAVE FILE FOUND."},
    /* 41 and 42 are already the original create prompt and progress. */
    {43,"DISK FULL."},{44,"FREE SOME SPACE"},{52,"AND TRY AGAIN."},
    /* Physical rows 48 to 50 are the old card and Triangle hints. */
    {48,""},{49,""},{50,"SAVING DISABLED"},
    {51,"SELECT SAVE FILE"}
};
static const struct StorageGlyph_live { uint8_t row,x,w; } glyphs_live[27]={
    {24,16,11},{44,188,10},{24,28,9},{25,190,11},{30,98,8},{30,178,8},
    {24,87,10},{31,19,12},{24,70,5},{0,0,0},{44,230,12},{30,189,7},
    {24,103,13},{25,52,13},{25,65,12},{29,108,10},{44,34,13},{25,180,10},
    {24,54,8},{31,11,9},{28,45,12},{29,30,12},{30,239,14},{0,0,11},
    {28,21,11},{0,0,0},{24,228,4}
};
/* There is no uppercase X on the original card sheet. Use the same
 * palette indices as the other gold letters. */
static const uint8_t storage_x_live[8][11]={
    {12,3,15,7,0,0,0,7,12,3,12},
    {7,11,13,3,7,0,7,3,13,6,7},
    {0,7,6,13,3,11,3,13,6,7,0},
    {0,0,7,6,13,13,13,6,7,0,0},
    {0,0,7,11,13,3,13,11,7,0,0},
    {0,7,11,13,6,7,6,13,11,7,0},
    {7,11,13,6,7,0,7,6,13,11,7},
    {12,6,5,7,0,0,0,7,5,6,12}
};
static unsigned storage_col_live(unsigned row){return 512+128*((row-24)/16);}
static unsigned storage_y_live(unsigned row){return ((row-24)%16)*16;}
static unsigned glyph_index_live(char c){return c=='.'?26u:(unsigned)(c-'A');}
unsigned storage_labels_live;
static void patch_storage_live(uint16_t *vram,const uint8_t *page){
    uint32_t hash=2166136261u;
    for(unsigned off=0;off<262144;off+=4){
        uint32_t word;
        memcpy(&word,page+off,4);
        hash=(hash^word)*16777619u;
    }
    if(hash!=0x9e904d99u)return;
    for(unsigned n=0;n<sizeof storage_lines_live/sizeof *storage_lines_live;n++){
        unsigned row=storage_lines_live[n].row,width=0;
        const char *text=storage_lines_live[n].text;
        unsigned limit=256;
        for(const char *p=text;*p;p++){
            if(*p==' '){width+=6;continue;}
            unsigned i=glyph_index_live(*p);
            if(i>26 || !glyphs_live[i].w)return;
            width+=glyphs_live[i].w;
        }
        if(width>limit-2)return;
        for(unsigned y=0;y<16;y++){
            uint8_t *dst=(uint8_t *)(vram+1024*(256+storage_y_live(row)+y)+512)+storage_col_live(row);
            memset(dst,0,128);
            unsigned x=(limit-width)/2;
            for(const char *p=text;*p;p++){
                if(*p==' '){x+=6;continue;}
                const struct StorageGlyph_live *g=glyphs_live+glyph_index_live(*p);
                for(unsigned k=0;k<g->w;k++,x++){
                    unsigned c;
                    if(*p=='X')c=y>=4 && y<12?storage_x_live[y-4][k]:0;
                    else{
                        unsigned u=g->x+k;
                        unsigned addr=1024*(storage_y_live(g->row)+y)+storage_col_live(g->row)+u/2;
                        c=(page[addr]>>(4*(u&1)))&15;
                    }
                    /* These two near-black shades are opaque surround
                     * pixels in the original gold alphabet. Only discard
                     * them in the disk heading, keeping gold antialiasing. */
                    if((row==31 || row==32) && (c==2 || c==7))c=0;
                    dst[x/2]|=(uint8_t)(c<<(4*(x&1)));
                }
            }
        }
    }
    /* The stock question on tile 41 spans x=36..221 in bright ink.
     * Shift it one texel to center at 127.5 like the other two lines.
     * Read from the unmodified sheet, including its transparent margins. */
    for(unsigned y=0;y<16;y++){
        unsigned line=storage_y_live(41)+y,col=storage_col_live(41);
        uint8_t *dst=(uint8_t *)(vram+1024*(256+line)+512)+col;
        const uint8_t *src=page+1024*line+col;
        for(unsigned j=0;j<127;j++)dst[j]=(uint8_t)((src[j]>>4)|(src[j+1]<<4));
        dst[127]=src[127]>>4;
    }
    /* The Xbox host rejects format requests. Keep just the original
     * verb on the unreachable format option in the third page. */
    for(unsigned y=48;y<64;y++){
        uint8_t *dst=(uint8_t *)(vram+1024*(256+y)+512)+768;
        memset(dst,0,128);
        memcpy(dst+17,page+1024*y+768+6,30);
    }
    ++storage_labels_live;
}
