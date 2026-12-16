"""Final surface passes in voxel coordinates, before pose anchors are fitted."""
import numpy as np
from voxmodel import _ORG
from relief import HOLO, ZOOM

REFLEX = HOLO | (ZOOM - {'sang_sang_sr','temp_rail','wheaton_photondmr'})


def sam(m, name, img):
    """Keep the pickup-facing paint but rebuild clean continuous curved sections."""
    h,w=img.shape
    o=m.occ[_ORG[0]:_ORG[0]+w,:,_ORG[2]:_ORG[2]+h]
    x,y,z=np.indices(o.shape,sparse=True)
    y=y-_ORG[1]
    if name=='serious_bomb':
        # A warm specular patch on the upper left, softer reflected light
        # along the shell edge. Keep the yellow expression and the fuse.
        i,j,k=np.where(o)
        t=(i+_ORG[0],j,k+_ORG[2])
        base=m.rgb[t].astype(float)
        r=np.hypot(i-24,k-15)
        spec=np.exp(-((i-17)**2/9+(k-10)**2/12))
        rim=np.exp(-((r-11)/1.4)**2)
        soft=np.exp(-((i-19)**2/54+(k-10)**2/60))
        val=2+10*rim+34*soft+147*spec
        shell=(r<12.8)&(base[:,0]<85)&(base[:,1]<85)
        rgb=val[:,None]*[1.02,.96,1.]
        m.rgb[t]=np.where(shell[:,None],rgb,base).clip(0,255).astype('uint8')
        # Only the side facing the player carries the expression. The
        # opposite hemisphere is plain black on the TSE model.
        back=(j<_ORG[1])&(r<12.8)
        m.rgb[i[back]+_ORG[0],j[back],k[back]+_ORG[2]]=((5+10*rim[back]+8*soft[back])[:,None]*[1.,.95,1.]).astype('uint8')
        m.glowm[t]=(base[:,0]>130)&(base[:,1]>100)&~back
        return
    if name not in ('raptor','xpml21'):
        return
    outline=img.T[:,None,:]!=255
    if name=='raptor':
        # Long straight central spine, a rounded walnut guard, a tapered
        # stock and separate dark ocular and objective bands.
        half=np.where(x<38,1,np.where(x<58,3,np.where(x<89,4,2)))
        half=np.where((x>=38)&(z<5),2,half)
        half=np.where(z>=15,2,half)
        half=np.where((x>=65)&(x<=85)&(z<=4),np.where((x<69)|(x>81),3,2),half)
        half=np.where((x>=58)&(x<=88)&(z>=5)&(z<11),4,half)
        half=np.where(((x>=90)|(x<58))&(z>=10),2,half)
        shape=(abs(y)<=half)&outline
        shape &= ~((abs(y)==half)&(z>=5)&(z<=6)&(x>=38))
        steel=np.select([x<15,x<38,x<58,x<89],[86,60,85,92],58)
        light=steel+np.where(y==-1,24,0)-abs(y)*10
        light=np.where((x<16)&(x%3==0),35,light)
        wood=((x>=39)&(x<=57)&(z>=7))|((x>=89)&(z>=5))
        metal=np.stack(np.broadcast_arrays(light,light,light+4),axis=-1)
        grain=1+.08*np.sin(1.6*x+z*.31)-.13*abs(y)
        rgb=np.where(wood[...,None],grain[...,None]*[147,74,29],metal)
        rgb=np.where(((x>=65)&(x<=85)&(z<5))[...,None],(37+16*(y==-1)+17*((x==68)|(x==82)))[...,None]*[1.,1.,1.08],rgb)
        o[:]=shape
        m.grp[_ORG[0]:_ORG[0]+w,:,_ORG[2]:_ORG[2]+h]=0
    else:
        # The TFE drum has long uninterrupted metallic rails. Keep the
        # hazard inset on top and make the flanges concentric in end views.
        radius=np.interp(x,[0,4,7,12,36,40,43,46,50,57,68,78,83],[5,9,12,12,12,14,14,11,10,10,9,6,4])
        centre=np.interp(x,[0,42,57,83],[20,20,15,14])
        r=np.hypot(y,z-centre)
        body=(r<=radius)&(x<74)
        trim=((x<46)&(abs(y)<=3)&(z<20))|((x>=46)&(abs(y)<=4)&(z<=23))|((x>=69)&(abs(y)<=2))
        o[:]=(body|trim|((abs(y)<=1)&(z>=21)))&outline
        band=(x==5)|(x==8)|(x==38)|(x==41)|(x==44)|(x==49)|(x==57)|(x==67)
        line=(abs(y)==5)|(abs(y)==9)
        light=.65+.25*np.cos(y*.4)+.22*line+.34*band-.2*(z>20)
        gold=light[...,None]*[181,88,32]
        iron=light[...,None]*[97,85,78]
        rgb=np.where(((x<39)&~band&~line)[...,None],iron,gold)
        stripe=(x>10)&(x<36)&(abs(y)<=3)&(z<17)
        rgb=np.where(stripe[...,None],np.where((((x+y)%6)<3)[...,None],[222,164,32],[21,18,12]),rgb)
        m.grp[_ORG[0]:_ORG[0]+w,:,_ORG[2]:_ORG[2]+h]=np.where((x>=8)&(x<39)&(r<=12),m.groups.index('rotor') if 'rotor' in m.groups else 0,0)
    i,j,k=np.where(o)
    t=(i+_ORG[0],j,k+_ORG[2])
    m.mat[t]=-1
    m.rgb[t]=np.broadcast_to(rgb,(*o.shape,3))[i,j,k].clip(0,255).astype('uint8')
    if name=='raptor':
        m.line((74,-3,8),(76,-6,10),.95,'gunmetal')
        m.ellipsoid((76,-6,10),(1.3,1.3,1.3),'black')
    else:
        m.cyl('x',(0,20),5,(0,3),'gunmetal')
        m.cyl('x',(0,20),4,(0,3),None)
        m.cyl('x',(0,20),4,(4,4),'black')
    for ys in (o.argmax(1),o.shape[1]-1-o[:,::-1,:].argmax(1)):
        i,k=np.where(o.any(1)&outline[:,0,:])
        t=(i+_ORG[0],ys[i,k],k+_ORG[2])
        m.mat[t]=-1
        m.rgb[t]=m.palette[img[k,i]]


    if name=='raptor':
        raptor_optic(m)


