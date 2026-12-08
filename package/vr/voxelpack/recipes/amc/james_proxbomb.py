"""AMC Squad: James's proximity charge (slot 8, his default: JAMES.CON WEAPON_TILE[8] 5217; drawjamesprox in
CODE/WEAP_DISP/WEP_JAMES.CON; picture 5217, 61 x 30 = 3.3 mm a pixel for a 200 mm bundle). Traced from the picture:
a bundle of dynamite sticks taped round a detonator (16 voxels = 53 mm deep, its edges rounded).
HUD (drawjamesprox, weaponcount): 5470 the charge held upright in the palm (bionic arm 19865), with its blinking light
overlays 5471 / 5472 (rest); 5175 / 1504 (bionic 1510 / 1509) the empty hand once it is placed (fire_10, hidden).
Held like the HUD shows it: traced lying, then stood up (the picture's length becomes the height) and held upright in
the fist round its middle, like the base game's pipe bomb."""
RELEASE = True      # meets the bar offline (viewer, side check, frames: hidden once placed); in-game proof by the coordinator
CONTRACT = 'pipebomb'
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('amc_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    if not m.trace(5217, [dict(x=(0, 60), z=(0, 29), section='box', half=8, chamfer=3)]):
        raise RuntimeError("AMC Squad's art is not available (EDUKE32_GAME_AMC)")
    m.stand_up()                                          # the bundle upright in the fist, as HUD 5470 holds it
    m.mark('grip', x=(-26, -4), y=(-8, 8), z=(18, 42))
    m.mark('muzzle', x=(-20, -10), z=(0, 1))
    m.option(length_m=0.20, scale_axis=2, upright=True, grip_axis=(0.0, 1.0), hold=dict(fist=dict(r=0.027, half=0.05)),
             hud_tiles=G.hud_ranges([(a, b, 'rest') for a, b in ((1504, 1504), (1509, 1510), (5175, 5175), (5470, 5472),
                                                                  (19865, 19865))]
                                    + [(a, b, 'fire_10') for a, b in ((5175, 5175), (1504, 1504), (1509, 1510))]))
    m.assign('bomb', (-40, 10), (-12, 12), (-5, 65))     # the whole charge as one part, hidden once placed
    G.poses(m, {10: {'bomb': dict(hide=True)}})
