/* Only the normal title can own the shortcut. Mask it during fly-in too,
 * as the guest can advance to Press Start before its next pad poll. */
enum { PASS_film, MASK_film, RUN_film };
static int trigger_film(int connected,int back,unsigned buttons,unsigned state,
                      unsigned mode,unsigned sub,int armed,int automatic){
    unsigned chord=PAD_L1|PAD_TRIANGLE;
    if(!connected || back || (buttons&chord)!=chord || state!=13 || mode)return PASS_film;
    return sub==3 && armed && !automatic ? RUN_film : MASK_film;
}
