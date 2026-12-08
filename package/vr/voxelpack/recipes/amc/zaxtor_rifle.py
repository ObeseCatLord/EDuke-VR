"""AMC Squad: Zaxtor's assault rifle (slot 1, his default: ZAXTOR.CON's last WEAPON_TILE[1] branch 5388 without the
grenade-launcher upgrade; displayzaxrifle in CODE/WEAP_DISP/WEP_ZAXTOR.CON, its "default non gl version"; picture
5388, 139 x 42 = 6.8 mm a pixel for 950 mm). Traced from the picture. Widths after a real HK416-style rifle: the
receiver 7 voxels (48 mm), the handguard and barrel round, the front sight tower 3, the rear sight block 5, the
pistol grip 7, the magazine 5 (its well the receiver's width), the stock 8, the trigger guard 3.
Sights (HUD 2524: an A2-style winged front post, a raised rear sight at the back of the top rail): the front post on
the centre line at x 31 (its top the picture's row 0), the rear notch cut into the rear block's top (row 1, x 80: its
two ears either side, the block's centre above row 2 cleared, the sides kept, so the side view is the picture's);
zeroed at 50 m.
Frames per HUD tile (displayzaxrifle, weaponcount, the non-GL branch): 2524 idle (rest); 2525 the shot with its flash
(fire_01, nothing moves); 2528 the reload's start and end, the rifle turned (rest); 2530 the rifle with the magazine
out (counts 12-35: fire_06, the magazine below the well's lip at row 25 hidden, the well stays; on 12-17 / 30-35 the magazine tile 2529 is drawn over it in the hand,
but 2530 is drawn first, so it picks the frame); 2529 itself is mapped at rest. The upgrade tiles (the grenade
launcher 5431-5440, ZAXTOR_UPGRADE 1; the glow 5434-5436, ZAXTOR_UPGRADE 2) are not mapped.
The grip's measured rake is 29 deg (work/t/rake.py 5388 89 101 22 33, mid line, the guard junction left out), so the wrist
pitches 29 deg (the stocked-gun rule).
Casings leave the receiver's right behind the magazine well."""
RELEASE = True      # meets the bar offline (viewer, sight picture, side check, frames); in-game proof by the coordinator
CONTRACT = 'shotgun'
WRIST_PITCH = -29.0
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('amc_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 5388, [dict(x=(66, 79), z=(26, 41), section='box', half=2.5, chamfer=1),     # magazine (below the well's lip)
                    dict(x=(80, 86), z=(21, 27), section='box', half=1.5),                # trigger guard and trigger
                    dict(x=(87, 101), z=(21, 34), section='box', half=3, chamfer=1),      # pistol grip
                    dict(x=(101, 138), z=(9, 27), section='box', half=4, chamfer=1),      # stock
                    dict(x=(30, 35), z=(0, 4), section='box', half=1.5),                  # front sight tower
                    dict(x=(76, 91), z=(0, 4), section='box', half=2),                    # rear sight block
                    dict(x=(0, 15), z=(9, 16), section='round'),                          # barrel and muzzle device
                    dict(x=(16, 66), z=(5, 16), section='round', half=4),                 # handguard
                    dict(x=(66, 101), z=(5, 21), section='box', half=3.5, chamfer=1)],    # receiver
          frames=[(2525, 2525, 1), (2530, 2530, 6)],
          length_m=0.95, hud=[(2524, 2525), (2528, 2530)], grip_axis=(0.55, 1.0),
          hold=dict(fist={}, wrist_pitch_deg=WRIST_PITCH),
          grip=dict(x=(89, 99), y=(-4, 4), z=(23, 33)), trigger=dict(x=(85, 86), z=(22, 23)),
          muzzle=dict(x=(0, 1), z=(11, 13)),
          support=dict(x=(30, 60), z=(14, 16)), support_hold=dict(kind='cradle', wrist_back_deg=70.0),
          casing=dict(x=(70, 78), y=(-3, -2), z=(8, 11)),
          irons=dict(front=dict(x=(31, 31), top=0), rear=dict(x=(80, 80), top=1), depth=1, zero_m=50))
    m.box((76, 91), (0, 0), (0, 1), None)       # the rear block's centre above the notch: open, its sides kept
    m.assign('mag', (66, 79), (-9, 9), (26, 42))
    G.poses(m, {1: {}, 2: {}, 6: {'mag': dict(hide=True)}, 7: {}})
