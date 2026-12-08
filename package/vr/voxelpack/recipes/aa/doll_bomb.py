"""Alien Armageddon: Dea's doll bomb (HUD 22005, thrown doll 22010).

A green plush alien doll held upright by its body and thrown: AA's own pickup voxel (doll, already at the
density of Voxel Duke's small items when scaled by its height) turned to face away from the player: the
egg-shaped fuzzy head with black bead eyes and snout, the dark vest with the orange collar, stubby green arms
and legs. The voxel wears only a stub on its head; the striped orange beanie with its ribbed tuft that fills
the top of HUD 22005 is added as an original part (parts/doll_bomb_hat.vox, drawn by parts/src/doll_bomb.py). Nothing from Voxel Duke.
"""

AAVOX = 'doll'   # built from AA's own voxel (this recipe's build() pastes it): no sprite trace



def build(m):
    m.aa('doll', at=(0, -18, 0), orient='yxz', flip=(0,), note='the whole pickup voxel, face toward the muzzle side')
    m.box((22, 28), (-4, 3), (0, 4), None)               # the voxel's own hat stub
    m.part('doll_bomb_hat')
    m.mark('grip', x=(3, 22), y=(-9, 8), z=(38, 50))
    m.option(flash=False, scale_axis=2, upright=True)
