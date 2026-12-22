#include "../precision_history.h"
#include "platform_trial.h"
/* UI changes settings only at the worker handoff. No guest writes. */
enum { D_live_COUNT=10, BENCH_live=300, LOG_live=16 };
typedef struct {
    unsigned records,geo,calls[3],shades[3],world_regs,actor_regs,x,y,z;
    unsigned first,last,level,mask,hud,n,ms,shortest,longest,packets,hidden,status;
    unsigned mode,step,blocks,muted,bulk,words,omitted,submit,materials,pairs,light;
    uint64_t worker,atlas,decode,mix,cd;
} Bench_live;
static struct {
    unsigned open,sel,prev,block,hud,active,runs,warm,mask;
    unsigned locked,anchor[3],retries,waiting;
    unsigned page,choice,step,level,light_frames;
    Bench_live log[LOG_live];
} debug_live;
unsigned dbg_layers_live;
static unsigned suppressed_live;
unsigned filter_live;
/* Keep source classifications through the shim's 64K-word OT buffer and
 * through capture. Only bounds-checked indices, no stored guest pointers. */
typedef struct {unsigned lo,hi,bit;} Span_live;
static struct {
    Span_live span[32];
    unsigned used,base,game;
    uint8_t ot[65536],hide[65536/8];
} tags_live;
unsigned dbg_cursor_live(void){
    unsigned state=title_word(0x800757d8u);
    // Match the live native world gate, excluding the balloon loading pause.
    return title_pad.active && !title_word(0x80075714u) &&
        (world_render(state) || (enabled_world && state-11u<=1u && resident_world()))
        ? title_word(0x800757b0u):0;
}
void dbg_mark_live(unsigned lo,unsigned bit){
    unsigned hi=dbg_cursor_live();
    if(hi<=lo || ((hi|lo)&3) || tags_live.used>=32)return;
    tags_live.span[tags_live.used++]=(Span_live){lo,hi,bit};
}
void dbg_copy_live(unsigned src,unsigned dst,unsigned pos,unsigned words){
    if(pos>65534 || words>65534-pos)return;
    if(!pos){
        tags_live.base=dst;
        tags_live.game=title_pad.active && !title_word(0x800757d8u) && !title_word(0x80075714u);
    }
    unsigned bit=0;
    for(unsigned j=tags_live.used;j;j--){
        Span_live s=tags_live.span[j-1];
        if(src>=s.lo && src<s.hi && (words+1)*4<=s.hi-src){bit=s.bit;break;}
    }
    if(words)memset(tags_live.ot+pos+2,bit,words);
}
void dbg_end_live(void){tags_live.used=tags_live.base=tags_live.game=0;}
void dbg_packet_live(unsigned i,unsigned addr){
    if(i>=65536)return;
    unsigned off=addr-tags_live.base;
    unsigned bit=tags_live.game && !(off&3) && off<65536*4?tags_live.ot[off/4]:0;
    uint8_t *p=&tags_live.hide[i>>3],mask=1u<<(i&7);
    if(tags_live.game && (bit&dbg_layers_live))*p|=mask;
    else *p&=~mask;
}
int dbg_skip_live(unsigned i,int textured,int blend){
    if(!filter_live || i>=65536)return 0;
    if((tags_live.hide[i>>3]>>(i&7))&1u ||
       ((dbg_layers_live&16) && textured) || ((dbg_layers_live&32) && blend)){
        ++suppressed_live;
        return 1;
    }
    return 0;
}
static Bench_live *latest_live(void){
    return &debug_live.log[(debug_live.runs-1)%LOG_live];
}
static unsigned rate_live(unsigned n,unsigned ms){
    return ms?(10000u*n+ms/2)/ms:0;
}
/* Only visibility filters need packet provenance. */
static void settings_live(void){
    dbg_layers_live=debug_live.mask;
    dbg_end_live();
}
#include "platform_play.inc"
#include "platform_suite.inc"
static void action_live(unsigned i){
    if(i==8){
        if(debug_live.active){stop_live(2);return;}
        debug_live.level=0;
        arm_live(BASE_live);
        return;
    }
    if(debug_live.active)stop_live(2);
    if(i<2)debug_live.hud^=1u<<i;
    else if(i<8)debug_live.mask^=1u<<(i-2);
    else debug_live.hud=debug_live.mask=0;
    settings_live();
}
/* Worker owns the native page. At a parked yield keep both stick shortcuts
 * out of it and dismiss on disconnect or departure from main pause. */
