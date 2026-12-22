"""Identify each projected actor at its actual 56-byte draw-list entry."""
import re

def objects227(src,native=False):
    for producer,local,names in (
        (2,10,('w2c_spyro_ha_EmitActorDrawList','x216_actors')),
        (3,46,('w2c_spyro_ha_EmitSecondaryActorPrimitives','x216_EmitSecondaryActorPrimitives'))):
        for name in names[:1 if native else 2]:
            start=src.index('void '+name+'(w2c_spyro* instance')
            end=src.index('\n}',start)
            body=src[start:end]
            # First read of the actor's projected Z, after sentinel rejection.
            pattern=rf'var_i0 = var_l{local};\s+var_i1 = 24u;\s+var_i0 \+= var_i1;'
            assert len(re.findall(pattern,body))==1,name
            hook=f'{{extern void draw_actor_pacing(unsigned,unsigned);draw_actor_pacing({producer},var_l{local});}}'
            body=re.sub(pattern,lambda m:hook+' '+m[0],body)
            src=src[:start]+body+src[end:]
    for name in (['w2c_spyro_ha_RasterizeSpritePrimQueue'] if native else
                 ['w2c_spyro_ha_RasterizeSpritePrimQueue','x216_ha_RasterizeSpritePrimQueue']):
        a=src.index('void '+name+'(w2c_spyro* instance')
        b=src.index('\n}',a)
        body=src[a:b]
        # Queue entry and packed point array stay live across this RTPS loop.
        start=body.index('var_L16:')
        site=body.index('var_i0 = 1572865u;',start)
        assert 'var_L18:' in body[start:site]
        i=body.index('var_l25 = var_i0;',body.index('var_i0 = 14u;',site))+len('var_l25 = var_i0;')
        body=body[:i]+' glyph_point_pacing(var_l25);'+body[i:]
        body=body[:start]+'glyph_pacing(var_l4,var_l6); '+body[start:]
        src=src[:a]+body+src[b:]
    call='w2c_spyro_ha_RasterizeSpritePrimQueue(instance, var_i0, var_i1);'
    assert src.count(call)==1
    src=src.replace(call,'{extern void sprite_pass_pacing(int);sprite_pass_pacing(1); '+call+' sprite_pass_pacing(0);}')
    # Emit is a fixed 32-byte pool. The translated loop advances l2
    # (record + 16) even on rejected particles. l4 is the OT write head.
    a=src.index('void w2c_spyro_ha_RasterizeEmitList(w2c_spyro* instance')
    b=src.index('\n}',a)
    body=src[a:b]
    assert body.count('var_L3:')==body.count('var_B7:;')==1
    assert 'var_i0 = var_l5;' in body.split('var_L3:')[1][:70]
    body=body.replace('var_L3:', 'var_L3: emit_begin_native(var_l2-16u,var_l5,var_l4);')
    body=body.replace('var_B7:;', 'var_B7:; emit_end_native(var_l4);')
    src=src[:a]+body+src[b:]
    return src