def window(m,name,img,scale):
    if name not in REFLEX:
        return
    w=img.shape[1]
    # Follow the actual raised housing on Jane's M14. Other variants use
    # the position of their original scope tags.
    centre=49 if name=='jane_m14' else round(sum(m.marks[k]['x'][0] for k in ('scope','scope_eye'))/2)
    # In the TC the window is usually 3 to 7 pixels clear. Recess the
    # central channel in the top ridge and keep the outer side panels.
    radius=max(1,min(3,round(.017/scale-.5)))
    if name=='jane_m14':
        radius=2
    level=radius+1
    rim,bottom=0,2*radius+2
    front,back=centre-2,centre+2
    for x in range(w):
        for z in range(1,bottom):
            col=m.occ[_ORG[0]+x,:,_ORG[2]+z]
            if col.any() and not (col[:_ORG[1]-radius].any() or col[_ORG[1]+radius+1:].any()):
                # Raised side ribs keep the original paint outside the opening.
                for y in (-radius-1,radius+1):
                    m.box(x,y,z,'bodytone')
    m.box((0,w-1),(-radius,radius),(rim+1,bottom-1),None)
    for y in (-radius-1,radius+1):
        m.box((front,back),y,(rim,bottom),'gunmetal')
        m.box(back,y,(rim+1,bottom-1),'black')
    m.box((front,back),(-radius,radius),rim,'gunmetal')
    m.box((front,back),(-radius,radius),bottom,'black')
    foot=max(bottom+1,int(np.argmax(img[:,centre]!=255))+2)
    m.box((front+1,back-1),(-2,2),(bottom+1,foot),'gunmetal')
    for x in range(w):
        for z in range(bottom+1):
            if img[z,x]==255:continue
            col=np.flatnonzero(m.occ[_ORG[0]+x,:,_ORG[2]+z])
            if not len(col):continue
            for y in (col[0],col[-1]):
                idx=(_ORG[0]+x,y,_ORG[2]+z)
                m.mat[idx]=-1
                m.rgb[idx]=m.palette[img[z,x]]
    m.mark('scope',x=front,y=0,z=level)
    m.mark('scope_eye',x=back,y=0,z=level)
    m.mark('reflex',x=front,y=0,z=level)



