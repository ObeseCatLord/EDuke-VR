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
Regions: hand (glove or bare hand), skin (fingers bare from the middle joint: fingerless gloves), nail, cuff (the
glove's wrist strap, raised by `offsets`), forearm (sleeve or bare arm)."""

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
}
