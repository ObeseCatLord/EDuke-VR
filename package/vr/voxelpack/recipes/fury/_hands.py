"""Ion Fury's own hands (the per-game hand contract of build_fury_pack.py): HANDS names the build_hands.py character
whose hands the Ion Fury set draws instead of Duke's. 'shelly' (build_hands.CHARS['shelly'], GAME_RIGS -> 'fury')
writes exports/eduke32/games/fury/hands/vr_hand_{left,right}_shell.{md3,png,skin}, the folder build_vr_def.py takes
for the fury overlay when pack.json has no game_hands entry. Colours are constants measured once from HUD
6983-6985; nothing of Ion Fury is read."""
HANDS = 'shelly'
