from pathlib import Path

def inject(code):
    # Use the original latch, calibration, substep and button-edge handling.
    i=code.index('void w2c_spyro_PollPadAndDistributeInput(w2c_spyro* instance) {')
    j=code.index('  var_i0 = (*instance->w2c_GOT0x2Emem_g_abPadRawReport);',i)
    assert 'i32_load8_u' in code[j:j+180] and 'FUNC_EPILOGUE;' not in code[i:j]
    if 'xbox_memory_guest_checked(' in code:
        return code[:j]+'''  extern void xboxPoll_replay(void);
  xboxPoll_replay();
'''+code[j:]
    return code[:j]+'''  extern void poll_replay(unsigned char *,unsigned);
  poll_replay(wasm_rt_local_memory_base+(*instance->w2c_GOT0x2Emem_g_abPadRawReport),
          wasm_rt_local_memory_base[(*instance->w2c_GOT0x2Emem_g_nPadLatchOpen)]);
'''+code[j:]

if __name__=='__main__':
    src=Path('host-build/combat_worker.c')
    Path('host-build/input_worker.c').write_text(inject(src.read_text()))
