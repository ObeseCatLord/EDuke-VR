"""Sam's black fingerless gloves and exposed forearms (TC tiles 2570, 2574, 6412)."""
CHARACTERS = {
    'serious_sam': dict(
        pchar=None, label='Serious Sam', rig='serioustc', glove_end=0.024,
        look='short black fingerless gloves, reinforced knuckles and warm bare forearms',
        shape=dict(palm_w=1.01, finger_w=.98, thumb_w=1., wrist=.96, forearm=1.02,
                   elbow=1., bands=[(.006, .024, 0.)]),
        offsets=[((.006, .024), False, .002), ((-.073, -.042), True, .002)],
        regions=dict(hand=((9,8,8),(17,15,16),(26,24,24),(41,36,34),(57,51,48)),
                     skin=((92,48,26),(147,84,44),(192,122,72),(225,164,108),(249,204,156)),
                     nail=((149,90,61),(186,123,87),(217,163,124),(233,188,148),(250,212,178)),
                     cuff=((5,4,4),(11,10,10),(20,18,18),(28,26,26),(39,35,33)),
                     forearm=((73,36,20),(121,63,35),(162,91,51),(197,129,78),(233,176,122))))
}
