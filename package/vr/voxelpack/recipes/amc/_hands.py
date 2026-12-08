"""AMC Squad's playable characters' own VR hands (data for build_hands.py: CHARACTERS = {name: CHARS entry + glove_end,
offsets, gloss, rig}); written to exports/eduke32/games/amc/hands/<character>/vr_hand_{left,right}_shell.*, the
engine's per-character slot (charvar CHAR, charonly: a character without its own hands keeps its 2D weapon sprites).
Folder names are the engine side's: james 0, zaxtor 1, merlijn 2, highwire 3, sang 4, rusty 5, geoffrey 6, mikko 7,
cultist 9, bombshell 10, maarten 11, jane 12, micky 13, snowfall 14, micky_nosuit 15, rosa 16, kagura 17, wheaton 18,
cassandra 20.
Each character's look comes from its own default first-person hand tiles (CODE/PLAYER/CHAR/<NAME>.CON: C_PISTOL_R,
C_PUNCH, C_ARM_*; AMCART.GRP), proportions as width factors on the shared skeleton (so every hold and support pose
applies unchanged) and five-step ramps: the 8/27/50/73/92 % brightness pixels of each region in those tiles,
measured once (work/t/ramps.py); constants only, nothing of AMC is read or shipped.
Regions: hand (glove or bare hand), skin (fingers bare from the middle joint: fingerless gloves; `bare_from='knuckle'`:
whole fingers, e.g. a gauntlet's metal fingers), nail, cuff (the glove's wrist strap, raised by `offsets`), forearm
(sleeve or bare arm), plus any region named by a `paint` rule (dict(region, z=(m, m) along the arm in the wrist frame,
z < 0 the hand, dorsal=True for the back only, x=(m, m) across, fingers=True to paint fingers too); first hit wins).
`offsets` items are ((z0, z1), dorsal, metres along the normal[, (x0, x1)]): raised straps, cuffs, plates, studs.
The look is each character's default (CHAR_APP 0: episodes 1-2 and the character's base look); the alternates of
CHAR_APP (James's bionic arm 1 / Abyssal 512 / Ringworld 64, Crusader Sang 2, Berserker Merlijn 4, SMART Highwire 16,
Rusty's hunter outfit 32 / 65536, Micky's alternate suit 256, set together from episode 3 on) are not modelled.
Proportions: side-on profiles of the C_PUNCH tiles (work/t/prof2.py: fist thickness, the narrowest point behind it,
the arm half / one fist-to-wrist length on) against James's 5186 (wrist / fist 0.70, forearm / fist 0.87 -> James's
factors); the women (P_GENDER FEMALE: Bombshell, Jane, Rosa, Kagura, Cassandra) on Shelly's slender base."""

# shared proportion bases (width factors on Duke's shell; only widths change, the skeleton and every pose are shared)
MAN = dict(palm_w=0.95, finger_w=0.93, thumb_w=0.95, wrist=0.97, forearm=0.90, elbow=0.95)
BARE_MAN = dict(palm_w=0.95, finger_w=0.95, thumb_w=0.95, wrist=0.90, forearm=0.85, elbow=0.95)
WOMAN = dict(palm_w=0.76, palm_back=0.76, palm_front=0.88, finger_w=0.74, finger_back=0.78, finger_front=0.90,
             thumb_w=0.76, wrist=0.63, forearm=0.56, elbow=0.97)
SKIN_TAN = ((109, 60, 38), (140, 90, 60), (168, 124, 88), (186, 145, 105), (204, 166, 128))   # 12237 / 16056 (bare)
NAIL_TAN = ((174, 125, 89), (186, 145, 105), (200, 165, 125), (212, 180, 140), (224, 196, 160))

