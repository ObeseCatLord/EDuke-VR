"""A.W.O.L. MP5 (cur_w 2; loadout icon 5601, 100 x 53 = 5.5 mm a pixel for 0.55 m, the collapsible stock in; HUD
5200-5266). Traced from the icon. Widths after the real gun: receiver 7 voxels (38 mm), the wider handguard 9,
cocking tube and barrel round, magazine 5, pistol grip 7, trigger guard 3, the stock's two struts and its butt plate.
Sights as on the real gun (HUD 5210: the hooded front post seen in the rear drum's aperture): the front sight is a
ring hood (x 7-9, rows 0-4, 5 wide) with a post rising into it from below (top row 4, centre line); the rear drum
(x 73-80, rows 2-5) has a round-ish aperture one voxel wide and two rows tall (rows 3-4); the line runs through the
aperture's centre and the post's top (row 3/4 boundary), the claw-mount recess at x 57-59 is cut so nothing stands
on the line. Zeroed at 25 m.
Moving parts per HUD tile (display_mp5: idle 5200 / ADS 5210; shot w_count_corr 0 = base + 1 / 3 / 5 with the
flash, corr 1 = base + 2 / 4 / 6; reload 5220 + reloadcount / 2):
  fire_01 shot (5201 5203 5205, 5211 5213 5215): the muzzle flash only (the roller-delayed bolt is not seen);
  fire_05 5225-5233: the cocking handle pulled back and locked (11 voxels = 6 cm); fire_06 5234: the magazine
  coming out (6 down), fire_07 5235-5248: gone, fire_08 5249: the new one below the well (12 down), fire_09 5250:
  going in (4 down), fire_10 5251-5254: seated, the handle still back; 5255-5266: the handle slapped forward (rest).
Casings leave the ejection port on the receiver's right (CASING_PISTL)."""
RELEASE = True      # meets the bar offline (viewer, sight picture, frames, sheet; see the ledger); in-game proof by the coordinator
CONTRACT = 'shotgun'
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('awol_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 5601, [dict(x=(6, 10), z=(0, 5), section='box', half=2),                           # front sight hood and base
                    dict(x=(72, 80), z=(0, 4), section='box', half=2),                           # rear sight drum
                    dict(x=(55, 70), z=(24, 34), section='box', half=1.5),                       # trigger guard, trigger
                    dict(x=(35, 50), z=(26, 53), section='box', half=2.5, chamfer=1),            # magazine
                    dict(x=(68, 86), z=(20, 44), section='box', half=3.5, chamfer=1),            # pistol grip
                    dict(x=(96, 99), z=(6, 31), section='box', half=4, chamfer=1),               # butt plate
                    dict(x=(87, 95), z=(6, 31), section='box', half=1, y=(-3, 3)),               # stock struts
                    dict(x=(7, 41), z=(5, 9), section='round', half=2),                          # cocking tube
                    dict(x=(0, 9), z=(9, 15), section='round'),                                  # barrel, muzzle
                    dict(x=(10, 41), z=(10, 20), section='box', half=4.5, chamfer=2),            # handguard
                    dict(x=(42, 95), z=(4, 30), section='box', half=3.5, chamfer=1)],            # receiver
          frames=[(5201, 5201, 1), (5203, 5203, 1), (5205, 5205, 1), (5211, 5211, 1), (5213, 5213, 1), (5215, 5215, 1),
                  (5225, 5233, 5), (5234, 5234, 6), (5235, 5248, 7), (5249, 5249, 8), (5250, 5250, 9), (5251, 5254, 10)],
          length_m=0.55, hud=[(5200, 5266)],
          grip=dict(x=(70, 83), y=(-4, 4), z=(27, 42)), trigger=dict(x=(63, 64), z=(25, 29)), muzzle=dict(x=(0, 2), z=(10, 14)),
          support=dict(x=(16, 36), z=(12, 19)), support_hold=dict(kind='cradle', wrist_back_deg=70.0), casing=dict(x=(46, 52), y=(-4, -3), z=(7, 11)))
    # front sight: the hood's hole (rows 2-4, 3 wide) and the post rising into it (row 4 up from the base)
    m.box((6, 9), (-1, 1), (2, 4), None)
    m.box((8, 8), (0, 0), (4, 5), 'black', shade=3)
    # rear drum: the aperture, 1 wide and 2 tall, through the drum; the claw-mount recess off the line
    m.box((72, 81), (0, 0), (3, 4), None)
    m.box((55, 61), (0, 0), (3, 4), None)
    m.mark('sight_front', x=(8, 8), y=(0, 0), z=(4, 4))
    m.mark('sight_rear', x=(73, 79), y=(-1, 1), z=(4, 4))
    m.option(sight_zero_m=25)
    m.assign('handle', (19, 24), (-9, 9), (3, 5))
    m.assign('mag', (35, 50), (-9, 9), (26, 53))
    back = dict(move=(11, 0, 0))
    G.poses(m, {5: {'handle': back}, 6: {'handle': back, 'mag': dict(move=(-1, 0, 6))}, 7: {'handle': back, 'mag': dict(hide=True)},
                8: {'handle': back, 'mag': dict(move=(-2, 0, 12))}, 9: {'handle': back, 'mag': dict(move=(-1, 0, 4))},
                10: {'handle': back}, 11: {}})
