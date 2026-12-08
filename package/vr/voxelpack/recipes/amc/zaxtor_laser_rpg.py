"""AMC Squad: Zaxtor's laser RPG (slot 4, his default: ZAXTOR.CON's last WEAPON_TILE[4] branch 5443, "laser rpg?";
draw_z_rpg in CODE/WEAP_DISP/WEP_ZAXTOR.CON; picture 5443, 131 x 46 = 7.3 mm a pixel for 950 mm). Traced from the
picture: a shoulder launcher with a round red-lensed emitter at the front, a blue vertical fore grip under it, the
body with a tall front sight post on top, a pistol grip whose blue strut loops back up to the body, a tube running
back to a boxed rear end with the rear sight trough on top and a shoulder brace hanging under it. Widths: the emitter
round (17 voxels across), the body 9, the rear box 9, the tube round, the pistol grip 7, the strut and the brace 5,
the fore grip 5, the rear sight trough 5.
Sights (HUD 2544: the tall post near the emitter, the rear trough's ears close to the eye): the front post on the
centre line at x 65-66 (its top the picture's row 1), the rear notch cut in the trough's top (row 3) at its back ears
(x 109-111), the trough's centre grooved; zeroed at 50 m. No optic (draw_z_rpg has no scope mode): no scope tags.
Frames per HUD tile (draw_z_rpg, weaponcount; MAGIC_UPGRADE's orb 12003 is drawn over it, unmapped): 2544 idle,
recoil and the reload's tilt (rest); 2545 the shot (fire_01, nothing moves; the flash sprites 16114 / 18143-18144 are
drawn first and are not the launcher).
The grip's measured rake is 16 deg (work/t/rake.py 5443 31 46 24 38, mid line); the forearm at 16 deg runs under the
rear brace, so the wrist pitches 16 deg. Off hand on the fore grip (peg). A laser: no casings."""
RELEASE = True      # meets the bar offline (viewer, sight picture, side check, frames); in-game proof by the coordinator
CONTRACT = 'rpg'
WRIST_PITCH = -16.0
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('amc_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 5443, [dict(x=(31, 46), z=(23, 44), section='box', half=3, chamfer=1),      # pistol grip and its foot
                    dict(x=(47, 58), z=(17, 41), section='box', half=2),                  # the grip's strut
                    dict(x=(0, 10), z=(23, 39), section='box', half=2.5, chamfer=1),      # fore grip
                    dict(x=(97, 113), z=(17, 31), section='box', half=2),                 # shoulder brace
                    dict(x=(63, 68), z=(0, 3), section='box', half=1),                    # front sight post
                    dict(x=(97, 113), z=(3, 5), section='box', half=2),                   # rear sight trough
                    dict(x=(0, 17), z=(0, 16), section='round'),                          # emitter
                    dict(x=(97, 130), z=(3, 16), section='box', half=4, chamfer=1),       # rear box
                    dict(x=(76, 96), z=(3, 16), section='round'),                         # tube
                    dict(x=(0, 130), z=(0, 45), section='box', half=4.5, chamfer=1)],     # body
          frames=[(2545, 2545, 1)],
          length_m=0.95, hud=[(2544, 2545)], grip_axis=(0.29, 1.0),
          hold=dict(fist={}, wrist_pitch_deg=WRIST_PITCH),
          grip=dict(x=(33, 42), y=(-4, 4), z=(24, 37)), trigger=dict(x=(30, 31), z=(21, 23)),
          muzzle=dict(x=(0, 1), z=(7, 11)),
          support=dict(x=(2, 8), z=(24, 36)), support_hold=dict(kind='peg'),
          irons=dict(front=dict(x=(65, 66), top=1), rear=dict(x=(109, 111), top=3), depth=1, zero_m=50))
    m.animate('all', {1: {}, 2: {}})          # frame fire_01 (the shot) with nothing moved
