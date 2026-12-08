"""Demon Throne: the knight's morning star (weapon 5 of character 1, thrown; no voxel and no pickup of its own (9137,
the ammo icon, is a sheaf of shafts); HUD 9141-9144). Modelled from the HUD frames in the pack's style (kit
primitives, standard materials): a round steel head studded with long spikes in every direction and a spike on its
face, a red collar round its waist, a steel haft with a red band below the head, a dark leather grip and a red end
cap (HUD 9141 / 9142 from behind and above, 9143 / 9144 thrown). Held as the other hand weapons: the fist round the
grip, pitched point-up (_gun.melee's hold). HUD: 9141 / 9142 held, 9143 / 9144 the throw (the hands never move):
all at rest."""
CONTRACT = 'pipebomb'
RELEASE = True      # done (2026-12-08): modelled from the HUD frames, held point-up, HUD tiles (knight's hands)
import math
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('dt_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    c = (12.0, 0.0, 0.0)
    m.ellipsoid(c, (8.5, 8.5, 8.5), 'silver')
    for k in range(-7, 8, 2):                                          # pressed bands round the head
        m.paint((int(c[0]) + k, int(c[0]) + k), (-9, 9), (-9, 9), 'steel', shade=2, only='silver')
    m.cyl('x', (0, 0), 9.2, (11, 13), 'red')                            # the red collar round its waist
    dirs = [(-1, 0, 0)]
    for i in range(8):                                                  # a ring of spikes round the waist
        a = i * math.pi / 4
        dirs.append((0, math.cos(a), math.sin(a)))
    for i in range(6):                                                  # and two rings leaning fore and aft
        a = i * math.pi / 3 + math.pi / 6
        for fx in (-0.6, 0.6):
            v = (fx, 0.8 * math.cos(a), 0.8 * math.sin(a))
            n = math.sqrt(sum(t * t for t in v))
            dirs.append(tuple(t / n for t in v))
    for d in dirs:
        p0 = tuple(c[i] + d[i] * 7.5 for i in range(3))
        p1 = tuple(c[i] + d[i] * 13.0 for i in range(3))
        p2 = tuple(c[i] + d[i] * 16.0 for i in range(3))
        m.line(p0, p1, 1.4, 'steel')
        m.line(p1, p2, 0.7, 'white')
    m.cyl('x', (0, 0), 2.3, (20, 84), 'gunmetal')                       # the haft
    m.cyl('x', (0, 0), 3.0, (21, 26), 'darkred')                        # red band under the head
    m.cyl('x', (0, 0), 2.8, (58, 79), 'rubber')                         # leather grip
    for x in range(60, 79, 3):
        m.cyl('x', (0, 0), 2.8, (x, x), 'black', shade=1)
    m.cyl('x', (0, 0), 3.2, (80, 85), 'darkred')                        # red end cap
    m.cyl('x', (0, 0), 2.0, (86, 86), 'steel', shade=4)
    m.mark('grip', x=(59, 78), y=(-3, 3), z=(-3, 3))
    m.mark('muzzle', x=(-4, -2))
    m.option(length_m=0.51, pitch_deg=-50.0, flash=False, support_hold=False, hold=dict(fist={}),
             hud_tiles=G.hud_ranges([(9141, 9144, 'rest')]))
