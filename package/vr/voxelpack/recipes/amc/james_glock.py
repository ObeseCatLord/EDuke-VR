"""AMC Squad: James's Glock 18 (slot 1, the default pistol; drawglock in CODE/WEAP_DISP/WEP_JAMES.CON; loadout picture
5210, 52 x 33 = 3.6 mm a pixel for 186 mm; HUD 5120-5124). Traced from the picture. Widths after the real pistol:
slide 7 voxels (25 mm), the dust cover under it 6, the grip 8 (30 mm, raked 22 degrees), trigger guard 3.
Sights: the picture draws the slide's top as one flat row (row 0), so the sights are cut from it as on the real gun
seen from behind (HUD 5120: a white-outlined rear notch, the front post in it): the front post one voxel on the centre
line at x 2-3, the rear blade at x 44-46 with a one-voxel notch, a groove along the centre of row 0 between and
behind them (the slide's top edges stay, so the side view is the picture's); zeroed at 15 m.
Frames per HUD tile (drawglock, weaponcount): 5120 idle and the end of the reload (rest); 5121 the shot (fire_01,
the flash, the slide back 7 voxels = 25 mm); 5122 recoil and empty (fire_03, the slide back); 5123 the reload from
empty, the gun tilted with the slide locked back (fire_03); 5124 the reload with a round in (rest). The reload tiles
are one picture tilted for the whole reload (weaponcount 7-35), so the magazine cannot follow it: it stays in.
The upgraded Glock's tiles (5165-5166, 5183-5185) are a different gun and are not mapped (the game draws them).
Casings leave the ejection port on the slide's right."""
RELEASE = True      # meets the bar offline (viewer, sight picture, side check, frames); in-game proof by the coordinator
CONTRACT = 'pistol'
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('amc_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 5210, [dict(x=(16, 35), z=(11, 20), section='box', half=1.5),                # trigger guard and trigger
                    dict(x=(30, 52), z=(11, 33), section='box', half=4, chamfer=1),       # grip
                    dict(x=(0, 29), z=(10, 13), section='box', half=3, chamfer=1),        # dust cover
                    dict(x=(0, 52), z=(0, 10), section='box', half=3.5, chamfer=1)],      # slide
          frames=[(5121, 5121, 1), (5122, 5123, 3)],
          length_m=0.186, hud=[(5120, 5124)], grip_axis=(0.4, 1.0),
          grip=dict(x=(34, 50), y=(-5, 5), z=(17, 32)), trigger=dict(x=(22, 23), z=(12, 16)), muzzle=dict(x=(0, 1), z=(5, 9)),
          casing=dict(x=(14, 24), y=(-4, -3), z=(2, 5)),
          irons=dict(front=dict(x=(2, 3), top=0), rear=dict(x=(44, 46), top=0), depth=1, zero_m=15))
    m.assign('slide', (0, 49), (-9, 9), (-2, 9))
    G.poses(m, {1: {'slide': dict(move=(7, 0, 0))}, 3: {'slide': dict(move=(7, 0, 0))}, 4: {}})
