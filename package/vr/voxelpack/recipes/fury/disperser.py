"""Ion Fury's Disperser (weapon 2; voxel 224_SHOTGUN of fury.grp, 135 x 27 x 48; HUD 5954-5976). A revolving-drum
combat shotgun. Ion Fury's own pickup voxel; on it the drum's four shell tubes (x 66-95, either side of the frame) are the moving part: it turns
a chamber on the shot (HUD 5957-5961, 15 degrees a tile) and a little as each shell goes in on the reload (5969-5975,
where the free hand feeds it); the hands never move. Frames 5-16: none of them a muzzle-flash frame of the shotgun
contract (1-4). Trigger hand on the pistol grip, off hand on the fore grip.
"""
CONTRACT = 'shotgun'
RELEASE = True      # done: see the ledger (spritematch, validate, hold checked offline)
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('fury_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, '224_SHOTGUN', length_m=0.80, hud=[(5954, 5976)],
          trigger=dict(x=(109, 111), y=(-2, 2), z=(26, 29)),
          hold=dict(fist=dict(r=0.020, half=0.014), fit_index=True, palm_sink=0.001, slide_up=0.008),
          grip=dict(x=(114, 128), y=(-2, 2), z=(30, 45)), grip_axis=(0.55, 1.0),
          muzzle=dict(x=(0, 2), z=(8, 17)),
          support=dict(x=(25, 35), z=(28, 44)), support_hold=dict(kind='peg'),
          parts=[('drum', (66, 95), (-13, -4), (12, 32)), ('drum', (66, 95), (4, 13), (12, 32))],   # the four tubes, not the frame
          frames=[(5957, 5957, 5), (5958, 5958, 6), (5959, 5959, 7), (5960, 5960, 8), (5961, 5961, 10),
                  (5969, 5970, 11), (5971, 5972, 12), (5973, 5974, 14), (5975, 5975, 16)])
    turn = lambda deg: {'drum': dict(rot=('x', deg, (80.0, 0.0, 21.5)))}
    G.poses(m, {5: turn(15), 6: turn(30), 7: turn(45), 8: turn(60), 10: turn(75),
                11: turn(30), 12: turn(60), 14: turn(30), 16: turn(60)})
