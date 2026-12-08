"""AMC Squad: Zaxtor's shrink ray (slot 6, his default: ZAXTOR.CON WEAPON_TILE[6] 5386; draw_zax_shrinker in
CODE/WEAP_DISP/WEP_ZAXTOR.CON; picture 5386, 84 x 44 = 4.2 mm a pixel for 350 mm). Traced from the picture (its HUD
tiles are a different drawing, the pickup wins): a white bulb body, a ribbed emitter coil in front between a top and a
bottom prong, a thin trigger under the bulb behind a curved guard, a wooden pistol grip at the back. Widths: the bulb
round (19 voxels), the coil round, the prongs 3, the guard 3, the trigger 3 (narrowed), the grip 7.
Sights: none drawn; the line runs over the top prong's tip and the bulb's crown, so a front post is cut on the centre
line of the prong's tip (x 1-2, row 0) and a notch in the crown's back (x 67-69, row 0), the crown's centre line grooved
between; zeroed at 15 m (a pistol).
Frames per HUD tile (draw_zax_shrinker, weaponcount): 2556 idle and the reload (rest); 2557 the shot and the reload's
end, the whole gun pushed (rest: nothing of it moves, and as the reload shows it too it cannot carry a flash); the
glows 2554 / 2555 and the burst 6240 are drawn over it (2555 mapped to fire_01, never drawn first).
The grip's measured rake is 15 deg (work/t/rake.py 5386 68 83 27 41); no stock, so the wrist pitches 15 deg. A ray:
no casings. One hand."""
RELEASE = True      # meets the bar offline (viewer, sight picture, side check, frames); in-game proof by the coordinator
CONTRACT = 'pistol'
WRIST_PITCH = -15.0
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('amc_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 5386, [dict(x=(60, 64), z=(24, 32), section='box', half=1),                  # trigger
                    dict(x=(44, 59), z=(23, 35), section='box', half=1.5),                # guard
                    dict(x=(66, 83), z=(24, 43), section='box', half=3.5, chamfer=1),     # wooden grip
                    dict(x=(0, 30), z=(0, 8), section='box', half=1.5),                   # top prong
                    dict(x=(0, 47), z=(24, 35), section='box', half=1.5),                 # bottom prong
                    dict(x=(0, 43), z=(9, 23), section='round'),                          # emitter coil
                    dict(x=(44, 83), z=(0, 23), section='round', half=9),                 # bulb
                    dict(x=(0, 83), z=(0, 43), section='box', half=3)],                   # the rest
          frames=[(2555, 2555, 1)],
          length_m=0.35, hud=[(2554, 2557)], grip_axis=(0.27, 1.0),
          hold=dict(fist={}, wrist_pitch_deg=WRIST_PITCH),
          grip=dict(x=(70, 82), y=(-4, 4), z=(27, 41)), trigger=dict(x=(62, 63), z=(26, 30)),
          muzzle=dict(x=(0, 1), z=(13, 21)),
          irons=dict(front=dict(x=(1, 2), top=0), rear=dict(x=(67, 69), top=0), depth=1, zero_m=15))
    m.animate('all', {1: {}, 2: {}})
