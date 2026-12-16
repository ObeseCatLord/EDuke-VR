"""Cross sections in pickup coordinates and details visible from the player's eye."""
import numpy as np

# AMC PLAYER/CHAR, INPUT/ALT_FIRE and TEMP_WEAPON, including optional zoom upgrades.
# HUD-only decorative windows are separate from the through-view optics.
SCOPES = set('''bombshell_bfr bombshell_sniper geoffrey_mag_dmr geoffrey_rail
highwire_gauss_rifle highwire_rifle jane_rail kagura_dragon_kuwabara kagura_psg1
micky_scoped micky_kobra mikko_awms rosa_awm rusty_big_game
snowfall_ar snowfall_lightning wheaton_leber zaxtor_silver temp_barrett temp_ar65
temp_rail raptor'''.split())
ZOOM = set('''geoffrey_shock highwire_mag_ak james_gold_caws james_aion james_g36
james_lr300 jane_famas jane_beowulf jane_m14 micky_magnum_megaclass micky_ar73
micky_ar micky_mc_pbeam mikko_mikko_battle_rifle rosa_sterling rusty_g11
sang_f2000 sang_sang_sr wheaton_xm8 wheaton_stg wheaton_kraft zaxtor_gold_zrifle
zaxtor_rotaryshotgun temp_crossbow temp_p90 temp_ak114 temp_fal temp_laser
micky_cryo_gun mikko_bolter wheaton_photondmr'''.split())
HOLO = set('''highwire_akm rusty_nailgun geoffrey_smg wheaton_shotgun highwire_saiga12
james_auto5 james_mp5 james_ump james_m4 james_an94 james_gilboa kagura_tesla_smg
micky_tecsmg mikko_msmg rusty_ak74 sang_kriss sang_ak47 wheaton_onagre
geoffrey_cutlass mikko_nail snowfall_gauss jane_p320'''.split())
BROAD = set('''temp_mg42 temp_garand temp_m60 mikko_shotgun_upgrade micky_stock
zaxtor_gl sang_bar rusty_winchester rusty_overunder rusty_alof rosa_huot mikko_msc12
micky_mc_whiplash james_auto5 highwire_rpkm highwire_pkm highwire_pribor highwire_ks23
rosa_trench jane_paw mikko_shotgun rusty_bar rusty_autoshotgun highwire_rpk'''.split())
BOWS = {'kagura_crossbow','james_j_autocrossbow','temp_crossbow','maarten_crossbow'}
DRUMS = {'cultist_tommy':.454,'sang_ppsh':.46,'rusty_drum':.49,'highwire_drum':.45,
         'bombshell_aa12':.44,'geoffrey_geo_autoshotgun':.52,'geoffrey_gl':.36,
         'geoffrey_gl_upgrade':.36,'highwire_gl':.37,'rusty_trimissile':.49}
TWINS = {'james_super':.65,'cultist_sawnoff':.56,'kagura_dragon':.49,'kagura_dp12':.53,
         'james_gilboa':.52,'merlijn_thunder':.41}
WINDOWS = set('''geoffrey_gl geoffrey_gl_upgrade highwire_akm james_ump
james_m4 james_an94 james_mp5 james_p320 highwire_saiga12 rusty_m41c rusty_ak74
sang_ak47 sang_kriss sang_gauss_smg snowfall_gauss wheaton_onagre wheaton_shotgun
micky_tecsmg mikko_msmg mikko_rifle rusty_nailgun'''.split())


# Temporary weapon reference pictures, never global HUD replacements.
HELD = {'temp_ak114': 9846,
 'temp_ar65': 22613,
 'temp_barrett': 8411,
 'temp_bloodstaff': 8426,
 'temp_calico': 16060,
 'temp_crossbow': 9381,
 'temp_dart': 14500,
 'temp_engineer': 21999,
 'temp_fal': 12088,
 'temp_flame': 11229,
 'temp_flesh': 9079,
 'temp_garand': 23200,
 'temp_guardian': 19882,
 'temp_heart': 18003,
 'temp_hellnailer': 22624,
 'temp_juggernaut': 23959,
 'temp_katana': 12201,
 'temp_laser': 9397,
 'temp_lizflame': 8971,
 'temp_lizman': 8971,
 'temp_m16': 12123,
 'temp_m60': 14560,
 'temp_mg42': 23195,
 'temp_mia': 9372,
 'temp_missile': 11211,
 'temp_mop': 12156,
 'temp_mossberg': 29928,
 'temp_mp40': 13218,
 'temp_nailer': 6545,
 'temp_ogre': 12653,
 'temp_p90': 7886,
 'temp_phplasma': 17243,
 'temp_pigcop': 8475,
 'temp_plasma': 12103,
 'temp_proto': 22666,
 'temp_rail': 19922,
 'temp_riot': 4058,
 'temp_riot_gl': 11199,
 'temp_riot_mini': 12224,
 'temp_riot_mk2': 16088,
 'temp_rotbolt': 28153,
 'temp_sabre': 20102,
 'temp_saw': 10927,
 'temp_skullduster': 9075,
 'temp_smg': 8415,
 'temp_stygian': 9088,
 'temp_sword': 12154,
 'temp_udp45': 29152,
 'temp_zchaingun': 19895,
 'temp_zmissile': 15933}


