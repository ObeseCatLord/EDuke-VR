"""Duke's laser trip bomb (weapon 8; HUD 2563-2565 show only the hand; pickup 27; placed 2566).

A flat black control panel: a small screen and a slider at one end, a red X emitter boss with its LED in the
middle, a twelve-key pad at the other end, a dark frame. Held flat in the hand and slapped on a wall. Modelled
as a thin plate (thin in y) whose face is on the left. Original work, procedural shapes only.
The model is hidden once placed (counters 4-15), as in the original set.
"""


def build(m):
    m.box((0, 51), (-1, 1), (0, 19), 'black')
    m.box((0, 51), (-2, -2), (0, 19), 'gunmetal')                          # back plate
    m.box((0, 51), (2, 2), (0, 0), 'gunmetal')                             # frame
    m.box((0, 51), (2, 2), (19, 19), 'gunmetal')
    m.box((0, 0), (2, 2), (0, 19), 'gunmetal')
    m.box((51, 51), (2, 2), (0, 19), 'gunmetal')
    face = ['..................................................',
            '..ssssss.........kkkkkkkkkk...........gg.gg.gg....',
            '..sSSSSs..oo....kkkkkkkkkkkk..........gg.gg.gg....',
            '..sSSSSs..yy...kkkkrrrrrrkkkk.....................',
            '..sSSSSs.......kkkrr.rr.rrkkk.........gg.gg.gg....',
            '..sSSSSs..yy...kkkrrr..rrrkkk.........gg.gg.gg....',
            '..ssssss.......kkkrr.rr.rrkkk.....................',
            '...............kkkkrrrrrrkkkk.........gg.gg.gg....',
            '..llllll...b....kkkkkkkkkkkk..........gg.gg.gg....',
            '...........b.....kkkkkkkkkk.......................',
            '..llllll..bbb.........................gg.gg.gg....',
            '......................................gg.gg.gg....',
            '..llllll..........................................',
            '..................................................']
    m.decal('left', (1, 3), face, {'s': ['gunmetal', 4], 'S': ['navy', 3], 'o': ['orange', 5], 'y': ['gold', 5],
                                   'k': ['gunmetal', 2], 'r': ['red', 5], 'l': ['gunmetal', 3], 'b': ['steel', 4],
                                   'g': ['steel', 5]})
    m.box((22, 25), (2, 2), (8, 9), 'red', shade=6)                        # the emitter LED, proud of the face
    m.glow((22, 25), (2, 2), (8, 9))
    m.mark('grip', x=(34, 49), y=(-2, 2), z=(1, 18))
    m.mark('muzzle', x=(21, 26), y=(1, 2), z=(7, 10))
    m.option(upright=True)
