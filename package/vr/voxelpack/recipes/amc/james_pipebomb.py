"""AMC Squad: James's pipe bomb (slot 5: JAMES.CON WEAPON_TILE[5] 5215; displayjgrenade in
CODE/WEAP_DISP/WEP_JAMES.CON; picture 5215, 21 x 41 = 2.7 mm a pixel for a 110 mm charge: the size the hand tiles 1498 / 1502 draw it in the fist). Traced from the picture,
standing as it is held: a squared charge (21 px = 56 mm wide, 10 voxels = 27 mm deep, its edges rounded) with the
detonator housing on top.
HUD (displayjgrenade, weaponcount; the hand tiles carry the bomb, C_PIPEBOMB 1498 for James): 1498 / 1502 / 1503 the
bomb held, raised and drawn back (rest); 1504 / 1505 the hand open after the throw: the bomb is gone (fire_10, hidden).
The bionic arm's set (1506-1508 held, 1509-1510 thrown) is mapped the same way. 1499-1501 are the other hand.
Held in the fingers round its lower third (rows 27-40), most of the charge above the hand, as a can is held to
throw (the coordinator, 2026-12-08); `scale_axis=2` makes length_m its height (it had sized the width: built 2x)."""
RELEASE = True      # meets the bar offline (viewer, side check, frames: hidden once thrown); in-game proof by the coordinator
CONTRACT = 'pipebomb'
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('amc_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 5215, [dict(x=(0, 20), z=(0, 40), section='box', half=5, chamfer=2)],
          frames=[(1504, 1505, 10), (1509, 1510, 10)],
          length_m=0.11, hud=[(1498, 1498), (1502, 1510)], grip_axis=(0.0, 1.0),
          hold=dict(fist=dict(r=0.014, half=0.028)),
          grip=dict(x=(0, 20), y=(-5, 5), z=(27, 40)), muzzle=dict(x=(8, 12), z=(0, 1)))
    m.option(upright=True, scale_axis=2)              # length_m is the height (the picture's rows), as the proximity charge
    m.assign('bomb', (0, 20), (-9, 9), (0, 40))          # the whole bomb as one part ('all' moves, it cannot hide)
    G.poses(m, {10: {'bomb': dict(hide=True)}})
