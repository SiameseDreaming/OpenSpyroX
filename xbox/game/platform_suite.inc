/* Keep the quick run focused on the old default, new default and OT copy.
 * The remaining configurations are optional individual diagnostics. */
enum { QUICK_live=150, SETTLE_live=120 };
static const unsigned quick_order_live[]={1,2,3,1};
static const struct {const char *label;unsigned mask,paths,mode;} configs_live[]={
    {"xbox_trace",3,0,LEAN_live},{"geometry_only",7,3,LEAN_live},{"xbox_native_packets",7,3,BULK_live},
    {"shade_only",7,0,LEAN_live},{"spans_only",3,3,LEAN_live},
    {"world_only",3,1,LEAN_live},{"actors_only",3,2,LEAN_live}
};
static const char *const geo_names_live[]={
    "Xbox_trace control","Geometry only","Gameplay + native packets","Colour and depth only",
    "Register spans only","World spans only","Actor spans only",
    "Quick test (4 passes)","Cancel test"
};
static void reset_geo_live(void){native_live=loops_live=0;registers_live=1;}
static const char *const tests_live[]={
    "Baseline","No world chunks","No actor emission","No sky mesh",
    "Silent output","Light profiling","Bulk OT copy","Run all 8 passes","Cancel test"
};
static const char *const labels_live[]={"baseline","world_off","actors_off","sky_off","silent_output","light_profile","bulk_ot"};
static const unsigned sequence_live[]={BASE_live,WORLD_live,ACTORS_live,SKY_live,SILENT_live,LEAN_live,BULK_live,BASE_live};
/* Full diagnostics for both reference passes, captures and performance HUD.
 * The light pass measures the default ordinary gameplay setting. */
/* State describes the last completed draw. Keep the checked native paths
 * armed for the first gameplay frame after a stream or respawn. */
#include "platform_balloon.h"
static int ordinary_live(unsigned state){
    /* Uploads and the save selector can share the title state. */
    if(state==13)return title_scene_native(title_word(0x80078d78u),title_word(0x80078d88u));
    if(state==14)return scripted_render(title_word(0x8007566cu));
    return native_scene_native(state) ||
           (state==12 && balloon_live(state,0,title_word(0x800777e8u)));
}
/* Attract playback runs the normal level update and draw plus a demo
 * overlay. Keep recording, debug trials and transitions separate. */
static int fast_scene_live(unsigned state,unsigned demo){
    return demo==1 ? state==0 : !demo && ordinary_live(state);
}
static unsigned light_mode_live(unsigned running,unsigned state,unsigned demo){
    if(!running)return 0;
    if(debug_live.active)return trial_live==LEAN_live || latest_live()->geo!=0;
    return fast_scene_live(state,demo) && !(debug_live.hud&1) && !debug_live.mask;
}
static void stop_live(unsigned status){
    latest_live()->status=status;
    reset_geo_live();
    trial_live=debug_live.active=debug_live.step=0;
    settings_live();
}
static void arm_pass_live(unsigned mode,unsigned geo){
    reset_geo_live();
    debug_live.waiting=0;
    if(geo)mode=configs_live[geo-1].mode;
    ++debug_live.runs;
    *latest_live()=(Bench_live){.geo=geo,.mask=debug_live.mask,.hud=debug_live.hud,.mode=mode,.step=debug_live.step};
    debug_live.active=1;debug_live.warm=geo?(debug_live.step<=1?SETTLE_live:10):(debug_live.level?2:1);
    trial_live=debug_live.open=0;
    settings_live();
}
static void arm_live(unsigned mode){arm_pass_live(mode,0);}
static void stage_live(unsigned choice){
    if(debug_live.active){
        if(choice==STOP_live)stop_live(2);
        return;
    }
    if(choice>=STOP_live)return;
    debug_live.mask=debug_live.hud=0;
    debug_live.locked=debug_live.retries=0;
    debug_live.step=choice==AUTO_live;
    debug_live.level=title_word(0x8007596cu)&65535;
    if(debug_live.page==2)arm_pass_live(0,debug_live.step?1:choice+1);
    else arm_live(debug_live.step?sequence_live[0]:choice);
}
/* Only the selected emitter may return early, and only in ordinary
 * gameplay on the level that armed the trial. */
