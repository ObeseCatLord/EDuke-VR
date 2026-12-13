"""Ion Fury's Chaingun (weapon 4; voxel 221_MINIGUN of fury.grp, 145 x 50 x 40; HUD 6034 with its barrel and belt
overlays 6035-6048). A heavy rotary gun. Ion Fury's own pickup voxel, which has no grip (HUD 6034 puts the free hand
on the top handle and the trigger hand low at the rear, out of the picture): the rear grip is hand-modelled, a raked
handle under the receiver's rear in the pickup's own dark metal (palette indices sampled from pickup 221). Casings
leave the right flank behind the belt. The off hand: HUD 6034's top handle runs along the gun and the voxel has
none, so a carry handle is hand-modelled on the receiver's top, the off hand round it palm down (support kind 'carry').
The six barrels (x 0-44 round the bore) spin: HUD 6034 is drawn with one of the barrel overlays 6035-6041, each
mapped to a frame with the cluster turned a seventh of a barrel step further (60/7 degrees). Ion Fury draws 6035 while
idle too, so 6035 is the rest pose and 6036-6041 are frames 1, 2, 5, 8, 11, 12 (not the contract's flash frames 3, 4,
6, 7, 9, 10). The belt overlays 6042-6048 are
not animated (the belt is the voxel's static strip).
"""
CONTRACT = 'chaingun'
RELEASE = True      # done: see the ledger (spritematch, validate, hold checked offline)
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('fury_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    # the barrels' axis is at y 28.5 of the 50 wide voxel (the belt and the cables stick out to the sides)
    G.gun(m, '221_MINIGUN', length_m=1.0, hud=[(6034, 6048)], voxel_y=28,
          parts=[('barrels', (0, 44), (-14, 14), (10, 37))],
          frames=[(6036 + k, 6036 + k, f) for k, f in enumerate((1, 2, 5, 8, 11, 12))],   # 6035 (also the idle overlay) = rest
          trigger=dict(x=(122, 124), y=(-2, 2), z=(39, 42)),
          hold=dict(fist=dict(r=0.022, half=0.017), fit_index=True, palm_sink=0.007, slide_up=0.014),
          grip=dict(x=(122, 136), y=(-2, 2), z=(40, 54)), grip_axis=(0.3, 1.0),
          muzzle=dict(x=(0, 2), z=(11, 36)), casing=dict(x=(116, 126), y=(-16, -11), z=(18, 30)))
    m.material('cgmetal', [1, 3, 5, 6, 8, 10, 13])                     # pickup 221's metal, dark to light
    for z in range(33, 57):                                            # the rear grip under the receiver, raked back
        m.cyl('z', (126 + (z - 36) * 0.3, 0), 3.4, (z, z), 'cgmetal')
    for z in range(41, 56, 3):
        m.paint((125 + int((z - 36) * 0.3), 131 + int((z - 36) * 0.3)), (-4, 4), (z, z), 'cgmetal', shade=1)   # finger grooves
    # the carry handle on top (HUD 6034 puts the off hand on it; the pickup voxel has none): a loop along the
    # receiver's flat top in the same metal, the off hand palm down round its bar (support kind 'carry')
    for x in (106, 107, 126, 127):
        m.cyl('z', (x, 0), 1.3, (2, 9), 'cgmetal')                    # the two posts
    m.cyl('x', (0, 2), 1.6, (105, 128), 'cgmetal')                     # the bar, 4.5 cm over the receiver
    m.paint((109, 124), (-2, 2), (0, 1), 'cgmetal', shade=5)            # lit top of the bar
    m.mark('support', x=(110, 122), y=(-2, 2), z=(0, 4))
    m.option(support_hold=dict(kind='carry'))
    G.poses(m, {f: {'barrels': dict(rot=('x', (k + 1) * 60.0 / 7, (0.0, 0.5, 23.5)))} for k, f in enumerate((1, 2, 5, 8, 11, 12))})
