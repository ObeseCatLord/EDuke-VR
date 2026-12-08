"""Alien Armageddon Eviscerator (family eviscerator; HUD 22263-22266, pickup 22262).

An alien plasma gun: a round black body with olive rings and a smaller drum on top, bright green carapace
plates over it (a front plate with a copper band and serrated edges rising from the barrel, a hood over the
back, as the HUD frames show them from behind), yellow vents under the plates' edges, angular grey flank
housings with copper bevels, a long flat two-tined prong for a barrel (green blade over a dark rail, the
emitter between them) and an olive loop handle behind the body, held by its rear bar with the trigger inside
the loop (the loop is drawn larger than the pickup's, so that a hand fits it). All original parts (parts/eviscerator_*.vox, drawn by parts/src/eviscerator.py); nothing from Voxel
Duke or AA's voxels.
That is by_hand(), used without the AA install; with it the model is AA's pickup sprite traced (AA has no voxel
for it) with hand-set sections.
"""

RELEASE = True      # done (2026-12-08): pickup traced with hand-set sections, grip, HUD tiles (model viewer)
AATRACE = 22262      # AA's pickup sprite (no AA voxel exists): traced by build() with hand-set sections
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)

# The automatic trace (build_recipes.auto_trace_aa) took the shoulder stock / a magazine for the grip: the
# trigger hand's grip (and the off hand's support) set by hand, in the traced sprite's pixels
AUTO_MARKS = dict(grip=dict(x=(99, 107), z=(10, 26)))


def by_hand(m):
    m.part('eviscerator_body')
    m.part('eviscerator_prong')
    m.part('eviscerator_plates')
    m.part('eviscerator_handle')
    m.glow((3, 4), (-1, 1), (6, 6))
    m.mark('grip', x=(58, 64), y=(-2, 2), z=(7, 17))
    m.mark('trigger', x=(51, 52), z=(7, 10))
    m.mark('muzzle', x=(0, 4), y=(-3, 3), z=(4, 8))
    m.mark('support', x=(28, 38), z=(9, 14))
    m.option(flash_colours=((255, 235, 200), (255, 70, 30)))


def build(m):
    # Pickup 22262 (110 x 29, muzzle left) traced: the flat two-tined prong (x 0-40) a thin chamfered box, the round
    # black body with its plates (x 41-77) round, the olive loop handle (x 78-110) a round bar; the fist closes on the
    # loop's rear bar (x 99-108), as the pickup and the HUD's hand show; no trigger is drawn (all fingers wrap).
    # HUD (draw_dea_weapons): 22263 idle, 22264-22266 the plates glowing while firing: all at rest. No casing.
    if not A.trace(m, AATRACE, [
            dict(x=(0, 40), section='box', half=2.5, chamfer=1),
            dict(x=(41, 77), section='round', half=6.5),
            dict(x=(78, 110), section='round', half=2.5)]):
        return by_hand(m)
    m.mark('grip', x=(99, 108), y=(-3, 3), z=(11, 26))
    m.mark('support', x=(50, 70), z=(20, 27))
    m.mark('muzzle', x=(0, 2), z=(6, 12))
    m.option(grip_axis=(0.3, 1.0), support_hold=dict(kind='cradle'), flash_colours=((255, 235, 200), (255, 70, 30)))
    A.animate(m, hud=[(22263, 22266)])
