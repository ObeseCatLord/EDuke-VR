"""Ion Fury's Electrifryer (weapon 0; voxel 209_BATON of fury.grp, 126 x 10 x 35; HUD 6983-6996). A shock tonfa: a
long striped shaft with a side handle standing up from it. Ion Fury's own pickup voxel. Held as HUD 6987 holds it:
the fist round the side handle, the shaft along under the fist, its long end forward (the shocks leave its tip). The
shaft is the moving part: it twirls round the handle as HUD 6988-6992 show (45, 90, 135 degrees, then 180: the long
end back along under the forearm, the tonfa's guard, then 270), and is forward again for the jab of 6993; the fist
never moves. (The immersive melee itself is the engine's.) A strike (button melee) draws the electrified shaft
overlays 6971-6981, the shaft seen at a length that gives its turn about the handle (length = 320 px * sin(turn): 320
sideways, about 74 pointing ahead): the shaft sweeps in from the right (90 deg on 6971 through 68, 47, 35,
22; + turns the long end to the right), is ahead on 6976-6978 (rest) and follows through to the left (-26, -10 deg
on 6979-6981); frames 8-24.
"""
CONTRACT = 'pistol'
RELEASE = True      # done: see the ledger (spritematch, validate, hold checked offline)
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('fury_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, '209_BATON', length_m=0.62, hud=[(6971, 6981), (6986, 6996)],
          grip=dict(x=(84, 92), y=(-3, 3), z=(3, 20)), grip_axis=(0.0, 1.0), hold=dict(fist={}, slide_up=-0.025),   # the fist down on the shaft
          muzzle=dict(x=(0, 2), z=(22, 31)),
          note='a tonfa: the fist round its side handle, the shaft under the fist pointing forward',
          parts=[('shaft', (0, 125), (-5, 5), (23, 34))],
          frames=[(6988, 6988, 1), (6989, 6989, 2), (6990, 6990, 3), (6991, 6991, 4), (6992, 6992, 6),
                  (6971, 6971, 8), (6972, 6972, 10), (6973, 6973, 14), (6974, 6974, 17), (6975, 6975, 19),
                  (6979, 6980, 22), (6981, 6981, 24)])
    spin = lambda deg: {'shaft': dict(rot=('z', deg, (88.0, 0.0, 28.0)))}
    G.poses(m, {1: spin(45), 2: spin(90), 3: spin(135), 4: spin(180), 6: spin(270),
                8: spin(90), 10: spin(68), 14: spin(47), 17: spin(35), 19: spin(22), 22: spin(-26), 24: spin(-10)})
    m.option(flash=False)

    # Three alternating arcs outside the shaft. Frame zero hides each effect.
    # Keys 25..27 leave the shaft in its tracked rest orientation.
    m.animate('shaft', {25: {}})
    from numpy import array
    colours = m.palette[:255].astype(float)
    m.material('spark', [int(((colours - array(rgb))**2).sum(axis=1).argmin())
                         for rgb in ((60, 110, 255), (90, 205, 255), (238, 255, 255))])
    m.glow_material('spark')
    for phase in range(3):
        group = f'arc{phase}'
        with m.group(group):
            for side in (-1, 1):
                points = [(2 + i * 5, side * (7 + (i * 7 + phase * 3) % 5),
                           28 + (i * 5 + phase * 2 + side) % 9 - 4) for i in range(15)]
                for i, (a, b) in enumerate(zip(points, points[1:])):
                    m.line(a, b, .84, 'spark', shade=1 + (i % 3 != 0))
        m.animate(group, {0: dict(hide=True), 25 + phase: {}, 26 + phase: dict(hide=True)})
