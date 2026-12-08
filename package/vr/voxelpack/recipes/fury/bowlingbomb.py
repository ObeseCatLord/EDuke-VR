"""Ion Fury's Bowling Bomb (weapon 5; voxel 232_BOMB of fury.grp, 46 x 46 x 55; HUD 6938-6941 show it in the hand,
6932-6937 light its fuse with a lighter, 6942-6943 are the empty hand after the throw). A round bomb with a skull
and a short fuse on top. Ion Fury's own pickup voxel, held upright like the pipe bomb: the ball sits in a closed
hand, the fingers round its near side, the thumb round its far side (HUD 6940). About 12 cm across.
Per HUD tile: 6932-6937 (the lighter at the fuse) map to the bomb in the hand too, since the bomb is what is being
lit; from 6935 (the flame on the fuse) a fullbright spark burns at the fuse's free end (the moving part 'spark': it
sits hidden inside the ball at rest and moves out to the fuse tip on frame fire_06), through the held tiles
6938-6941. The hand never moves.
"""
CONTRACT = 'pipebomb'
RELEASE = True      # done: see the ledger (the game's own voxel, validate, hold checked in the model viewer)


def build(m):
    m.game_voxel('232_BOMB')
    m.material('spark', [189, 193, 197, 248, 203, 204, 204])        # Ion Fury palette: deep orange .. white-hot
    # the pickup voxel is a hollow shell and the exporter gives interior cells the nearest voxel's part, so the spark
    # sits in a small solid block of the body's own part inside the ball (else the interior round it would move too)
    m.box((18, 25), (-4, 3), (26, 33), 'spark')
    m.box((21, 22), (-1, 0), (29, 30), 'spark')                       # inside the ball at rest
    m.glow((21, 22), (-1, 0), (29, 30))
    m.assign('spark', (21, 22), (-1, 0), (29, 30))
    m.animate('spark', {6: dict(move=(-20, 0, -21))})                 # out at the fuse's free end (x 1-2, z 8-9)
    m.mark('grip', x=(4, 41), y=(-18, 18), z=(24, 50))           # the ball's lower half, inside the hand
    m.option(upright=True, scale_axis=2, muzzle='v6', length_m=0.145,
             hold=dict(fist=dict(r=0.045, half=0.045)),            # a fist round the ball, the thumb round its far side
             hud_tiles=[[6932, 6934, 'rest'], [6935, 6941, 'fire_06']])
