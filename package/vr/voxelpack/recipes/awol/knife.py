"""A.W.O.L. combat knife (cur_w 0; loadout icon 5606, 88 x 18; HUD 5120-5141). Traced from the icon: a thin
blade, a cross guard, a round handle. No swing animation (immersive melee comes later)."""
CONTRACT = 'pistol'
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('awol_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 5606, [dict(x=(0, 45), section='box', half=0.8),
                    dict(x=(46, 51), section='box', half=3),
                    dict(x=(52, 87), section='round', half=3)],
          length_m=0.182, hud=[(5120, 5141)],
          grip=dict(x=(54, 86), y=(-3, 3), z=(4, 13)), muzzle=dict(x=(0, 2)))
    # Held in the fist like a hammer: the handle is the grip, the blade stands up out of the fist and leans 25
    # degrees forward (the icon's length runs 65 degrees up from the aim axis; length_m is its extent along that
    # axis, for a 30 cm knife).
    m.option(flash=False, pitch_deg=-65, grip_axis=None, hold_note='a knife: held by its handle in the fist, the blade up and forward')
