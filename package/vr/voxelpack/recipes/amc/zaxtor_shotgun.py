"""AMC Squad: Zaxtor's pump shotgun (slot 2, his default: ZAXTOR.CON's last WEAPON_TILE[2] branch 11107; draw_z_shotgun
in CODE/WEAP_DISP/WEP_ZAXTOR.CON; picture 11107, 144 x 36 = 5.6 mm a pixel for 800 mm). Traced from the picture: a
pistol-grip pump gun with a box magazine, the barrel in a vented heat shield over the vented magazine tube, the pump
forend (x 18-56, rows 11-21) on the tube. Widths: the barrel shroud and the tube round, the forend 9 voxels (50 mm),
the receiver 8, the box magazine 5, the pistol grip 7, the trigger guard 3.
Sights: the picture's front bead (row 0, x 5-8) is the front sight (the post its centre, x 6-7); the rear notch is cut
in the receiver's flat top (row 0) at its back (x 111-113), and row 0's centre line is grooved between them (the edges
stay, so the side view is the picture's); zeroed at 25 m.
Frames per HUD tile (draw_z_shotgun, weaponcount; the flame-breath mode, kickbackpic_2, draws only 11108 and its
flash): 11108 idle, the shot (counts 2-3, the flash 16114 / 3605 and 11109 drawn over it: 11108 first, so fire_01
there is not reached; the flash frame is keyed to 11109 for a reader that takes it) and the end of the cycle (rest);
the pump stroke: 11110 (counts 4-5, 18-21) the pump a third back (fire_05, 4 voxels = 22 mm), 11111 (6-8, 14-17) two
thirds (fire_06, 8 voxels), 11112 (9-13) fully back (fire_07, 12 voxels = 67 mm); a gunmetal core fills the tube under
the forend so the stroke shows the tube, not a hole. The off hand stays where it holds the forend at rest (hands
never move).
No stock: the wrist pitches to the grip's measured 37-deg rake (work/t/rake.py 11107 118 143 23 34, mid line).
Casings (shells) leave the receiver's right."""
RELEASE = True      # meets the bar offline (viewer, sight picture, side check, frames); in-game proof by the coordinator
CONTRACT = 'shotgun'
WRIST_PITCH = -37.0
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('amc_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 11107, [dict(x=(97, 117), z=(19, 24), section='box', half=1.5),              # trigger guard and trigger
                     dict(x=(113, 143), z=(19, 35), section='box', half=3.5, chamfer=1),  # pistol grip
                     dict(x=(76, 96), z=(19, 34), section='box', half=2.5, chamfer=1),    # box magazine
                     dict(x=(18, 56), z=(11, 21), section='box', half=4.5, chamfer=2),    # pump forend
                     dict(x=(0, 71), z=(0, 7), section='round'),                          # barrel in its heat shield
                     dict(x=(0, 71), z=(8, 21), section='round', half=3.5),               # magazine tube and the gap
                     dict(x=(72, 143), z=(0, 18), section='box', half=4, chamfer=1)],     # receiver
           frames=[(11109, 11109, 1), (11110, 11110, 5), (11111, 11111, 6), (11112, 11112, 7)],
           length_m=0.80, hud=[(11108, 11112)], grip_axis=(0.75, 1.0),
           hold=dict(fist={}, wrist_pitch_deg=WRIST_PITCH),
           grip=dict(x=(118, 138), y=(-4, 4), z=(23, 34)), trigger=dict(x=(113, 114), z=(19, 21)),
           muzzle=dict(x=(0, 1), z=(2, 6)),
           support=dict(x=(24, 50), z=(18, 20)), support_hold=dict(kind='cradle', wrist_back_deg=70.0),
           casing=dict(x=(76, 90), y=(-4, -3), z=(4, 8)),
           irons=dict(front=dict(x=(6, 7), top=0), rear=dict(x=(111, 113), top=0), depth=1, zero_m=25))
    m.assign('pump', (18, 56), (-9, 9), (11, 21))
    m.cyl('x', (0, 13.5), 2.5, (18, 56), 'gunmetal')          # the tube under the forend (body: shows on the stroke)
    G.poses(m, {1: {}, 2: {}, 5: {'pump': dict(move=(4, 0, 0))}, 6: {'pump': dict(move=(8, 0, 0))},
                7: {'pump': dict(move=(12, 0, 0))}, 8: {}})
