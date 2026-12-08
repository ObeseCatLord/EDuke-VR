"""Alien Armageddon Eviscerator (family eviscerator; HUD 22263-22266, pickup 22262).

An alien plasma gun: a round black body with olive rings and a smaller drum on top, bright green carapace
plates over it (a front plate with a copper band and serrated edges rising from the barrel, a hood over the
back, as the HUD frames show them from behind), yellow vents under the plates' edges, angular grey flank
housings with copper bevels, a long flat two-tined prong for a barrel (green blade over a dark rail, the
emitter between them) and an olive loop handle behind the body, held by its rear bar with the trigger inside
the loop (the loop is drawn larger than the pickup's, so that a hand fits it). All original parts (parts/eviscerator_*.vox, drawn by parts/src/eviscerator.py); nothing from Voxel
Duke or AA's voxels.
"""

# The automatic trace (build_recipes.auto_trace_aa) took the shoulder stock / a magazine for the grip: the
# trigger hand's grip (and the off hand's support) set by hand, in the traced sprite's pixels
AUTO_MARKS = dict(grip=dict(x=(99, 107), z=(10, 26)))


def build(m):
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
