"""Life's a Beach Voodoo Ring, red eye (reskin of the expander; HUD 2554-2555).

The same skull ring as the shrinker's (recipes/vacation/shrinker.py: worn on the middle finger of the fist, two
bone charms on cords), but the skull's eye is red and its shot flashes red. Original parts only
(parts/voodoo_ring_*.vox; this recipe paints the eye); nothing from Voxel Duke.
"""
import importlib.util
from pathlib import Path

_spec = importlib.util.spec_from_file_location('recipe_vacation_shrinker_ring', Path(__file__).with_name('shrinker.py'))
_ring = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(_ring)


def build(m):
    _ring.build(m, eye='red')
