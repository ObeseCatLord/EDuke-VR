"""AMC Squad: James's M4 with an under-barrel Masterkey shotgun (slot 9, his default: JAMES.CON "Using the M4+Masterkey
Shotgun?" WEAPON_TILE[9] 5213; draw_m4_shotgun in CODE/WEAP_DISP/WEP_JAMES.CON; picture 5213, 132 x 38 = 6.4 mm a
pixel for 840 mm). Traced from the picture. Widths after the real guns: receivers 7 voxels (45 mm), the handguard and
barrel round, the Masterkey's tube and pump round under them, the carry handle and the front sight tower 5, the
pistol grip 7, the magazine 5, the stock 8, the trigger guard 3.
Sights (HUD 5167: the A2 front post between its ears, the carry handle's rear aperture): as on A.W.O.L.'s M4: the
front post on the centre line (x 26-27, top row 3) between ears at y +-2, the rear aperture plate at the carry
handle's back (x 80-82) with a 1 x 2 hole (rows 2-3), the line's path cut on the centre line through the handle;
zeroed at 50 m.
Frames per HUD tile (draw_m4_shotgun): 5167 idle (rest); 5168 the rifle's flash drawn over it (fire_01, nothing
moves); 5173 recoil (rest); 5169 the rifle's reload, the whole gun raised and turned (no magazine drawn moving:
rest); 5171 / 5172 / 5170 the Masterkey's shot and pump, the gun turned (rest: the pump's travel is not drawn apart
from the turn); 5174 / 5240-5242 are the upgrade's drum overlays (JAMES_UPGRADE 32: another gun, unmapped).
The grip's measured rake is 29 deg (work/t/rake.py), so the wrist pitches 29 deg (the stocked-gun rule).
Casings leave the receiver's right."""
RELEASE = True      # meets the bar offline (viewer, sight picture, side check, frames); in-game proof by the coordinator
CONTRACT = 'shotgun'
WRIST_PITCH = -29.0
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('amc_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 5213, [dict(x=(22, 29), z=(2, 9), section='box', half=2),                           # front sight tower
                    dict(x=(59, 88), z=(1, 7), section='box', half=2),                           # carry handle
                    dict(x=(73, 88), z=(20, 26), section='box', half=1.5),                       # trigger guard, trigger
                    dict(x=(59, 73), z=(25, 31), section='box', half=2.5, chamfer=1),            # magazine
                    dict(x=(82, 96), z=(24, 37), section='box', half=3.5, chamfer=1),            # pistol grip
                    dict(x=(94, 131), z=(9, 25), section='box', half=4, chamfer=1),              # stock
                    dict(x=(0, 22), z=(8, 14), section='round'),                                 # barrel
                    dict(x=(0, 75), z=(15, 24), section='round', half=4),                        # Masterkey tube and pump
                    dict(x=(29, 59), z=(7, 14), section='round', half=4),                        # handguard
                    dict(x=(59, 95), z=(7, 25), section='box', half=3.5, chamfer=1)],            # receivers
          frames=[(5168, 5168, 1)],
          length_m=0.84, hud=[(5167, 5173)], grip_axis=(0.55, 1.0),
          hold=dict(fist={}, wrist_pitch_deg=WRIST_PITCH),
          grip=dict(x=(85, 94), y=(-4, 4), z=(25, 35)), trigger=dict(x=(77, 78), z=(21, 24)),
          muzzle=dict(x=(2, 3), z=(9, 12)),
          support=dict(x=(30, 55), z=(14, 16)), support_hold=dict(kind='cradle', wrist_back_deg=70.0),
          casing=dict(x=(85, 93), y=(-3, -2), z=(10, 14)))
    # front sight: ears at y +-2, the post the centre line from row 3 down
    m.box((22, 29), (-1, 1), (0, 2), None)
    m.box((22, 29), (-1, -1), (3, 3), None); m.box((22, 29), (1, 1), (3, 3), None)
    m.box((26, 27), (0, 0), (3, 5), 'black', shade=3)
    # rear sight: the aperture plate at x 80-82 (y -1..1, rows 1-4) with its hole (y 0, rows 2-3)
    m.box((78, 88), (-1, 1), (0, 3), None)
    m.box((80, 82), (-1, 1), (1, 4), 'black', shade=2)
    m.box((80, 82), (0, 0), (2, 3), None)
    # the line's path: the carry handle's groove and the tower's rear, cut on the centre line
    m.box((28, 79), (0, 0), (0, 3), None)
    m.mark('sight_front', x=(26, 27), y=(0, 0), z=(3, 3))
    m.mark('sight_rear', x=(80, 82), y=(-1, 1), z=(3, 3))
    m.option(sight_zero_m=50)
    m.animate('all', {1: {}, 2: {}})          # frame fire_01 (the flash) with nothing moved
