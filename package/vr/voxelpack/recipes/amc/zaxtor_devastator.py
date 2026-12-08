"""AMC Squad: Zaxtor's rocket pistol (slot 7, his default: ZAXTOR.CON's last WEAPON_TILE[7] branch 5464; DISP_zaxdevi in
CODE/WEAP_DISP/WEP_ZAXTOR.CON, always one in each hand; picture 5464, 78 x 45 = 5.1 mm a pixel for 400 mm). Traced from
the picture: a chunky pistol with a ringed round launcher drum in front, green-lit body panels, a front post and a
rear sight hump on top, the trigger guard under the body and a near-upright grip. Widths: the drum round (13 voxels),
the body 11, the grip 7, the guard 3, the sight post 3 (narrowed), the rear hump 5.
Sights (HUD 2510: the post on the front top): the front post on the centre line at x 6-7 (row 0), the rear notch cut in
the hump's top (x 62-64, row 0); zeroed at 25 m.
Frames per HUD tile (DISP_zaxdevi, weaponcount): 2510 idle (rest); 2511 the shot, lit (fire_01, nothing moves). Both
guns are drawn every frame, the right first (2510 / 2511 at angle 0), the left mirrored (flag 4) at angle 1024: the
map's first-drawn rule follows the right gun; when only the left fires (ALT_DEVI_CYCLE) the right's 2510 keeps it at
rest. A second, left-hand gun is the engine's side (the vr-akimbo plan).
The grip is near upright (its rear edge 1 deg, the lower front 0, work/t/rake.py 5464 54 74 31 44); the wrist pitches
5 deg. Rockets: no casings. One hand."""
RELEASE = True      # meets the bar offline (viewer, sight picture, side check, frames); in-game proof by the coordinator
CONTRACT = 'pistol'
WRIST_PITCH = -5.0
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('amc_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 5464, [dict(x=(4, 9), z=(0, 2), section='box', half=1),                      # front post
                    dict(x=(56, 69), z=(0, 2), section='box', half=2),                    # rear sight hump
                    dict(x=(44, 54), z=(26, 36), section='box', half=1.5),                # trigger guard, trigger
                    dict(x=(55, 73), z=(26, 44), section='box', half=3.5, chamfer=1),     # grip
                    dict(x=(0, 18), z=(3, 26), section='round', half=6.5),                # launcher drum
                    dict(x=(0, 43), z=(22, 36), section='box', half=4, chamfer=1),        # lower front
                    dict(x=(0, 77), z=(0, 36), section='box', half=5.5, chamfer=1)],      # body
          frames=[(2511, 2511, 1)],
          length_m=0.40, hud=[(2510, 2511)], grip_axis=(0.09, 1.0),
          hold=dict(fist={}, wrist_pitch_deg=WRIST_PITCH),
          grip=dict(x=(60, 71), y=(-4, 4), z=(30, 43)), trigger=dict(x=(48, 49), z=(29, 31)),
          muzzle=dict(x=(0, 1), z=(8, 20)),
          irons=dict(front=dict(x=(6, 7), top=0), rear=dict(x=(62, 64), top=0), depth=1, zero_m=25))
    m.animate('all', {1: {}, 2: {}})
