"""Read the player's Classic TFE V010 bind surfaces, preserving per-corner UVs."""
from pathlib import Path
import sys
import zipfile
import struct
import numpy as np

PARTS = {
    'thompson': ['TommyGun/Body', 'TommyGun/Slider'],
    'schofield': ['Colt/ColtMain', 'Colt/ColtCock', 'Colt/ColtBullets'],
    'pump': ['SingleShotgun/Barrels', 'SingleShotgun/Handle', 'SingleShotgun/Slider'],
    'coach': ['DoubleShotgun/Dshotgunbarrels', 'DoubleShotgun/Dshotgunhandle'],
    'minigun': ['MiniGun/Barrels','MiniGun/Body','MiniGun/Engine','Minigun/Handle'],
    'xpml21': ['RocketLauncher/Body','RocketLauncher/RotatingPart','RocketLauncher/Projectile/Rocket'],
    'xl2': ['Laser/Body','Laser/Barrel'],
    'sbc': ['Cannon/Body'],
}

SKINS = {'DoubleShotgun/Dshotgunbarrels':'DoubleShotgun/Barrels',
         'DoubleShotgun/Dshotgunhandle':'DoubleShotgun/Handle',
         'MiniGun/Engine':'MiniGun/Body','Minigun/Handle':'MiniGun/Body',
         'SingleShotgun/Slider':'SingleShotgun/Handle','TommyGun/Slider':'TommyGun/Body'}


WARPED = 'Mods/Warped/Warped3.gro'
SECOND = {'raptor': ['Sniper/Body'], 'xop': ['Flamer/Body','Flamer/FuelReservoir'],
          'serious_bomb': ['Items/PowerUps/SeriousBomb/SeriousBomb']}


def mesh(z,n):
    root = 'ModelsMP/' if n.startswith(('Items/','Enemies/')) else ('ModelsMP/Weapons/' if n.startswith(('Flamer/', 'Sniper/')) else 'Models/Weapons/')
    b=z.read(root+n+'.mdl')
    def u(i):
        return struct.unpack_from('<I',b,i)[0]
    if b[:8]!=b'MDATV010':
        raise ValueError(n)
    vertices=np.frombuffer(b,'<f4',u(20)*3,b.index(b'AMMV')+8).reshape(-1,3)
    i=b.index(b'IPOL')+12
    tris=[]
    for _ in range(u(i-4)):
        if b[i:i+4]!=b'MDP2':
            raise ValueError(n)
        nv=u(i+4)
        ix=np.frombuffer(b,'<u4',2*nv,i+8).reshape(-1,2)
        tris.extend((ix[0],ix[k],ix[k+1]) for k in range(1,nv-1))
        i+=20+8*nv
    count=u(i)
    stride=u(i+8)//count
    texcoords=np.ndarray((count,2),dtype='<i4',buffer=b,offset=i+24,strides=(stride,4))
    idx,uv=np.array(tris).transpose(2,0,1)
    # Discard attachment coordinate triangles and unused guide planes.
    counts=np.bincount(idx.ravel())
    keep=np.max(counts[idx],axis=1)>1
    points=vertices[idx[keep]][:,:,[2,0,1]]*[1,1,-1]
    tex=z.read(root+SKINS.get(n,n)+'.tex')
    flags,w,h,_,level,_=struct.unpack_from('<6I',tex,12)
    if tex[36:40]!=b'FRMS':
        raise ValueError(n)
    w,h=w>>level,h>>level
    pixels=np.frombuffer(tex,np.uint8,w*h*(3+(flags&1)),40).reshape(h,w,-1)
    return points,texcoords[uv[keep]]/(2**level),pixels[:,:,:3]


def sample(uv,tex):
    x,y=np.floor(uv).astype(int).T
    return tex[y%len(tex),x%tex.shape[1]]