CHARACTERS = {
    # James (CHAR 0), the default look (JAMES.CON's last branch: C_PISTOL_R 8988, C_PUNCH 5186, C_ARM_1..3 5182 /
    # 9007 / 5350): black leather fingerless gloves (pale bare fingers from the middle joint, 5186 / 9426), a
    # darker strap round the wrist, a long charcoal sleeve. Proportions measured on 5186 (side on, wrist at the strap
    # 105,72 -> knuckles 20,40, L = 91 px; work/t/amcj1/prof.png): the arm at the wrist is 0.93 of the fist's
    # thickness half a length on, so the sleeve meets the glove almost flush (thicker at the wrist than Duke's
    # tapered bare wrist) and the forearm runs on without a bulge; a slightly lighter hand than Duke's. Skin pale
    # (5186 fingers). The glove's leather is smooth (no gloss streaks: they read as speckle in the viewer).
    'amc_james': dict(
        pchar=None, label='James (AMC Squad)', rig='amc/hands/james',
        look='black leather fingerless gloves with a raised wrist strap, pale bare fingers from the middle joint, a '
             'long charcoal sleeve; the sleeve flush with the glove at the wrist',
        shape=dict(palm_w=0.95, finger_w=0.93, thumb_w=0.95, wrist=0.97, forearm=0.90, elbow=0.95,
                   bands=[(0.006, 0.022, 0.0)]),
        glove_end=0.022,
        offsets=[((0.006, 0.022), False, 0.0025), ((0.022, 0.30), False, 0.0015)],      # wrist strap, sleeve
        regions=dict(hand=((8, 8, 4), (16, 12, 16), (24, 24, 24), (36, 32, 32), (44, 40, 44)),
                     skin=((109, 93, 80), (141, 117, 105), (157, 133, 121), (182, 157, 141), (226, 198, 178)),
                     nail=((157, 133, 121), (182, 157, 141), (200, 175, 160), (214, 190, 172), (232, 210, 196)),
                     cuff=((4, 4, 4), (8, 8, 4), (12, 12, 12), (16, 12, 16), (24, 24, 24)),
                     forearm=((20, 16, 16), (24, 24, 24), (30, 28, 28), (36, 32, 32), (48, 44, 46)))),
    # Zaxtor (CHAR 1; C_PISTOL_R 8993, C_PUNCH 5965, C_ARM_1 16054): a reptile's clawed, scaly dark grey-brown hand,
    # long dark claws, a dark two-tone strap round the wrist, a lighter scaly forearm (5965: wrist / fist 0.81 with
    # the hand open; a lean arm). The scales are left out (they read as speckle); the claws are the nails, lengthened.
    'amc_zaxtor': dict(
        pchar=None, label='Zaxtor (AMC Squad)', rig='amc/hands/zaxtor',
        look='scaly dark grey-brown clawed hands with long dark claws, a raised dark strap round the wrist, a lighter '
             'grey-brown scaly forearm',
        shape=dict(palm_w=1.0, finger_w=0.92, thumb_w=0.95, wrist=0.95, forearm=0.90, elbow=0.95, tip=1.6),
        glove_end=None,
        paint=[dict(region='cuff', z=(0.022, 0.050)), dict(region='forearm', z=(0.050, 0.5))],
        offsets=[((0.022, 0.050), False, 0.006)],
        regions=dict(hand=((20, 16, 14), (32, 26, 24), (44, 38, 36), (60, 52, 50), (85, 68, 64)),
                     nail=((12, 10, 8), (24, 20, 16), (40, 32, 28), (60, 48, 44), (93, 80, 72)),
                     cuff=((16, 12, 12), (24, 20, 18), (32, 28, 24), (44, 38, 34), (56, 52, 52)),
                     forearm=((60, 48, 44), (76, 64, 56), (93, 76, 68), (101, 85, 76), (115, 99, 86)))),
    # Merlijn (CHAR 2; the knight armour, his default: C_PISTOL_R 8992, C_PUNCH 4971, C_ARM_1 15973): a plate
    # gauntlet in lilac-grey steel with bronze finger plates, the cuff flaring at the wrist, a steel vambrace (4971:
    # wrist / fist 0.85, the arm one length on 1.23 of the fist: bulky).
    'amc_merlijn': dict(
        pchar=None, label='Merlijn (AMC Squad)', rig='amc/hands/merlijn',
        look='a lilac-grey steel plate gauntlet with bronze finger plates, a raised flared cuff, a steel vambrace with '
             'a plate edge',
        shape=dict(palm_w=1.06, palm_back=1.12, finger_w=1.04, finger_back=1.08, thumb_w=1.04, wrist=1.15,
                   forearm=1.28, elbow=1.0),
        glove_end=None, bare_from='knuckle',
        paint=[dict(region='seam', z=(0.034, 0.041)), dict(region='cuff', z=(0.0, 0.034))],
        offsets=[((0.0, 0.034), False, 0.004), ((0.041, 0.30), False, 0.002), ((-0.09, -0.02), True, 0.002)],
        regions=dict(hand=((38, 35, 41), (48, 44, 52), (72, 68, 80), (98, 92, 104), (124, 118, 130)),
                     skin=((32, 16, 8), (52, 30, 8), (78, 44, 20), (104, 62, 36), (132, 86, 56)),
                     cuff=((41, 38, 44), (52, 48, 56), (76, 72, 84), (102, 96, 108), (128, 122, 134)),
                     seam=((28, 26, 30), (36, 34, 40), (46, 44, 50), (56, 52, 60), (68, 64, 72)),
                     forearm=((35, 32, 36), (44, 40, 46), (66, 62, 70), (88, 82, 92), (112, 104, 114)))),
    # Highwire (CHAR 3; regular Highwire: C_PISTOL_R 5961, C_PUNCH 6054, C_ARM_1 5960): a worn grey leather glove
    # weathered orange over the knuckles and the back, a wide grey-brown sleeve whose cuff wraps the wrist (6054:
    # wrist / fist 0.65, one length on 0.89 of the fist: James's build).
    'amc_highwire': dict(
        pchar=None, label='Highwire (AMC Squad)', rig='amc/hands/highwire',
        look='worn grey leather gloves weathered orange on the back, a raised wrapped sleeve cuff, a grey-brown sleeve',
        shape=dict(MAN, wrist=0.95, forearm=0.92),
        glove_end=0.010,
        paint=[dict(region='cuff', z=(0.010, 0.050))],
        offsets=[((0.010, 0.050), False, 0.004), ((0.050, 0.30), False, 0.0015)],
        regions=dict(hand=((36, 32, 30), (56, 50, 48), (76, 68, 64), (98, 84, 74), (128, 96, 72)),
                     cuff=((44, 36, 32), (64, 52, 48), (80, 66, 58), (96, 80, 70), (121, 101, 89)),
                     forearm=((48, 36, 32), (64, 52, 48), (76, 64, 56), (93, 76, 68), (121, 101, 89)))),
    # Sang (CHAR 4, default Sang: C_PISTOL_R 8987 and C_PUNCH 12237 are the Cultist's bare hand, but every two-handed
    # and held-gun arm (WEP_SANG.CON: C_ARM_1 16056, C_ARM_2 9003, CHOLDING_R 9430) wears his wide black robe sleeve
    # with a red patterned trim at its edge over a bare tan hand: the sleeve is modelled, flared from the wrist.
    'amc_sang': dict(
        pchar=None, label='Sang (AMC Squad)', rig='amc/hands/sang',
        look='bare tan hands, a wide black robe sleeve from the wrist with a raised dark-red trim at its edge',
        shape=dict(BARE_MAN, wrist=1.05, forearm=1.35, elbow=1.05),
        glove_end=None,
        paint=[dict(region='cuff', z=(0.012, 0.042)), dict(region='forearm', z=(0.042, 0.5))],
        offsets=[((0.012, 0.042), False, 0.007), ((0.042, 0.30), False, 0.004)],
        regions=dict(hand=((113, 64, 40), (141, 85, 56), (153, 101, 68), (174, 125, 89), (186, 145, 105)),
                     nail=((153, 101, 68), (174, 125, 89), (186, 145, 105), (198, 161, 121), (210, 176, 138)),
                     cuff=((60, 16, 8), (88, 28, 14), (116, 40, 20), (140, 56, 30), (160, 74, 44)),
                     forearm=((10, 4, 4), (18, 10, 6), (26, 18, 12), (36, 24, 16), (48, 34, 26)))),
    # The Cultist (CHAR 9; C_PISTOL_R 8987, C_PUNCH 12237, C_ARM_1 15968): bare tan hands and forearms, a lean man's
    # arm (12237: wrist / fist 0.54, the forearm 0.54 of the fist: slimmer than James's sleeve; A.W.O.L.'s lean arm).
    'amc_cultist': dict(
        pchar=None, label='Cultist (AMC Squad)', rig='amc/hands/cultist',
        look='bare tan hands and forearms, a lean male arm',
        shape=dict(BARE_MAN), glove_end=None,
        regions=dict(hand=SKIN_TAN, nail=NAIL_TAN, forearm=SKIN_TAN, cuff=SKIN_TAN)),
    # Rusty (CHAR 5, default: C_PISTOL_R 8995, C_PUNCH 6725, C_ARM_1 6903): black leather gloves, a thick dark-brown
    # leather sleeve with a wide cuff at the wrist bound by two raised straps (6725: the cuff 1.05 of the fist one
    # length on: a heavy sleeve).
    'amc_rusty': dict(
        pchar=None, label='Rusty (AMC Squad)', rig='amc/hands/rusty',
        look='black leather gloves, a thick dark-brown leather sleeve with a wide cuff bound by two raised straps',
        shape=dict(MAN, wrist=1.08, forearm=1.10, elbow=1.0),
        glove_end=0.008,
        paint=[dict(region='strap', z=(0.026, 0.034)), dict(region='strap', z=(0.046, 0.054)),
               dict(region='cuff', z=(0.008, 0.070))],
        offsets=[((0.008, 0.070), False, 0.003), ((0.026, 0.034), False, 0.003), ((0.046, 0.054), False, 0.003),
                 ((0.070, 0.30), False, 0.002)],
        regions=dict(hand=((6, 6, 6), (16, 12, 14), (30, 26, 26), (48, 44, 44), (72, 66, 66)),
                     cuff=((14, 10, 8), (24, 18, 16), (36, 30, 28), (52, 44, 40), (72, 60, 52)),
                     strap=((24, 18, 14), (40, 32, 28), (56, 46, 40), (72, 60, 52), (92, 76, 66)),
                     forearm=((16, 12, 14), (24, 22, 22), (36, 32, 32), (52, 44, 40), (76, 64, 58)))),
    # Geoffrey (CHAR 6; C_PISTOL_R 8997, C_PUNCH 12234, C_ARM_1 15971): black gloves with a rust-brown leather pad
    # over the knuckles, a flared rust-brown gauntlet cuff at the wrist, a black sleeve (12234: wrist / fist 0.61,
    # one length on 0.81).
    'amc_geoffrey': dict(
        pchar=None, label='Geoffrey (AMC Squad)', rig='amc/hands/geoffrey',
        look='black gloves with a raised rust-brown knuckle pad, a flared rust-brown gauntlet cuff, a black sleeve',
        shape=dict(MAN, wrist=0.95, forearm=0.90),
        glove_end=None,
        paint=[dict(region='plate', z=(-0.095, -0.062), dorsal=True, x=(-0.034, 0.030)),
               dict(region='cuff', z=(0.004, 0.060)), dict(region='forearm', z=(0.060, 0.5))],
        offsets=[((-0.095, -0.062), True, 0.004, (-0.034, 0.030)), ((0.004, 0.060), False, 0.005),
                 ((0.060, 0.30), False, 0.0015)],
        regions=dict(hand=((8, 8, 6), (18, 14, 14), (26, 24, 24), (36, 32, 32), (52, 44, 40)),
                     plate=((32, 16, 8), (48, 28, 16), (68, 36, 24), (85, 48, 28), (105, 60, 36)),
                     cuff=((28, 14, 8), (44, 26, 16), (62, 34, 22), (80, 46, 28), (100, 56, 34)),
                     forearm=((16, 14, 14), (24, 22, 22), (32, 28, 26), (38, 34, 34), (48, 44, 44)))),
    # Mikko (CHAR 7; C_PISTOL_R 8989, C_PUNCH 12240, C_ARM_1 7026): dark tactical gloves (a hex weave, left smooth: it
    # reads as speckle), a raised device box on the back of the hand, a chunky segmented bracer at the wrist, a dark
    # sleeve (12240: wrist / fist 0.60, the bracer 0.95 of the fist).
    'amc_mikko': dict(
        pchar=None, label='Mikko (AMC Squad)', rig='amc/hands/mikko',
        look='dark tactical gloves with a raised device box on the back of the hand, a chunky raised bracer at the '
             'wrist, a dark sleeve',
        shape=dict(MAN, wrist=1.0, forearm=0.92),
        glove_end=None,
        paint=[dict(region='plate', z=(-0.060, -0.022), dorsal=True, x=(-0.014, 0.014)),
               dict(region='cuff', z=(0.006, 0.062)), dict(region='forearm', z=(0.062, 0.5))],
        offsets=[((-0.060, -0.022), True, 0.006, (-0.014, 0.014)), ((0.006, 0.062), False, 0.006),
                 ((0.062, 0.30), False, 0.0015)],
        regions=dict(hand=((8, 8, 6), (16, 12, 16), (24, 24, 24), (32, 28, 26), (40, 36, 36)),
                     plate=((20, 18, 18), (30, 28, 28), (42, 40, 40), (54, 50, 50), (68, 64, 64)),
                     cuff=((14, 12, 10), (28, 22, 20), (44, 38, 34), (56, 52, 50), (76, 64, 56)),
                     forearm=((16, 12, 16), (24, 24, 24), (34, 30, 30), (44, 40, 44), (58, 48, 44)))),
    # Bombshell (CHAR 10, a woman; C_PISTOL_R 8999, C_PUNCH 12243, C_ARM_1 15972): black leather gloves to the
    # wrist, a pale grey wrap round the wrist and lower forearm, bare tan skin above it; slender.
    'amc_bombshell': dict(
        pchar=None, label='Bombshell (AMC Squad)', rig='amc/hands/bombshell',
        look='a slender woman: black leather gloves to the wrist, a raised pale grey wrap over the wrist and lower '
             'forearm, bare tan forearm above it',
        shape=dict(WOMAN, palm_w=0.73, palm_back=0.73, palm_front=0.85, finger_w=0.71, thumb_w=0.73, wrist=0.76, forearm=0.63, elbow=0.97),  # measured, work/t/prof3.py: 12243 (K 12,35 -> W 122,62): palm 0.49 L, wrist / palm 0.78, the arm 0.5 L on / palm 0.84
        glove_end=None,
        paint=[dict(region='cuff', z=(0.010, 0.100)), dict(region='forearm', z=(0.100, 0.5))],
        offsets=[((0.010, 0.100), False, 0.002)],
        regions=dict(hand=((2, 2, 2), (6, 6, 6), (12, 12, 10), (24, 20, 20), (44, 40, 44)),
                     cuff=((60, 56, 58), (84, 78, 80), (104, 96, 100), (124, 114, 118), (146, 136, 140)),
                     forearm=((101, 66, 48), (129, 89, 64), (153, 113, 84), (176, 133, 100), (198, 156, 118)))),
    # Maarten (CHAR 11; C_PISTOL_R 38282, C_PUNCH 38278, C_ARM_1 38298): black gloves, a dark mail sleeve and a big
    # gold vambrace on the back of the forearm set with pearl studs (38278: the bracer stands well off the arm).
    'amc_maarten': dict(
        pchar=None, label='Maarten (AMC Squad)', rig='amc/hands/maarten',
        look='black gloves, a dark mail sleeve, a raised gold vambrace on the back of the forearm with four raised '
             'pearl studs',
        shape=dict(MAN, wrist=1.0, forearm=1.02),
        glove_end=0.006,
        paint=[dict(region='stud', z=(0.040, 0.052), dorsal=True, x=(-0.007, 0.007)),
               dict(region='stud', z=(0.075, 0.087), dorsal=True, x=(-0.007, 0.007)),
               dict(region='stud', z=(0.110, 0.122), dorsal=True, x=(-0.007, 0.007)),
               dict(region='stud', z=(0.145, 0.157), dorsal=True, x=(-0.007, 0.007)),
               dict(region='bracer', z=(0.020, 0.185), dorsal=True)],
        offsets=[((0.020, 0.185), True, 0.005),
                 ((0.040, 0.052), True, 0.005, (-0.007, 0.007)), ((0.075, 0.087), True, 0.005, (-0.007, 0.007)),
                 ((0.110, 0.122), True, 0.005, (-0.007, 0.007)), ((0.145, 0.157), True, 0.005, (-0.007, 0.007))],
        regions=dict(hand=((2, 2, 2), (10, 6, 6), (22, 20, 20), (40, 38, 38), (64, 58, 58)),
                     cuff=((2, 2, 2), (10, 6, 6), (22, 20, 20), (40, 38, 38), (64, 58, 58)),
                     bracer=((90, 66, 30), (128, 98, 50), (164, 132, 76), (196, 166, 104), (220, 194, 136)),
                     stud=((112, 102, 94), (140, 128, 118), (170, 158, 148), (194, 184, 176), (214, 206, 200)),
                     forearm=((14, 14, 14), (24, 24, 24), (34, 32, 32), (46, 44, 44), (60, 56, 56)))),
    # Jane (CHAR 12, a woman; C_PISTOL_R 8998, C_PUNCH 15089, C_ARM_1 16057): white-silver metal hands, a beige
    # metal cuff ring with a domed rivet on top, a blue sleeve; slender hands, a fuller sleeve (15089).
    'amc_jane': dict(
        pchar=None, label='Jane (AMC Squad)', rig='amc/hands/jane',
        look='a slender woman: white-silver metal hands, a raised beige cuff ring with a domed rivet, a blue sleeve',
        shape=dict(WOMAN, palm_w=0.85, palm_back=0.85, palm_front=0.97, finger_w=0.83, thumb_w=0.85, wrist=0.75, forearm=1.3, elbow=1.0),  # measured, work/t/prof3.py: 15089 (K 5,45 -> W 105,50): palm 0.61 L, wrist / palm 0.77, the sleeve 0.5 L on / palm 1.97 (a puffed sleeve; taken as 1.30)
        glove_end=None,
        paint=[dict(region='stud', z=(0.012, 0.030), dorsal=True, x=(-0.009, 0.009)),
               dict(region='cuff', z=(-0.004, 0.048)), dict(region='forearm', z=(0.048, 0.5))],
        offsets=[((-0.004, 0.048), False, 0.005), ((0.012, 0.030), True, 0.006, (-0.009, 0.009)),
                 ((0.040, 0.30), False, 0.002)],
        regions=dict(hand=((44, 44, 51), (56, 56, 64), (90, 88, 98), (124, 120, 132), (160, 156, 168)),
                     cuff=((87, 74, 64), (109, 93, 80), (150, 128, 114), (186, 160, 144), (210, 182, 166)),
                     stud=((67, 64, 70), (84, 80, 88), (116, 112, 122), (150, 146, 156), (184, 180, 190)),
                     forearm=((16, 20, 32), (26, 34, 56), (38, 48, 78), (54, 68, 106), (90, 112, 160)))),
    # Micky (CHAR 13, in his suit: C_PISTOL_R 8990, C_PUNCH 16445, C_ARM_1 15969): black gloves with a dark cuff, a
    # thick navy-blue suit sleeve (16445: the sleeve 1.18 of the fist one length on).
    'amc_micky': dict(
        pchar=None, label='Micky (AMC Squad)', rig='amc/hands/micky',
        look='black gloves with a raised dark cuff, a thick navy-blue suit sleeve',
        shape=dict(MAN, wrist=1.08, forearm=1.18, elbow=1.0),
        glove_end=0.030,
        offsets=[((0.006, 0.030), False, 0.003), ((0.030, 0.30), False, 0.002)],
        regions=dict(hand=((6, 6, 6), (14, 12, 10), (24, 24, 24), (40, 36, 40), (56, 52, 52)),
                     cuff=((6, 6, 4), (12, 12, 8), (20, 16, 16), (32, 28, 28), (44, 40, 44)),
                     forearm=((20, 24, 44), (32, 40, 64), (44, 56, 93), (52, 64, 101), (64, 78, 122)))),
    # Snowfall (CHAR 14; C_PUNCH 20872, C_ARM_1 20970; his C_PISTOL_R 8996 is drawn in a blue suit unlike the other
    # two, which agree: the white look is taken): white armoured gauntlets, a white cuff, a dark ribbed sleeve.
    'amc_snowfall': dict(
        pchar=None, label='Snowfall (AMC Squad)', rig='amc/hands/snowfall',
        look='white-grey armoured gauntlets with a raised white cuff, a dark brown-black ribbed sleeve',
        shape=dict(MAN, wrist=0.98, forearm=1.0),
        glove_end=None,
        paint=[dict(region='seam', z=(0.060, 0.30), x=(-0.004, 0.004)),
               dict(region='cuff', z=(0.0, 0.040)), dict(region='forearm', z=(0.040, 0.5))],
        offsets=[((0.0, 0.040), False, 0.004), ((0.040, 0.30), False, 0.002)],
        regions=dict(hand=((60, 57, 64), (76, 72, 80), (112, 108, 118), (146, 142, 152), (176, 172, 182)),
                     cuff=((67, 64, 70), (84, 80, 88), (120, 116, 126), (156, 152, 162), (186, 182, 192)),
                     seam=((10, 8, 8), (16, 12, 12), (22, 18, 18), (30, 26, 24), (40, 36, 34)),
                     forearm=((16, 12, 16), (26, 22, 22), (40, 36, 34), (56, 50, 46), (80, 72, 64)))),
    # Micky out of his suit (CHAR 15; C_PISTOL_R 16621, C_PUNCH 16485): blue rubber gloves to the wrist, a grey
    # sleeve; the lean arm of 12237 (16485 profiles as 12237: wrist / fist 0.54).
    'amc_micky_nosuit': dict(
        pchar=None, label='Micky without the suit (AMC Squad)', rig='amc/hands/micky_nosuit',
        look='blue rubber gloves to the wrist with a slight cuff, a grey sleeve',
        shape=dict(BARE_MAN, forearm=0.88),
        glove_end=0.016,
        offsets=[((0.004, 0.016), False, 0.0015), ((0.016, 0.30), False, 0.0015)],
        regions=dict(hand=((30, 40, 66), (56, 70, 110), (90, 110, 158), (113, 137, 182), (141, 174, 210)),
                     cuff=((30, 40, 66), (56, 70, 110), (90, 110, 158), (113, 137, 182), (141, 174, 210)),
                     forearm=((40, 40, 44), (62, 58, 62), (86, 80, 82), (104, 98, 102), (124, 118, 122)))),
    # Rosa (CHAR 16, a woman; C_PISTOL_R 9000, C_PUNCH 32342, C_ARM_1 32330): pale bare fingers and knuckles, a black
    # glove-sleeve over the back of the hand and the forearm; slender.
    'amc_rosa': dict(
        pchar=None, label='Rosa (AMC Squad)', rig='amc/hands/rosa',
        look='a slender woman: pale bare fingers and knuckles, a black sleeve over the back of the hand and the forearm',
        shape=dict(WOMAN, palm_w=0.85, palm_back=0.85, palm_front=0.97, finger_w=0.83, thumb_w=0.85, wrist=0.75, forearm=0.6, elbow=0.97),  # measured, work/t/prof3.py: 32342 (sword cropped; K 88,190 -> W 180,210): wrist / palm 0.80 (her fist is turned toward the camera, so its thickness reads high: palm taken as 0.85; the forearm leaves the tile: Shelly-like 0.60)
        glove_end=None, bare_from='knuckle',
        paint=[dict(region='skin', z=(-0.20, -0.068))],
        offsets=[((-0.060, 0.30), False, 0.0015)],
        regions=dict(hand=((6, 6, 6), (14, 12, 10), (22, 20, 20), (36, 32, 32), (52, 44, 40)),
                     skin=((89, 76, 72), (112, 96, 90), (148, 130, 122), (176, 158, 150), (198, 184, 178)),
                     nail=((128, 115, 108), (160, 144, 136), (184, 168, 160), (204, 190, 184), (220, 210, 206)),
                     cuff=((6, 6, 6), (14, 12, 10), (22, 20, 20), (36, 32, 32), (52, 44, 40)),
                     forearm=((6, 6, 6), (14, 12, 10), (22, 20, 20), (36, 32, 32), (52, 44, 40)))),
    # Kagura (CHAR 17, a woman; C_PISTOL_R 27300, C_PUNCH 27294, C_ARM_1 27329): silver armoured finger plates, black
    # glove and long black sleeve; slender (27294).
    'amc_kagura': dict(
        pchar=None, label='Kagura (AMC Squad)', rig='amc/hands/kagura',
        look='a slender woman: silver armoured fingers, a black glove and long black sleeve',
        shape=dict(WOMAN, palm_w=0.82, palm_back=0.82, palm_front=0.94, finger_w=0.8, thumb_w=0.82, wrist=0.73, forearm=0.56, elbow=0.97),  # measured, work/t/prof3.py: 27294 (K 5,45 -> W 110,62): palm 0.55 L, wrist / palm 0.75, the arm 0.5 L on / palm 0.73
        glove_end=None, bare_from='knuckle',
        offsets=[((0.0, 0.30), False, 0.0015)],
        regions=dict(hand=((2, 2, 2), (6, 6, 6), (16, 14, 14), (30, 28, 28), (44, 40, 44)),
                     skin=((35, 33, 35), (44, 42, 44), (66, 62, 64), (92, 86, 90), (120, 114, 118)),
                     cuff=((2, 2, 2), (6, 6, 6), (16, 14, 14), (30, 28, 28), (44, 40, 44)),
                     forearm=((2, 2, 2), (6, 6, 6), (16, 14, 14), (30, 28, 28), (44, 40, 44)))),
    # Wheaton (CHAR 18; C_PISTOL_R 35920, C_PUNCH 35925, C_ARM_1 35914): black fingerless gloves with a steel stud on
    # the back, bare tan-brown fingers, a big grey armour bracer on the forearm (35925: one length on 0.87 of the
    # open hand; the bracer bulky).
    'amc_wheaton': dict(
        pchar=None, label='Wheaton (AMC Squad)', rig='amc/hands/wheaton',
        look='black fingerless gloves with a raised steel stud on the back, bare tan-brown fingers, a raised grey '
             'armour bracer on the forearm',
        shape=dict(MAN, wrist=1.0, forearm=1.15, elbow=1.0),
        glove_end=None,
        paint=[dict(region='stud', z=(-0.052, -0.034), dorsal=True, x=(-0.022, -0.004)),
               dict(region='forearm', z=(0.030, 0.5))],
        offsets=[((-0.052, -0.034), True, 0.004, (-0.022, -0.004)), ((0.030, 0.30), False, 0.006)],
        regions=dict(hand=((14, 12, 14), (24, 24, 24), (36, 32, 32), (44, 40, 44), (56, 52, 52)),
                     skin=((68, 36, 24), (105, 62, 38), (140, 90, 58), (165, 114, 78), (190, 148, 108)),
                     nail=((140, 90, 58), (165, 114, 78), (186, 140, 104), (200, 160, 124), (214, 180, 146)),
                     stud=((64, 62, 66), (88, 86, 90), (112, 110, 116), (138, 134, 140), (164, 160, 168)),
                     cuff=((14, 12, 14), (24, 24, 24), (36, 32, 32), (44, 40, 44), (56, 52, 52)),
                     forearm=((40, 36, 36), (58, 54, 54), (84, 78, 78), (104, 96, 98), (120, 112, 116)))),
    # Cassandra (CHAR 20, a woman, the dream levels; C_PUNCH 34037 only): bare brown skin, a raised double gold bangle
    # at the wrist, a dark-blue patterned sleeve above it; slender.
    'amc_cassandra': dict(
        pchar=None, label='Cassandra (AMC Squad)', rig='amc/hands/cassandra',
        look='a slender woman: bare brown skin, a raised double gold bangle (two rings, a dark groove between) at the wrist, a dark-blue sleeve',
        shape=dict(WOMAN, palm_w=0.7, palm_back=0.7, palm_front=0.82, finger_w=0.68, thumb_w=0.7, wrist=0.86, forearm=0.61, elbow=0.97),  # measured, work/t/prof3.py: 34037 (K 5,50 -> W 125,68): palm 0.47 L, wrist / palm 0.89, the sleeve 0.5 L on / palm 0.81
        glove_end=None,
        paint=[dict(region='seam', z=(0.034, 0.038)), dict(region='bangle', z=(0.022, 0.050)),
               dict(region='forearm', z=(0.060, 0.5))],
        offsets=[((0.022, 0.050), False, 0.006), ((0.060, 0.30), False, 0.002)],
        regions=dict(hand=((60, 32, 20), (90, 52, 32), (121, 72, 46), (150, 100, 66), (170, 117, 80)),
                     nail=((121, 72, 46), (150, 100, 66), (170, 120, 86), (186, 140, 104), (200, 160, 124)),
                     cuff=((60, 32, 20), (90, 52, 32), (121, 72, 46), (150, 100, 66), (170, 117, 80)),
                     bangle=((145, 93, 60), (165, 115, 76), (190, 150, 108), (222, 198, 157), (238, 218, 178)),
                     seam=((70, 44, 26), (92, 60, 36), (112, 76, 46), (130, 90, 56), (148, 104, 66)),
                     forearm=((16, 20, 32), (24, 32, 52), (40, 52, 80), (52, 64, 101), (64, 80, 129)))),
    # ---- alternate looks (CHAR_APP bits, set per episode in CODE/PLAYER/CHAR_APP.CON; each look's own tiles). Folder
    # games/amc/hands/<character>_<look>; the engine picks it from the game's CHAR_APP (conditions in the ledger).
    # James, bionic right hand (CHAR_APP & 1, not & 512; JAMES.CON): C_PISTOL_R 8991 is a blue steel robot hand and
    # forearm, the left (C_PUNCH 5186, C_ARM_1 5182) stays his gloved hand: `left_from` James.
    'amc_james_bionic': dict(
        pchar=None, label='James, bionic arm (AMC Squad)', rig='amc/hands/james_bionic', left_from='amc_james',
        look='right: a blue steel robot hand (darker articulated fingers, a dark joint ring at the wrist) and a blue '
             'steel forearm; left: his black fingerless glove',
        shape=dict(MAN, palm_w=1.0, finger_w=0.95, wrist=0.92, forearm=0.95),
        glove_end=None, bare_from='knuckle',
        paint=[dict(region='seam', z=(0.004, 0.016)), dict(region='forearm', z=(0.016, 0.5))],
        offsets=[((-0.090, -0.020), True, 0.002), ((0.016, 0.30), False, 0.002)],
        regions=dict(hand=((30, 38, 64), (48, 60, 98), (64, 80, 129), (80, 97, 149), (100, 122, 170)),
                     skin=((20, 24, 40), (34, 42, 70), (48, 60, 98), (64, 80, 129), (84, 102, 150)),
                     seam=((6, 6, 8), (12, 12, 20), (20, 24, 36), (28, 32, 52), (40, 48, 76)),
                     forearm=((40, 52, 86), (58, 72, 116), (74, 92, 140), (92, 114, 164), (110, 134, 182)))),
    # James, Abyssal armour (CHAR_APP & 512, wins over the bionic arm; JAMES.CON: C_PISTOL_R 8991, C_PUNCH 19827,
    # C_ARM_1 19864): blue armoured gauntlets with dark claw tips over a ragged black sleeve (both hands).
    'amc_james_abyssal': dict(
        pchar=None, label='James, Abyssal armour (AMC Squad)', rig='amc/hands/james_abyssal',
        look='blue armoured gauntlets with dark pointed fingertips, a raised dark cuff, a ragged black sleeve',
        shape=dict(MAN, palm_w=1.0, wrist=1.0, forearm=1.05, elbow=1.0, tip=1.3),
        glove_end=None,
        paint=[dict(region='cuff', z=(0.0, 0.030)), dict(region='forearm', z=(0.030, 0.5))],
        offsets=[((0.0, 0.030), False, 0.004), ((0.030, 0.30), False, 0.003)],
        regions=dict(hand=((30, 38, 64), (40, 52, 80), (52, 64, 101), (64, 80, 129), (85, 105, 153)),
                     nail=((6, 6, 8), (14, 14, 20), (22, 24, 34), (32, 34, 48), (44, 48, 66)),
                     cuff=((8, 8, 10), (16, 16, 22), (24, 26, 36), (34, 36, 50), (46, 50, 70)),
                     forearm=((4, 4, 4), (14, 12, 14), (24, 24, 24), (36, 32, 32), (48, 46, 40)))),
    # Sang, Crusader (CHAR_APP & 2; SANG.CON: C_PISTOL_R 8994, C_PUNCH 23895, C_ARM_1 23850): dark brown skin, a white
    # ring, a heavy red sleeve folded back at the cuff.
    'amc_sang_crusader': dict(
        pchar=None, label='Sang, Crusader (AMC Squad)', rig='amc/hands/sang_crusader',
        look='dark brown bare hands, a heavy red sleeve with a raised folded cuff (the white ring of 23895 is left out: '
             'paint rules cannot pick one finger)',
        shape=dict(BARE_MAN, wrist=1.05, forearm=1.25, elbow=1.0),
        glove_end=None,
        paint=[dict(region='cuff', z=(0.016, 0.055)), dict(region='forearm', z=(0.055, 0.5))],
        offsets=[((0.016, 0.055), False, 0.007), ((0.055, 0.30), False, 0.004)],
        regions=dict(hand=((60, 34, 18), (76, 44, 24), (88, 50, 30), (100, 58, 34), (118, 72, 44)),
                     nail=((100, 58, 34), (118, 72, 44), (136, 88, 56), (150, 102, 68), (164, 118, 82)),
                     ring=((120, 116, 124), (160, 156, 164), (196, 192, 200), (220, 216, 224), (240, 238, 244)),
                     cuff=((90, 18, 6), (120, 26, 10), (150, 36, 14), (172, 48, 20), (190, 64, 32)),
                     forearm=((80, 16, 4), (110, 24, 8), (141, 32, 12), (165, 42, 16), (186, 56, 24)))),
    # Merlijn, Berserker / Slayer suit (CHAR_APP & 4 or & 131072; MERLIJN.CON: C_PISTOL_R 32268, C_PUNCH 32260, C_ARM_1
    # 15974): a darker charcoal plate gauntlet and vambrace, no bronze (32260).
    'amc_merlijn_berserker': dict(
        pchar=None, label='Merlijn, Berserker suit (AMC Squad)', rig='amc/hands/merlijn_berserker',
        look='a charcoal steel plate gauntlet with a raised flared cuff, a charcoal vambrace with a plate edge',
        shape=dict(palm_w=1.06, palm_back=1.12, finger_w=1.04, finger_back=1.08, thumb_w=1.04, wrist=1.15,
                   forearm=1.28, elbow=1.0),
        glove_end=None,
        paint=[dict(region='seam', z=(0.034, 0.041)), dict(region='cuff', z=(0.0, 0.034))],
        offsets=[((0.0, 0.034), False, 0.004), ((0.041, 0.30), False, 0.002), ((-0.09, -0.02), True, 0.002)],
        regions=dict(hand=((6, 6, 6), (14, 14, 14), (24, 22, 24), (36, 34, 36), (56, 52, 56)),
                     cuff=((8, 8, 8), (18, 18, 18), (30, 28, 30), (44, 42, 44), (66, 62, 66)),
                     seam=((4, 4, 4), (8, 8, 8), (12, 12, 12), (18, 18, 18), (26, 26, 26)),
                     forearm=((6, 6, 6), (14, 14, 14), (24, 22, 24), (36, 34, 36), (56, 52, 56)))),
    # Highwire, SMART (CHAR_APP & 16, not on the prison level TIMEZONE 23; HIGHWIRE.CON: C_PISTOL_R 8990, C_PUNCH
    # 16445, C_ARM_1 5915, drawn through arm_pal 11 (DISPLAY.CON EVENT_DISPLAYWEAPON): Micky's suit tiles turned olive):
    # black gloves with a dark cuff, a thick olive suit sleeve.
    'amc_highwire_smart': dict(
        pchar=None, label='Highwire, SMART suit (AMC Squad)', rig='amc/hands/highwire_smart',
        look='black gloves with a raised dark cuff, a thick olive suit sleeve',
        shape=dict(MAN, wrist=1.08, forearm=1.18, elbow=1.0),
        glove_end=0.030,
        offsets=[((0.006, 0.030), False, 0.003), ((0.030, 0.30), False, 0.002)],
        regions=dict(hand=((6, 6, 6), (14, 12, 10), (24, 24, 24), (40, 36, 40), (56, 52, 52)),
                     cuff=((6, 6, 4), (12, 12, 8), (20, 16, 16), (32, 28, 28), (44, 40, 44)),
                     forearm=((30, 30, 18), (48, 48, 28), (64, 68, 40), (80, 82, 48), (96, 100, 58)))),
    # Rusty, "Slick" (CHAR_APP & 65536, episode 5 levels; RUSTY.CON: C_PISTOL_R 38237, C_PUNCH 38233, C_ARM_1 38253):
    # black leather gloves to the wrist, a bare tan forearm.
    'amc_rusty_slick': dict(
        pchar=None, label='Rusty, Slick (AMC Squad)', rig='amc/hands/rusty_slick',
        look='black leather gloves to the wrist with a slight cuff, a bare tan forearm',
        shape=dict(BARE_MAN, wrist=0.92, forearm=0.88),
        glove_end=0.018,
        offsets=[((0.004, 0.018), False, 0.0015)],
        regions=dict(hand=((6, 6, 6), (16, 12, 14), (30, 26, 26), (48, 44, 44), (72, 66, 66)),
                     cuff=((6, 6, 6), (16, 12, 14), (30, 26, 26), (48, 44, 44), (72, 66, 66)),
                     forearm=((120, 82, 54), (150, 110, 76), (176, 140, 106), (196, 162, 126), (212, 180, 146)))),
    # Micky, SMART2 suit (CHAR_APP & 256; MICKY.CON: C_PISTOL_R 38325, C_PUNCH 38321, C_ARM_1 38343): black gloves, a
    # raised silver wrist ring, a bulky blue armour sleeve with light-blue plates.
    'amc_micky_smart2': dict(
        pchar=None, label='Micky, SMART2 suit (AMC Squad)', rig='amc/hands/micky_smart2',
        look='black gloves, a raised silver wrist ring, a bulky blue armour sleeve with raised light-blue plates on top',
        shape=dict(MAN, wrist=1.10, forearm=1.25, elbow=1.0),
        glove_end=None,
        paint=[dict(region='cuff', z=(0.008, 0.032)),
               dict(region='plate', z=(0.060, 0.110), dorsal=True, x=(-0.018, 0.018)),
               dict(region='plate', z=(0.140, 0.190), dorsal=True, x=(-0.018, 0.018)),
               dict(region='forearm', z=(0.032, 0.5))],
        offsets=[((0.008, 0.032), False, 0.005), ((0.032, 0.30), False, 0.003),
                 ((0.060, 0.110), True, 0.004, (-0.018, 0.018)), ((0.140, 0.190), True, 0.004, (-0.018, 0.018))],
        regions=dict(hand=((4, 4, 4), (14, 12, 14), (28, 24, 22), (44, 38, 36), (60, 54, 52)),
                     cuff=((90, 100, 120), (120, 130, 150), (150, 160, 178), (180, 186, 200), (206, 210, 222)),
                     plate=((80, 104, 140), (106, 134, 172), (132, 160, 198), (152, 182, 214), (170, 200, 230)),
                     forearm=((20, 28, 46), (32, 42, 72), (44, 56, 93), (62, 78, 124), (80, 97, 149)))),
}
