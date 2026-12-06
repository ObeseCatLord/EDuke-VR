"""Life's a Beach Ice Crusher "MR. ICE MAKER" (vacation.grp HUD 2548 / 2550, pickup 24): a white kitchen
appliance with a vented sloped top, an ice window, a nameplate, three buttons, a black handle and a cord."""

HW = 8                    # half width: the housing is 17 voxels wide
BOT = 18                  # underside
X0, XS, X1 = 2, 40, 72    # front face, where the tall housing starts, rear face


def top(x):
    """Top of the housing at x: the low front deck, the steep front of the tall part, its gently sloped top."""
    if x < XS:
        return 5
    if x <= 49:
        return round(5 - (x - XS + 1) * 0.75)
    return round(-2 - (x - 49) * 3 / 21)


def housing(m):
    for x in range(X0, X1 + 1):
        t = top(x)
        m.box((x, x), (-HW, HW), (t, BOT), 'white')
        for s in (-1, 1):                                    # rounded long edges, top and underside
            m.box((x, x), (s * HW, s * HW), (t, t + 1), None)
            m.box((x, x), (s * (HW - 1), s * (HW - 1)), (t, t), None)
            m.box((x, x), (s * HW, s * HW), (BOT, BOT), None)
    for s in (-1, 1):                                        # rounded upright corners, front and rear
        m.box((X0, X0), (s * HW, s * HW), (-9, BOT), None)
        m.box((X1, X1), (s * HW, s * HW), (-9, BOT), None)
    m.box((X1, X1), (-HW, HW), (top(X1), top(X1)), None)
    m.box((X0, X0), (-HW, HW), (5, 5), None)
    # black vent slots along the sloped top, staggered like the art's
    for i, y in enumerate((-5, -2, 2, 5)):
        for x in range(53 + i, 66 + i):
            m.paint((x, x), (y, y), (top(x), top(x)), 'black', shade=1)
    # the seam where the tall housing meets the front deck, and a highlight along the deck's edge
    m.paint((XS, XS), (-HW, HW), (5, BOT), 'white', shade=2)
    m.paint((X0 + 1, XS - 1), (-HW + 2, HW - 2), (5, 5), 'white', shade=6)
    # four rubber feet
    for x in (6, 64):
        for y in (-6, 5):
            m.box((x, x + 2), (y, y + 1), (BOT + 1, BOT + 1), 'rubber')
    sides(m)


def chute(m):
    # the ice chute in the front face: a chrome spout, dark inside, crushed ice on its floor
    m.box((0, X0), (-5, 5), (8, 15), 'silver')
    m.box((0, 1), (-4, 4), (9, 14), None)
    m.box((2, 2), (-4, 4), (9, 14), 'black', shade=0)
    m.box((1, 2), (-4, 4), (14, 14), 'lblue', shade=5)
    m.box((1, 1), (-2, -2), (13, 13), 'white', shade=6)
    m.box((1, 1), (2, 3), (13, 13), 'lblue', shade=6)


