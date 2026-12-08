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
"""

# The automatic trace (build_recipes.auto_trace_aa) took the shoulder stock / a magazine for the grip: the
# trigger hand's grip (and the off hand's support) set by hand, in the traced sprite's pixels
AUTO_MARKS = dict(grip=dict(x=(42, 52), z=(24, 40)))


def build(m):
    m.part('carbonite_rifle_receiver')
    m.part('carbonite_rifle_cell')
    m.part('carbonite_rifle_stock')
    m.glow_material('carb_ring', 'carb_glow')
    m.mark('grip', x=(54, 64), y=(-2, 2), z=(26, 37))
    m.mark('trigger', x=(49, 50), z=(25, 28))
    m.mark('muzzle', x=(-1, 1), y=(-3, 3), z=(12, 18))
    m.mark('support', x=(15, 21), z=(20, 32))
    m.option(flash_colours=((235, 250, 255), (120, 190, 255)))
