"""Install free flight in the shared checked guest translation only."""
def install(src):
    def once(s, old, new):
        assert s.count(old)==1,old
        return s.replace(old,new)
    def patch(s,name,fn):
        a=s.index('void w2c_spyro_'+name+'(w2c_spyro* instance) {')
        b=s.index('\n}',a)
        return s[:a]+fn(s[a:b])+s[b:]

    # Keep the existing eight IDs and confirmation prompts. The fifth
    # row is centred and remembers which column the player came from.
    src=once(src,'static unsigned enabled_live;', '''static unsigned enabled_live;
enum { FREE239=8, FLY_ROW239=8 };
static unsigned column239;''')
    src=once(src,'cheat_row216=confirm216=yes216=applied216=0;', 'column239=cheat_row216=confirm216=yes216=applied216=0;')
    src=once(src,'''        else if(edge&(PAD_UP|PAD_DOWN))
            cheat_row216=(cheat_row216&4u)|((cheat_row216+(edge&PAD_UP?3:1))&3u);
        else cheat_row216^=4u;''','''        else if(edge&(PAD_UP|PAD_DOWN)){
            unsigned row=cheat_row216==FLY_ROW239?4:cheat_row216&3;
            row=(row+((edge&PAD_UP)?4:1))%5;
            cheat_row216=row==4?FLY_ROW239:column239+row;
        }else if(cheat_row216!=FLY_ROW239){
            column239^=4;
            cheat_row216^=4;
        }''')
    src=once(src,'        if(cheat_row216>=4 && cheat_row216<7)', '''        if(cheat_row216==FLY_ROW239){
            enabled_live^=FREE239;
        }else if(cheat_row216>=4 && cheat_row216<7)''')
    src=once(src,'        for(unsigned i=0;i<4;i++){\n            label216(instance,frame,choices216[i]', '''        label216(instance,frame,(enabled_live&FREE239)?"FREE FLIGHT ON":"FREE FLIGHT OFF",
                 256,166,cheat_row216==FLY_ROW239);
        for(unsigned i=0;i<4;i++){
            label216(instance,frame,choices216[i]''')
    assert src.count('110+18*i')==2
    src=src.replace('110+18*i','106+15*i')
    src=once(src,'static void prepare_flame216(','''static int flying239(w2c_spyro *instance){
    return active_cheat216(instance,FREE239) && !WORD216(g_nGamestate) &&
           !WORD216(g_nFlightLevelActive) && !WORD216(g_nPortalTransitionActive);
}
static void mode239(w2c_spyro *instance,unsigned mode){
    WRITE216(i32_store_default32,GOT216(g_nSpyroFlightMode),mode);
}
static void prepare_flame216(''')
    def tick(s):
        s=once(s,'  FUNC_PROLOGUE;', '''  FUNC_PROLOGUE;
  unsigned borrowed239=flying239(instance) &&
      !i32_load_default32(instance->w2c_env_memory->data,instance->w2c_env_memory->size,
          instance->w2c_env_memory,*instance->w2c_GOT0x2Emem_g_nSpyroFlightMode);
  if(borrowed239)mode239(instance,1);''')
        assert 'return;' not in s
        return once(s,'  FUNC_EPILOGUE;', '  if(borrowed239)mode239(instance,0);\n  FUNC_EPILOGUE;')
    def behavior(s):
        # Keep regular glide animations. The same movement integrator
        # supplies powered flight whenever the flight mode flag is set.
        call='  var_i0 = 15u;\n  w2c_spyro_ChangeSpyroState(instance, var_i0);'
        assert s.count(call)==6
        # Skip the four local height caps only. Preserve landing, wall,
        # hazard, portal, dive and charge transitions.
        check='  var_i1 = 513u;\n  var_i0 = (u32)((s32)var_i0 < (s32)var_i1);'
        assert s.count(check)==4
        return s.replace(check,check.replace('= (u32)', '= flying239(instance) || (u32)'))
    # Keep cruise speed and upward steering above the original reference.
    # Only adjust the local height difference in the three flight branches.
    # Never change ground probes, respawn data or the actual floor height.
    import re
    a=src.index('void w2c_spyro_IntegrateSpyroMotionForSubstep(w2c_spyro* instance,')
    b=src.index('\n}',a)
    flight,n=re.subn(r'(  var_i0 = [^;]+g_nSpyroFloorReferenceZ\);\n  var_i0 = [^;]+;\n  var_i1 = var_p0;\n  var_i0 -= var_i1;)(?=\n  var_\w+ = var_i0;\n  var_i1 = 4294967295u;\n.*\n.*\n  var_i0 = 4160u;)',r'\1\n  if((s32)var_i0<0 && flying239(instance))var_i0=0;',src[a:b])
    assert n==3,n
    # The steering limit also depends on altitude. Use the native
    # maximum angle (0x320), so pulling back clears nearby walls.
    limit='  var_i0 = var_l5;\n  var_i1 = 306u;\n  var_i0 += var_i1;\n  var_i1 = 2u;'
    flight=once(flight,limit,limit.replace('var_i0 += var_i1;', 'var_i0 = flying239(instance)?3200u:var_i0+var_i1;'))
    src=src[:a]+flight+src[b:]
    src=patch(src,'TickSpyroGameplayFrame',tick)
    src=patch(src,'UpdateSpyroStateBehavior',behavior)
    def camera(s):
        i=s.index('g_nSpyroFlightMode);')
        j=s.index('  var_i0 = !(var_i0);',i)
        assert j-i<200
        return 'static int flying239(w2c_spyro *);\n'+s[:j]+'  var_i0 |= flying239(instance);\n'+s[j:]
    return patch(src,'UpdateCameraSpringForMode',camera)
