"""Duke's Expander (weapon 11, Atomic Edition; HUD 2554 / 2555; pickup 32).

The Shrinker's cradle with a red-orange crystal, red lamps and a small grey dish on a stalk at the rear left
(the microwave emitter). Original work, procedural shapes only; the body is shrinker.py's.

Moving parts (counters = kickback_pic): the shot is on 3; the crystal pulses on 1-5.
"""
import importlib.util
from pathlib import Path


def build(m):
    spec = importlib.util.spec_from_file_location('recipe_base_shrinker_body', Path(__file__).with_name('shrinker.py'))
    shrinker = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(shrinker)
    if shrinker.traced(m, tile=32, z0=20, crystal=(130, 134, 138, 141, 200, 208, 216), lamp='red', pulse=range(1, 6), dish_y=8):
        m.box((40, 42), (7, 9), (18, 21), 'steel')           # the dish's stalk, on the left rail (HUD 2554)               # pickup 32 (99 x 50): the dish stands 20 rows above the body
        m.anim['all'] = {}
        m.animate('all', {3: dict(move=(2, 0, 0)), 4: dict(move=(1, 0, 0)), 5: {}})
        m.option(flash_colours=((255, 230, 180), (240, 90, 40)))
        return
    shrinker.body(m, [130, 134, 138, 141, 200, 208, 216], 'red')
    m.cyl('z', (58, 6), 0.9, (-13, -5), 'steel')                           # stalk
    m.ellipsoid((57, 6, -17), (1.6, 6.5, 6.5), 'silver')                   # dish, facing forward
    m.ellipsoid((55.6, 6, -17), (1.2, 5.6, 5.6), None)
    m.line((56, 6, -17), (52, 6, -17), 0.6, 'steel')                       # feed
    m.anim['crystal'] = {}
    m.anim['all'] = {}
    m.animate('crystal', {k: dict(move=(0, 0, -1 if k % 2 else 0)) for k in range(1, 6)})
    m.animate('all', {3: dict(move=(2, 0, 0)), 4: dict(move=(1, 0, 0)), 5: {}})
    m.option(flash_colours=((255, 230, 180), (240, 90, 40)))
