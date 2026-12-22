/* Optional extension to the input route, after charging away from the
 * first dragon. No position or game-state writes. Use the platform Y as
 * a brake point so small timing differences do not run past the fairy. */
        if(!r->extended || t<60 || r->error)return 0;
        if(t<120)return PAD_DOWN;
        if(t>=140 && t<220 && y<51700)return PAD_UP;
        if(t>320)r->error=8;
        return 0;
    case 13:
    case 16:
        if(word(0x80078d0c)!=SAVE_SCREEN_MAIN){r->error=9;return 0;}
        if(word(0x80078d00)==SAVE_MODE_MENU && t%15==0){
            unsigned target=r->step==13?SAVE_ROW_REPLAY_DRAGON:SAVE_ROW_CONTINUE;
            return word(0x80078d08)==target?PAD_CROSS:PAD_DOWN;
        }
        return 0;
    case 14:
        return t%15?0:PAD_CROSS;
    case 15:
        if(t>=30 && t<50)return PAD_DOWN;
        if(t>=75 && t<170 && y<51700)return PAD_UP;
        if(t>280)r->error=10;
        return 0;
    case 17:
        if(t==30){r->firstY=y;r->firstCamera=camera;}
        if(t>=30 && t<50)return PAD_DOWN;
        if(t==60){
            if(y==r->firstY || camera==r->firstCamera || word(0x800758b4)!=10 ||
               (int)word(0x80075864)>=0 || word(0x80075918) || !word(0x80077888))r->error=11;
            else r->done=1;
        }
        return 0;
