"""Bind the digital pad's unused Options row to the port's aspect setting."""
import re
from pathlib import Path


def options216(src):
    def routine(name):
        a=src.index('\nvoid w2c_spyro_PauseMenu_'+name+'(')
        return src[a:src.index('\n}',a)+2]
    draw=routine('Draw')
    update=routine('Update')
    def change(text, old, new):
        assert text.count(old)==1, old
        return text.replace(old,new)

    # Xbox presents a digital ID 0x41. Keep both normal cursor directions,
    # wrap, menu sounds, Back, camera and Done. Never impersonate a DualShock
    # or touch the rumble option in guest RAM.
    dual='  var_i0 = (*instance->w2c_GOT0x2Emem_g_nPadIsDualshockFlag);'
    assert update.count(dual)==3
    a=update.index(dual)
    b=update.index('  var_B13:;',a)
    patched=update[:a]+'  goto var_B11;\n'+update[b:]
    a=patched.index(dual)
    b=patched.index('  var_B12:;',a)
    patched=patched[:a]+'  goto var_B11;\n'+patched[b:]
    a=patched.index(dual)
    b=patched.index('  var_i0 = var_l1;\n  var_i1 = 41024u;',a)
    c=patched.index('  var_i0 = (*instance->w2c_GOT0x2Emem_g_nOptionVibrationEnabled);',b)
    d=patched.index('  var_B17:;',c)
    assert 'w2c_spyro_PlaySoundEffect' in patched[b:c] and 'var_B28:;' in patched[c:d]
    patched=patched[:a]+patched[b:c]+'''  extern void toggle_wide_live(void);
  toggle_wide_live();
  goto var_B1;
'''+patched[d:]
    # Confirmed Exit Game reloads the title sample bank immediately.
    # Do not key on a new level voice after stopping every channel.
    # Keep the mixer tick, cancel/selection sounds and load sequence.
    stop='  w2c_spyro_StopAllSoundExceptMask(instance, var_i0);\n'
    sync='  wasm_rt_local_memory_size = (instance->w2c_env_memory)->size;\n'
    tick='  w2c_spyro_TickSpuPerFrame(instance);'
    assert patched.count(stop)==patched.count(tick)==1
    a=patched.index(stop+sync)+len(stop+sync)
    b=patched.index(tick,a)
    late=patched[a:b]
    assert late.startswith('  var_i0 = (*instance->w2c_GOT0x2Emem_g_pLevelSampleBankHeader);')
    assert late.count('w2c_spyro_')==1 and ' + 45u);' in late
    assert late.endswith('  var_i0 = w2c_spyro_PlaySoundEffect(instance, var_i0, var_i1, var_i2, var_i3);\n'+sync)
    assert 'w2c_spyro_BeginStoryIntro(' in patched[b:]
    patched=patched[:a]+patched[b:]
    print('PASS confirmed Exit Game leaves level voices stopped through title bank swap')
    # Keep the original Done handler at the new last row.
    patched=change(patched,"var_i1 = 5u;\n  var_i0 = (u32)((s32)var_i0 > (s32)var_i1);\n  if (var_i0) {goto var_B12;}",
                           "var_i1 = 7u;\n  var_i0 = (u32)((s32)var_i0 > (s32)var_i1);\n  if (var_i0) {goto var_B12;}")
    patched=change(patched,"var_i0 = 5u;\n  var_l1 = var_i0;\n  goto var_B12;","var_i0 = 7u;\n  var_l1 = var_i0;\n  goto var_B12;")
    patched=change(patched,"    case 5: goto var_B16;", """    case 5:
      if(var_l1 & (PAD_CROSS|PAD_RIGHT|PAD_LEFT)){
        extern void change_detail_live(unsigned);
        change_detail_live(var_l1 & PAD_LEFT);
        sound216(instance,0x2c);
      }
      goto var_B1;
    case 6:
      if(var_l1 & (PAD_CROSS|PAD_RIGHT|PAD_LEFT)){
        u32 addr=*instance->w2c_GOT0x2Emem_g_nOptionVibrationEnabled;
        u32 on=!i32_load_default32(wasm_rt_local_memory_base,wasm_rt_local_memory_size,instance->w2c_env_memory,(u64)addr);
        i32_store_default32(wasm_rt_local_memory_base,wasm_rt_local_memory_size,instance->w2c_env_memory,(u64)addr,on);
        if(on){
          u32 timer=*instance->w2c_GOT0x2Emem_g_nVibrationLevel;
          if(i32_load_default32(wasm_rt_local_memory_base,wasm_rt_local_memory_size,instance->w2c_env_memory,(u64)timer)<10)
            i32_store_default32(wasm_rt_local_memory_base,wasm_rt_local_memory_size,instance->w2c_env_memory,(u64)timer,10);
        }
        sound216(instance,0x2c);
      }
      goto var_B1;
    case 7: goto var_B16;""")
    # Insert after the five-frame transition, before the normal page handlers.
    press='  var_l1 = var_i0;\n  var_i1 = 256u;'
    patched=change(patched,press,'  if(cheats_update216(instance,var_i0))goto var_B1;\n'+press)
    matcher=src.split('\nvoid w2c_spyro_CheckCheatCodeMatch(',1)[1].split('\n}',1)[0]
    # BeginCreditsSequence stops level voices and flushes key-off. Starting
    # the reward chime after that lets it read the next page's music from
    # the same SPU RAM at the old pitch. Drop just that call and its bank
    # lookup before deriving the pause shortcut from the inventory handler.
    start='    w2c_spyro_BeginCreditsSequence(instance, var_i0);\n    wasm_rt_local_memory_size = (instance->w2c_env_memory)->size;\n'
    bank='    var_i0 = (*instance->w2c_GOT0x2Emem_g_pLevelSampleBankHeader);'
    assert matcher.count(start)==1
    a=matcher.index(start)+len(start)
    b=matcher.index('    goto var_B10;',a)
    reward=matcher[a:b]
    assert reward.startswith(bank) and reward.count('w2c_spyro_PlaySoundEffect(')==1
    assert matcher.count(reward)==2 and matcher.index(reward)<matcher.index('    var_B12:;')<a
    quiet=matcher[:a]+matcher[b:]
    src=change(src,matcher,quiet)
    matcher=quiet
    print('PASS credits entry leaves level voices stopped, Open Worlds reward retained')
    a=matcher.index('    var_i0 = var_l6;\n    var_i1 = 4294967294u;')
    switch=matcher[a:matcher.index('    var_B10:;',a)]+ '    var_B10:;'
    assert all(s in switch for s in ('g_nExtraLives','g_abLevelVisitedFlag','BeginCreditsSequence','g_abWorldBalloonistState'))
    helper=change(Path('native_cheats.inc').read_text(),'    /* EFFECT_SWITCH */',switch)
    src=change(src,update,patched)

    def load(name):
        return (r'  (var_i[02]) = \(\*instance->w2c_GOT0x2Emem_'+name+
            r'\);\n  \1 = i32_load_default32\(wasm_rt_local_memory_base, wasm_rt_local_memory_size, instance->w2c_env_memory, \(u64\)\(\1\)\);')
    body,n=re.subn(load('g_nPadIsDualshockFlag'),r'  \1 = 1u;',draw)
    assert n==3
    body,n=re.subn(load('g_nOptionVibrationEnabled'),'  extern unsigned requested_live;\n  var_i0 = requested_live;',body)
    assert n==1
    # Give the translated draw its own aligned 16-byte extension. Use checked
    # wasm stores and the original BuildTextSprites call for all ten glyphs.
    for op in ('-','+'):
        pattern='  var_i1 = 208u;\n  var_i0 '+op+'= var_i1;'
        body=change(body,pattern,pattern.replace('208u','224u'))
    body=change(body,'670014898339ull','670014898323ull') # x 163 -> 147
    label='  var_i0 = (*instance->w2c_GOT0x2Emem_g_szVibration);'
    a=body.index(label)
    b=body.index('  var_B13:;',a)
    body=body[:a]+change(body[a:b],'  var_i0 = 9u;', '  var_i0 = 10u;')+body[b:]
    code=[]
    for i in range(0,12,4):
        w=int.from_bytes(b'WIDESCREEN\0\0'[i:i+4],'little')
        code.append(f'  i32_store_default32(wasm_rt_local_memory_base, wasm_rt_local_memory_size, instance->w2c_env_memory, (u64)var_l0 + {208+i}u, {w}u);')
    body=change(body,label,'\n'.join(code)+'\n  var_i0 = var_l0 + 208u;')
    # Keep the box, backdrop, HUD and normal end-of-frame submission.
    heading='  var_B8:;\n  var_i0 = var_l0;\n  var_i1 = 3072u;'
    # The pause panel has its own geometry and four radial border lines.
    # Expand both for the two columns only, keeping prompts and Options intact.
    left=body.index('  var_i0 = 176u;\n  var_l1 = var_i0;\n  var_i0 = 372u;')
    right=body.index(heading,left)
    panel=body[left:right]
    for before,after in ((140,32),(372,480)):
        token=f' = {before}u;'
        assert panel.count(token)==5
        panel=panel.replace(token,f' = (cheat_open_live && !confirm216 && !applied216)?{after}u:{before}u;')
    body=body[:left]+panel+body[right:]
    body=change(body,heading,heading.replace('  var_B8:;','''  var_B8:;
  if(cheat_open_live){
    cheats_draw216(instance,var_l0);
    goto var_B3;
  }'''))
    # Draw before native row setup, which reinitializes the scratch glyphs.
    body=change(body,"  var_B11:;", """  var_B11:;
  {
    extern unsigned detail_choice_live;
    static const char *const modes[]={"ORIGINAL","ENHANCED","HIGH","MAXIMUM","ADAPTIVE"};
    int selected=i32_load_default32(wasm_rt_local_memory_base,wasm_rt_local_memory_size,instance->w2c_env_memory,(u64)*instance->w2c_GOT0x2Emem_g_nPauseMenuCursor);
    label216(instance,var_l0,"WORLD DETAIL",198,185,selected==5);
    label216(instance,var_l0,modes[detail_choice_live<5?detail_choice_live:0],352,185,selected==5);
    unsigned rumble=i32_load_default32(wasm_rt_local_memory_base,wasm_rt_local_memory_size,instance->w2c_env_memory,(u64)*instance->w2c_GOT0x2Emem_g_nOptionVibrationEnabled);
    label216(instance,var_l0,"RUMBLE",198,198,selected==6);
    label216(instance,var_l0,rumble?"ON":"OFF",352,198,selected==6);
  }""")
    body=change(body,'  var_i0 = 198u;', '  var_i0 = 222u;')
    body=change(body,'  var_i4 = 182u;', '  var_i4 = 206u;')
    body=change(body,'  var_i2 = 172u;\n  var_i1 |= var_i2;', '  var_i2 = 195u;\n  var_i1 += var_i2;')
    body=change(body,'  var_i3 = 5u;\n  var_i2 = var_i2 == var_i3;', '  var_i3 = 7u;\n  var_i2 = var_i2 == var_i3;')
    src=change(src,draw,"\n"+helper+body)
    # Use the existing non-depletion tests independently. Preserve the
    # checked flag read, including any native reason for skipping damage.
    flag='var_i0 = (*instance->w2c_GOT0x2Emem_g_bDebugNoDepletion);\n  var_i0 = i32_load_default32(wasm_rt_local_memory_base, wasm_rt_local_memory_size, instance->w2c_env_memory, (u64)(var_i0));'
    flight_flag=flag.replace('\n  ','\n    ')
    assert src.count(flag)==src.count(flight_flag)==5
    def patch_routine(src,name,hook):
        start=src.index(' w2c_spyro_'+name+'(w2c_spyro* instance')
        end=src.index('\n}',start)
        return src[:start]+hook(src[start:end])+src[end:]
    src=patch_routine(src,'TickSpyroAttackEffects',
        lambda body: change(body,'  FUNC_PROLOGUE;', '  FUNC_PROLOGUE;\n  renew_flame216(instance);'))
    def protect(body):
        assert body.count(flag) in (2,3)
        return body.replace(flag,flag+'\n  var_i0 |= active_cheat216(instance,GUARD216);')
    for name in ('DispatchSpyroChargeStateChanges','ApplySpyroTriggerEvents'):
        src=patch_routine(src,name,protect)
    for level in (5,11,17,23,29):
        src=patch_routine(src,f'Level{level}_UpdateActors',
            lambda body: change(body,flight_flag,flight_flag+'\n    var_i0 |= active_cheat216(instance,TIME_LOCK216);'))
    # Scripted resets in UpdateSpyroStateBehavior already award a life just
    # before spending it. Only the four gameplay deaths need protection.
    call='w2c_spyro_TriggerRespawnOrGameOver(instance);'
    assert src.count(call)==6
    def deaths(body):
        assert body.count(call)==4
        return body.replace(call,'respawn216(instance);')
    src=patch_routine(src,'TickSpyroGameplayFrame',deaths)
    start=src.index('\nvoid w2c_spyro_TriggerRespawnOrGameOver(')
    end=src.index('\n}',start)+2
    original=src[start:end]
    mark='  var_i0 = (*instance->w2c_GOT0x2Emem_g_nRespawnOrGameOverMode);'
    assert original.count(mark)==1 and 'var_B0:;\n'+mark in original
    # The protected branch still runs the translated respawn mode and
    # frame resets even with no spare lives. No temporary save edits.
    protected=original[:original.index('  var_i0 = (*instance->w2c_GOT0x2Emem_g_nExtraLives);')]
    protected=protected.replace('void w2c_spyro_TriggerRespawnOrGameOver','static void respawn216').replace('var_i0, var_i1, var_i2;', 'var_i0, var_i1;')
    protected+='  var_l0 = 4u;\n'+original[original.index(mark):]
    protected=protected.replace('  FUNC_PROLOGUE;', '  if(!active_cheat216(instance,LIFE216)){w2c_spyro_TriggerRespawnOrGameOver(instance);return;}\n  FUNC_PROLOGUE;')
    src=src[:end]+protected+src[end:]
    Path('host-build/native_respawn.inc').write_text(original+protected)
    # Install both sides of a mode change together before a complete draw.
    # Delay changes while the pause snapshot is still being displayed.
    marker='    w2c_spyro_GamestateDraw(instance);'
    src=change(src,marker,'''    {
      extern unsigned requested_live, active_wide_live;
      if(requested_live!=active_wide_live &&
         i32_load_default32(wasm_rt_local_memory_base, wasm_rt_local_memory_size,
                             instance->w2c_env_memory, (u64)*instance->w2c_GOT0x2Emem_g_nGamestate)!=2u){
        unsigned pad=requested_live?86u:0u;
        w2c_spyro_native_set_view_0(instance,0u-pad,512u+pad,0u);
        w2c_spyro_native_set_hud_0(instance,requested_live);
        active_wide_live=requested_live;
      }
    }
'''+marker)
    Path('host-build/native_menu.inc').write_text(helper+patched+'\n'+body+'\n')
    print('PASS digital Options row, checked label, native view and culling handoff')
    return src


