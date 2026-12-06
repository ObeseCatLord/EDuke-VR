"""Alien Armageddon Versa's bow (HUD 8930-8935 / 19280-19285, pickup 8938): a black recurve bow, held upright.
x = from the bow's back (toward the target) to the string, z = down; the grip's middle is z = 37."""

MID = 37


def bow(m):
    for s in (-1, 1):                                  # s = -1: the upper half, +1: the lower half
        def Z(d):
            return MID + s * d
        # riser: a flare at each end of the grip, then a skeleton arm with a cut-out up to the limb pocket
        for d in range(5, 8):
            m.box((1, 7), (-2, 2), (Z(d), Z(d)), 'gunmetal')
        for d in range(8, 15):
            m.box((2 + (d - 8) // 3, 6 + (d - 8) // 3), (-2, 2), (Z(d), Z(d)), 'black')
        for d in range(9, 12):
            m.box((4, 5), (-2, 2), (Z(d), Z(d)), None)
        m.paint((1, 8), (-2, 2), (Z(7), Z(7)), 'black', shade=1)
        for d in (12, 13):                             # the dark red marks on the riser (HUD 8930)
            m.paint((3, 9), (-2, -2), (Z(d), Z(d)), 'darkred', shade=4)
            m.paint((3, 9), (2, 2), (Z(d), Z(d)), 'darkred', shade=4)
        # limb: flat (5 wide, 2 thick), sweeping back, narrowing, with the recurved tip
        for d in range(14, 32):
            x = int(round(4 + 14 * ((d - 13) / 18.0) ** 1.4))
            hw = 2 if d < 26 else 1
            m.box((x, x + 1), (-hw, hw), (Z(d), Z(d)), 'black')
        for d in range(32, 38):
            x = int(round(18 - (d - 31) * 0.5))
            m.box((x, x + 1), (-1, 1), (Z(d), Z(d)), 'black')
        m.box((19, 20), (0, 0), (Z(33), Z(33)), 'black')       # string nock
        m.paint((0, 20), (-2, 2), (Z(14), Z(14)), 'gunmetal', shade=5)      # limb bolt plate
    # the arrow shelf over the grip and the sight window cut into the right of the upper riser arm
    m.box((0, 7), (-2, 2), (MID - 6, MID - 5), 'gunmetal')
    m.box((2, 9), (-2, -1), (MID - 12, MID - 7), None)
    # grip: narrower and thinner than the riser, wrapped
    m.box((3, 6), (-2, 2), (MID - 4, MID + 4), 'rubber')
    for z in range(MID - 3, MID + 4, 2):
        m.paint((3, 6), (-2, 2), (z, z), 'gunmetal', shade=2)
    # string
    m.box((20, 20), (0, 0), (MID - 33, MID + 33), 'white', shade=4)
    m.box((20, 20), (0, 0), (MID - 1, MID + 1), 'red', shade=3)            # nocking point serving


PARTS = {
    'versa_bow_bow': (bow, "Versa's recurve bow, upright: skeleton riser with arrow shelf, sight window and wrapped grip, flat "
                           'black limbs with recurved tips, the string with its nocking point.'),
}
