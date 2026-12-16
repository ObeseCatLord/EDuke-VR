"""Data-driven pickup recipes. Coordinates are fractions of the opaque side view.
Each line gives name, pickup, profile, length in mm, palm x/z in percent, HUD
ranges, then optional tile:pose overrides. Only explicit HUD tiles replace art.
"""
from pathlib import Path
from types import SimpleNamespace
from functools import lru_cache
import numpy as np
import relief
import finish
import projection
import first_encounter
import os


@lru_cache(None)
def catalog(game):
    path = Path(__file__).parent / 'recipes' / game / '_arsenal.txt'
    entries = {}
    if path.exists():
        for line in path.read_text().splitlines():
            line = line.partition('#')[0].strip()
            if not line:
                continue
            name, tile, kind, mm, x, z, ranges, *keys = line.split()
            hud = {}
            for span in ([] if ranges == '-' else ranges.split(',')):
                ends = list(map(int, span.split('-')))
                hud.update(dict.fromkeys(range(ends[0], ends[-1]+1), 'rest'))
            for key in keys:
                number, frame = map(int, key.split(':'))
                assert number in hud, line
                hud[number] = f'fire_{frame:02d}'
            contract = 'pistol' if kind in ('short', 'colt') else 'shotgun'
            args = (name, int(tile), kind, int(mm)/1000, int(x)/100, int(z)/100, hud)
            entries[name] = SimpleNamespace(CONTRACT=contract, PICKUP=int(tile), __doc__=line,
                                            build=lambda m, a=args: build(m, *a))
    return entries


