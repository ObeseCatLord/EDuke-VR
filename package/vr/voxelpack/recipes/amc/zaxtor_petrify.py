"""AMC Squad: Zaxtor's petrify ray (slot 9, his default: ZAXTOR.CON's last WEAPON_TILE[9] branch 5385, "Petrify ray";
draw_petrify / petrify_draw in CODE/WEAP_DISP/WEP_ZAXTOR.CON; picture 5385, 66 x 40 = 6.8 mm a pixel for 450 mm).
Traced from the picture: a three-armed claw round the emitter at the front, a yellow drum, the blue housing, the
trigger guard loop and a near-upright grip. Widths: the claw's arms 3 voxels (the top arm on the centre line, the
picture's lower arm as two arms either side, y +-4: three arms, so the 40 / 80-deg steps loop), the drum round, the housing 13, the guard 3, the trigger 3 (narrowed), the grip 7.
Sights: none drawn; the line runs over the housing's crown, so a front post is cut on the centre line at the crown's
front edge (x 45-46, row 1) and a notch on the same row (row 1) in the raised hump at its back
(x 56-58, the hump's centre above it opened, its sides kept: the line is level, the gun is not pitched by it), the hump's centre grooved
behind it; zeroed at 25 m.
Frames per HUD tile (draw_petrify, weaponcount; petrify_draw turns the claw by a counter while idle): 2552 the claw at
rest (rest), 2551 turned a third of the way to the next arm (fire_05, 40 deg about the emitter's axis), 2550 two
thirds (fire_06, 80 deg); 2553 the shot, lit (fire_01, nothing moves); the glow 2549 is drawn over it (unmapped).
The grip is near upright (3 deg, work/t/rake.py 5385 54 64 23 37); the wrist pitches 3 deg. A ray: no casings. One
hand."""
RELEASE = True      # meets the bar offline (viewer, sight picture, side check, frames); in-game proof by the coordinator
CONTRACT = 'pistol'
WRIST_PITCH = -3.0
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('amc_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 5385, [dict(x=(51, 54), z=(24, 28), section='box', half=1),                  # trigger
                    dict(x=(43, 50), z=(19, 36), section='box', half=1.5),                # guard loop
                    dict(x=(51, 65), z=(19, 39), section='box', half=3.5, chamfer=1),     # grip
                    dict(x=(0, 26), z=(0, 9), section='box', half=1.5),                   # claw: the top arm, centred
                    dict(x=(0, 26), z=(16, 24), section='box', half=1.5, y=(4, -4)),      # the two lower arms either side
                    dict(x=(0, 26), z=(10, 15), section='round'),                         # the emitter between them
                    dict(x=(27, 41), z=(0, 21), section='round'),                         # yellow drum
                    dict(x=(42, 65), z=(0, 21), section='box', half=6.5, chamfer=2),      # blue housing
                    dict(x=(0, 65), z=(0, 39), section='box', half=3)],                   # the rest
          frames=[(2553, 2553, 1), (2551, 2551, 5), (2550, 2550, 6)],
          length_m=0.45, hud=[(2550, 2553)], grip_axis=(0.05, 1.0),
          hold=dict(fist={}, wrist_pitch_deg=WRIST_PITCH),
          grip=dict(x=(55, 63), y=(-4, 4), z=(23, 37)), trigger=dict(x=(52, 53), z=(25, 27)),
          muzzle=dict(x=(0, 1), z=(10, 14)),
          irons=dict(front=dict(x=(45, 46), top=1), rear=dict(x=(56, 58), top=1), depth=1, zero_m=25))
    m.box((56, 61), (0, 0), (0, 0), None)       # the hump's centre above the notch: open, its sides kept (a level line)
    m.assign('claw', (0, 26), (-9, 9), (0, 24))
    piv = (13, 0, 12.5)
    G.poses(m, {1: {}, 2: {}, 5: {'claw': dict(rot=('x', 40, piv))}, 6: {'claw': dict(rot=('x', 80, piv))}, 7: {}})
