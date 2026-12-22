import re
# The actor delta is written only by the previous level's actor loop.
# Credits use the camera's live frame step for both line countdowns.
# Specialize the translated timer so all checked loads, signed widths,
# clamping and result codes stay identical without touching any actor.
def credits_clock216(src):
    def body(name):
        return re.search(r'^(?:u32|void) w2c_spyro_'+name+r'\(w2c_spyro\* instance[^;\n]*\) \{.*?^}',src,re.M|re.S)[0]
    timer=body('TickCountdownByFrameDelta')
    update=body('Credits_Update')
    old='w2c_spyro_TickCountdownByFrameDelta'
    new='credits_countdown216'
    assert timer.count('g_nActorFrameDelta')==3 and update.count(old)==2
    assert re.findall(r'var_i1 = (\d+)u;\s+var_i0 \+= var_i1;\s+var_i1 = 2u;\s+var_i0 = '+old,update)==['6','8']
    local=timer.replace(old,new).replace('g_nActorFrameDelta','g_nFrameStep')
    return src.replace(update,'static '+local+'\n'+update.replace(old,new))
