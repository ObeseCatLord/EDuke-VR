"""A.W.O.L.'s own hands (the per-game hand contract, as recipes/fury/_hands.py): HANDS names the build_hands.py
character whose hands the A.W.O.L. set draws instead of Duke's. 'awol' (GAME_RIGS -> 'awol') writes
exports/eduke32/games/awol/hands/vr_hand_{left,right}_shell.*, the folder build_vr_def.py takes for the awol overlay
by default. Colours are constants measured once from the soldier's HUD hands; nothing of A.W.O.L. is read."""
HANDS = 'awol'
