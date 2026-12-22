"""Check the linked Xbox package and the objects selected by its nxdk map."""
from pathlib import Path
import argparse
import struct


def require(ok, message):
    if not ok:
        raise ValueError(message)


def check_image(data, *, developer=False):
    def word(offset):
        return struct.unpack_from('<I', data, offset)[0]

    require(len(data) >= 0x178 and data[:4] == b'XBEH', 'Invalid XBE header')
    base, headers, size = word(0x104), word(0x108), word(0x10c)
    cert = word(0x118) - base
    require(0x178 <= cert <= headers - 92 and headers <= len(data), 'Invalid certificate bounds')
    require(word(cert) >= 92 and word(cert+8) == 0x4f535059, 'Save title ID changed')
    title = data[cert+12:cert+92].decode('utf-16-le').split('\0')[0]
    require(title == 'Spyro the Dragon', 'Dashboard name changed')
    count, table = word(0x11c), word(0x120) - base
    require(count and 0x178 <= table <= headers - count*56, 'Invalid section table')
    last_file = last_mem = headers
    for i in range(count):
        addr, length, start, stored = struct.unpack_from('<4I', data, table+56*i+4)
        require(last_file <= start and start+stored <= len(data), f'Invalid section {i} data')
        require(last_mem <= addr-base and stored <= length and addr-base+length <= size,
                f'Invalid section {i} memory')
        last_file, last_mem = start+stored, addr-base+length
    require(last_mem == size, 'Inconsistent declared load size')
    for marker in (b'QUICK START', b'L3+B INPUT CHECK', b'L3+R3+B ASSISTED CAMPAIGN',
                   b'NATIVE TERRAIN TOUR', b'R3+START LEGACY'):
        require((marker in data) == developer, f'Wrong build configuration for {marker!r}')
    for marker in (b'ProfileA.osv', b'ProfileB.osv', b'XBOX HARD DISK',
                   b'Data.pak', b'Audio.pak', b'Data178.pak', b'Audio178.pak'):
        require(marker in data, f'Missing marker {marker!r}')
    if developer:
        for marker in (b'alpha,%u,', b'Campaign.csv'):
            require(marker in data, f'Missing marker {marker!r}')
        for name in ('Gameplay','Scenes','PlayScenes','Models','Tour','Bench','Raw','Route','Audio'):
            ext = 'txt' if name == 'Audio' else 'csv'
            require(f'D:\\{name}.{ext}'.encode() in data, f'Missing {name} export')
    return size

def check_map(text):
    entries = {parts[1]:parts[-1] for line in text.splitlines()
               if len(parts := line.split()) >= 4 and parts[0].startswith('0001:')}
    worker = 'game_worker.obj'
    paths = {
        'main.obj': ['_save_call_live', '_x_live_prepare_scene', '_useSavedPause_pause',
                     '_nativeBackdrop_pause', '_advance_render', '_nextFilm_render', '_xbox_coop_coop_yield'],
        'platform_imports_wrap.obj': ['_x_live_capture_snapshot', '_x_live_prepare_input'],
        'platform_gpu.obj': ['_xbox_gpu_gpu_render', '_terrain_terrain', '_captureBackdrop_pause'],
        'platform_texture.obj': ['_xbox_gpu_texture_build', '_xbox_gpu_texture_uv'],
        'platform_native.obj': ['_x_live_mix_live'],
        'platform_module_wrap.obj': ['_x_live_game_mix'],
        worker: ['_w2c_spyro_GamestateUpdate', '_w2c_spyro_DragonRescue_Update',
                 '_w2c_spyro_BuildSaveGameBuffer', '_w2c_spyro_ApplySaveGameBuffer',
                 '_w2c_spyro_TickLevelTransitionStream', '_x216_actors',
                 '_x216_RasterizeSpyroModel', '_x216_EmitSecondaryActorPrimitives'],
    }
    paths[worker].extend(f'_w2c_spyro_Level{i}_UpdateActors' for i in range(35))
    paths[worker].extend(f'_w2c_spyro_Level{i}_BalloonistCutscene_Update' for i in range(0,31,6))
    paths[worker].extend(f'_wrap_w2c_spyro_Level{i}_HandleFlightResults' for i in range(5,30,6))
    paths[worker].extend(['_target_campaign','_portal_campaign'])
    paths['campaign.obj']=['_tickCampaign_campaign']
    paths['platform_module_wrap.obj'].append('_runCampaign_campaign')
    for obj, names in paths.items():
        for name in names:
            require(entries.get(name) == obj, f'Expected {name} from {obj}')