int omit_live(unsigned mode){
    if(!debug_live.active || trial_live!=mode || mode<WORLD_live || mode>SKY_live ||
       !title_pad.active || title_word(0x800757d8u) || title_word(0x80075714u) ||
       (title_word(0x8007596cu)&65535)!=debug_live.level)return 0;
    ++cost_live.omitted;
    return 1;
}
static void measure_live(const TitleRow *r){
    debug_live.light_frames+=light_live;
    unsigned calls[3],shades[3];
    for(unsigned j=0;j<3;j++){shades[j]=shade_calls_live[j];shade_calls_live[j]=0;}
    for(unsigned j=0;j<3;j++){calls[j]=geo_calls_live[j];geo_calls_live[j]=0;}
    TrialCost_live cost=cost_live;
    cost_live=(TrialCost_live){0};
    unsigned world=transfers_live[0],actor=transfers_live[1];
    transfers_live[0]=transfers_live[1]=0;
    if(!debug_live.active)observe_live(r,&cost);
    clear_stages_live();
    if(!debug_live.active){
        native_live=(fast_scene_live(r->game_state,r->demo_mode) && native_level_native(r->game_state,r->level))?7:0;
        loops_live=native_live?3:0;
        trial_live=native_live && !debug_live.mask?BULK_live:BASE_live;
        return;
    }
    Bench_live *b=latest_live();
    if(r->game_state || r->demo_mode){
        reset_geo_live();trial_live=0;debug_live.warm=b->geo?SETTLE_live:(debug_live.level?2:1);
        if(r->demo_mode || r->game_state!=2)stop_live(2);
        return;
    }
    if((debug_live.level && r->level!=debug_live.level) || (b->n && b->level!=r->level)){
        stop_live(2);return;
    }
    if(b->geo){
        /* Avoid an endless amber bar on a moving platform or held pad. */
        if(debug_live.warm && ++debug_live.waiting>900){stop_live(3);return;}
        unsigned pos[3]={title_word(0x80078a58u),title_word(0x80078a5cu),r->spyro_z};
        int moving=r->xbox_buttons || r->spyro_state ||
            (debug_live.locked && memcmp(debug_live.anchor,pos,sizeof pos));
        if(moving){
            if(debug_live.step>1 || b->n){
                unsigned retry=debug_live.step && !debug_live.retries;
                stop_live(3);
                if(retry){
                    debug_live.retries=1;
                    debug_live.step=1;
                    arm_pass_live(0,1);
                }
            }else debug_live.warm=SETTLE_live;
            debug_live.locked=0;
            return;
        }
        if(!debug_live.locked){
            memcpy(debug_live.anchor,pos,sizeof pos);
            debug_live.locked=1;
        }
        b->x=pos[0];b->y=pos[1];b->z=pos[2];
    }
    if(debug_live.warm){
        if(b->geo){
            native_live=configs_live[b->geo-1].mask;
            loops_live=configs_live[b->geo-1].paths;
        }
        trial_live=b->mode;
        --debug_live.warm;
        return;
    }
    if(!b->n){b->first=title_count;b->level=r->level;b->shortest=r->ms;}
    for(unsigned j=0;j<3;j++)b->calls[j]+=calls[j];
    for(unsigned j=0;j<3;j++)b->shades[j]+=shades[j];
    b->records+=cost.records;
    b->world_regs+=world;b->actor_regs+=actor;
    b->last=title_count;
    b->ms+=r->ms;b->packets+=r->packets;b->hidden+=suppressed_live;
    b->worker+=r->worker;b->atlas+=r->atlas;
    b->light+=light_live;
    b->materials+=cost.materials;b->pairs+=cost.pairs;
    b->decode+=r->decode;b->submit+=r->submit;
    b->mix+=cost.mix;b->cd+=cost.cd;b->blocks+=cost.blocks;b->muted+=cost.muted;
    b->bulk+=cost.bulk;b->words+=cost.words;b->omitted+=cost.omitted;
    if(r->ms>b->longest)b->longest=r->ms;
    if(r->ms<b->shortest)b->shortest=r->ms;
    if(++b->n==(b->geo?QUICK_live:BENCH_live)){
        b->status=1;
        if(b->geo && debug_live.step && debug_live.step<sizeof quick_order_live/sizeof *quick_order_live){
            unsigned next=quick_order_live[debug_live.step++];
            arm_pass_live(0,next);
        }else if(!b->geo && debug_live.step && debug_live.step<sizeof sequence_live/sizeof *sequence_live){
            unsigned mode=sequence_live[debug_live.step++];
            arm_live(mode);
        }else stop_live(1);
    }
}
