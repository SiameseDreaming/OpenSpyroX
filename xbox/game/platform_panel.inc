typedef __typeof__(debug_live) Panel_precision;
static Panel_precision frozen_precision;
static Picker_live picker_precision;
static void panel_precision(const Panel_precision *ui){
    static const char *const names[]={"Performance HUD","Audio HUD","World","Actors","Spyro",
        "Sky and portals","Textured draws","Blended draws","300 frame benchmark","Reset defaults"};
    const Bench_live *b=&ui->log[(ui->runs-1)%LOG_live];
    if(ui->open){
        pb_fill(16,36,608,398,0x00132233);
        if(ui->page){
            pb_print("\n   %s TESTS   LEFT/RIGHT Pages\n",ui->page==2?"GAMEPLAY":"CPU");
            for(unsigned j=0;j<=STOP_live;j++)
                pb_print("   %s %s\n",j==ui->choice?">":" ",ui->page==2?geo_names_live[j]:tests_live[j]);
            if(ui->active)pb_print("   Running %s   Pass %u\n",b->geo?geo_names_live[(b->geo-1)%7]:tests_live[b->mode],b->step);
            else pb_print("   Tests reset HUD and visibility\n");
            pb_print("   A Select   B Close   Resume to measure\n");
        }else{
        pb_print("\n   DEBUG    LEFT Game  RIGHT CPU\n");
        for(unsigned i=0;i<D_live_COUNT;i++){
            const char *value=i<2?(ui->hud&(1u<<i)?"ON":"OFF"):
                i<8?(ui->mask&(1u<<(i-2))?"HIDDEN":"SHOW"):
                i==8?(ui->active?"CANCEL":"ARM"):"";
            pb_print("   %s %s   %s\n",ui->sel==i?">":" ",names[i],value);
        }
        pb_print("   A Select   B Close   Resume to measure\n");
        }
        if(ui->runs){
            unsigned lo=rate_live(1,b->longest),hi=rate_live(1,b->shortest),avg=rate_live(b->n,b->ms);
            pb_print("   Run %u  %s  %u/%u   Mask %u\n",ui->runs,
                ui->active?"Armed":b->status==1?"Done":b->status==3?"Moved":"Cancelled",b->n,b->geo?QUICK_live:BENCH_live,b->mask);
            pb_print("   FPS min %u.%u  avg %u.%u  max %u.%u\n",lo/10,lo%10,avg/10,avg%10,hi/10,hi%10);
        }
    }else{
        if(!title_count || (!ui->hud && !ui->active && !ui->mask))return;
        const TitleRow *r=&title_rows[(title_count-1)%X_live_HISTORY];
        pb_print("\n\n");
        if(ui->hud&1){
            pb_print("  Frame %u ms  Worker %u ms  Atlas %u.%u ms\n",r->ms,r->worker,r->atlas/733000,(r->atlas/73300)%10);
            pb_print("  Packets %u  Tris %u  Free %u KiB\n",r->packets,r->vertices/3,r->free_pages*4);
            pb_print("  World %u  Actors %u  OT %u ms\n",r->world/733000,r->actors/733000,r->otag/733000);
        }
        if(ui->hud&2){
            unsigned queued=__atomic_load_n(&ring_live.head,__ATOMIC_ACQUIRE)-__atomic_load_n(&ring_live.tail,__ATOMIC_ACQUIRE);
            pb_print("  Audio %u ms  Underruns %u\n",queued/48,__atomic_load_n(&hud_lost_live,__ATOMIC_ACQUIRE));
        }
        if(ui->mask && !ui->active)pb_print("  Hidden mask %u  Skipped %u draws\n",ui->mask,suppressed_live);
        if(ui->active){
            if(b->step)pb_fill(165,38,b->step*(b->geo?76:38),4,0x004488ee);
            pb_fill(165,26,304,8,0x00132233);
            if(b->geo && ui->warm)pb_fill(165,28,1+300*(SETTLE_live-ui->warm)/SETTLE_live,4,0x00cc8822);
            else if(b->n)pb_fill(165,28,b->n*(b->geo?2:1),4,0x0000cc66);
        }
    }
    pb_draw_text_screen();
}