def build(m, name, tile, kind, length, gx, gz, hud):
    original = img = m.sprite(tile)
    if img is None:
        raise RuntimeError(f'pickup {tile} not available')
    if kind == "remote":  # the TC draws only a button above a closed fist
        img = np.full((28, 12), 255, dtype=np.uint8)
        def nearest(rgb):
            return np.argmin(np.linalg.norm(m.palette[:255].astype(float)-rgb,axis=1))
        img[4:, 1:11] = nearest((19,16,17))
        img[5:26, 2:10] = nearest((43,39,39))
        img[1:4, 4:8] = nearest((194,24,10))
    z, x = np.where(img != 255)
    img = img[z.min():z.max()+1, x.min():x.max()+1]
    h, w = img.shape
    # Voxel Duke references: 39x6x21 pistol, 88x6x25 shotgun, 77x27x24 RPG.
    # Keep small sprites 1:1. On supersampled art preserve thin features by
    # choosing the nearest opaque sample in each covered destination cell.
    cap = dict(colt=52, short=51, rocket=84, cannon=84, mini=98, orb=38,
               heavy=93, staff=112, blade=125, scope=112).get(kind, 94)
    factor = min(1, cap/max(w,h))
    if factor < 1:
        z, x = np.where(img != 255)
        out = np.full((round(h*factor), round(w*factor)), 255, np.uint8)
        u, v = (x+.5)*out.shape[1]/w, (z+.5)*out.shape[0]/h
        order = np.argsort((u%1-.5)**2+(v%1-.5)**2)[::-1]
        out[v[order].astype(int), u[order].astype(int)] = img[z[order],x[order]]
        img = out
    h, w = img.shape
    held_tile = next((i for i,f in hud.items() if f == 'rest'),None)
    if held_tile is None:
        held_tile = relief.HELD.get(name)
    m.option(held_tile=held_tile)
    held = m.sprite(held_tile) if held_tile else None
    m.tiles = {tile: img}
    vertical = kind in ('staff', 'orb', 'remote')
    scale = length / (h if vertical else w)
    r = np.clip(.017/scale, 1.5, 10.)
    def X(a): return round((w-1)*a)
    def Z(a): return round((h-1)*a)
    def section(x0, x1, z0, z1, half, shape='round', **kw):
        return dict(x=(X(x0), X(x1)), z=(Z(z0), Z(z1)), half=float(half),
                    section=shape, chamfer=int(half*.32), **kw)
    parts = []
    if name in ('sang_tome','sang_spell5','maarten_word','sang_ice','sang_fire','sang_gold','kagura_talisman','wheaton_claymore','cultist_rocks'):
        parts = [section(0,1,0,1,1 if name=='kagura_talisman' else max(2,round(.10*w)),'box')]
    elif kind == 'blade':
        parts = [section(gx-.09,1,0,1,r), section(0,1,0,1,max(1,r*.34))]
    elif kind == 'orb':
        parts = [dict(section='round')]
    elif vertical:
        parts = [section(0,1,0,.34,w*.26),section(0,1,0,1,r if kind=='staff' else w*.34)]
    elif kind == 'cannon':
        parts = [section(0,1,0,1,h*.496)]
    else:
        # Widths from the end views. A separate fore-end keeps the sliding wood
        # off the stationary tube. Twin and quad clusters have distinct centres.
        if kind == 'double':
            parts.append(section(0,.57,0,.53,h*.105,y=(-round(.11*h),round(.11*h))))
        if kind == 'laser':
            for a,b in [(0,.39),(.4,.84)]:
                parts.append(section(0,.47,a,b,h*.107,y=(-round(.28*h),round(.28*h))))
        if kind == 'pump':
            parts += [section(.41,.6,.34,.82,r*1.35),section(0,.6,0,.33,h*.10)]
        if kind == 'tommy':
            parts += [section(.62,.71,.37,1,h*.29),section(.35,.52,.38,1,r)]
        if kind == 'colt':
            parts.append(section(.63,.83,.17,.56,h*.113))
        if kind == 'mini':
            parts += [section(0,.62,0,1,h*.32),section(.62,1,0,1,h*.46)]
        if kind == 'rocket':
            parts += [section(0,.52,0,1,h*.39),section(.52,1,0,.73,h*.35)]
        if kind in ('heavy','flame','plasma'):
            parts += [section(0,.46,0,1,h*.29)]
        if kind == 'scope':
            parts += [section(.3,.94,0,.22,r*1.28)]
        parts += [section(max(0,gx-.10),min(1,gx+.09),.53,1,r,'box'),
                  section(0,.34,0,1,min(r*1.12,h*.14),small=1.5),
                  section(0,1,.68,1,r*.9),
                  section(0,1,0,1,r*(1.03 if kind in ('short','colt') else 1.45),'box',small=1.5)]
    parts = relief.sections(name,kind,w,h,gx,r,section) + parts
    m.trace(tile, parts)
    relief.sculpt(m,name,kind,img,held,scale)
    if kind == 'cannon':
        # TFE Body.mdl rings, relative widths 417/343/416/256/133.
        m.cyl('x', (0,(h-1)/2), h*.32, (-1,X(.28)), None)
        m.cyl('x', (0,(h-1)/2), h*.32, (X(.28),X(.28)), 'black')
    if kind == 'mini' and tile == 6720:
        # Six channels and the three bands visible on TC 6716/6720.
        mid = round(.5*(h-1))
        m.box((0,X(.62)),(-32,32),(0,h-1),None)
        for angle in np.arange(6)*np.pi/3:
            c = (round(.204*h*np.cos(angle)),mid+round(.204*h*np.sin(angle)))
            m.cyl('x',c,h*.084,(0,X(.64)),'gunmetal',hollow=1)
        for a,b in ((.031,.06),(.103,.126),(.30,.35),(.58,.62)):
            m.cyl('x',(0,mid),h*.33,(X(a),X(b)),'steel',hollow=h*.12)
    if kind == 'laser':
        m.box((X(.46),X(.5)),(-round(h*.29),round(h*.29)),(Z(.26),Z(.63)),'gunmetal')
    classic = os.environ.get('EDUKE32_TFE')
    if not classic:
        installed = Path.home() / 'LargeGames/SteamLibrary/steamapps/common/Serious Sam Classic The First Encounter'
        classic = installed if (installed / '1_00c.gro').is_file() else None
    second = Path(os.environ.get('EDUKE32_TSE', Path.home() / 'LargeGames/SteamLibrary/steamapps/common/Serious Sam Classic The Second Encounter'))
    use_second = name in first_encounter.SECOND and (second / 'SE1_00.gro').is_file()
    warped = name == 'plasma' and (second / first_encounter.WARPED).is_file()
    classic_model = warped or use_second or (classic and name in first_encounter.PARTS)
    if classic_model:
        if warped:
            first_encounter.plasma(m,second)
        elif use_second:
            first_encounter.second(m,name,second)
        else:
            first_encounter.build(m,name,classic)
        from voxmodel import _ORG
        art = projection.sample(original,img.shape)
        if name == 'serious_bomb':
            projection.register(m, art, name)
        else:
            first_encounter.register(m, art, name)
        cells = np.argwhere(m.occ)-_ORG
        xx,zz = cells[:,0],cells[:,2]
    else:
        if kind != 'remote':
            projection.register(m, projection.sample(original,img.shape), name)
        if name == 'nharre':
            finish.staff(m,projection.sample(original,img.shape))
        zz,xx = np.where(img != 255)
    if name in ('raptor','xpml21','serious_bomb') or name in finish.REFLEX:
        art = projection.sample(original,img.shape)
        if classic_model and name == 'raptor':
            finish.raptor_optic(m)
        elif not classic_model or name == 'serious_bomb':
            finish.sam(m,name,art)
        if name == 'raptor':
            m.option(reference_height=h)
        finish.window(m,name,art,scale)
    def mark(name, x, z, dx, dz):
        i = ((xx-X(x))**2+(zz-Z(z))**2).argmin()
        a,b = int(xx[i]),int(zz[i])
        m.mark(name,x=(max(0,a-dx),min(w-1,a+dx)),z=(max(0,b-dz),min(h-1,b+dz)))
    mark('grip',gx,gz,max(1,round(r)),max(2,round(.034/scale)))
    mark('muzzle',0,.38,2,max(2,h//8))
    if not vertical and kind not in ('blade','cannon','mini'):
        mark('trigger',max(.05,gx-.034/length),gz-.20,1,1)
        if length>.46 and gx>.45:
            mark('support',min(gx-.21,.44),.59,max(2,w//22),2)
            m.option(support_hold=dict(kind='cradle',wrist_back_deg=70.))
    if tile == 69 and kind == 'heavy':  # AMC WEP_THROW draws a hand on each side
        mark('support',.17,.64,3,3)
        m.option(support_hold=dict(kind='bar'))
    if kind in ('mini','cannon'):
        mark('support',.34,.85,3,2)
        m.option(support_hold=dict(kind='cradle',wrist_back_deg=70.))
    m.option(length_m=length,scale_axis=2 if vertical else 0,grip_axis=(.2,1.),
             hold=dict(fist={}),hud_tiles=[[n,n,f] for n,f in sorted(hud.items())],
             flash=False)
    if name in ('coach','pump'):
        m.option(grip_axis=(.86,.5),hold=dict(fist=dict(r=.025,half=.018),
                 wrist_pitch_deg=None,palm_sink=.001,slide_up=-.012))
    if name=='schofield':
        m.option(grip_axis=(.42,1.),hold=dict(fist=dict(r=.021,half=.019,top=.022,clear=.034),
                 palm_sink=0.,slide_up=-.009,fit_index=True))
    if name == 'james_auto5':
        m.option(hold=dict(fist={},slide_up=-.027,palm_sink=.002))
    if name == 'serious_bomb':
        # Face the painted side toward the player, as in held tile 2573.
        from voxmodel import _ORG
        src=np.where(m.occ)
        x,y,z=(np.column_stack(src)-_ORG).T
        dest=tuple((np.column_stack((12+y,24-x,z))+_ORG).T)
        m.occ.fill(False)
        m.occ[dest]=True
        for channel in (m.mat,m.rgb,m.fix,m.glowm,m.grp):
            channel[dest]=channel[src]
        m.mark('grip',x=(7,17),z=(22,27))
        m.mark('muzzle',x=(0,3),z=(12,18))
        m.option(palm=(12,0,26),grip_axis=(1.,0.),
                 hold=dict(dorsal=[0.,0.,-1.],fist=dict(r=.026,half=.036),
                           palm_sink=0.,wrist_back_deg=55.))
    if name == 'kagura_firework':
        # Cradle the underside of the wooden stock, above the hanging strap.
        m.option(palm=(72,0,23),grip_axis=(1.,0.),
                 hold=dict(dorsal=[0.,0.,-1.],fist=dict(r=.023,half=.028),
                           palm_sink=0.,wrist_back_deg=61.),
                 support_hold=dict(kind='cradle',wrist_back_deg=54.,fist=dict(r=.027,half=.031)))
        m.mark('support',x=(44,46),y=0,z=(14,16))
    if tile in (6752,6768,12606,7684,6720,6704,6654,6672,6688,29905):
        m.option(flash_frames={'flash':['fire_02'] if tile != 6720 else ['fire_04','fire_05','fire_06']})
    if name in ('thompson','schofield','pump','coach','james_super'):
        m.option(flash_frames={'flash':['fire_01']})
    if name == 'serious_bomb':
        m.animate('all',{1:dict(rot=('y',-5,(12,0,25)))})
    elif warped:
        pass  # animated with its separate Warped components
    elif classic and name in first_encounter.PARTS:
        first_encounter.animate(m,name)
    elif name == 'raptor':
        m.assign('bolt',(72,80),(-10,-5),(6,13))
        m.animate('bolt',{1:{},2:dict(move=(4,0,-2)),3:dict(move=(9,0,0)),4:dict(move=(3,0,-1)),5:{}})
        m.animate('all',{1:dict(move=(2,0,0)),2:dict(rot=('x',-12,(70,0,10))),3:dict(rot=('x',-32,(70,0,10))),4:dict(rot=('x',-18,(70,0,10))),5:dict(rot=('x',-5,(70,0,10)))})
    elif name == 'james_super':
        m.assign('pair',(0,61),(-15,15),(-6,14))
        m.animate('pair',{1:{},2:dict(rot=('y',19,(61,0,7))),3:dict(rot=('y',36,(61,0,7)))})
        m.animate('all',{1:dict(rot=('y',-3,(76,0,13))),2:{},3:{}})
    else:
        motion(m,kind,w,h,gx,gz,hud)
    if name in finish.REFLEX:
        eye=m.marks['reflex']
        x,z=eye['x'][0],eye['z'][0]
        with m.group('reflex_dot'):
            m.box(x,0,z,'red',shade=5)
            m.glow(x,0,z)


def motion(m,kind,w,h,gx,gz,hud):
    keys = {int(f[-2:]) for f in hud.values() if f != 'rest'}
    if not keys:
        keys = {1, 2, 3}  # pickup-only loadout: the engine supplies the shot frame
    def part(name,a,b,c,d,poses):
        m.assign(name,(round(a*(w-1)),round(b*(w-1))),(-78,78),(round(c*(h-1)),round(d*(h-1))))
        m.animate(name, {i:poses.get(i,{}) for i in keys})
    def slide(d):
        return {i:dict(move=(max(1,round(w*d*v)),0,0)) for i,v in [(1,.55),(2,1),(3,.45)]}
    def spin(axis,p,angles):
        return {i+1:dict(rot=(axis,v,p)) for i,v in enumerate(angles)}
    if kind == 'pump':
        part('pump',.41,.60,.36,.84,slide(.103))
        m.cyl('x',(0,h*.43),max(1,h*.064),(round(w*.40),round(w*.62)),'gunmetal')
    elif kind == 'double':
        part('hinge',0,.59,0,1,spin('y',(.59*w,0,.39*h),[10,25,39]))
    elif kind == 'colt':
        part('cylinder',.64,.81,.19,.51,spin('x',(0,0,.35*h),[20,40,60,110,160]))
    elif kind in ('mini','rocket'):
        part('rotor',0,.60 if kind=='mini' else .51,0,1,
             spin('x',(0,0,h*(.5 if kind=='mini' else .59)),[15,30,45,60,75,90]))
    elif kind in ('blade','staff','orb','cannon'):
        m.animate('all',spin('y',(gx*w,0,gz*h),[-4,-9,-3]))
    elif kind == 'remote':
        part('button',.25,.75,0,.2,{1:dict(move=(0,0,1))})
    elif kind in ('long','heavy','scope','tommy'):
        # HUD-selected stepped recoil. Keep the stock and grip together.
        m.animate('all',spin('y',(gx*w,0,gz*h),[-1.2,-2.6,-.8]))
    else:
        part('action',0 if kind in ('short','laser','flame','plasma') else .48,
             .94 if kind=='short' else .72,0,.39,slide(.042))