def sides(m):
    # everything on the flanks, drawn on the housing's left and mirrored (part of the housing: it carves and paints it)
    y = HW
    # the ice window: a chrome frame, the glass set one voxel in, ice cubes behind it
    m.box((46, 63), (y, y), (4, 15), 'silver', shade=3)
    m.box((47, 62), (y, y), (5, 14), None)
    m.box((47, 62), (-y, -y), (5, 14), None)                 # (the mirror below copies voxels, not holes)
    ice = ['bbbbbbbbbbbbbbbb',
           'bbbbwwwwbbbbbbcb',
           'bbbwcccwbbwwwbbb',
           'bbbwcccwbwcccwbb',
           'bwwwwccwbwcccwbb',
           'bwcccwwwwwcccwbb',
           'bwcccwcccwwwwwwb',
           'bwcccwcccwcccccw',
           'bwwwwwcccwcccccw',
           'ddddddwwwwwwwwwd']
    m.box((47, 62), (y - 1, y - 1), (5, 14), 'lblue')
    for v, row in enumerate(ice):
        for u, ch in enumerate(row):
            mat, sh = {'b': ('lblue', 3), 'c': ('lblue', 6), 'w': ('white', 6), 'd': ('lblue', 1)}[ch]
            m.paint((47 + u, 47 + u), (y - 1, y - 1), (5 + v, 5 + v), mat, shade=sh)
        # the MR. ICE MAKER nameplate: dark lettering over the window, a chrome rivet at each end
    for u, ch in enumerate('kk.k.kkk.kk.kkkk'):
        if ch == 'k':
            m.paint((47 + u, 47 + u), (y, y), (2, 2), 'steel', shade=1)
    for u, ch in enumerate('k..k.k.k.k..k.kk'):
        if ch == 'k':
            m.paint((47 + u, 47 + u), (y, y), (1, 1), 'steel', shade=2)
    for x in (45, 64):
        m.paint((x, x), (y, y), (2, 2), 'steel', shade=3)
    # the black bracket handle beside the window
    m.box((66, 67), (y + 1, y + 1), (4, 13), 'rubber')
    m.box((66, 67), (y + 2, y + 2), (5, 12), 'rubber')
    m.paint((66, 66), (y + 2, y + 2), (5, 12), 'rubber', shade=6)
    # OFF / SHAVE / CRUSH: three black buttons on the front deck's flank, a dash of lettering over each
    for i, x in enumerate((10, 19, 28)):
        m.box((x, x + 2), (y + 1, y + 1), (11, 13), 'black')
        m.paint((x, x + 2), (y + 1, y + 1), (11, 11), 'black', shade=6)
        m.paint((x - (i > 0), x + 2 + (i > 0)), (y, y), (8, 8), 'steel', shade=2)
    # the embossed panel line of the pickup sprite along the deck
    m.paint((6, 36), (y, y), (16, 16), 'white', shade=3)
    m.mirror_y()


def handle(m):
    # the black knob on the rear face, its arm, and the grip the fist closes on
    m.cyl('x', (0, 1), 3.4, (X1 + 1, X1 + 2), 'black')
    m.box((X1 + 1, 82), (-1, 1), (0, 2), 'black')
    for i, z in enumerate(range(-1, 16)):
        cx = 81 + round(i * 0.2)
        m.box((cx - 2, cx + 2), (-1, 1), (z, z), 'black')
        m.box((cx - 1, cx + 1), (-2, 2), (z, z), 'black')
    m.ellipsoid((81, 0, -2), (3.3, 3.0, 2.6), 'black')      # the knob on top
    for z in (5, 8, 11):                                    # finger grooves
        m.paint((77, 86), (-2, 2), (z, z), 'black', shade=6)
    m.box((80, 86), (-2, 2), (16, 16), 'black', shade=1)


def cord(m):
    # the power cord: out of the underside near the rear, a curly length hanging down, a plug with two pins
    m.box((66, 67), (-4, -3), (BOT + 1, BOT + 2), 'rubber')
    m.coil('z', (66.5, -3.5), 1.5, (BOT + 2, BOT + 9), 'rubber', wire=0.95, pitch=3.0)
    m.box((65, 68), (-5, -3), (BOT + 10, BOT + 12), 'rubber')
    m.box((65, 65), (-4, -4), (BOT + 13, BOT + 14), 'silver', shade=5)
    m.box((68, 68), (-4, -4), (BOT + 13, BOT + 14), 'silver', shade=5)


PARTS = {
    'ice_crusher_housing': (housing, 'Ice Crusher housing: a white appliance, a low front deck and a tall rear part with a sloped '
                                     'top, rounded edges, four black vent slots, rubber feet; on both flanks the ice window '
                                     '(cubes behind recessed glass, chrome frame), nameplate lettering with rivets, a black '
                                     'bracket handle, three black buttons with labels, a panel line.'),
    'ice_crusher_chute': (chute, 'Ice Crusher chute: a chrome spout in the front face, dark inside, crushed ice on its floor.'),
    'ice_crusher_handle': (handle, 'Ice Crusher handle: the black knob on the rear face, its arm and a black grip with a knob on top.'),
    'ice_crusher_cord': (cord, 'Ice Crusher cord: a curly black power cord hanging under the rear, with a plug.'),
}
