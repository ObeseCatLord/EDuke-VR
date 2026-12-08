"""A.W.O.L. AK-47 (cur_w 5; loadout icon 5604, 162 x 47 = 5.4 mm a pixel for 0.88 m; HUD 5410-5452). Traced from
the icon. Widths after the real rifle: receiver 7 voxels (38 mm), the wooden handguards round (upper 7, lower 9),
gas tube and barrel round, magazine 5, pistol grip 7, stock 8, trigger guard 3. The bolt carrier's handle sits on
the right of the receiver (the side the icon does not show), modelled by hand in steel.
Sights (HUD 5415: the rear leaf's U-notch, the front post between its ears): the front post (x 7-8) one voxel thick
on the centre line, its top on row 0 with the ears either side (y +-2); the rear leaf (x 64-66) 5 wide with a
one-voxel notch in its top row; the line over the leaf's top and the post's top (row 0), level; zeroed at 50 m.
Moving parts per HUD tile (display_ak: idle 5410 / ADS 5415; the shot is drawn on the idle tile, so no tile can
carry the muzzle flash; recoil w_count_corr 1 -> base + 1 / 3, 2 -> base + 2 / 4; reload reloadcount / 2:
1-7 -> 5420-5426, 8-17 -> 5427, 18-41 -> 5428-5451, 42-43 -> 5452; clip out at 2, in at 38, bolt at 60):
  fire_11 recoil corr 1 (5411 5413, 5416 5418): the bolt handle back (14 voxels = 7.5 cm); fire_12 corr 2 (5412 5414,
  5417 5419): on its way forward (7); fire_05 5422: the magazine rocked forward out of the well; fire_06 5423-5429:
  gone; fire_07 5430: the new one below; fire_08 5431: rocking in; fire_09 5432: nearly seated; fire_10 5438-5440:
  the bolt handle pulled back; the rest at rest.
Casings (CASING_RIFLE) leave the ejection port on the receiver's right."""
# Wrist pitch (coordinator's decision 2026-12-08 for stocked long guns): yaw / roll stay 0, the wrist pitches as on a
# real pistol grip so the forearm clears the stock: the grip's rake measured on the icon (work/t/rake.py: the
# grip's mid line 12 deg from vertical), the knuckle line along it and the forearm down-back by the same angle.
WRIST_PITCH = -12.0
RELEASE = True      # meets the bar offline (viewer, sight picture, frames, sheet; see the ledger); in-game proof by the coordinator
CONTRACT = 'shotgun'
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('awol_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 5604, [dict(x=(5, 10), z=(0, 5), section='box', half=2),                           # front sight and ears
                    dict(x=(63, 74), z=(0, 5), section='box', half=2.5),                        # rear sight leaf and block
                    dict(x=(92, 108), z=(15, 22), section='box', half=1.5),                     # trigger guard, trigger
                    dict(x=(64, 92), z=(16, 46), section='box', half=2.5, chamfer=1),           # magazine
                    dict(x=(106, 120), z=(16, 34), section='box', half=3.5, chamfer=1),         # pistol grip
                    dict(x=(119, 161), z=(6, 27), section='box', half=4, chamfer=1),            # stock
                    dict(x=(0, 41), z=(6, 12), section='round'),                                # barrel
                    dict(x=(11, 41), z=(0, 5), section='round', half=1.5),                      # gas tube
                    dict(x=(42, 62), z=(0, 5), section='round', half=3.5),                      # upper handguard
                    dict(x=(42, 71), z=(6, 15), section='round', half=4.5),                     # lower handguard
                    dict(x=(72, 120), z=(0, 16), section='box', half=3.5, chamfer=1)],          # receiver
          frames=[(5411, 5411, 11), (5413, 5413, 11), (5416, 5416, 11), (5418, 5418, 11),
                  (5412, 5412, 12), (5414, 5414, 12), (5417, 5417, 12), (5419, 5419, 12),
                  (5422, 5422, 5), (5423, 5429, 6), (5430, 5430, 7), (5431, 5431, 8), (5432, 5432, 9), (5438, 5440, 10)],
          length_m=0.88, hud=[(5410, 5452)],
          grip_axis=(0.21, 1.0), hold=dict(fist={}, wrist_pitch_deg=WRIST_PITCH),
          grip=dict(x=(108, 118), y=(-4, 4), z=(20, 33)), trigger=dict(x=(101, 102), z=(16, 19)), muzzle=dict(x=(0, 2), z=(7, 10)),
          support=dict(x=(46, 68), z=(9, 14)), support_hold=dict(kind='cradle', wrist_back_deg=70.0),
          casing=dict(x=(84, 94), y=(-4, -3), z=(5, 9)))
    # front: the post on the centre line between the ears (y +-2, the icon's own pixels on their outer faces)
    m.box((5, 10), (-1, -1), (0, 3), None); m.box((5, 10), (1, 1), (0, 3), None)
    # rear leaf: 5 wide, a one-voxel U-notch in its top row
    m.box((64, 66), (-9, -3), (0, 0), None); m.box((64, 66), (3, 9), (0, 0), None); m.box((64, 66), (0, 0), (0, 0), None)
    m.box((67, 161), (0, 0), (0, 0), None)        # behind the leaf the line runs over the receiver: nothing on it
    m.mark('sight_front', x=(7, 8), y=(0, 0), z=(0, 0))
    m.mark('sight_rear', x=(64, 66), y=(-1, 1), z=(0, 0))
    m.option(sight_zero_m=50)
    # the bolt carrier's handle on the right (hidden side): a stub out of the receiver
    m.box((80, 83), (-6, -4), (7, 8), 'steel', shade=2)
    m.assign('bolt', (79, 84), (-6, -4), (6, 9))
    m.assign('mag', (64, 92), (-9, 9), (16, 47))
    G.poses(m, {5: {'mag': dict(move=(-3, 0, 5))}, 6: {'mag': dict(hide=True)}, 7: {'mag': dict(move=(-4, 0, 14))},
                8: {'mag': dict(move=(-3, 0, 7))}, 9: {'mag': dict(move=(-1, 0, 3))}, 10: {'bolt': dict(move=(14, 0, 0))},
                11: {'bolt': dict(move=(14, 0, 0))}, 12: {'bolt': dict(move=(7, 0, 0))}, 13: {}})
