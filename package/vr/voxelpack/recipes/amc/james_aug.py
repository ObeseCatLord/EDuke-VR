"""AMC Squad: James's Steyr AUG (slot 7, his default rifle: JAMES.CON "Steyr AUG?" WEAPON_TILE[7] 5218; draw_steyr_aug
in CODE/WEAP_DISP/WEP_JAMES.CON; picture 5218, 119 x 43 = 6.6 mm a pixel for 790 mm). Traced from the picture.
Widths after the real rifle: the bullpup stock 9 voxels (60 mm), the barrel round, the optic's tube round on two
legs 3 wide, the big trigger guard 3, the pistol grip 7, the fore grip 5, the magazine 5.
Optic: the AUG's 1.5x scope in its carry handle (the game uses it: draw_steyr_aug's `scope` mode), so the model has
`tag_scope` at the objective lens (the tube's front, x 47-49) and `tag_scope_eye` at the eyepiece (x 80-82), both on
the tube's axis (rows 1-3). The housing's emergency iron sights on top (as on the real A1) are cut from the tube's flat
top row: a post at x 50-51, a notch at x 79-81, the centre line of row 0 cleared between them; zeroed at 50 m.
Frames per HUD tile (draw_steyr_aug, weaponcount): 12146 idle (rest), 12147 the shot's flash drawn over it (fire_01,
nothing moves), 12148 recoil (rest), 12149 / 12150 the reload, the rifle turned and tilted with nothing drawn moving
(rest). 12145 is the sling, not the rifle (unmapped).
Trigger hand on the pistol grip, off hand on the fore grip. Wrist pitch: the grip's measured rake is only 8 deg
(work/t/rake.py), which leaves the forearm inside the bullpup stock behind the grip; 20 deg is the least that runs it
under the stock (the coordinator's rule for stocked guns: the forearm clears the stock; yaw and roll 0). Casings leave the stock's right side."""
RELEASE = True      # meets the bar offline (viewer, sight picture, side check, frames); in-game proof by the coordinator
CONTRACT = 'shotgun'
WRIST_PITCH = -20.0
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('amc_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 5218, [dict(x=(79, 93), z=(19, 42), section='box', half=2.5, chamfer=1),     # magazine
                    dict(x=(58, 76), z=(19, 35), section='box', half=3.5, chamfer=1),     # pistol grip
                    dict(x=(47, 82), z=(16, 36), section='box', half=1.5),                # trigger guard
                    dict(x=(31, 40), z=(16, 33), section='box', half=2.5, chamfer=1),     # fore grip
                    dict(x=(47, 83), z=(0, 4), section='round'),                          # optic tube
                    dict(x=(40, 66), z=(5, 10), section='box', half=1.5),                 # optic legs
                    dict(x=(0, 31), z=(11, 15), section='round'),                         # barrel
                    dict(x=(31, 119), z=(9, 36), section='box', half=4.5, chamfer=1)],    # receiver and stock
          frames=[(12147, 12147, 1)],
          length_m=0.79, hud=[(12146, 12150)], grip_axis=(0.14, 1.0),
          hold=dict(fist={}, wrist_pitch_deg=WRIST_PITCH),
          grip=dict(x=(62, 72), y=(-4, 4), z=(21, 33)), trigger=dict(x=(59, 60), z=(20, 22)),
          muzzle=dict(x=(0, 1), z=(11, 15)),
          support=dict(x=(33, 37), z=(18, 30)), support_hold=dict(kind='peg'),
          casing=dict(x=(88, 98), y=(-4, -3), z=(11, 14)),
          irons=dict(front=dict(x=(50, 51), top=0), rear=dict(x=(79, 81), top=0), depth=1, zero_m=50))
    m.mark('scope', x=(47, 48), y=(0, 0), z=(2, 2))
    m.mark('scope_eye', x=(81, 82), y=(0, 0), z=(2, 2))
    m.animate('all', {1: {}, 2: {}})          # frame fire_01 (the flash) with nothing moved
