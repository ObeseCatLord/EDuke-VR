"""A.W.O.L. RPG-7 (cur_w 6; loadout icon 5605, 189 x 34; HUD 5500-5538). Traced from the icon: a round tube and
warhead (each column a circle), the grips 5 wide. An RPG-7's trigger grip is the FORWARD one and the rear grip
is the off hand's, so this hold is the reverse of the usual rule."""
CONTRACT = 'rpg'
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('awol_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 5605, [dict(x=(0, 188), section='round', small=2.5)],
          length_m=1.30, hud=[(5500, 5538)],
          grip=dict(x=(74, 86), y=(-2, 2), z=(16, 32)), trigger=dict(x=(72, 74), z=(12, 16)), muzzle=dict(x=(0, 3)),
          support=dict(x=(102, 106), z=(14, 26)),
          note="an RPG-7's trigger grip is the forward one; the rear grip is the off hand's")
