"""AMC Squad: James's MP7 (slot 3, his default SMG: JAMES.CON "Using the MP7?" WEAPON_TILE[3] 5211; draw_mp7 in
CODE/WEAP_DISP/WEP_JAMES.CON; picture 5211, 73 x 48 = 4.66 mm a pixel for 340 mm with the stock pushed in).
Traced from the picture. Widths after the real gun: the upper receiver with its rails 11 voxels (51 mm), the barrel
round, the pistol grip 7 (the magazine rides in it, 6 below it), the trigger guard 3, the stock's butt plate 8.
Sights (HUD 5155: a flip-up post at the front of the top rail, a flip-up rear sight at its back): cut from the
picture's flat top row (row 0, x 12-60): the front post one voxel on the centre line at x 12-13, the rear sight at
x 57-60 with a one-voxel notch, the centre line of row 0 cleared between and behind them (the rail's edges stay, so
the side view is the picture's); zeroed at 25 m. (The real rear sight is a rotary aperture; a notch of the same width
gives the same line.)
Frames per HUD tile (draw_mp7, weaponcount; `gun_firemode_two & 2048` draws the suppressed set 5159-5161, mapped
like the plain one): 5155 / 5159 idle, recoil and the end of the reload (rest); 5156 the shot (fire_01, the flash;
the suppressed shot is drawn on 5159); 5157 / 5160 and 5158 / 5161 the reload: the whole gun tilted with the
magazine in its grip, so nothing can follow it (rest).
Casings leave the ejection port on the receiver's right."""
RELEASE = True      # meets the bar offline (viewer, sight picture, side check, frames); in-game proof by the coordinator
CONTRACT = 'shotgun'
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('amc_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 5211, [dict(x=(27, 36), z=(13, 19), section='box', half=1.5),                # trigger guard and trigger
                    dict(x=(35, 50), z=(31, 47), section='box', half=3, chamfer=1),       # magazine below the grip
                    dict(x=(36, 51), z=(12, 31), section='box', half=3.5, chamfer=1),     # pistol grip
                    dict(x=(51, 72), z=(3, 25), section='box', half=4, chamfer=1),        # stock: rods and butt plate
                    dict(x=(0, 6), z=(8, 11), section='round'),                           # barrel / muzzle
                    dict(x=(6, 51), z=(0, 13), section='box', half=5.5, chamfer=1)],      # upper receiver and rails
          frames=[(5156, 5156, 1)],
          length_m=0.34, hud=[(5155, 5161)], grip_axis=(0.15, 1.0),
          grip=dict(x=(39, 49), y=(-4, 4), z=(14, 30)), trigger=dict(x=(31, 32), z=(14, 17)),
          muzzle=dict(x=(0, 1), z=(8, 11)),
          support=dict(x=(10, 24), z=(11, 13)), support_hold=dict(kind='cradle', wrist_back_deg=70.0),
          casing=dict(x=(32, 40), y=(-6, -5), z=(3, 6)),
          irons=dict(front=dict(x=(12, 13), top=0), rear=dict(x=(57, 60), top=0), depth=1, zero_m=25))
    m.animate('all', {1: {}, 2: {}})          # frame fire_01 (the flash) with nothing moved; back at rest by fire_02
