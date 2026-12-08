"""Ion Fury's Bowling Bomb (weapon 5; voxel 232_BOMB of fury.grp, 46 x 46 x 55; HUD 6938-6941 show it in the hand,
6932-6937 light its fuse with a lighter, 6942-6943 are the empty hand after the throw). A round bomb with a skull
and a short fuse on top. Ion Fury's own pickup voxel, held upright like the pipe bomb: the ball sits in a closed
hand, the fingers round its near side, the thumb round its far side (HUD 6940). About 12 cm across.
"""
CONTRACT = 'pipebomb'
RELEASE = True      # done: see the ledger (the game's own voxel, validate, hold checked in the model viewer)


def build(m):
    m.game_voxel('232_BOMB')
    m.mark('grip', x=(4, 41), y=(-18, 18), z=(24, 50))           # the ball's lower half, inside the hand
    m.option(upright=True, scale_axis=2, muzzle='v6', length_m=0.145,
             hold=dict(fist=dict(r=0.045, half=0.045)),            # a fist round the ball, the thumb round its far side
             hud_tiles=[[6938, 6941, 'rest']])
