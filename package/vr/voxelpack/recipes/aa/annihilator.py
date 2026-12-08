"""Alien Armageddon: Mando's Annihilator (HUD 21242-21246; AA has no pickup art or voxel for it).

A boxy orange-yellow launcher as the HUD frames show it from behind: a cluster of three rounded white muzzle
tips behind a dark band and a pale collar, the orange top deck with two dark vent grilles, a silver bracket, a
thin green line and three ringed silver ports on its left half, a red rear deck carrying the long grey right
housing with its lifting bar and the darker strapped left rear housing, dark rails along the flanks and the
banded orange drum slung low on the left front. The side and the underside are not shown by any tile: the grip,
trigger guard and belly are plain. All original parts (parts/annihilator_*.vox, drawn by
parts/src/annihilator.py); nothing from AA voxels or Voxel Duke.
"""

RELEASE = True      # done (2026-12-08): follows its HUD frames (AA has no pickup or voxel), HUD tiles mapped


def build(m):
    m.part('annihilator_body')
    m.part('annihilator_housings')
    m.part('annihilator_grip')
    m.mark('grip', x=(41, 49), y=(-3, 1), z=(14, 23))
    m.mark('trigger', x=(38, 39), z=(12, 14))
    m.mark('muzzle', x=(0, 3), z=(1, 10))
    m.mark('support', x=(14, 26), y=(-5, 4), z=(10, 11))
    m.option(flash_colours=((255, 245, 215), (255, 150, 40)))
    # HUD 21240-21246: no part moves on its own (lights / the shard's shimmer), all at rest.
    from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
    from pathlib import Path as _P
    _s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)
    A.animate(m, hud=[(21240, 21246)])