def tint(m, name, rgb):
    pal = m.palette[:255].astype(float)
    m.material(name,[int(np.argmin(np.sum((pal-np.clip(np.array(rgb)*k,0,255))**2,axis=1)))
                     for k in (.39,.53,.68,.85,1.,1.17,1.42)])


def swatches(m, image, held):
    # Keep the dominant midtones of the model. Sample the held top separately
    # so that its highlights are not just copies of the side's uppermost pixels.
    for key,source in [('bodytone',image),('crown',held if held is not None else image)]:
        colors=m.palette[source[source!=255]].astype(float)
        lum=colors@[.30,.59,.11]
        band=colors[(lum>=np.percentile(lum,52)) & (lum<=np.percentile(lum,86))]
        rgb=np.mean(band if len(band) else colors,axis=0)
        tint(m,key,np.clip(rgb,30,212))


def dragon(m):
    # Kagura HUD 24043–45. The red horns sweep out of the gold skull,
    # above a tapered snout and two separated cheek plates.
    for key,rgb in [('lacquer',(178,36,12)),('honey',(212,124,53)),('ivorytip',(254,202,122)),('bronze',(116,54,26))]:
        tint(m,key,rgb)
    m.cyl('x',(0,13),4.35,(17,60),'honey')
    for x in (25,39,54):
        m.cyl('x',(0,13),5,(x,x+1),'bronze',hollow=3.75)
        m.cyl('x',(0,13),5,(x,x),'ivorytip',hollow=4.5)
    m.ellipsoid((14,0,10),(10,9,8),'honey')
    m.cyl('x',(0,12),5,(1,12),'bronze',r2=7)
    m.cyl('x',(0,12),3.4,(0,8),None)
    m.cyl('x',(0,12),3.4,(8,8),'black',shade=0)
    m.ellipsoid((11,0,4),(6,5,3),'ivorytip')
    for side in (-1,1):
        def p(x,y,z): return (x,y*side,z)
        m.ellipsoid(p(14,7,10),(6,3,5),'bronze')
        m.line(p(5,4,8),p(14,8,5),1.7,'ivorytip')
        m.line(p(6,6,9),p(11,8,7),1.1,'lacquer')
        m.line(p(11,4,4),p(10,9,2),1.7,'lacquer')
        m.line(p(10,9,2),p(8,12,0),1.1,'lacquer')
        m.line(p(8,12,0),p(6,13,-2),.82,'lacquer')
        for x in (12,16,20):
            m.line(p(x,8,12),p(x+4,10,8),1.1,'honey')
            m.line(p(x,8,12),p(x+3,10,10),.76,'ivorytip')
        m.line(p(13,4,4),p(24,1,9),1.5,'honey')
        m.line(p(15,3,3),p(21,1,7),.85,'lacquer')
        m.line(p(58,3,10),p(61,5,6),1,'bronze')
        m.line(p(61,5,6),p(63,6,3),.9,'honey')
    for x in range(29,53,4):
        m.paint((x,x+1),(-1,1),(8,9),'ivorytip')
    m.line((15,0,3),(23,0,9),1,'lacquer')


def drum(m, x, z, r, depth):
    # The broad circular faces are visible from the rear and the front.
    a,b=x-depth,x+depth
    m.cyl('x',(0,z),r,(a,b),'bodytone')
    for face,sign in ((a,-1),(b,1)):
        m.cyl('x',(0,z),r+.35,(face,face),'crown',hollow=r-1.2)
        m.cyl('x',(0,z),r*.66,(face,face),'black',hollow=r*.49)
        m.cyl('x',(0,z),r*.26,(face,face+sign),'gunmetal')
        m.cyl('x',(0,z),1,(face+sign,face+sign),'steel')
    for angle in np.arange(12)*np.pi/6:
        y=int(round(np.sin(angle)*r))
        h=int(round(np.cos(angle)*r))+z
        m.box((a+1,b-1),y,h,'black')


