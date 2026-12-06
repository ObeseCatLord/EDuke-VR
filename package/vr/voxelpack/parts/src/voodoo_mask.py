"""Life's a Beach Voodoo Trip Bomb (vacation.grp pickup 27, placed tile 2566): a carved wooden voodoo mask with
grey hair on a rough plank. The plank lies in the x-z plane like the stock trip bomb's panel; the mask is on
its left face (+y), where the stock bomb has its keypad and lens."""
import numpy as np
from voxmodel import _ORG

MATERIALS = {'plank': ([41, 43, 45, 47, 49, 51, 53], (150, 96, 56)),          # weathered orange-brown boards
             'carved': ([43, 46, 49, 52, 55, 58, 61], (190, 140, 96))}         # the mask's lighter carved wood

BOARDS = ((0, 1, 2, 1), (2, 4, 0, 3), (5, 6, 3, 0), (7, 9, 1, 2), (10, 11, 0, 0), (12, 14, 2, 1), (15, 16, 1, 3))   # z0, z1, front cut, rear cut
CX = 24


def plank(m):
    for i, (z0, z1, f, r) in enumerate(BOARDS):
        m.box((f, 49 - r), (-1, 1), (z0, z1), 'plank')
        for y in (-1, 1):
            m.paint((f, 49 - r), (y, y), (z0, z0), 'plank', shade=5)             # each board's lit upper edge
            m.paint((f, 49 - r), (y, y), (z1, z1), 'plank', shade=2 if z1 > z0 else 3)   # and the gap under it
            for x in range(f, 50 - r):                                           # grain: broken dark and pale streaks
                h = (x * 7 + i * 13 + (x // 5) * 3) % 11
                if z1 - z0 >= 2 and h < 3:
                    m.paint((x, x), (y, y), (z0 + 1, z0 + 1), 'plank', shade=2)
                elif h == 5:
                    m.paint((x, x), (y, y), (z0, z0), 'plank', shade=6)
        m.paint((f, f), (-1, 1), (z0, z1), 'plank', shade=1)                     # sawn end grain
        m.paint((49 - r, 49 - r), (-1, 1), (z0, z1), 'plank', shade=1)


def _top(m, x, z):
    col = m.occ[x + _ORG[0], :, z + _ORG[2]]
    ys = np.nonzero(col)[0]
    return int(ys.max() - _ORG[1]) if len(ys) else None


def _face(m, x, z, mat, shade, dy=0):
    y = _top(m, x, z)
    if y is not None:
        m.paint((x, x), (y + dy, y + dy), (z, z), mat, shade=shade)


def mask(m):
    # head: a long domed face, bald crown above the plank's top edge, a narrow chin at its bottom edge
    m.ellipsoid((CX, 1.0, 6.5), (5.4, 5.3, 9.2), 'carved')
    m.ellipsoid((CX, 1.0, 13.5), (3.6, 4.2, 3.4), 'carved')                     # jaw
    m.box((CX - 7, CX + 7), (-9, 1), (-4, 18), None)                            # only the relief in front of the plank
    # brow ridge and nose stand proud; cheekbones
    for x in range(CX - 4, CX + 5):
        if x != CX:
            y = _top(m, x, 4)
            m.box((x, x), (y + 1, y + 1), (4, 4), 'carved', shade=5)
    for z, hw, d in ((5, 0, 1), (6, 0, 1), (7, 0, 2), (8, 0, 2), (9, 1, 2), (10, 1, 1)):
        for x in range(CX - hw, CX + hw + 1):
            y = _top(m, x, z)
            m.box((x, x), (y + 1, y + d if x == CX else y + 1), (z, z), 'carved', shade=6 if x == CX else 4)
    for x in (CX - 1, CX + 1):
        _face(m, x, 10, 'wood', 0)                                              # nostrils
    # eye sockets: sunk, black, a pale eye in each staring out
    for s in (-1, 1):
        for x in (CX + 2 * s, CX + 3 * s):
            for z in (5, 6):
                y = _top(m, x, z)
                m.box((x, x), (y, y), (z, z), None)
                _face(m, x, z, 'black', 0)
        _face(m, CX + 2 * s, 6, 'cream', 6)
        _face(m, CX + 4 * s, 8, 'carved', 6)                                    # cheekbone highlight
        _face(m, CX + 4 * s, 9, 'carved', 5)
        _face(m, CX + 3 * s, 10, 'carved', 2)                                   # hollow cheek
        _face(m, CX + 3 * s, 11, 'carved', 1)
    # forehead: lit dome, two carved wrinkles
    for x in range(CX - 2, CX + 3):
        _face(m, x, -1, 'carved', 6)
        _face(m, x, 0, 'carved', 6)
    for z, hw in ((1, 3), (3, 2)):
        for x in range(CX - hw, CX + hw + 1):
            _face(m, x, z, 'carved', 2)
    # mouth: a grimace: a dark slot with two rows of teeth, lips above and below
    for x in range(CX - 3, CX + 4):
        _face(m, x, 11, 'carved', 3 if abs(x - CX) < 3 else 2)
        for z in (12, 13):
            if abs(x - CX) == 3:
                _face(m, x, z, 'wood', 0)
            else:
                _face(m, x, z, 'cream', (5 if z == 12 else 4) if (x - CX) % 2 == 0 else 2)
    for x in range(CX - 2, CX + 3):
        _face(m, x, 14, 'carved', 2)
        _face(m, x, 15, 'carved', 5)                                            # chin
    # hair: grey strands from the temples down past the jaw, lying on the plank
    for s in (-1, 1):
        for k, (dx, z0, z1, sh, lift) in enumerate(((5, 3, 14, 4, 1), (6, 4, 17, 5, 1), (7, 6, 16, 3, 0), (8, 9, 17, 4, 0), (4, 12, 17, 5, 0))):
            for z in range(z0, min(z1, 16) + 1):
                wob = (1 if (z + k) % 5 == 0 else 0) * s
                x = CX + s * dx + wob
                y = max(_top(m, x, z) or 1, 1)
                if y > 3:
                    continue
                m.box((x, x), (2, max(2, 2 + lift)), (z, z), 'silver', shade=min(6, sh + (1 if z % 3 == 0 else 0) - (2 if z % 4 == 3 else 0)))


PARTS = {
    'voodoo_mask_plank': (plank, 'Voodoo trip bomb plank: seven rough boards of uneven length side by side (50 long, 17 high, '
                                 '3 thick), lit upper edges, dark gaps, grain streaks, sawn ends.'),
    'voodoo_mask_face': (mask, 'Voodoo trip bomb mask: a carved wooden face in relief on the plank\'s left side (+y): bald domed '
                               'forehead with wrinkles, brow ridge, sunk black eye sockets with pale eyes, long nose, hollow '
                               'cheeks, a grimace of teeth, and grey hair strands down both sides.'),
}
