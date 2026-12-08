"""AMC Squad: James's six-shot grenade launcher (slot 4, his default: JAMES.CON WEAPON_TILE[4] 5212; drawn by
drawjgrenadel in CODE/WEAP_DISP/WEP_JAMES.CON unless an upgrade picks draw_40MMlauncher / draw_abyssal_rpg; picture
5212, 112 x 40 = 7.0 mm a pixel for 780 mm with the stock out). Traced from the picture. Widths after the real MGL:
the cylinder round (its height in the picture is its diameter), the barrel round, the reflex sight's body 5 voxels,
the frame and stock 8, the pistol grip 7, the front grip 6.
Sight (HUD 5162: a round green-lensed reflex sight on top, unmagnified: no scope tags): its body (x 42-62, rows 0-8)
is opened on the centre (y -1..1, rows 2-5) between its sides, the dot one voxel at the front lens (x 44, row 4), the
rear mark on the sides at the back (x 59-60, row 4): the line runs level through the sight; zeroed at 50 m.
Frames per HUD tile (drawjgrenadel, weaponcount): 5162 idle (rest); 5163 the shot's flash drawn over it (fire_01,
nothing moves); 5164 recoil (rest); 5628-5630 the reload, the launcher turned toward its cylinder (rest: the
cylinder's swing-out is not drawn apart from the turn; 5629 / 5631-5632 are close-ups and shells, unmapped).
The trigger hand's wrist pitches to the grip's front edge, 20 deg (work/t/rake.py; the stocked-gun rule); the off
hand takes the vertical front grip. No casings (the cylinder keeps them). The sight picture check lists the sight
body's roof (rows 0-1) above the line: the housing over the opening, not on the line."""
RELEASE = True      # meets the bar offline (viewer, sight picture, side check, frames); in-game proof by the coordinator
CONTRACT = 'shotgun'
WRIST_PITCH = -20.0
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('amc_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 5212, [dict(x=(66, 86), z=(26, 39), section='box', half=3.5, chamfer=1),     # pistol grip and guard
                    dict(x=(20, 30), z=(25, 39), section='box', half=3, chamfer=1),       # front grip
                    dict(x=(42, 62), z=(0, 8), section='box', half=2),                    # reflex sight
                    dict(x=(38, 81), z=(9, 37), section='round'),                         # cylinder
                    dict(x=(0, 37), z=(14, 24), section='round'),                         # barrel
                    dict(x=(82, 111), z=(7, 29), section='box', half=4, chamfer=1)],      # frame rear and stock
          frames=[(5163, 5163, 1)],
          length_m=0.78, hud=[(5162, 5164), (5628, 5630)], grip_axis=(0.36, 1.0),
          hold=dict(fist={}, wrist_pitch_deg=WRIST_PITCH),
          grip=dict(x=(74, 83), y=(-4, 4), z=(30, 37)), trigger=dict(x=(72, 73), z=(29, 31)),
          muzzle=dict(x=(0, 1), z=(15, 23)),
          support=dict(x=(22, 28), z=(27, 37)), support_hold=dict(kind='peg'))
    # reflex sight: the body open on the centre between its sides, the dot at the front lens
    m.box((44, 62), (-1, 1), (2, 5), None)
    m.box((44, 44), (0, 0), (4, 4), 'red', shade=4)
    m.mark('sight_front', x=(44, 44), y=(0, 0), z=(4, 4))
    m.mark('sight_rear', x=(59, 60), y=(-2, 2), z=(4, 4))
    m.option(sight_zero_m=50)
    m.animate('all', {1: {}, 2: {}})          # frame fire_01 (the flash) with nothing moved
