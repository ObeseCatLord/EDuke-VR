"""Check both rested hand skeletons against the model and seat buried poses.
Applies to the weapons listed in recipes/amc and recipes/serioustc/_arsenal.txt. Distances are in mm.
"""
import csv
import json
import multiprocessing as mp
import sys
from pathlib import Path

import numpy as np
from scipy.ndimage import distance_transform_edt, map_coordinates

sys.path.insert(0,str(Path(__file__).resolve().parent))
import build_recipes as build


def seat(joints, distance, pitch, offset, side, cradle):
    xyz=np.asarray(joints)[:,:3]
    # Compare rigid corrections, never stretch individual fingers.
    outward=1 if side=='right' else -1
    steps=np.arange(0,46 if cradle else 34,3)
    drift=np.array([-9,-6,-3,0,3,6,9])
    a,b,c=np.meshgrid(steps,drift,drift)
    candidates=np.column_stack((b.ravel(),c.ravel(),-a.ravel())) if cradle else np.column_stack(
        (b.ravel(),a.ravel()*outward,c.ravel()))
    if cradle:
        # Broader pieces need an open approach from the hand's own side.
        depth,lateral=np.meshgrid(np.arange(0,49,4),np.arange(12,46,3))
        candidates=np.vstack((candidates,np.column_stack((np.zeros(depth.size),
                              outward*lateral.ravel(),-depth.ravel()))))
    candidates=np.vstack(([0,0,0],candidates))
    q=(offset-xyz)*1000/pitch+11.5
    field=map_coordinates(distance,(q[None,:,:]-candidates[:,None,:]/pitch).transpose(2,0,1),
                          order=1,mode='constant',cval=200.)
    inside=(field < -2).sum(1)
    clearance=np.array([16,14,8,7,6,5]+[7,7,6,5,4]*4)
    cost=np.square(np.maximum(0,clearance-field)).sum(1)
    # Constrain contact so a pose cannot win by floating away.
    cost+=np.square(np.maximum(0,field.min(1)-5))*20
    cost+=np.square(np.maximum(0,field[:,0]-43))*3
    cost+=np.square(candidates).sum(1)*.18
    cost[inside>inside[0]]=np.inf
    best=int(cost.argmin()) if inside[0] or field[0,0]<10 else 0
    out=np.array(joints,float)
    out[:,:3]+=candidates[best]/1000
    return np.round(out,6).tolist(),[int(inside[0]),int(inside[best]),*candidates[best].tolist()]


def fit(name):
    meta=json.loads((build.META/(name+'.json')).read_text())
    m,_=build.model(meta['set'],meta['weapon'])
    grid=m.export()[0]['solid']
    if list(grid.shape)!=meta['grid']:
        raise ValueError('Rebuild stale geometry before fitting '+name)
    solid=np.pad(grid,12)
    pitch=meta['metres_per_voxel']*1000
    distance=(distance_transform_edt(~solid)-distance_transform_edt(solid))*pitch
    changes=[]
    for side in ('left','right'):
        for role in ('hold','support'):
            key=role+'_'+name
            if key not in flat['poses'][side]:continue
            cradle=(role=='support' and meta.get('support_hold',{}).get('kind')=='cradle') or (
                role=='hold' and name in ('amc_kagura_firework','serioustc_serious_bomb'))
            old=flat['poses'][side][key]['joints']
            joints,stats=seat(old,distance,pitch,np.array(meta['translation_m']),side,cradle)
            changes.append((side,key,joints,stats))
    return changes


if __name__=='__main__':
    path=build.META.parent/'hand_poses_flat.json'
    flat=json.loads(path.read_text())
    selected=sys.argv[1].split(',')
    jobs=int(sys.argv[2])
    for game in ('amc','serioustc'):
        if any(n.startswith(game+'_') for n in selected):build.game(game)
    if 'fork' in mp.get_all_start_methods():
        with mp.get_context('fork').Pool(max(1,min(jobs,6))) as pool:
            changes=pool.map(fit,selected,chunksize=3)
    else:
        changes=list(map(fit,selected))
    with (path.parent/'pose-audit.csv').open('w',newline='') as stream:
        writer=csv.writer(stream)
        writer.writerow(['side','pose','inside_before','inside_after','dx_mm','dy_mm','dz_mm'])
        for model in changes:
            for side,key,joints,stats in model:
                flat['poses'][side][key]['joints']=joints
                writer.writerow([side,key,*stats])
    tmp=path.with_suffix('.fit.tmp')
    tmp.write_text(json.dumps(flat,indent=1))
    tmp.replace(path)
