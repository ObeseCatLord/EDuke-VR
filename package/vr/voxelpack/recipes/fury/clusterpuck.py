"""Ion Fury's Clusterpuck (weapon 8; voxel 222_LAM of fury.grp, 64 x 64 x 23; HUD 5776-5790: 5777-5781 the puck
in the hand ready to place, 5783-5786 ready to throw; 5782 / 5787 the empty hand). A round mine like an ice-hockey
puck, about 13 cm across and 5 cm thick. Ion Fury's own pickup voxel, stood on its edge (the face toward the side, as
HUD 5783 holds it): the hand closes round the rear of the rim, fingers on the left face, thumb on the right face.
"""
CONTRACT = 'pipebomb'
RELEASE = True      # done: see the ledger (the game's own voxel, validate, hold checked in the model viewer)


def build(m):
    m.game_voxel('222_LAM', orient='xzy', centre_y=False, at=(0, -11, 0))   # stood on edge: the faces toward +-y
    m.mark('grip', x=(48, 63), y=(-11, 11), z=(18, 45))          # the rear of the rim
    m.mark('muzzle', x=(0, 2), z=(24, 40))
    m.option(grip_axis=(0.0, 1.0), length_m=0.13,
             hold=dict(fist=dict(r=0.016, half=0.024)),            # fingers round the rim, the thumb on the far face
             hud_tiles=[[5777, 5781, 'rest'], [5783, 5786, 'rest']])
