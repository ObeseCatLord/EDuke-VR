"""A.W.O.L. M4 carbine (cur_w 4; loadout icon 5603, 157 x 50 = 5.35 mm a pixel for 0.84 m; HUD 5360-5388).
Traced from the icon. Widths after the real carbine: round handguard 9 voxels (48 mm), upper and lower receiver 7,
magazine 5, pistol grip 7, carry handle 5 with a sighting groove, the collapsible stock 8, trigger guard 3.
Sights as the A2 sights the HUD draws (5365: the rear aperture between two protective ears, the front post between
the front sight's ears): the front sight tower (x 30-40) keeps its two ears (y +-2, rows 1-3) round a one-voxel
post whose top is row 3; the rear sight (x 100-114) keeps its ears and has an aperture plate (x 107-109) with a
hole one voxel wide and two rows tall (rows 2-3); the line runs through the hole's centre and the post's top (row
2/3 boundary, 12 voxels = 6.4 cm over the bore as on the real M4), along the carry handle's groove and over the
front sight tower's rear leg (both cut on the centre line). Zeroed at 50 m.
Moving parts per HUD tile (display_m4: idle 5360 / ADS 5365; the shot is drawn on the idle tile, so no tile can
carry the muzzle flash; recoil base + 1..4; reload reloadcount / 2: 1-7 -> 5370-5376, 8-17 -> 5377, 18-21 ->
5378-5381, 22-27 -> 5382-5387, 28-30 -> 5388):
  fire_05 5371: the magazine dropping (8 down); fire_06 5372-5377: gone; fire_07 5378-5379: the new one below
  (14 down); fire_08 5380: going in (5 down); 5381-5383 seated; fire_09 5384-5386: the charging handle pulled
  (9 voxels = 5 cm); 5387-5388 rest.
Casings (CASING_RIFLE) leave the ejection port on the upper receiver's right."""
# Wrist pitch (coordinator's decision 2026-12-08 for stocked long guns): yaw / roll stay 0, the wrist pitches as on a
# real pistol grip so the forearm clears the stock: the grip's rake measured on the icon (work/t/rake.py: the
# grip's mid line 27 deg from vertical), the knuckle line along it and the forearm down-back. The hold solver turns
# the hand within the grip by at most 45 deg (poses.py), and the forearm square to a 27-deg grip already rises 27 deg,
# so 18 deg down is the most it reaches: the recipe asks for that (viewer pitch 18.0, the stock cleared).
WRIST_PITCH = -18.0
RELEASE = True      # meets the bar offline (viewer, sight picture, frames, sheet; see the ledger); in-game proof by the coordinator
CONTRACT = 'shotgun'
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('awol_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 5603, [dict(x=(30, 40), z=(0, 12), section='box', half=2),                         # front sight tower
                    dict(x=(100, 114), z=(0, 9), section='box', half=2),                        # rear sight and ears
                    dict(x=(80, 99), z=(0, 9), section='box', half=2),                          # carry handle
                    dict(x=(93, 108), z=(24, 31), section='box', half=1.5),                     # trigger guard, trigger
                    dict(x=(79, 97), z=(24, 49), section='box', half=2.5, chamfer=1),           # magazine
                    dict(x=(106, 124), z=(26, 44), section='box', half=3.5, chamfer=1),         # pistol grip
                    dict(x=(121, 156), z=(10, 36), section='box', half=4, chamfer=1),           # stock
                    dict(x=(0, 29), z=(10, 16), section='round'),                               # barrel
                    dict(x=(40, 79), z=(6, 20), section='round', half=4.5),                     # handguard
                    dict(x=(80, 125), z=(8, 30), section='box', half=3.5, chamfer=1)],          # receivers
          frames=[(5371, 5371, 5), (5372, 5377, 6), (5378, 5379, 7), (5380, 5380, 8), (5384, 5386, 9)],
          length_m=0.84, hud=[(5360, 5388)],
          grip_axis=(0.51, 1.0), hold=dict(fist={}, wrist_pitch_deg=WRIST_PITCH),
          grip=dict(x=(108, 121), y=(-4, 4), z=(30, 43)), trigger=dict(x=(103, 104), z=(25, 28)), muzzle=dict(x=(0, 2), z=(12, 15)),
          support=dict(x=(46, 74), z=(12, 19)), support_hold=dict(kind='cradle', wrist_back_deg=70.0),
          casing=dict(x=(95, 103), y=(-4, -3), z=(12, 16)))
    # front sight: the ears stay at y +-2, the post is the centre line from row 3 down
    m.box((30, 35), (-1, 1), (0, 2), None)
    m.box((30, 35), (-1, -1), (3, 3), None); m.box((30, 35), (1, 1), (3, 3), None)
    m.box((32, 33), (0, 0), (3, 5), 'black', shade=3)
    # rear sight: ears at y +-2; the aperture plate at x 107-109 (y -1..1, rows 1-4) with its hole (y 0, rows 2-3)
    m.box((100, 114), (-1, 1), (0, 3), None)
    m.box((107, 109), (-1, 1), (1, 4), 'black', shade=2)
    m.box((107, 109), (0, 0), (2, 3), None)
    # the line's path: the carry handle's groove and the front sight tower's rear leg, cut on the centre line
    m.box((34, 106), (0, 0), (0, 3), None)
    m.mark('sight_front', x=(32, 33), y=(0, 0), z=(3, 3))
    m.mark('sight_rear', x=(107, 109), y=(-1, 1), z=(3, 3))
    m.option(sight_zero_m=50)
    m.assign('mag', (78, 97), (-9, 9), (25, 50))
    m.assign('charge', (113, 121), (-9, 9), (9, 11))
    G.poses(m, {5: {'mag': dict(move=(0, 0, 8))}, 6: {'mag': dict(hide=True)}, 7: {'mag': dict(move=(0, 0, 14))},
                8: {'mag': dict(move=(0, 0, 5))}, 9: {'charge': dict(move=(9, 0, 0))}, 10: {}})