def pause_luma216(src):
    a=src.index('\nvoid w2c_spyro_ConvertRGB15ToLuma8(')
    b=src.index('\n}',a)+2
    ref=src[a:b]
    anchor='    var_L1:'
    assert ref.count(anchor)==1 and ref.count('i32_store8_default32')==2
    # Finish the last pair with the existing wasm2c loop. It reads one more
    # word and publishes all final register values through ha_leave.
    patch=ref.replace(anchor,'''    if(var_p1==0x7000u && !(var_p0&3u) && var_p0<=UINT32_MAX-0xe004u &&
       xbox_memory_guest_valid(var_p0,0xe004u)){
      uint8_t *strip=xbox_memory_guest_checked(var_p0,0xe004u);
      for(u32 i=0;i<0x6ffeu;i+=2){
        u32 p;
        memcpy(&p,strip+2*i,4);
        /* Both 16-bit lanes fit the 4R + 3G + B numerator without a carry. */
        u32 green=(p>>5)&0x001f001fu;
        u32 luma=((p&0x001f001fu)*4u+green*3u+((p>>10)&0x001f001fu))>>3;
        strip[i]=luma&31u;
        strip[i+1]=(luma>>16)&31u;
      }
      var_l28+=0x6ffeu;
      var_l29+=0xdffcu;
      memcpy(&var_l27,strip+0xdffcu,4);
    }
'''+anchor)
    Path('host-build/native_luma.inc').write_text(ref.replace('w2c_spyro_ConvertRGB15ToLuma8','original_luma')+patch)
    return src[:a]+patch+src[b:]
