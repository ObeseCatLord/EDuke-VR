"""Life's a Beach Coconut Launcher (reskin of the RPG; HUD 2544-2546, pickup 23).

A fat, short bundle of nine bamboo canes round one wide launch tube with a big open mouth (a coconut sits in
it), nodes and staggered cane ends, two rope lashings whose loops cross on the flanks like the pickup sprite's,
a top strand, and the leaf sprig of HUD 2544 on top. A shoulder launcher's layout: a raked bamboo pistol grip
with a trigger peg under the middle, the tube running on behind it, and a fore grip for the off hand. Shorter
than the RPG it replaces (0.84 m), as the art shows a stubby bundle. All original parts
(parts/coconut_launcher_*.vox, drawn by parts/src/coconut_launcher.py); nothing from Voxel Duke.
"""


def build(m):
    m.part('coconut_launcher_canes')
    m.part('coconut_launcher_coconut')
    m.part('coconut_launcher_lashing')
    m.part('coconut_launcher_sprig')
    m.part('coconut_launcher_handle')
    m.mark('grip', x=(45, 53), y=(-2, 2), z=(13, 23))
    m.mark('trigger', x=(41, 43), z=(11, 13))
    m.mark('muzzle', x=(2, 3), y=(-6, 6), z=(-6, 6))
    m.mark('support', x=(20, 25), z=(11, 18))
    m.option(length_m=0.84)