def raptor_optic(m):
    """Separate the low-profile TSE optic from the raised receiver.
    The original TC side drawing compresses both into three pixels.
    """
    m.box((63,89),(-6,6),(-4,2),None)
    for x in (70,80):
        m.box((x-1,x+1),(-2,2),(1,4),'black')
        m.box(x,(-3,3),3,'steel')
    m.cyl('x',(0,0),1.65,(65,86),'gunmetal')
    for x in (70,80):
        m.cyl('x',(0,0),2.15,(x-1,x),'black')
        m.cyl('x',(0,0),2.2,(x,x),'steel',hollow=1.75)
    for a,b in ((64,68),(83,87)):
        m.cyl('x',(0,0),3.25,(a,b),'black')
        m.cyl('x',(0,0),3.35,(a+1,b-1),'gunmetal')
        m.cyl('x',(0,0),3.3,(b-1,b-1),'steel',hollow=2.7)
    m.cyl('x',(0,0),2.35,(87,88),None)
    m.cyl('x',(0,0),2.35,(86,86),'navy',shade=2)
    m.cyl('x',(0,0),2.1,(64,64),'navy',shade=1)
    m.box(86,-1,-1,'silver')
    m.box(86,0,-1,'navy',shade=5)
    m.mark('scope',x=64,y=0,z=0)
    m.mark('scope_eye',x=87,y=0,z=0)


def staff(m,img):
    """The TC's horned skull differs from the TSE Summoner's crystal staff.
    Follow the TC curled horns, eye sockets and slender shaft in depth."""
    h,w=img.shape
    x,y,z=_ORG
    m.occ.fill(False)
    i,k=np.where(img.T!=255)
    dx=np.abs(i-18.)
    # Rounded skull, tapering horns, narrow hanging ring and wooden shaft.
    head=np.sqrt(np.maximum(0,1-((k-13)/10)**2-(dx/10)**2))*7
    horn=np.clip(4.2-np.abs(k-10)*.25-(dx-10)*.12,1,4)
    r=np.where(dx>=9,horn,np.maximum(head,2))
    r=np.where(k>20,np.where(dx>3,1,1.6),r)
    centre=np.where((dx>=9)&(k<21),np.rint((dx-9)*.4),0).astype(int)
    for d in range(-7,8):
        sel=np.abs(d)<=np.rint(r)
        a,b=i[sel],k[sel]
        idx=(x+a,y+centre[sel]+d,z+b)
        m.occ[idx]=True
        m.mat[idx]=-1
        shade=np.where(abs(d)==np.rint(r[sel]),1.,.76+.2*np.cos(d*.5))
        m.rgb[idx]=(m.palette[img[b,a]]*shade[:,None]).astype('uint8')
    for side in (-1,1):
        m.ellipsoid((18+side*4,6,13),(1.7,1.5,1.4),'amber')
    m.ellipsoid((18,2,5),(3.5,3.5,4),'purple')