unsigned cheat_open_live;
static unsigned controls_live(unsigned buttons,int right,int connected){
    unsigned input=buttons|(right?PAD_R3:0),edge=input&~debug_live.prev;
    debug_live.prev=input;
    /* R3 belongs to level select when paused. Never feed an extra game input. */
    if(connected && (edge&PAD_R3) && !(buttons&(PAD_SELECT|PAD_START)) && !actions_enabled_live &&
       !picker_live.block && !debug_live.block && title_pad.active &&
       !title_word(0x800757d8u) && !title_word(0x80075714u))enabled_motion^=1;
    if(!diagnostics_session)return buttons;
    if(!connected || !pause_live())debug_live.open=cheat_open_live=0;
    else if(cheat_open_live){
        picker_live.previous=input;
        return buttons&~PAD_SELECT;
    }
    else if(!debug_live.open && !debug_live.block && !picker_live.open && !picker_live.pending &&
            !picker_live.block && (edge&PAD_SELECT) && !right){
        debug_live.open=debug_live.block=1;
    }else if(debug_live.open){
        if(edge&(PAD_CIRCLE|PAD_SELECT|PAD_START))debug_live.open=0;
        else if(edge&(PAD_LEFT|PAD_RIGHT)){
            debug_live.page=(debug_live.page+((edge&PAD_LEFT)?2:1))%3;
            if(debug_live.page)debug_live.choice=debug_live.active?STOP_live:AUTO_live;
        }else if(debug_live.page){
            if(edge&PAD_UP)debug_live.choice=(debug_live.choice+STOP_live)%(STOP_live+1);
            else if(edge&PAD_DOWN)debug_live.choice=(debug_live.choice+1)%(STOP_live+1);
            else if(edge&PAD_CROSS)stage_live(debug_live.choice);
        }else if(edge&PAD_UP)debug_live.sel=(debug_live.sel+D_live_COUNT-1)%D_live_COUNT;
        else if(edge&PAD_DOWN)debug_live.sel=(debug_live.sel+1)%D_live_COUNT;
        else if(edge&PAD_CROSS)action_live(debug_live.sel);
    }
    if(debug_live.block){
        if(!input && !debug_live.open)debug_live.block=0;
        pick_live(0,0,connected);
        return 0;
    }
    return pick_live(buttons,right,connected);
}
static unsigned bench_saved_audio;
static void bench_save_live(void){
    if(!debug_live.runs)return;
    FILE *f=fopen("E:\\OpenSpyro_BENCH.csv","wb");
    if(!f)return;
    fprintf(f,"run,status,level,first,last,hidden_mask,hud,frames,wall_ms,min_fps_x10,avg_fps_x10,max_fps_x10,packets,hidden_draws,worker_ms,atlas_ms,test,pass,omitted_calls,bulk_packets,bulk_words,mix_blocks,silent_blocks,mix_us,cd_us,decode_ms,submit_ms,material_switches,paired_draws,light_frames,native_rtps,native_rtpt,native_nclip,world_regs,actor_regs,spyro_x,spyro_y,spyro_z,dpcs,intpl,avsz3,native_records\n");
    unsigned start=debug_live.runs>LOG_live?debug_live.runs-LOG_live:0;
    for(unsigned j=start;j<debug_live.runs;j++){
        Bench_live *b=&debug_live.log[j%LOG_live];
        fprintf(f,"%u,%s,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%s,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u\n",
            j+1,b->status==1?"complete":b->status==3?"moved":b->status?"cancelled":"partial",b->level,b->first,b->last,
            b->mask,b->hud,b->n,b->ms,rate_live(1,b->longest),rate_live(b->n,b->ms),
            rate_live(1,b->shortest),b->packets,b->hidden,(unsigned)b->worker,(unsigned)(b->atlas/733000),b->geo?configs_live[b->geo-1].label:labels_live[b->mode],
            b->step,b->omitted,b->bulk,b->words,b->blocks,b->muted,(unsigned)(b->mix/733),
            (unsigned)(b->cd/733),(unsigned)(b->decode/733000),b->submit,b->materials,b->pairs,b->light,b->calls[0],b->calls[1],b->calls[2],b->world_regs,b->actor_regs,b->x,b->y,b->z,b->shades[0],b->shades[1],b->shades[2],b->records);
    }
    int ok=!ferror(f);
    bench_saved_audio=fclose(f)==0 && ok;
}
