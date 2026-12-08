"""Demon Throne: the gunslinger's magical buzzsaw (weapon 0 once he has it, `gotsaw`; voxel michaelvoxels/BUZZSAW.KVX,
65 x 26 x 20, pickup 35; HUD 270-279). A spoked saw disc lying flat at the front (x 0-24, round x 12 / y 0.5), the arm,
the yellow-banded engine block with its red lamp, a bar along the top. It has no handle the fist can close on, so a
raked grip coloured like the engine's dark underside is added under its rear (_aavox.handle, as Alien Armageddon's
circular saw, which is the same design) with a throttle blade ahead; the off hand on the top bar.
HUD (WGR2HUD.CON draw_duke_kicks, currentweapon 0 with gotsaw): 277 idle, 278 idling long, 272 running with fuel,
275 running dry; 270 / 271 the other glowing frames, 273 / 274 / 279 unlit: the disc turns 10 / 20 / 30 degrees on
270-272 (fire_05..07); the rest at rest; the hands never move. 276 (the fuel icon) is not mapped."""
CONTRACT = 'chaingun'
RELEASE = True      # done (2026-12-08): own voxel, a handle under the engine, the disc turns, HUD tiles mapped
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('dt_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)
_s = spec_from_file_location('aa_aavox', Path(__file__).parent.parent / 'aa' / '_aavox.py'); A = module_from_spec(_s); _s.loader.exec_module(A)

_M = {}


def build(m):
    spin = lambda a: {'disc': dict(rot=('z', a, (12.0, 0.5, 9.5)))}
    G.gun(m, 'BUZZSAW', length_m=0.6, hud=[(270, 275), (277, 279)],
          after=lambda m: _M.update(A.handle(m, 48, 17, 11, ((48, 58), (-3, 3), (13, 18)), rake=0.3)),
          grip=dict(x=(48, 58), y=(-3, 3), z=(17, 28)), trigger=dict(x=(45, 46), z=(17, 20)), grip_axis=(0.3, 1.0),
          muzzle=dict(x=(0, 2)), support=dict(x=(22, 42), y=(-2, 2), z=(0, 4)), support_hold=dict(kind='bar'),
          parts=[('disc', (0, 24), (-13, 14), (6, 12))],
          frames=[(270, 270, 5), (271, 271, 6), (272, 272, 7)], poses={5: spin(10.0), 6: spin(20.0), 7: spin(30.0)},
          extra=dict(flash=False))
