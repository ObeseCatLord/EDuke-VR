"""A.W.O.L. SPAS-12 (cur_w 3; loadout icon 5602, 142 x 38 = 6.5 mm a pixel for 0.93 m, the skeleton stock folded
over the top; HUD 5280-5309, reload 5320-5332). Traced from the icon. Widths: receiver 7 voxels (45 mm), the ribbed
pump 9, barrel and magazine tube round, pistol grip 7, trigger guard 3; the folded stock is two side arms and a
U-shaped butt (9 wide, open in the middle) so the sight line runs between them as on the real gun.
Sights (HUD 5300: the rear ghost ring on the receiver, the front post seen in it): the front post (x 13, top row 6,
on the barrel) and a ghost ring on the receiver top (x 112-114, the receiver's rear, hidden from the side by the stock arms), its hole one
voxel wide and two rows tall (rows 5-6), the line through the hole's centre and the post's top; zeroed at 25 m.
Moving parts per HUD tile (display_spas12: idle 5280 / ADS 5300; the shot itself is drawn on the idle tile, so no
tile can carry the muzzle flash; recoil base + 1 / 2; the pump base + 3 .. 9 for w_count 11-24, shell out at 16):
  fire_05 (5283 5288, 5303 5308): the pump half back (5 voxels); fire_06 (5284-5287, 5304-5307): fully back
  (10 voxels = 6.5 cm); 5289 / 5309: forward again. Shells are pushed into the tube from below in 5320-5332 (the
  loose shell is the hand's, not the gun's): rest.
Casings (CASING_SHELL) leave the ejection port on the receiver's right."""
RELEASE = True      # meets the bar offline (viewer, sight picture, frames, sheet; see the ledger); in-game proof by the coordinator
CONTRACT = 'shotgun'
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('awol_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 5602, [dict(x=(11, 15), z=(4, 8), section='box', half=1),                        # front sight post
                    dict(x=(68, 131), z=(0, 7), section='box', half=4),                         # folded stock
                    dict(x=(130, 141), z=(18, 37), section='box', half=3.5, chamfer=1),         # pistol grip
                    dict(x=(112, 129), z=(18, 26), section='box', half=1.5),                    # trigger guard, trigger
                    dict(x=(0, 34), z=(8, 13), section='round'),                                # barrel
                    dict(x=(0, 34), z=(14, 19), section='round'),                               # magazine tube
                    dict(x=(35, 81), z=(8, 22), section='box', half=4.5, chamfer=2),            # pump
                    dict(x=(82, 141), z=(8, 24), section='box', half=3.5, chamfer=1)],          # receiver
          frames=[(5283, 5283, 5), (5288, 5288, 5), (5303, 5303, 5), (5308, 5308, 5), (5284, 5287, 6), (5304, 5307, 6)],
          length_m=0.93, hud=[(5280, 5309), (5320, 5332)],
          grip=dict(x=(131, 140), y=(-4, 4), z=(22, 36)), trigger=dict(x=(124, 127), z=(20, 23)), muzzle=dict(x=(0, 2), z=(9, 13)),
          support=dict(x=(42, 74), z=(14, 21)), support_hold=dict(kind='cradle', wrist_back_deg=70.0),
          casing=dict(x=(88, 96), y=(-4, -3), z=(11, 15)))
    m.box((11, 15), (-1, -1), (4, 7), None); m.box((11, 15), (1, 1), (4, 7), None)   # the front post one voxel thick
    m.box((68, 131), (-2, 2), (0, 7), None)                      # the stock's open middle (arms at |y| 3-4)
    # the ghost ring: a square ring on the receiver top, rows 4-8, hole rows 5-6 at y 0
    m.box((112, 114), (-1, 1), (4, 8), 'black', shade=2)
    m.box((112, 114), (0, 0), (5, 6), None)
    m.mark('sight_front', x=(12, 14), y=(0, 0), z=(6, 6))
    m.mark('sight_rear', x=(112, 114), y=(-1, 1), z=(6, 6))
    m.option(sight_zero_m=25)
    m.assign('pump', (35, 81), (-9, 9), (8, 22))
    G.poses(m, {5: {'pump': dict(move=(5, 0, 0))}, 6: {'pump': dict(move=(10, 0, 0))}, 7: {}})