def twin(m, end, z, r):
    # Two complete round profiles and an uninterrupted centre rib.
    for y in (-r,r):
        m.cyl('x',(y,z),r+.24,(0,end),'crown')
        m.cyl('x',(y,z),r-.8,(0,3),None)
        m.cyl('x',(y,z),r-.8,(3,3),'black',shade=0)
        m.cyl('x',(y,z),r+.7,(end-5,end),'bodytone',hollow=r-.75)
        m.cyl('x',(y,z),r-.8,(end-2,end),None)
        m.cyl('x',(y,z),r-.8,(end-2,end-2),'black',shade=0)
    m.box((0,end),0,(z-r,z),'gunmetal')
    m.box((end//2,end),0,z-r-1,'crown')
    m.box((2,3),0,z-r-1,'silver')


def optic(m, name, w, h, img, scale, short):
    # Match vr.cpp's 42 mm image. The rear cap is recessed one cell to
    # leave the compositor's texture unobstructed.
    compact=name in ZOOM
    a,b=(.44,.81) if not compact else (.53,.74)
    a,b={'raptor':(.57,.79),'rosa_awm':(.49,.77),'kagura_psg1':(.52,.76),
         'highwire_rifle':(.54,.84),'bombshell_sniper':(.55,.83),
         'mikko_awms':(.56,.82),'temp_barrett':(.44,.78),
         'rusty_big_game':(.52,.80),'bombshell_bfr':(.44,.78)}.get(name,(a,b))
    a,b=round(a*w),round(b*w)
    r=max(2,min(6,round(.021/scale)))
    top=np.argmax(img[:,a:b]!=255,axis=0)
    z=min(round(np.median(top)),round(.12*h))-max(0,r-2)
    for x in (a+(b-a)//3,b-(b-a)//3):
        m.box((x-1,x+1),(-1,1),(z, max(z+r,int(np.argmax(img[:,x]!=255))+1)),'bodytone')
    m.cyl('x',(0,z),max(1.6,r*.75),(a,b-1),'black')
    for x in (a,b-3):
        m.cyl('x',(0,z),r+1,(x,x+3),'bodytone')
        m.cyl('x',(0,z),r+1.15,(x+1,x+1),'gunmetal',hollow=r)
    m.cyl('x',(0,z),r,(a,a),'navy',shade=1)
    m.cyl('x',(0,z),r,(b-1,b),None)
    m.cyl('x',(0,z),r,(b-2,b-2),'black',shade=0)
    m.cyl('z',((a+b)//2,0),max(1.3,r*.67),(z-r-1,z),'black')
    m.mark('scope',x=a,y=0,z=z)
    m.mark('scope_eye',x=b,y=0,z=z)


def sections(name,kind,w,h,gx,r,section):
    if name=='kagura_firework':
        return [section(0,1,.69,1,.65),section(0,.27,0,1,7),
                section(.26,.62,0,1,4),section(.62,.75,0,1,5),section(.75,1,0,1,3)]
    if kind not in ('long','heavy','scope','short'):
        return []
    if kind=='short':
        return [section(.45,.9,.48,1,r*1.12,'box'),section(0,.25,0,1,r*.91),
                section(.25,.76,0,.46,r*1.34,'box'),section(.76,1,0,.53,r*1.12,'box')]
    # Profile widths are voxel half-widths. Vary the silhouette along the
    # length independently of the height of a projecting hand or magazine.
    wide=kind=='heavy'
    radius=max(3,round(min(w*.107,h*.245))) if wide else max(2.6,min(4.5,r*1.76))
    if name in BROAD:
        radius=3.85
    parts=[]
    if name in DRUMS:
        x=DRUMS[name]
        parts.append(section(x-.055,x+.055,.39,.94,max(5,h*.26)))
    if any(t in name for t in ('blunder','warcannon','launcher','rpg','firestorm','laser','melta','pulse')):
        parts.append(section(0,.16,0,.67,max(radius*1.32,h*.14)))
    return parts+[section(gx-.071,gx+.07,.56,1,r*1.12,'box'),
                  section(.26,.76,.62,1,r*1.21,'box'),
                  section(.0,.09,0,.68,radius*(.94 if wide else .71)),
                  section(.09,.31,0,.68,radius*(.81 if wide else .52)),
                  section(.31,.51,0,.68,radius*.92),
                  section(.51,.77,0,.68,radius,'box',small=1.55),
                  section(.77,1,0,.78,radius*.75,'box')]


def sculpt(m,name,kind,img,held,scale):
    h,w=img.shape
    swatches(m,img,held)
    tc_details(m,name)
    if name=='kagura_firework':
        dragon(m)
        return
    if name in BOWS:
        x=round(.16*w)
        z=int(np.median(np.where(img[:,x]!=255)[0])) if np.any(img[:,x]!=255) else h//2
        for side in (-1,1):
            end=(x+9,side*round(.31*w),z+1)
            m.line((x,0,z),(x+1,side*14,z-2),2,'bodytone')
            m.line((x+1,side*14,z-2),end,1.27,'crown')
            m.line(end,(round(w*.57),0,z-2),.86,'black')
        m.line((0,0,z-2),(round(.59*w),0,z-2),1,'warmgrey')
    if name in HOLO:
        x=round(.65*w)
        base=int(np.argmax(img[:,x]!=255))
        r=max(2,min(5,round(.021/scale)))
        z=base-r-1
        for y in (-r-1,r+1):
            m.box((x-3,x+2),y,(z-r,base),'bodytone')
        m.box((x-3,x+2),(-r,r),z-r,'crown')
        m.box((x-3,x+2),(-r,r),(base-1,base),'black')
        m.mark('scope',x=x-3,y=0,z=z)
        m.mark('scope_eye',x=x+2,y=0,z=z)
    if name in TWINS:
        end=round(TWINS[name]*w)
        r=3 if w>=80 else 2
        z=int(np.median(np.argmax(img[:,:end]!=255,axis=0)))+r
        m.box((0,end),(-20,20),(-1,z+r),None)
        twin(m,end,z,r)
        if name=='james_super':
            m.box((end,end+12),(-4,4),(z-2,z+3),'bodytone')
            m.box((end,end+7),(-1,1),(z-3,z-2),'steel')
            m.box((end+4,end+6),0,z-4,'silver')
        return
    if name in DRUMS:
        r=max(4,min(10,round(.25*h)))
        drum(m,round(w*DRUMS[name]),round(h*.65),r,max(1,r//3))
    if name in SCOPES or name in ZOOM:
        optic(m,name,w,h,img,scale,kind=='short')
        return
    if kind in ('long','heavy','scope','short') and name not in ('shared_trip','geoffrey_cutlass','james_rocketpunch','jane_handlaser'):
        # Use the continuous upper run in the pickup. Isolated posts and
        # broken sections must not bridge negative space in the sprite.
        top=np.argmax(img!=255,axis=0)
        start,end=round(.39*w),round(.75*w)
        if name in WINDOWS and name not in HOLO:
            x=round(.68*w)
            z=int(top[x])
            for y in (-3,3):
                m.box((x-1,x+1),y,(z-5,z),'bodytone')
            m.box((x-1,x+1),(-3,3),z-5,'crown')
            m.box(x+1,0,z-2,'red')
        if 'revolver' in name or name in ('cultist_flare','rusty_r1858','highwire_automag','mikko_gold_rose'):
            m.cyl('x',(0,round(.275*h)),max(3,h*.124),(round(.52*w),round(.72*w)),'crown')
        if kind=='short':
            start,end=round(.22*w),round(.82*w)
        for x in range(start,end):
            z=int(top[x])
            if img[z,x]==255 or z>h*.45 or abs(z-int(top[x-1]))>2:continue
            if kind=='short':
                m.box(x,(-1,1),z,'crown')
                if x==end-1:
                    for y in (-1,1):m.box((x-1,x),y,z-1,'black')
            elif kind=='heavy':
                if x%5<2:
                    m.box(x,(-2,2),z,'bodytone')
                    for y in (-2,2):m.box(x,y,z-1,'crown')
            elif any(s in name for s in ('shotgun','garand','winchester','trench','auto5','mos','ks23')):
                m.box(x,0,z,'crown')
            elif x%3:
                m.box(x,(-1,1),z-1,'crown')
            else:
                m.box(x,0,z,'black')
    if name == 'rusty_overunder':
        z=int(np.argmax(img[:,0]!=255))
        for level in (z+1,z+4):
            m.cyl('x',(0,level),1.7,(0,round(w*.52)),'bodytone')
            m.cyl('x',(0,level),.9,(0,3),None)
            m.cyl('x',(0,level),.9,(3,3),'black',shade=0)
    if name in ('sang_staff','sang_nemesis','sang_magic_missile','sang_magma'):
        x=round(w*.14)
        z=int(np.median(np.where(img[:,x]!=255)[0])) if np.any(img[:,x]!=255) else h//2
        m.ellipsoid((x,0,z),(6,5,5),'bodytone')
        for y in (-1,1):
            m.line((x,0,z),(x-4,y*8,z-3),1.6,'crown')
            m.line((x-4,y*8,z-3),(x-9,y*9,z-4),1,'bodytone')
        m.cyl('x',(0,z),2.4,(x+4,x+8),'crown')
    if kind=='blade' and 'sword' in name:
        m.ellipsoid((round(.78*w),0,round(.49*h)),(3,3,3),'bodytone')
    if kind=='staff' and h>45:
        m.cyl('z',(int(np.median(np.where(img!=255)[1])),0),2.3,(int(.41*h),int(.43*h)),'crown')


def tc_details(m,name):
    """TC-only designs. No equivalent mesh in the First Encounter archive."""
    if name=='xop':
        tint(m,'oxide',(178,95,29))
        m.cyl('x',(0,7),6.4,(0,68),'gunmetal')
        for a,b in ((0,2),(15,17),(34,37),(43,46),(59,61)):
            m.cyl('x',(0,7),7.4,(a,b),'black',hollow=5)
            m.cyl('x',(0,7),7.5,(a,a),'oxide',hollow=6.5)
        for x in range(18,34,3):
            m.cyl('x',(0,7),6.7,(x,x),'black',hollow=5.1)
        for side in (-1,1):
            y=side*4
            m.line((18,y,2),(35,y,2),1,'steel')
            for x in (51,59):
                m.cyl('z',(x,y),1.75,(-2,3),'gunmetal')
                m.line((x,y,-2),(x+4,y+side*3,-3),1.45,'rubber')
                m.line((x+4,y+side*3,-3),(x+11,y+side*3,6),1.4,'rubber')
        m.cyl('x',(0,7),4.5,(0,4),None)
        m.cyl('x',(0,7),4.5,(5,5),'black')
    elif name=='nharre':
        tint(m,'bone',(141,111,81))
        for s in (-1,1):
            m.line((18,6*s,14),(16,17*s,12),3.2,'bodytone')
            m.line((16,17*s,12),(14,18*s,5),1.8,'bone')
            m.line((14,18*s,5),(13,16*s,2),1,'ivory' if 'ivory' in m.ramps else 'cream')
            m.ellipsoid((24,4*s,13),(2,1.7,1.2),'amber')
            m.line((18,6*s,19),(18,10*s,25),1.35,'black')
            m.line((18,10*s,25),(18,0,29),1.4,'steel')
        m.ellipsoid((18,0,7),(4,4,5),'purple')
    elif name=='plasma':
        tint(m,'copper',(185,91,32))
        m.cyl('x',(0,16),8,(17,75),'copper')
        for side in (-1,1):
            y=side*9
            m.cyl('x',(y,15),3.5,(25,71),'warmgrey')
            for x in (26,42,63):
                m.cyl('x',(y,15),4.3,(x,x+2),'gunmetal')
        m.cyl('x',(0,6),5.2,(57,91),'copper')
        for x in (57,69,85,90):
            m.cyl('x',(0,6),5.8,(x,x+1),'steel',hollow=4.6)
        for x in range(18,48,4):
            m.box(x,(-3,3),(7,9),'gunmetal')
    elif name=='raptor':
        m.cyl('x',(0,4),2.25,(0,19),'gunmetal')
        for x in range(1,20,3):
            m.cyl('x',(0,4),2.35,(x,x),'black',hollow=1.4)
        m.cyl('x',(0,4),1.1,(0,2),None)
        m.cyl('x',(0,8),4.5,(44,76),'crown')
        for x in (45,60,74):
            m.cyl('x',(0,8),4.9,(x,x+1),'gunmetal',hollow=3.45)
        m.line((74,-4,8),(76,-7,10),.95,'gunmetal')
        m.ellipsoid((76,-7,10),(1.6,1.6,1.6),'black')
    elif name=='serious_bomb':
        # Rounded black shell, glint and curved fuse, preserving the face on both cheeks.
        m.ellipsoid((24,0,14),(12,11,12),'black')
        m.ellipsoid((20,-8,7),(2,1.5,2),'gunmetal')
        m.line((16,0,7),(13,0,2),2.2,'gunmetal')
        m.line((13,0,2),(8,0,0),.85,'rubber')
