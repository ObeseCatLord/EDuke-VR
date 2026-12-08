"""Alien Armageddon DEA quad launcher (HUD 21989-21994, pickup 21987; AA voxel 21987_dea_rpg as the measure).

Alien hardware: four steel barrels in a square round a dark core, each with a flared open mouth, a dark window
panel and a round hole (the two left ones fill the HUD frames), blue trim between them and the pickup's green
lights (lit); a blue chrome body with the hood and the plate with two dark buttons of the HUD frames, tapering
into a ribbed tail; a dark raked grip with a foot (the thin strut AA's voxel runs from the grip to the tail is left out: it
would pass through the wrist), and the blue strut and dark skid under the front. All original parts (parts/dea_quad_launcher_*.vox, drawn by parts/src/dea_quad_launcher.py); nothing
pasted from AA's voxel or Voxel Duke.
"""

AAVOX = '21987_dea_rpg'   # AA's own pickup voxel (recipes/aa/_aavox.py); by_hand() without the AA install
RELEASE = True      # done (2026-12-08): grip, HUD-tile frames, casing, handle checked in the model viewer (ledger)
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)



def by_hand(m):
    m.part('dea_quad_launcher_barrels')
    m.part('dea_quad_launcher_body')
    m.part('dea_quad_launcher_grip')
    m.glow_material('led_green')
    m.mark('grip', x=(50, 58), y=(-2, 2), z=(13, 21))
    m.mark('trigger', x=(47, 48), z=(13, 15))
    m.mark('muzzle', x=(0, 2), z=(1, 15))
    m.mark('support', x=(24, 40), z=(15, 20))
    m.option(flash_colours=((235, 245, 255), (90, 130, 255)))


def build(m):
    # AA's own pickup voxel (154 x 30 x 45): the four-tube cluster at the front (x 0-55), the pistol grip under the
    # rear (x 109-120, z 33-44), the lower fore-body the off hand holds.
    # HUD (weapons_hud.CON draw_dea_weapons, RPG_WEAPON): 21989 idle, 21990 shot (counters 4-6), 21991 / 21992 the
    # tube cluster tipped up open for the reload (13-17 / 18-22). Frames fire_06 / fire_07: the cluster turned
    # 8 / 16 degrees up about its hinge at its rear lower edge; the hands never move. No casing.
    tip = lambda d: {'tubes': dict(rot=('y', d, (55.0, 0.0, 32.0)))}
    if not A.aavox(m, AAVOX,
                   marks=dict(grip=dict(x=(109, 120), y=(-5, 5), z=(33, 44)), trigger=dict(x=(104, 107), z=(32, 36)),
                              support=dict(x=(58, 86), y=(-6, 6), z=(33, 43)), muzzle=dict(x=(0, 2), z=(5, 32))),
                   grip_axis=(0.3, 1.0), support_hold=dict(kind='cradle'),
                   parts=[('tubes', (0, 55), (-15, 16), (0, 32))],
                   hud=[(21989, 21992)], frames=[(21991, 21991, 6), (21992, 21992, 7)], poses={6: tip(-8.0), 7: tip(-16.0)}):
        by_hand(m)