def render(data,angle,width,height):
    points,uv,tex=data
    axis,sign=angle
    t=points[:,:,[i for i in range(3) if i!=axis]+[axis]].copy()
    t*= [1 if sign==1 else -1,1,sign]
    lo,hi=t.min((0,1)),t.max((0,1))
    t=(t-(lo+hi)*.5)*min((width-6)/max(.001,hi[0]-lo[0]),(height-6)/max(.001,hi[1]-lo[1]))
    t+=[width//2,height//2,0]
    out=np.full((height,width,3),[60,65,76],np.uint8)
    depth=np.full((height,width),-np.inf)
    for (a,b,c),coords in zip(t,uv):
        l,r=np.floor(np.min([a,b,c],0)).astype(int),np.ceil(np.max([a,b,c],0)).astype(int)
        mat=np.array([b[:2]-a[:2],c[:2]-a[:2]])
        if abs(np.linalg.det(mat))<1e-6:
            continue
        xy=np.mgrid[l[0]:r[0]+1,l[1]:r[1]+1].reshape(2,-1).T
        q=(xy-a[:2])@np.linalg.inv(mat)
        weights=np.c_[1-q.sum(1),q]
        x,y=xy.T
        z=weights@[a[2],b[2],c[2]]
        ok=(weights.min(1)>=-1e-6)&(z>depth[y,x])
        depth[y[ok],x[ok]]=z[ok]
        out[y[ok],x[ok]]=sample(weights[ok]@coords,tex)
    return out


def project(path):
    from PIL import Image,ImageDraw
    names=sum(PARTS.values(),[])
    im=Image.new('RGB',(1440,len(names)*152),(60,65,76))
    d=ImageDraw.Draw(im)
    with zipfile.ZipFile(Path(path)/'1_00c.gro') as z:
        for row,n in enumerate(names):
            data=mesh(z,n)
            d.text((5,row*152),n,fill='#ffdc91')
            x=0
            for axis in (1,2,0):
                w=280 if axis else 160
                for sign in (1,-1):
                    im.paste(Image.fromarray(render(data,(axis,sign),w,132)),(x,row*152+17))
                    x+=w
    im.save('textured.png')


if __name__=='__main__':
    project(sys.argv[1])


def textured_voxels(m, data, bounds, part, group=None, rotate=False, mirror=False):
    """Quantize the textured triangle shells into a shared model space."""
    from voxmodel import _ORG
    points,uv,tex=data
    if rotate:
        points=points[:,:,[2,1,0]]
    if part.endswith('/Slider') and part.startswith('Single'):
        keep=points[:,:,0].mean(1)<.01
        points,uv=points[keep],uv[keep]
    if mirror:
        points[:,:,1]*=-1
    lo,hi=np.array(bounds).reshape(3,2).T
    low=points.min((0,1))
    span=np.maximum(1e-8,points.max((0,1))-low)
    points=(points-low)/span*(hi-lo)+lo
    if part=='TommyGun/Body':
        # Match the TC drum station while keeping its cross-section circular.
        points[:,:,0]=np.interp(points[:,:,0],[0,31,64.26,68.10,93],[0,31,59,63,93])
    if part=='Laser/Body':
        # The upper and lower pods on Body.mdl have different lateral offsets.
        # Align the paired TC beams with the centres of the two sockets.
        q=points[:,:,2]
        q+=np.clip((69-points[:,:,0])/10,0,1)*np.interp(q,[0,7.9,14,23],[0,1.1,3,0])
    if part=='Sniper/Body':
        # Preserve the fine red guide at the front of the Classic model.
        points[:,:,2]-=np.clip((58-points[:,:,0])/19,0,1)*3
    if getattr(m,'classic_surfaces',None) is not None:
        m.classic_surfaces.append((points,uv,tex))
    cells=[]
    colors=[]
    for (a,b,c),corners in zip(points,uv):
        size=max(np.linalg.norm(b-a),np.linalg.norm(c-a),np.linalg.norm(b-c))
        i,j=np.tril_indices(max(2,int(np.ceil(size*1.8))+1))
        q=np.column_stack((i-j,j))/i.max()
        cells.append(np.rint(a+q@np.array([b-a,c-a])).astype(int))
        colors.append(sample(corners[0]+q@(corners[1:]-corners[0]),tex))
    pos,idx=np.unique(np.vstack(cells),axis=0,return_inverse=True)
    vals=np.vstack(colors).astype(float)
    rgb=np.column_stack([np.bincount(idx.ravel(),v) for v in vals.T])/np.bincount(idx.ravel())[:,None]
    coord=tuple((pos+_ORG).T)
    m.occ[coord]=True
    m.mat[coord]=-1
    m.rgb[coord]=np.clip(rgb*1.13,0,255).astype(np.uint8)
    if group and group not in m.groups:
        m.groups.append(group)
    m.grp[coord]=m.groups.index(group) if group else 0
    m._log('textured_surface',model=part,texture=SKINS.get(part,part),bounds=bounds,group=group)


def plasma(m,path):
    """Warped3 stores the two lateral cylinders and rear lamp in one MDL.
    Scale those islands separately from the two forward silver caps."""
    m.occ.fill(False)
    m.glowm.fill(False)
    with zipfile.ZipFile(Path(path)/WARPED) as z:
        part='PlasmaThrower/Body'
        textured_voxels(m,mesh(z,part),(0,83,-18,18,8,59),part)
        part='PlasmaThrower/Barrel_big'
        points,uv,tex=mesh(z,part)
        for rear,bounds in [(True,(56,93,-6,6,0,12)),(False,(11,29,-15,15,20,27))]:
            mask=(points[:,:,0].mean(1)>0)==rear
            textured_voxels(m,(points[mask],uv[mask],tex),bounds,part,'capacitor' if rear else None)
        part='PlasmaThrower/Barrel'
        textured_voxels(m,mesh(z,part),(0,20,-4,4,11,17),part)
    # Only move the lamp with its individual HUD pose.
    m.animate('capacitor',{1:dict(move=(1,0,0)),2:dict(move=(2,0,0)),3:dict(move=(3,0,0))})
    m.animate('all',{1:dict(move=(1,0,0)),2:dict(move=(3,0,0)),3:dict(move=(4,0,0))})


def second(m,name,path):
    from voxmodel import _ORG
    with zipfile.ZipFile(Path(path)/'SE1_00.gro') as z:
        m.occ.fill(False)
        m.glowm.fill(False)
        def add(i,bounds):
            part=SECOND[name][i]
            data=mesh(z,part)
            if name=='serious_bomb':
                xyz,uv,tex=data
                data=xyz[:,:,[1,0,2]],uv,tex
            textured_voxels(m,data,bounds,part)
        if name=='raptor':
            add(0,(0,111,-3,3,0,26))
            m.line((74,-3,8),(76,-7,10),1,'gunmetal')
            m.ellipsoid((76,-7,10),(1.6,1.6,1.6),'black')
            m.mark('scope',x=65,y=0,z=2)
            m.mark('scope_eye',x=86,y=0,z=2)
        elif name=='xop':
            add(0,(0,93,-10,7,0,26))
            add(1,(35,59,-5,5,16,26))
        else:
            add(0,(0,37,-12,12,0,27))
    return np.argwhere(m.occ)-_ORG


def build(m,name,path):
    """Compose the separate Classic parts in the TC's pickup and HUD coordinates."""
    with zipfile.ZipFile(Path(path)/'1_00c.gro') as z:
        parts=PARTS[name]
        def add(i,bounds,group=None,**opts):
            textured_voxels(m,mesh(z,parts[i]),bounds,parts[i],group,**opts)
        m.occ.fill(False)
        m.glowm.fill(False)
        if name=='thompson':
            add(0,(0,93,-9,9,0,23))
            add(1,(75,77,-1,1,-1,2),'bolt')
            for y in (-2,2):
                m.box((79,89),y,(0,1),'bodytone')
            for x in (1,3,5,7,9):
                m.cyl('x',(0,5),2.2,(x,x),'gunmetal',hollow=1.4)
            m.cyl('x',(0,5),1,(0,2),None)
            m.cyl('x',(0,5),1,(3,3),'black',shade=0)
        elif name=='schofield':
            add(0,(0,51,-3,3,0,21))
            add(1,(39,44,-1,1,-2,5),'spur')
            add(2,(30,37,-4,4,1,9),'cylinder',rotate=True)
        elif name=='pump':
            add(0,(0,60,-2,2,0,7))
            add(1,(56,93,-2,2,1,17))
            add(2,(39,55,-3,3,5,12),'pump')
            with m.group('pump'):
                for x in range(39,56):
                    m.cyl('x',(0,8),3.4,(x,x),'wood' if x%3 else 'bodytone',squash=1.18)
        elif name=='coach':
            add(0,(0,64,-4,4,0,6),'hinge')
            add(1,(64,93,-2,2,1,15))
            with m.group('hinge'):
                for y in (-2,2):
                    m.cyl('x',(y,2),1.2,(0,3),None)
                    m.cyl('x',(y,2),1.2,(3,3),'black',shade=0)
                    m.cyl('x',(y,2),1.3,(62,64),None)
                m.box((2,62),0,0,'gunmetal')
        elif name=='minigun':
            add(1,(61,97,-10,10,0,17))
            for side in (-1,1):
                add(2,(70,81,3*side,10*side,10,18))
            add(3,(90,95,-1,1,5,11))
            add(0,(0,60,-6,6,3,15),'rotor')
            with m.group('rotor'):
                for angle in np.arange(6)*np.pi/3:
                    y,z0=round(4*np.sin(angle)),9+round(4*np.cos(angle))
                    m.cyl('x',(y,z0),1.6,(0,2),'steel')
                    m.cyl('x',(y,z0),.8,(0,3),None)
                    m.cyl('x',(y,z0),.8,(4,4),'black')
        elif name=='xpml21':
            add(0,(0,83,-14,14,0,36))
            add(1,(1,50,-13,13,7,33),'rotor')
            # The Classic rotating part has four radial rails. Seat a
            # textured projectile between each pair, in the moving group.
            for y,z0 in ((7,7),(-7,7),(-7,-7),(7,-7)):
                add(2,(6,45,y-5,y+5,20+z0-5,20+z0+5),'rotor')
            with m.group('rotor'):
                m.cyl('x',(0,20),5,(4,49),'gunmetal')
        elif name=='xl2':
            add(0,(42,93,-14,14,0,23))
            for side in (-1,1):
                for z0,y in ((9,8*side),(17,10*side)):
                    add(1,(0 if z0==17 else 4,47,y-2,y+2,z0-2,z0+2),'quad')
        elif name=='sbc':
            add(0,(0,83,-16,16,0,32))
            m.cyl('x',(0,16),9.0,(0,16),None)
            m.cyl('x',(0,16),9.0,(17,17),'black',shade=0)
    # Only real occupied cells can be grip anchors.
    from voxmodel import _ORG
    pos=np.argwhere(m.occ)-_ORG
    return pos


def animate(m,name):
    # WEAPHUD.con selects poses by tile, including shared fire/idle sprites.
    def turn(group,axis,pivot,angles):
        m.animate(group,{i+1:dict(rot=(axis,angle,pivot)) for i,angle in enumerate(angles)})
    def shift(group,offsets):
        m.animate(group,{i+1:dict(move=(amount,0,0)) for i,amount in enumerate(offsets)})
    if name=='pump':
        shift('pump',[0,2,6,9,6,2,0])
        turn('all','y',(85,0,12),[-4,-8,-14,-17,-13,-7,-2])
    elif name=='coach':
        turn('hinge','y',(64,0,5),[0,8,25,41,33,18,4])
        turn('all','y',(80,0,9),[-4,-11,-15,-9,-7,-5,-2])
    elif name=='schofield':
        turn('cylinder','x',(33,0,5),[15,42,60,90,125,161,180,240])
        turn('spur','y',(40,0,4),[12,5,-8,-15,-15,-15,-5,0])
        turn('all','y',(46,0,16),[-6,-4,-1,-12,-33,-53,-28,-9])
    elif name=='thompson':
        shift('bolt',[3,6,2])
        turn('all','y',(76,0,15),[-1,-2,-.5])
    elif name=='minigun':
        turn('rotor','x',(0,0,9),[9,18,27,36,45,54])
    elif name=='xpml21':
        turn('rotor','x',(0,0,20),[12,30,48,72,90])
        shift('all',[2,4,3,2,1])
    elif name=='xl2':
        shift('quad',[2,4,1])
    elif name=='sbc':
        shift('all',[1,4,2,5,3])


def register(m, img, name):
    """Keep the Classic shell in place. Extend missing side contours from
    a local surface, never pull an entire cross-section into the outline."""
    from voxmodel import _ORG
    from scipy.ndimage import distance_transform_edt
    h,w=img.shape
    x,y,z=_ORG
    if name == 'coach':
        # Move the pickup's break line with the extended barrels. Otherwise
        # registration trims them back and paints a second stock contour.
        img = img[:, np.rint(np.interp(np.arange(w), [0,64,w-1], [0,54,w-1])).astype(int)]
    # All source parts are placed in model coordinates before registration.
    m.occ[:x]=False
    m.occ[x+w:]=False
    m.occ[:,:,:z]=False
    m.occ[:,:,z+h:]=False
    occ=m.occ[x:x+w,:,z:z+h]
    ink=img.T!=255
    profile=occ.any(1)
    dist,near=distance_transform_edt(~profile,return_indices=True)
    # Retain true end contours and thin ridges if the sprite missed them.
    extra=profile&~ink
    # Save the nearest layer before trimming. A newly exposed piece of
    # pickup art inherits the moving group of its source surface.
    i,k=np.where(ink&~profile)
    a,b=near[:,i,k]
    lines=occ[a,:,b]
    if extra.any():
        border=distance_transform_edt(~ink)
        # Protect the contours that define the width of the model.
        width=np.abs(np.arange(occ.shape[1])-y)
        span=(occ*width[None,:,None]).max(1)
        # A strip defining a unique end or top pixel is more important
        # than an interior strip hidden by neighbouring geometry.
        unique=occ & ((occ.sum(0,keepdims=True)==1)|(occ.sum(2,keepdims=True)==1))
        weight=border-.75*span/np.maximum(1,span.max(1,keepdims=True))-unique.sum(1)*2
        order=np.argsort(weight[extra],kind='stable')
        ei,ek=np.where(extra)
        limit=.021 if name=='raptor' else .064
        cut=order[int(limit*ink.sum()):]
        occ[ei[cut],:,ek[cut]]=False
    # Extend the nearest surface toward its medial plane. Constrain new
    # cells to the top silhouette and keep opposing components separate.
    if len(i):
        raw=m.occ[x:x+w,:,z:z+h].any(2)
        for flip in (False,True):
            edge=lines.argmax(1) if not flip else lines.shape[1]-1-lines[:,::-1].argmax(1)
            source_group=m.grp[x+a,edge,z+b]
            edge+=np.sign(y-edge)*np.minimum(np.abs(y-edge),np.maximum(0,dist[i,k].astype(int)-1))
            outside=~raw[i,edge]
            if outside.any():
                idx=distance_transform_edt(~raw,return_distances=False,return_indices=True)[1]
                edge[outside]=idx[i[outside],edge[outside]]
            dest=(x+i,edge,z+k)
            m.occ[dest]=True
            m.grp[dest]=source_group
            m.mat[dest]=-1
            m.rgb[dest]=m.palette[img[k,i]]
    # Some silhouettes (notably the Thompson drum) have a thin shell.
    # Connect separated shell islands to their nearest parent in 3D.
    from scipy.ndimage import label
    cc,n=label(occ,np.ones((3,3,3)))
    if n>1:
        main=np.argmax(np.bincount(cc.ravel())[1:])+1
        gap,closest=distance_transform_edt(cc!=main,return_indices=True)
        for part in range(1,n+1):
            if part==main:continue
            pts=np.argwhere(cc==part)
            start=pts[np.argmin(gap[tuple(pts.T)])]
            end=closest[(slice(None),*start)]
            link=np.rint(np.linspace(start,end,int(np.abs(start-end).max())+1)).astype(int)
            for u,v,t in link[1:-1]:
                if occ[u,v,t]:continue
                idx=(x+u,v,z+t)
                occ[u,v,t]=True
                m.mat[idx]=-1
                m.rgb[idx]=m.rgb[x+start[0],start[1],z+start[2]]
                m.grp[idx]=m.grp[x+start[0],start[1],z+start[2]]
    # Preserve UV colour on the four non-side views. Blend shared edge
    # pixels instead of plastering the pickup over end caps and rails.
    i,k=np.where(ink&occ.any(1))
    lines=occ[i,:,k]
    exposed=np.zeros_like(occ)
    for axis in (0,2):
        for sign in (-1,1):
            side=np.moveaxis(exposed,axis,0)[::sign]
            shell=np.moveaxis(occ,axis,0)[::sign]
            u,v=np.where(shell.any(0))
            side[shell.argmax(0)[u,v],u,v]=True
    for j in (lines.argmax(1),lines.shape[1]-1-lines[:,::-1].argmax(1)):
        idx=(i+x,j,k+z)
        keep=exposed[i,j,k] & (m.mat[idx]<0)
        retention={'minigun':.42, 'coach':.45, 'schofield':.51, 'xop':.50}.get(name,.6)
        mix=np.where(keep,retention,.05)[:,None]
        color=m.palette[img[k,i]].astype(float)
        m.rgb[idx]=np.rint(color*(1-mix)+m.rgb[idx]*mix).clip(0,255).astype('uint8')
        m.mat[idx]=-1
    if name=='xl2':
        with m.group('quad'):
            for side in (-1,1):
                for start,level,j in ((0,17,10*side),(4,9,8*side)):
                    m.cyl('x',(j,level),2.1,(start,start+1),'black')
                    m.cyl('x',(j,level),2.1,(start,start),'green' if 'green' in m.ramps else 'gunmetal',hollow=1.35)
                    m.cyl('x',(j,level),1.1,(start,start+1),None)
                    m.cyl('x',(j,level),1.1,(start+2,start+2),'black',shade=0)
        for side in (-1,1):
            for j,level in ((10*side,17),(8*side,9)):
                # Preserve the small illuminated pixels on the rear caps.
                row=np.flatnonzero(occ[:,y+j,level])
                if len(row):
                    idx=(x+row[-1],y+j,z+level)
                    m.mat[idx]=-1
                    m.rgb[idx]=[146,218,69]
                    m.glowm[idx]=True
    if name=='minigun':
        with m.group('rotor'):
            for angle in np.arange(6)*np.pi/3:
                c=round(4*np.sin(angle)),9+round(4*np.cos(angle))
                m.cyl('x',c,1.5,(0,0),'gunmetal',hollow=1.)
                m.cyl('x',c,1.,(0,1),None)
                m.cyl('x',c,1.,(2,2),'black',shade=0)
    if name=='pump':
        m.cyl('x',(0,2.5),1.25,(0,2),None)
        m.cyl('x',(0,2.5),1.25,(3,3),'black',shade=0)
    if name=='plasma':
        # Keep the blue plasma loop distinct from the dark side decoration.
        u,v,t=np.where(occ[:25,:,19:47])
        idx=(x+u,v,z+t+19)
        rgb=m.rgb[idx].astype(float)
        blue=(rgb[:,2]>rgb[:,0]*1.32)&(rgb[:,2]>70)
        rgb[blue,1]=np.minimum(240,rgb[blue,1]*1.24)
        m.rgb[idx]=rgb.astype('uint8')
    m._log('side_art',pixels=len(i))
