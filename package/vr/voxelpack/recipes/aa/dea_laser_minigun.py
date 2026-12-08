"""Alien Armageddon Dea's laser minigun (HUD 21934-21939, pickup 21932).

A fat blue, orange and yellow rotary laser: a ribbed steel barrel cluster with lit emitters, a dark blue
top cover edged in yellow over orange side panels, a big blue drum slung under the front, a dark receiver
with a raked grip, and an orange stock.
The body is AA's own pickup voxel (dea_chaingun) at half resolution (2x2x2 blocks -> one voxel: AA's voxel
is twice as fine as Voxel Duke's). What the downsample broke is redrawn with kit primitives in this recipe:
the round barrel cluster with its rings, grooves and emitters, the round drum with its bright band and end
caps, the grip with trigger and guard, the yellow edge lines of the cover. Nothing from Voxel Duke, no part
files.
Since 2026-12-08 build() pastes AA's voxel at FULL resolution with hand-set marks; the resampled body above is
kept as resampled() for reference.
"""

RELEASE = True      # done (2026-12-08): AA's voxel at full resolution, grip, HUD-tile map checked in the model viewer
AAVOX = 'dea_chaingun'   # built from AA's own voxel (this recipe's build() pastes it): no sprite trace
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)


CY = -0.5                                             # the gun is 12 voxels wide: y -6 .. 5


def resampled(m):
    """The previous model: AA's voxel resampled to Voxel Duke density plus kit primitives (kept for reference)."""
    m.material('lit', [92, 95, 65, 67, 69, 71, 73])
    m.aa('dea_chaingun', at=(0, -6, 0), downsample=2)
    # barrel cluster: a round steel bundle with dark grooves between the barrels, bright rings, lit emitters
    m.box((0, 16), (-6, 5), (5, 12), None)
    m.cyl('x', (CY, 8.5), 4.1, (0, 16), 'steel')
    for z in (6, 8, 9, 11):
        m.paint((1, 16), (-5, 4), (z, z), 'gunmetal', shade=1, only='steel')
    for x in (1, 6, 11, 16):
        m.cyl('x', (CY, 8.5), 4.1, (x, x), 'silver', shade=5)
    m.cyl('x', (CY, 8.5), 4.1, (0, 0), 'gunmetal', shade=2)
    for y, z in ((-3, 8), (2, 8), (-1, 6), (0, 6), (-1, 11), (0, 11), (-3, 9), (2, 9)):
        m.box((0, 0), (y, y), (z, z), 'lit', shade=6)
    m.box((0, 0), (-1, 0), (8, 9), 'black', shade=0)
    m.glow_material('lit')
    for y in (-4, 3):                                                  # the cover's yellow edge lines
        m.paint((5, 22), (y, y), (4, 4), 'yellow', shade=5)
    # the drum under the front: round, blue, darker end caps, two pale hoops, a dark port in its face
    m.box((17, 34), (-6, 5), (14, 24), None)
    m.cyl('x', (CY, 18.5), 5.6, (17, 34), 'blue')
    for x in (17, 34):
        m.cyl('x', (CY, 18.5), 5.6, (x, x), 'navy')
    for x in (21, 30):
        m.cyl('x', (CY, 18.5), 5.6, (x, x), 'lblue', shade=5)
    m.cyl('x', (CY, 18.5), 2.1, (17, 17), 'black', shade=0)
    for side in (-6, 5):                                               # the pressed panel on each flank
        m.paint((23, 28), (side, side), (17, 20), 'navy', shade=3)
        m.paint((24, 27), (side, side), (18, 19), 'blue', shade=5)
    # grip, trigger and guard
    m.box((40, 54), (-6, 5), (16, 24), None)
    m.box((40, 46), (-1, 0), (15, 19), 'black')
    m.box((41, 45), (-1, 0), (15, 18), None)
    m.box((44, 44), (-1, 0), (15, 17), 'orange', shade=4)
    for z in range(14, 25):
        x0 = 46 + int((z - 14) * 0.35)
        m.box((x0, x0 + 5), (-2, 1), (z, z), 'black')
    for z in (17, 19, 21, 23):
        m.paint((46, 56), (-2, -2), (z, z), 'gunmetal', shade=3)
        m.paint((46, 56), (1, 1), (z, z), 'gunmetal', shade=3)
    m.mark('grip', x=(46, 54), y=(-2, 1), z=(15, 24))
    m.mark('trigger', x=(44, 44), z=(15, 17))
    m.mark('support', x=(19, 32), y=(-6, 5), z=(20, 24))
    m.option(flash_colours=((235, 245, 255), (90, 150, 255)))
    # HUD (weapons_hud.CON draw_dea_weapons, CHAINGUN_WEAPON): 21934 idle, 21935 spinning up, 21936 spinning and
    # firing (21938 / 21939 and 22015 the heat overlays). The barrel cage (x 0-17 round y -0.5 / z 8.5) turns 30 / 60
    # degrees on 21935 / 21936 (fire_05 / 06); the hands never move. No casing (laser).
    from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
    from pathlib import Path as _P
    _s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)
    m.assign('barrels', (0, 17), (-6, 5), (2, 14))
    A.animate(m, hud=[(21934, 21939)], frames=[(21935, 21935, 5), (21936, 21936, 6)],
              poses={5: {'barrels': dict(rot=('x', 30.0, (0.0, -0.5, 8.5)))}, 6: {'barrels': dict(rot=('x', 60.0, (0.0, -0.5, 8.5)))}})
    m.mark('muzzle', x=(0, 2), y=(-5, 4), z=(4, 13))


def build(m):
    # AA's own pickup voxel at FULL resolution (146 x 23 x 50; it was 2x2x2 blocks plus kit primitives, kept as
    # resampled()): the ribbed barrel cage with lit emitters (x 0-34 round y -1 / z 17), the blue / orange / yellow
    # cover, the big blue drum slung under the front (the off hand cradles it), the raked pistol grip x 92-108 with
    # the trigger ahead, the orange stock.
    # HUD (weapons_hud.CON draw_dea_weapons, CHAINGUN_WEAPON): 21934 idle, 21935 spinning up, 21936 / 21937 spinning
    # and firing (21938 / 21939 the heat overlays, not the gun). The barrel cage turns 30 / 60 / 90 degrees on
    # 21935-21937 (fire_05..07); the hands never move. No casing (laser).
    spin = lambda a: {'barrels': dict(rot=('x', a, (0.0, -1.0, 17.0)))}
    if not A.aavox(m, AAVOX,
                   marks=dict(grip=dict(x=(92, 106), y=(-3, 3), z=(30, 46)), trigger=dict(x=(88, 90), z=(30, 34)),
                              support=dict(x=(38, 64), z=(40, 48)), muzzle=dict(x=(0, 2), z=(8, 26))),
                   grip_axis=(0.3, 1.0), support_hold=dict(kind='cradle'),
                   parts=[('barrels', (0, 30), (-7, 6), (11, 24))],
                   hud=[(21934, 21937)], frames=[(21935, 21935, 5), (21936, 21936, 6), (21937, 21937, 7)],
                   poses={5: spin(30.0), 6: spin(60.0), 7: spin(90.0)}):
        raise RuntimeError('dea_laser_minigun: needs the Alien Armageddon install (AA voxel dea_chaingun)')
    m.option(flash_colours=((235, 245, 255), (90, 150, 255)))
