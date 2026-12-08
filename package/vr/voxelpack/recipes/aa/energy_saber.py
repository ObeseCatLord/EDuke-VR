"""Alien Armageddon energy saber (family energy_saber; HUD 10928-10930, pickup 10934).

A lit energy sword: a chrome hilt (rubber-stripped handle, black switch housing with its control box, grooved
neck, an emitter with two claws clasping the blade root, pommel) and a broad, flat blade of light as the HUD
frames show it: about twice the hilt's width at the emitter, tapering steadily to a slanted point, pale
yellow in the flat with orange rims and white-hot streaks; the whole blade is fullbright.
All original parts (parts/energy_saber_*.vox, drawn by parts/src/energy_saber.py); AA's hilt voxel
(10934_vorpal) was only looked at, nothing is taken from it or from Voxel Duke.
Since 2026-12-08 the hilt is AA's own pickup voxel (10934_vorpal: the pickup is the hilt) resampled 3:5 to the
blade's density; the drawn hilt is by_hand(), used without the AA install.
"""

RELEASE = True      # done (2026-12-08): AA's hilt voxel (3:5) + the drawn blade, every HUD tile mapped
AAVOX = '10934_vorpal'   # built from AA's own voxel (the hilt): no sprite trace
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)
def by_hand(m):
    m.part('energy_saber_blade')
    m.part('energy_saber_hilt')
    m.glow_material('saber_core', 'saber_edge')
    m.mark('grip', x=(127, 139), y=(-3, 3), z=(-3, 3))
    m.mark('muzzle', x=(0, 2))
    m.option(flash=False)


def build(m):
    # The lit blade (an original part: AA has no voxel of it, its pickup is the hilt alone) and AA's own hilt voxel
    # (76 x 16 x 13, emitter at x 0) resampled 3:5 to the blade part's density (46 x 10 x 8) in the drawn hilt's place
    # (x 97-142), the blade's root in its emitter. HUD: Duke 10928-10933 (yellow blade), Shelly 10940-10945 (red) (10934, between them, is the pickup: unmapped),
    # Mando 20705-20710 (green), the swing 10935-10939 (the whole sword moves: the hands never move): all at rest
    # (the one model keeps the drawn pale yellow blade). No casing, no flash.
    if not A.paste_scaled(m, '10934_vorpal', 3, 5, at=(97, -5, -4), note="the hilt (the saber's pickup)"):
        return by_hand(m)
    m.part('energy_saber_blade')
    m.glow_material('saber_core', 'saber_edge')
    m.mark('grip', x=(120, 139), y=(-4, 4), z=(-4, 4))
    m.mark('muzzle', x=(0, 2))
    # pitched 50 degrees point-up (as wes_blade) so the hilt lies in the fist like a raked grip, the blade forward
    # and up as the HUD carries it
    m.option(flash=False, pitch_deg=-50.0, support_hold=False,          # one-handed: the off hand stays free
             hold_note='one-handed sword: no off-hand support (tag_support is only the default point)')
    A.animate(m, hud=[(10928, 10933), (10935, 10939), (10940, 10945), (20705, 20710)])   # 10934 is the pickup
