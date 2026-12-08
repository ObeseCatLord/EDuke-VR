"""AMC Squad: Zaxtor's flame SMG (slot 3, his default: ZAXTOR.CON's last WEAPON_TILE[3] branch 5389, "flame smgs";
drawzsmg and, akimbo, OTHERONE4 in CODE/WEAP_DISP/WEP_ZAXTOR.CON; picture 5389, 74 x 45 = 6.8 mm a pixel for 500 mm).
Traced from the picture: a red-and-gunmetal alien SMG with a box reflex sight on top, a fore grip housing the slanted
magazine, a trigger guard behind it and a raked slab grip closed by a loop up to the receiver's back. Widths: the
body and receiver 9 voxels (61 mm), the nozzle round, the fore grip 7, the magazine 5, the slab grip and its loop 7,
the trigger guard 3, the sight box 5.
Sight (HUD 5625: a box reflex sight with a red ring reticle on its rear glass; unmagnified, so no scope tags): the
window opened through the box (y -1..1, rows 2-3) between its walls (y +-2), a red dot voxel at the front glass (x 36,
row 3), the rear mark on the walls at the back (x 48-49, row 3); zeroed at 25 m. The roof (rows 0-1) stays over the
window, as on the HUD.
Frames per HUD tile (drawzsmg, weaponcount): one gun 5625 idle (rest) / 5626 the shot (fire_01, nothing moves);
akimbo (gun_firemode 1024) 5581 / 5582 the same for the right gun; ZAXTOR_UPGRADE 16 recolours them (5585 / 5586 one
gun, 5583 / 5584 akimbo): mapped the same. Akimbo: the left gun is the same tile mirrored (flag 4) and drawn first
(OTHERONE4), so the map's first-drawn rule picks this model for it; showing a second, left-hand gun is the engine's
side (the vr-akimbo plan).
The grip: the slab behind the trigger, a wedge (its front edge raked 56 deg, the mid line 28-44 deg by where the box
starts: work/t/rake.py 5389 47 70 22 34 / 40 66 21 34); taken as 37 deg. No stock (the loop is above the hand), so the
wrist pitches 37 deg (the hold solver turns the hand at most 75 deg minus the grip's rake: a 45-deg axis caps the
pitch at 30). Off hand on the fore
grip (peg). Casings (9 mm, NINEMM_SHELL) leave the receiver's right behind the sight."""
RELEASE = True      # meets the bar offline (viewer, sight picture, side check, frames); in-game proof by the coordinator
CONTRACT = 'shotgun'
WRIST_PITCH = -37.0
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('amc_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 5389, [dict(x=(35, 49), z=(0, 3), section='box', half=2),                    # reflex sight box
                    dict(x=(37, 47), z=(17, 28), section='box', half=1.5),                # trigger guard and trigger
                    dict(x=(48, 73), z=(19, 34), section='box', half=3, chamfer=1),       # slab grip and the loop's foot
                    dict(x=(27, 40), z=(33, 44), section='box', half=2.5, chamfer=1),     # magazine
                    dict(x=(14, 36), z=(17, 34), section='box', half=3.5, chamfer=1),     # fore grip / magazine housing
                    dict(x=(0, 8), z=(6, 19), section='round'),                           # nozzle
                    dict(x=(9, 36), z=(4, 16), section='box', half=4.5, chamfer=1),       # front body
                    dict(x=(36, 73), z=(4, 20), section='box', half=4.5, chamfer=1)],     # receiver and the loop
          frames=[(5582, 5582, 1), (5584, 5584, 1), (5586, 5586, 1), (5626, 5626, 1)],
          length_m=0.50, hud=[(5581, 5586), (5625, 5626)], grip_axis=(0.75, 1.0),
          hold=dict(fist={}, wrist_pitch_deg=WRIST_PITCH),
          grip=dict(x=(50, 64), y=(-3, 3), z=(23, 33)), trigger=dict(x=(46, 47), z=(20, 22)),
          muzzle=dict(x=(0, 1), z=(11, 13)),
          support=dict(x=(22, 34), z=(20, 31)), support_hold=dict(kind='peg'),
          casing=dict(x=(50, 58), y=(-4, -3), z=(7, 10)))
    # reflex sight: the window open between the box's walls, the dot at the front glass
    m.box((36, 49), (-1, 1), (2, 3), None)
    m.box((36, 36), (0, 0), (3, 3), 'red', shade=4)
    m.mark('sight_front', x=(36, 36), y=(0, 0), z=(3, 3))
    m.mark('sight_rear', x=(48, 49), y=(-2, 2), z=(3, 3))
    m.option(sight_zero_m=25)
    m.animate('all', {1: {}, 2: {}})          # frame fire_01 (the flash) with nothing moved
