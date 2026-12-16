"""Aftershock slot 9. The expansion provides the pickup, HUD and both fire modes."""
CONTRACT = 'chaingun'
RELEASE = True
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('fury_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, '17201_WRECKER', length_m=.86, voxel_y=12,
          hud=[(16280,16299),(18200,18204)],
          grip=dict(x=(109,114), y=(-2,2), z=(49,63)),
          muzzle=dict(x=(0,2), y=(-2,2), z=(29,49)),
          trigger=dict(x=(104,106), y=(-2,2), z=(47,50)),
          hold=dict(fist=dict(r=.022,half=.014),fit_index=True))
    m.material('gripmetal',[1,3,5,6,8,10,13])
    for z in range(35,69):
        m.cyl('z',(109+(z-44)*.2,0),3,(z,z),'gripmetal')
