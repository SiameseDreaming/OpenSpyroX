"""Keep the original timers, priority and two-byte motor command for digital input."""
def enable225(src):
    begin=src.index('void w2c_spyro_PollPadAndDistributeInput(w2c_spyro* instance) {')
    end=src.index('\n}',begin)
    poll=src[begin:end]
    gate='  goto var_B10;\n  var_B11:;'
    assert poll.count(gate)==1 and 'g_nPadIsDualshockFlag' in poll[:poll.index(gate)]
    assert poll.count('  var_B9:;')==1 and poll.count('g_abPadActCommand')==6
    # Keep pad detection and both branches intact. Only bypass the digital
    # pad's forced reset. Action tests use an override without writing a save.
    poll=poll.replace(gate,'''  {
    extern unsigned actions_enabled_live,drive_live;
    if(actions_enabled_live ? drive_live!=0 :
       i32_load_default32(wasm_rt_local_memory_base, wasm_rt_local_memory_size, instance->w2c_env_memory,
           (u64)*instance->w2c_GOT0x2Emem_g_nOptionVibrationEnabled)!=0)goto var_B9;
  }
'''+gate)
    return src[:begin]+poll+src[end:]
