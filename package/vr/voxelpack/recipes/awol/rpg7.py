"""A.W.O.L. RPG-7 (cur_w 6; loadout icon 5605, 189 x 34; HUD 5500-5538). Traced from the icon: a round tube and
warhead (each column a circle), the grips 5 wide. An RPG-7's trigger grip is the FORWARD one and the rear grip
is the off hand's, so this hold is the reverse of the usual rule."""
CONTRACT = 'rpg'
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('awol_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 5605, [dict(x=(66, 90), z=(13, 33), section='box', half=2.5, chamfer=1),      # trigger group and grip
                    dict(x=(98, 110), z=(13, 27), section='box', half=2, chamfer=1),       # rear grip
                    dict(x=(0, 188), section='round', small=1.5)],                         # tube, warhead; sight leaves
          frames=[(5501, 5504, 1), (5510, 5527, 1)],
          length_m=1.30, hud=[(5500, 5538)],
          grip=dict(x=(74, 86), y=(-2, 2), z=(16, 32)), trigger=dict(x=(72, 74), z=(12, 16)), muzzle=dict(x=(0, 3)),
          support=dict(x=(102, 106), z=(14, 26)),
          irons=dict(front=dict(x=(59, 60), top=0), rear=dict(x=(99, 103), top=0), depth=3, zero_m=50),
          note="an RPG-7's trigger grip is the forward one; the rear grip is the off hand's")
    optic(m)
    # the rocket leaves with the shot and is back once the reload has seated it (HUD 5528 on)
    m.assign('rocket', (0, 53), (-12, 12), (0, 20))
    G.poses(m, {1: {'rocket': dict(hide=True)}})


def optic(m):
    """The PGO-7 optical sight, modelled by hand (the icon and the HUD frames show the launcher with its iron
    sights only): on its bracket on the LEFT of the tube, as on the real launcher, level with the tube so the
    icon's outline is kept. A square prism housing with the objective in front, a round eyepiece with a rubber
    cup behind, range drum on top. The game shows the magnified picture on the eyepiece (`scope` / `scope_eye`).
    The tube is 5 voxels in radius about z = 8; the optic's axis runs at y = 9, z = 6."""
    m.material('optic', [0, 1, 2, 3, 4, 5, 7])
    m.material('glass', [0, 1, 198, 199, 200, 201, 203])
    cy, cz = 9, 6
    m.box((92, 110), (5, 6), (6, 9), 'optic')                       # bracket: a plate from the tube to the housing
    m.box((95, 106), (cy - 3, cy + 3), (cz - 3, cz + 3), 'optic')   # prism housing
    m.box((96, 105), (cy - 2, cy + 2), (cz - 4, cz - 4), 'optic')   # its raised lid
    m.cyl('x', (cy, cz), 2.6, (89, 94), 'optic')                    # objective barrel
    m.cyl('x', (cy, cz), 1.6, (89, 89), 'glass', shade=3)           # objective lens
    m.cyl('x', (cy, cz), 2.6, (107, 112), 'optic')                  # eyepiece tube
    m.cyl('x', (cy, cz), 3.4, (113, 116), 'optic', hollow=2.4)      # rubber eye cup
    m.cyl('x', (cy, cz), 2.4, (113, 113), 'glass', shade=2)         # eyepiece lens, set back in the cup
    m.cyl('y', (100, cz), 1.6, (cy + 4, cy + 5), 'optic')           # range drum on the outer side
    m.paint((100, 100), (cy + 5, cy + 5), (cz, cz), 'steel', shade=5)
    m.mark('scope', x=(89, 89), y=(cy - 1, cy + 1), z=(cz - 1, cz + 1))
    m.mark('scope_eye', x=(113, 113), y=(cy - 1, cy + 1), z=(cz - 1, cz + 1))
