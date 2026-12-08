"""Demon Throne: the knight's hand cannon (weapon 9 of character 1; voxel michaelvoxels/CANNON.KVX, 79 x 21 x 20, pickup
CANNONSPRITE 6879; HUD 6880-6897). A short black iron cannon barrel: the flared muzzle ring at x 0, the bands, the
copper reinforce near the breech and the knob (cascabel) at the rear. The game's HUD lays it along the forearm with
no handle (HUD 6880-6883 from behind, 6891-6896 tipped up to load a ball); the user's rule wants a proper handle, so a
raked iron pistol grip coloured like the barrel's own dark iron is added under the breech (_aavox.handle, the same
helper as Alien Armageddon's handles) with a trigger blade ahead of it; the off hand under the barrel's front half.
HUD: 6880 idle, 6881 / 6882 firing (the flash at the muzzle), 6883 idle, 6891-6896 tipped up for the reload (the
whole cannon moves; the hands never move): all at rest. 6884-6888 (the smoke) and 6897 (off screen) are not mapped."""
CONTRACT = 'rpg'
RELEASE = True      # done (2026-12-08): own voxel, a handle under the breech, HUD tiles mapped (model viewer)
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('dt_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)
_s = spec_from_file_location('aa_aavox', Path(__file__).parent.parent / 'aa' / '_aavox.py'); A = module_from_spec(_s); _s.loader.exec_module(A)

_GRIP = {}


def build(m):
    def handle(m):
        _GRIP.update(A.handle(m, 56, 17, 11, ((50, 64), (-3, 3), (15, 19)), rake=0.3))
    if not G.paste(m, 'CANNON'):
        return
    handle(m)
    m.mark('grip', **_GRIP['grip'])
    m.mark('trigger', **_GRIP['trigger'])
    m.mark('muzzle', x=(0, 2), z=(1, 18))
    m.mark('support', x=(14, 34), z=(15, 19))
    m.option(support_hold=dict(kind='cradle'), length_m=0.8, grip_axis=(0.3, 1.0), hold=dict(fist={}),
             hud_tiles=G.hud_ranges([(6880, 6883, 'rest'), (6891, 6896, 'rest')]),
             flash_colours=((255, 235, 190), (255, 140, 40)))
