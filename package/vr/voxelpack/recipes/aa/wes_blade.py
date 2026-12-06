"""Alien Armageddon: Wes's blade, the Daywalker sword (HUD 19458-19463, pickup 19674).

A long straight double-edged sword held by its hilt: a bright silver blade of diamond section (edges up and
down, flats to the sides) with a white ridge, a little wider at the base, a round guard collar, a black handle
banded with steel rings like the pickup shows, and a pommel cap. The blue blade of HUD 19459 / 19461 / 19463 is
the charged state and is not modelled. All original parts (parts/wes_blade_*.vox, drawn by
parts/src/wes_blade.py); nothing from AA's voxel (255 voxels long, 2.5x finer than Voxel Duke) or Voxel Duke.
"""


def build(m):
    m.part('wes_blade_blade')
    m.part('wes_blade_hilt')
    m.mark('grip', x=(84, 104), y=(-3, 3), z=(-3, 3))
    m.mark('muzzle', x=(0, 2))
    m.option(flash=False)
