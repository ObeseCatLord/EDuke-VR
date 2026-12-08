"""A.W.O.L. combat knife (cur_w 0; loadout icon 5606, 88 x 18 = 2 mm a pixel; HUD 5120-5141). Traced from the icon:
a blade 3 voxels thick at the spine (6 mm), the cross guard 11 wide (22 mm), the handle round (as thick as it is high,
20 mm), so it reads as a knife from above and behind too. Nothing moves on a fixed blade (the HUD tiles only swing the
arm: every tile shows rest; the VR swing melee drives the stab). Held in the fist like the forward slash, HUD 5124-5127: the handle in a
closed hand, the blade up and forward; the documented exception to the bore-along-the-forearm rule."""
RELEASE = True      # meets the bar offline (viewer, sight picture, frames, sheet; see the ledger); in-game proof by the coordinator
CONTRACT = 'pistol'
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('awol_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 5606, [dict(x=(0, 45), section='box', half=1, chamfer=1),
                    dict(x=(46, 51), section='box', half=5, chamfer=1),
                    dict(x=(52, 87), section='round')],
          length_m=0.182, hud=[(5120, 5141)],
          grip=dict(x=(54, 86), y=(-3, 3), z=(4, 13)), muzzle=dict(x=(0, 2)))
    # Held in the fist like a hammer: the handle is the grip, the blade stands up out of the fist and leans 25
    # degrees forward (the icon's length runs 65 degrees up from the aim axis; length_m is its extent along that
    # axis, for a 30 cm knife).
    m.option(flash=False, pitch_deg=-65, grip_axis=None, hold_note='a knife: held by its handle in the fist, the blade up and forward')
