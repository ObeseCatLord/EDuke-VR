"""One revolver per tracked hand. The pickup contains the complete pair."""
CONTRACT = 'pistol'
RELEASE = True      # done (2026-12-08): grip, HUD-tile frames, casing checked in the model viewer (ledger)
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('dt_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)



def single(m):
    # The pickup is centred on the gap. Retain the negative-Y half and
    # translate every channel together before the builder computes its tags.
    y = G._ORG[1]
    for name in G._ARRS:
        a = getattr(m, name)
        a[:, y:] = 0
        a[:] = G.np.roll(a, 8, axis=1)


def build(m):
    G.gun(m, 'PISTOLS', length_m=0.32, hud=[(2680, 2686), (5434, 5435)],
          grip=dict(x=(46, 60), y=(-4, 3), z=(16, 34)), grip_axis=(0.4, 1.0),
          muzzle=dict(x=(0, 2), z=(3, 12)), after=single, extra=dict(support_hold=False))
