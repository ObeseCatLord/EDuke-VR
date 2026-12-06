"""Alien Armageddon: the doll bomb's hat (HUD 22005): a striped beanie with a ribbed tuft, worn tilted back."""
import math


def hat(m):
    # a dome of stacked discs leaning back with the doll's head; orange with black stripes running down from the tuft
    for z in range(-1, 11):
        cx = 25.0 - (z + 1) * 0.55
        r = 10.8 * math.sqrt((z + 2.2) / 13.2)
        m.cyl('z', (cx, -0.5), r, (z, z), 'orange')
        n = int(r) + 2
        for x in range(int(cx) - n, int(cx) + n + 1):
            for y in range(-n - 1, n + 1):
                d = math.hypot(x - cx, y + 0.5)
                if d > r or d < r - 1.7:
                    continue
                k = int((math.atan2(y + 0.5, x - cx) + math.pi) / (2 * math.pi) * 14)
                if z >= 9:                                   # the brim band
                    m.paint((x, x), (y, y), (z, z), 'orange', shade=5 if z == 9 else 3)
                elif k % 2:
                    m.paint((x, x), (y, y), (z, z), 'black', shade=2)
                elif k % 6 == 0:
                    m.paint((x, x), (y, y), (z, z), 'green', shade=3)
    # the tuft: a dark ribbed stub flaring at the top
    m.cyl('z', (25.5, -0.5), 1.6, (-4, -2), 'black', shade=2)
    m.cyl('z', (25.5, -0.5), 2.4, (-5, -5), 'olive', shade=4)
    m.paint((25, 25), (-2, 1), (-5, -5), 'black', shade=1)
    m.paint((27, 27), (-2, 1), (-5, -5), 'black', shade=1)


PARTS = {
    'doll_bomb_hat': (hat, 'Doll bomb hat: a beanie leaning back, orange with black and green stripes, a brim band and a ribbed tuft.'),
}
