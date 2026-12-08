"""Alien Armageddon Duke minigun (the upgraded chaingun; HUD 10367-10372, pickup 8958).

A black four-barrel rotary gun: the barrel cluster in a ribbed collar, two blocky housings, the side handle
the off hand holds, the hooked rear handle with its red thumb button for the trigger hand, and the green LCD
ammo counter on top of the rear housing that the HUD frames show from behind.
The body is AA's own pickup voxel (8958_chaingun_upgrade) at its native size, which already is Voxel Duke
density. Added with kit primitives: the raised LCD housing with its lit screen (AA's voxel only has
an empty frame there);
the red thumb button is lit. Nothing from Voxel Duke, no original part files.
"""

AAVOX = '8958_chaingun_upgrade'   # built from AA's own voxel (this recipe's build() pastes it): no sprite trace
RELEASE = True      # done (2026-12-08): grip, HUD-tile frames, casing, handle checked in the model viewer (ledger)
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)



def build(m):
    m.aa('8958_chaingun_upgrade', at=(0, -11, 0))
    # the LCD counter on the rear housing (HUD 10367): dark bezel, lit green screen with two digit shadows
    m.material('lcd', [104, 108, 112, 116, 120, 122, 124])
    m.box((51, 62), (-4, 4), (5, 5), 'black')
    m.box((52, 61), (-3, 3), (4, 4), 'black')
    m.decal('top', (52, -3), ['kkkkkkkkkk',
                              'kgGgGGgGGk',
                              'kGgdGgdGgk',
                              'kGGdGGdGGk',
                              'kGgdGgdGgk',
                              'kgGGgGGgGk',
                              'kkkkkkkkkk'],
            {'k': ['gunmetal', 2], 'g': ['lcd', 4], 'G': ['lcd', 5], 'd': ['lcd', 2]})
    m.glow_material('lcd')
    m.glow((75, 78), (-4, 4), (3, 6))            # the red thumb button on the rear handle
    m.mark('grip', x=(82, 88), y=(-4, 4), z=(4, 18))      # the rear bar of the D handle (x 76-88), upright like a pistol grip
    m.option(grip_axis=(0.15, 1.0))
    m.mark('muzzle', x=(0, 3), y=(-5, 5), z=(9, 20))
    m.mark('support', x=(28, 35), y=(6, 16), z=(15, 20))
    m.mark('casing', x=(60, 70), y=(-11, -9), z=(10, 16))
    m.option(flash_colours=((255, 240, 180), (250, 150, 40)))
    # HUD (weapons_hud.CON displayminigun): 10367 idle, 10368-10370 the barrels spinning up, 10371-10373 spinning and
    # firing. The four-barrel cluster (x 0-22 round the bore, y 0 / z 14.5) turns a quarter of a barrel step a tile
    # (22.5 degrees: fire_05..07, then fire_08..10 for the firing tiles); the hands never move.
    m.assign('barrels', (0, 22), (-7, 7), (7, 22))
    spin = lambda k: {'barrels': dict(rot=('x', 22.5 * k, (0.0, 0.0, 14.5)))}
    A.animate(m, hud=[(10367, 10373)], frames=[(10368 + k, 10368 + k, 5 + k) for k in range(6)],
              poses={5 + k: spin(k + 1) for k in range(6)})
