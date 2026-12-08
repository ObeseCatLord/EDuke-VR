"""Alien Armageddon cluster bomb (family cluster_bomb; HUD 13006 / 13007, pickup 13004).

A cast-iron tube mace thrown like a pipe bomb: the fist holds the tube upright (HUD 13006), a flanged, domed
head bristling with spikes stands above the hand and a smaller spiked cap hangs below it (the two ends of the
pickup sprite). Modelled upright (z is the long axis, 0.2 m as the old builder had it): tube 11 voxels across,
flange 16, spikes reaching 25. All original parts (parts/cluster_bomb_*.vox, drawn by
parts/src/cluster_bomb.py); nothing from Voxel Duke or AA's voxels.
That is by_hand(), used without the AA install; with it the model is AA's pickup sprite traced (AA has no voxel
for it) with hand-set sections.
"""

RELEASE = True      # done (2026-12-08): pickup traced with hand-set sections, grip, HUD tiles (model viewer)
AATRACE = 13004      # AA's pickup sprite (no AA voxel exists): traced by build() with hand-set sections
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)


def by_hand(m):
    m.part('cluster_bomb_body')
    m.part('cluster_bomb_spikes')
    m.mark('grip', x=(-6, 6), y=(-6, 6), z=(15, 29))
    m.option(upright=True, scale_axis=2, length_m=0.2)


def build(m):
    # Pickup 13004 (77 x 40) traced round (each column a circle: the iron tube, the flanged spiked head, the spiked
    # cap) and stood on end, as HUD 13006 holds it in the fist; seen all round, so no dark underside (under='mirror').
    # HUD: 13006 held upright, 13007 held across the fist (the same model in the fist); 13005 the empty fist after
    # the throw is not the bomb. No moving part.
    if not A.trace(m, AATRACE, [dict(section='round', under='mirror')]):
        return by_hand(m)
    m.stand_up()
    m.mark('grip', x=(-40, 0), y=(-20, 20), z=(24, 50))
    m.option(upright=True, scale_axis=2, length_m=0.2, flash=False, hold=dict(fist=dict(r=0.022, half=0.022)))
    A.animate(m, hud=[(13006, 13007)])
