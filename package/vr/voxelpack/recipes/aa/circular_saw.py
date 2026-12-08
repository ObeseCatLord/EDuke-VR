"""Alien Armageddon: the circular saw (HUD 8859-8861, pickup 36).

A spiked saw disc lying flat ahead of a dark engine, as the HUD frames show it from behind: the grey disc with
long white teeth, the yellow / black hazard-striped guard round its rear, a dark arm and engine block with
bright bolts down the top, a carrying handle over it, the brown drive cog and two steel exhaust tubes low on
the left, yellow flank bands and a red lamp as on the pickup, and a raked rear grip for the trigger hand.
AA's pickup voxel (0036_chainsaw) was only looked at for the layout: its disc is small and toothless and the
HUD's striped guard, cog and tubes are missing, so the model is all original parts (parts/circular_saw_*.vox,
drawn by parts/src/circular_saw.py); nothing from AA's voxel or Voxel Duke.
With the AA install (since 2026-12-08) the model is AA's own pickup voxel with a handle added; the drawn model is
by_hand(), used without it.
"""

RELEASE = True      # done (2026-12-08): own voxel, a handle under the engine, the disc turns per HUD tile
AAVOX = '0036_chainsaw'   # AA's own pickup voxel (recipes/aa/_aavox.py); by_hand() without the AA install
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)



def by_hand(m):
    m.part('circular_saw_blade')
    m.part('circular_saw_body')
    m.part('circular_saw_guard')
    m.part('circular_saw_grip')
    m.mark('grip', x=(37, 44), y=(-2, 2), z=(15, 23))
    m.mark('trigger', x=(35, 36), z=(13, 15))
    m.mark('muzzle', x=(-3, 2))
    m.mark('support', x=(29, 37), z=(-4, -3))
    m.option(flash=False)


def build(m):
    # AA's own pickup voxel (68 x 24 x 21, full resolution): the spoked saw disc lying flat at the front (x 0-25,
    # round x 12.5 / y -0.5), the arm, the yellow-banded engine, the bar over the top (the off hand's carrying
    # handle). It has no handle the fist can close on, so a raked grip coloured like the engine's dark underside is
    # added under its rear (_aavox.handle). HUD 8859-8861 (SAWSTART, sawpic cycles while it runs): the disc turns 15 /
    # 30 degrees on 8860 / 8861 (fire_05 / 06; its eight spokes repeat every 45); the hands never move. No casing.
    spin = lambda a: {'disc': dict(rot=('z', a, (12.5, -0.5, 10.0)))}
    def grip(m):
        return A.handle(m, 52, 17, 12, ((52, 62), (-3, 3), (14, 19)), rake=0.3)
    if not A.aavox(m, AAVOX, after=grip,
                   marks=dict(support=dict(x=(26, 44), y=(-2, 2), z=(0, 3)), muzzle=dict(x=(0, 2))),
                   grip_axis=(0.3, 1.0), support_hold=dict(kind='bar'),
                   parts=[('disc', (0, 25), (-13, 12), (6, 13))],
                   hud=[(8859, 8861)], frames=[(8860, 8860, 5), (8861, 8861, 6)], poses={5: spin(15.0), 6: spin(30.0)}):
        return by_hand(m)
    m.option(flash=False)
