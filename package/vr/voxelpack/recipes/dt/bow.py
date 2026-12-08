"""Demon Throne: the knight's bow (weapon 4 of character 1; voxel michaelvoxels/BOW.KVX, 99 x 2 x 101, pickup BOWSPRITE 16;
HUD 6760-6767). The game's own voxel is a recurve longbow drawn on the diagonal (the limbs from corner to corner of
its box, the string the straight diagonal): it is stood up (turned 45 degrees in the side plane) so the string is
upright behind the riser and the belly faces forward, as HUD 6760 holds it. An archer's hold (the user's rule for
bows; as Alien Armageddon's versa_bow): the riser on the thumb side of the fist (palm point set right of the riser,
nominal handle widened) so the string passes beside the forearm, not through it; the forearm straight (yaw / pitch /
roll 0); the off hand on the string. HUD (WGR2HUD.CON barbweapdisplay, currentweapon 4): 6760 / 6761 idle, 6762 an
arrow nocked, 6763-6765 the string drawn back further, 6766 / 6767 loosed and recovering. Frames fire_05..07: the two
halves of the string turn about the limb tips so the nocking point is 6 / 12 / 18 voxels back; the hands never move."""
CONTRACT = 'shotgun'
RELEASE = True      # done (2026-12-08): stood up, archer's hold, string frames (model viewer, knight's hands)
import math
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('dt_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    def stand(m):
        G.rotate_y(m, -45.0, (49.0, 50.0))
        # the one-voxel string comes out of the turn dotted: close it (x 52, from tip to tip), in its own colour
        o = G._ORG
        col = next(m.rgb[52 + o[0], y + o[1], z + o[2]].copy() for z in range(40, 60) for y in (0, 1)
                   if m.occ[52 + o[0], y + o[1], z + o[2]])
        for z in range(-14, 113):
            for y in (0, 1):
                t = (52 + o[0], y + o[1], z + o[2])
                if not m.occ[t]:
                    m.occ[t] = True
                    m.rgb[t] = col
                    m.mat[t] = -1
    # stood up (vside): the riser's dark wrap x 37-42 / z 42-56, the belly forward (small x), the limb tips at
    # (49, -20) and (50, 120), the string upright at x 52; the nocking point level with the grip's top (z 46)
    tips = ((49.5, -16.0), (50.5, 114.0))
    nock = 46.0

    def draw(d):
        up = math.degrees(math.atan2(d, nock - tips[0][1]))
        lo = math.degrees(math.atan2(d, tips[1][1] - nock))
        return {'string_u': dict(rot=('y', up, (tips[0][0], 0.0, tips[0][1]))),
                'string_l': dict(rot=('y', -lo, (tips[1][0], 0.0, tips[1][1])))}
    if not G.gun(m, 'BOW', length_m=1.25, hud=[(6760, 6767)], after=stand,
                 grip=dict(x=(37, 42), y=(0, 1), z=(43, 56)), grip_axis=(0.0, 1.0),
                 muzzle=dict(x=(36, 39), z=(40, 44)), support=dict(x=(51, 53), z=(42, 50)), support_hold=dict(kind='peg'),
                 parts=[('string_u', (51, 53), (-1, 2), (-14, int(nock))), ('string_l', (51, 53), (-1, 2), (int(nock) + 1, 106))],
                 frames=[(6763, 6763, 5), (6764, 6764, 6), (6765, 6765, 7)], poses={5: draw(6), 6: draw(12), 7: draw(18)},
                 hold=dict(fist=dict(half=0.045)),
                 note='a bow: the riser on the thumb side of the fist so the string passes beside the forearm, '
                      'the off hand on the string behind it (HUD 6760-6767)'):
        return
    # the archer's hold: the palm point 6 voxels (5.3 cm: the knight's vambrace is thick) right of the riser's right face (y -0.5)
    m.option(scale_axis=2, flash=False, palm=(39.5, -6.5, 49.5))
