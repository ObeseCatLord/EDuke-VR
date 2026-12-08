"""AMC Squad: James's Protecta-12 (slot 2, his default shotgun: JAMES.CON "USING THE PROTECTA-12" WEAPON_TILE[2] 5216;
draw_protecta in CODE/WEAP_DISP/WEP_JAMES.CON; picture 5216, 113 x 48 = 5.0 mm a pixel for 570 mm with the stock
folded over the top). Traced from the picture. Widths after the real gun: the 12-round drum round (its height in the
picture is its diameter), the barrel shroud round, the receiver 9 voxels (45 mm), the folded stock's frame 7, the
pistol grip 8, the fore grip 7, the trigger guard 3.
Sights: the picture's 1-pixel bead at the muzzle (x 4, row 13) is the front sight; the rear notch is cut from the
receiver's top at its back (x 92-94, row 13), and the centre line of that row is cleared between them (the drum's
and receiver's edges stay, so the side view is the picture's); the folded stock rides above the line, as on the real
gun, which is sighted under and through it (the frame open in the middle). Zeroed at 25 m.
Frames per HUD tile (draw_protecta, weaponcount): 5360 idle and recoil (rest); 5361 is the shot's flash drawn over
5360 on counts 2-3 (fire_01, nothing moves: the drum's turn is not drawn); 5348 the reload, the gun turned toward the
loading gate while a separate hand tile (7893) feeds shells: nothing of the gun moves (rest).
Casings leave the drum's right side."""
RELEASE = True      # meets the bar offline (viewer, sight picture, side check, frames); in-game proof by the coordinator
CONTRACT = 'shotgun'
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('amc_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 5216, [dict(x=(85, 98), z=(25, 34), section='box', half=1.5),                # trigger guard and trigger
                    dict(x=(97, 112), z=(22, 47), section='box', half=4, chamfer=1),      # pistol grip
                    dict(x=(22, 40), z=(22, 41), section='box', half=3.5, chamfer=1),     # fore grip
                    dict(x=(54, 88), z=(14, 46), section='round'),                        # drum
                    dict(x=(0, 22), z=(14, 21), section='round'),                         # barrel shroud
                    dict(x=(3, 5), z=(13, 13), section='box', half=0.5),                  # front bead
                    dict(x=(22, 112), z=(1, 10), section='box', half=3.5, chamfer=1),     # folded stock
                    dict(x=(22, 112), z=(11, 25), section='box', half=4.5, chamfer=1)],   # receiver
          frames=[(5361, 5361, 1)],
          length_m=0.57, hud=[(5348, 5348), (5360, 5361)], grip_axis=(0.15, 1.0),
          grip=dict(x=(99, 108), y=(-4, 4), z=(24, 44)), trigger=dict(x=(92, 93), z=(26, 31)),
          muzzle=dict(x=(0, 1), z=(15, 20)),
          support=dict(x=(27, 36), z=(24, 40)), support_hold=dict(kind='peg'),
          casing=dict(x=(56, 62), y=(-8, -7), z=(16, 20)),
          irons=dict(front=dict(x=(4, 4), top=13), rear=dict(x=(92, 94), top=13), depth=1, zero_m=25))
    # the folded stock is a U frame: two arms either side of the sight line, open in the middle (its butt plate too),
    # and the receiver's top behind the rear notch is grooved: nothing above or on the line from the eye
    m.box((22, 112), (-1, 1), (1, 12), None)
    m.animate('all', {1: {}, 2: {}})          # frame fire_01 (the flash) with nothing moved
