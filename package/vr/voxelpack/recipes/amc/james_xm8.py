"""AMC Squad: James's XM8 laser rifle (slot 6, his default: JAMES.CON "XM8 Laser rifle" WEAPON_TILE[6] 5214;
draw_laser_xm9 in CODE/WEAP_DISP/WEP_JAMES.CON; picture 5214, 109 x 45 = 6.4 mm a pixel for 700 mm). Traced from
the picture. Widths after the real XM8 compact carbine shape: the receiver 9 voxels (58 mm), the carry-handle rail 5,
the barrel round, the pistol grip 7, the magazine 5, the stock 8, the trigger guard 3.
Sight: the box reflex sight on the handle (x 57-66, rows 0-7: an unmagnified red-dot window, so no scope tags): the
window is open on the centre (y -1..1, rows 1-4) between the frame's sides (y +-2), the red dot is one voxel at the
front glass (x 57, row 3), and the rear mark takes the frame's sides on row 3 at the back (x 65-66), so the line runs
level through the window at the dot; zeroed at 50 m.
Frames per HUD tile (draw_laser_xm9, weaponcount): 5254 idle (rest); 5255 the shot (fire_01, the laser flash; the
glow overlays 5179 / 5227 are not the rifle, unmapped); 5256 recoil / the reload's start (rest); 5231 the reload, the
rifle turned with the battery pack drawn apart (5259): the pack is out (fire_06, the magazine hidden) on 5231.
Casings: a laser, none (no tag_casing). The trigger hand's wrist pitches to the grip's measured 14-deg rake
(work/t/rake.py) so the forearm runs under the deep stock (a little clipping at its bottom edge by the wrist).
The sight picture check lists the window's roof (x 59-64, row 0) above the line: that is the reflex housing over the
window, not on the line (the view through the window is open)."""
RELEASE = True      # meets the bar offline (viewer, sight picture, side check, frames); in-game proof by the coordinator
CONTRACT = 'shotgun'
WRIST_PITCH = -14.0
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('amc_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 5214, [dict(x=(52, 61), z=(24, 40), section='box', half=1.5),                # trigger guard and trigger
                    dict(x=(60, 75), z=(24, 39), section='box', half=3.5, chamfer=1),     # pistol grip
                    dict(x=(38, 53), z=(29, 44), section='box', half=2.5, chamfer=1),     # magazine (battery)
                    dict(x=(76, 108), z=(12, 44), section='box', half=4, chamfer=1),      # stock
                    dict(x=(54, 70), z=(0, 7), section='box', half=2),                    # reflex sight box
                    dict(x=(16, 70), z=(8, 13), section='box', half=2.5, chamfer=1),      # carry handle / rail
                    dict(x=(0, 15), z=(15, 23), section='round'),                         # barrel / muzzle
                    dict(x=(15, 76), z=(14, 38), section='box', half=4.5, chamfer=1)],    # receiver
          frames=[(5255, 5255, 1), (5231, 5231, 6)],
          length_m=0.70, hud=[(5231, 5231), (5254, 5256)], grip_axis=(0.25, 1.0), hold=dict(fist={}, wrist_pitch_deg=WRIST_PITCH),
          grip=dict(x=(64, 72), y=(-4, 4), z=(25, 37)), trigger=dict(x=(55, 56), z=(25, 28)),
          muzzle=dict(x=(0, 1), z=(16, 19)),
          support=dict(x=(20, 36), z=(23, 25)), support_hold=dict(kind='cradle', wrist_back_deg=70.0))
    # reflex sight: the window open between the frame's sides, the dot at the front glass
    m.box((57, 66), (-1, 1), (1, 4), None)
    m.box((57, 57), (0, 0), (3, 3), 'red', shade=4)
    m.mark('sight_front', x=(57, 57), y=(0, 0), z=(3, 3))
    m.mark('sight_rear', x=(65, 66), y=(-2, 2), z=(3, 3))
    m.option(sight_zero_m=50)
    m.assign('mag', (38, 53), (-9, 9), (29, 45))
    G.poses(m, {1: {}, 2: {}, 6: {'mag': dict(hide=True)}, 7: {}})
