#pragma once
#include <stdint.h>
/* UI thread only. The guest's two-byte command is sampled at a confirmed
 * cooperative park. SDL uses the low-frequency (large) motor first. */
typedef struct {
    unsigned samples,active,starts,accepted,errors,missing,peak;
} MotorLog_view;
typedef struct {
    MotorLog_view log[4]; /* ordinary game, movement, combat, rescue */
    unsigned command,requested,last,phase,failed;
} Motor_view;
static Motor_view motor_view;
static SDL_GameController *motor_pad_view;

static void output_view(SDL_GameController *pad,unsigned command,unsigned phase,unsigned now){
    Motor_view *m=&motor_view;
    MotorLog_view *row=&m->log[phase];
    if(command){
        ++row->active;
        if(!m->requested || phase!=m->phase)++row->starts;
        if((command>>8)>row->peak)row->peak=command>>8;
    }
    m->requested=command;
    m->phase=phase;
    if(!pad){
        if(command)++row->missing;
        m->command=m->failed=0;
        return;
    }
    if(!m->failed && m->command==command && (!command || now-m->last<64u))return;
    /* Bound retries on unsupported controllers. A stop is always allowed. */
    if(command && m->failed && now-m->last<250u)return;
    unsigned low=(command>>8)*257u,high=(command&1u)?65535u:0u;
    m->last=now;
    if(SDL_GameControllerRumble(pad,low,high,command?128u:0u)<0){
        ++row->errors;
        m->failed=command || m->command;
        return;
    }
    if(command)++row->accepted;
    m->failed=0;
    m->command=command;
}
static void stop_view(void){
    SDL_GameController *pad=motor_pad_view;
    if(motor_view.command || motor_view.requested || motor_view.failed)
        output_view(pad && SDL_GameControllerGetAttached(pad)?pad:NULL,0,motor_view.phase,0);
}
static unsigned command_view(unsigned state,unsigned demo,unsigned enabled,unsigned command){
    if(demo || !enabled || (state!=0 && state!=8 && state!=2))return 0;
    /* Ignore unrelated actuator bytes and reject invalid small-motor codes. */
    return command&254u?0:command&65535u;
}
