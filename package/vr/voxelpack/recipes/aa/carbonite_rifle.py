"""Alien Armageddon carbonite rifle (family carbonite_rifle; HUD 20962-20964, pickup 20960).

An angular freezer carbine. From the muzzle: a tall pale front frame, wider than the gun, with a visor and a
round emitter; a receiver with pale engraved flank plates, a recessed vent panel glowing red low on each flank
and a narrower grey ribbed top housing; behind the housing a dark red hood with the lit ring sight of the HUD
frames, facing the player; a ribbed stock tube running back to a tall butt; underneath a fore grip, the centre
block with the slanted orange-striped carbonite cell, a raked grip with a guard bar and the strut of a thumbhole
stock. The pickup tile shows the weapon with its MUZZLE AT THE LEFT (the pale frame and visor are the far end
in the HUD frames, the ribbed tube the near end; the grip then sits where v6's palm is and the fore grip where
its support is), so it is modelled that way round. Ring, cell stripes and vent glow are fullbright.
All original parts (parts/carbonite_rifle_*.vox, drawn by parts/src/carbonite_rifle.py); nothing from AA's
voxels or Voxel Duke.
That is by_hand(), used without the AA install; with it the model is AA's pickup sprite traced (AA has no voxel
for it) with hand-set sections.
"""

RELEASE = True      # done (2026-12-08): pickup traced with hand-set sections, grip, HUD tiles (model viewer)
AATRACE = 20960      # AA's pickup sprite (no AA voxel exists): traced by build() with hand-set sections
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)

# The automatic trace (build_recipes.auto_trace_aa) took the shoulder stock / a magazine for the grip: the
# trigger hand's grip (and the off hand's support) set by hand, in the traced sprite's pixels
AUTO_MARKS = dict(grip=dict(x=(42, 52), z=(24, 40)))


def by_hand(m):
    m.part('carbonite_rifle_receiver')
    m.part('carbonite_rifle_cell')
    m.part('carbonite_rifle_stock')
    m.glow_material('carb_ring', 'carb_glow')
    m.mark('grip', x=(54, 64), y=(-2, 2), z=(26, 37))
    m.mark('trigger', x=(49, 50), z=(25, 28))
    m.mark('muzzle', x=(-1, 1), y=(-3, 3), z=(12, 18))
    m.mark('support', x=(15, 21), z=(20, 32))
    m.option(flash_colours=((235, 250, 255), (120, 190, 255)))


def build(m):
    # Pickup 20960 (88 x 42, muzzle left) traced: the pale front frame with its visor (x 0-8) wider than the gun; the
    # grey ribbed top housing (rows 0-13) a chamfered box; the fore grip (x 9-26) and the raked grip with its guard
    # (x 41-53) round; the centre block with the orange carbonite cell (x 27-40) a narrow box; the thumbhole stock's
    # struts (x 54-77) thin; the tall butt (x 78-88) a box. HUD 20962 idle, 20963 firing (20964 the muzzle glow, not
    # the gun): both at rest. No casing.
    if not A.trace(m, AATRACE, [
            dict(x=(0, 8), section='box', half=6.0, chamfer=1),
            dict(x=(78, 88), section='box', half=3.0, chamfer=1),
            dict(x=(9, 77), z=(0, 13), section='box', half=4.5, chamfer=2),
            dict(x=(27, 40), z=(14, 30), section='box', half=3.5, chamfer=1),
            dict(x=(9, 26), z=(14, 40), section='round', half=2.5),
            dict(x=(41, 53), z=(14, 41), section='round', half=3.0),
            dict(x=(54, 77), z=(14, 41), section='box', half=2.0)]):
        return by_hand(m)
    m.mark('grip', x=(42, 52), y=(-3, 3), z=(22, 36))
    m.mark('trigger', x=(39, 41), z=(19, 23))
    m.mark('support', x=(10, 20), z=(18, 30))
    m.mark('muzzle', x=(0, 2), z=(5, 20))
    m.option(grip_axis=(0.4, 1.0), support_hold=dict(kind='peg'), flash_colours=((235, 250, 255), (120, 190, 255)))
    A.animate(m, hud=[(20962, 20963)])
