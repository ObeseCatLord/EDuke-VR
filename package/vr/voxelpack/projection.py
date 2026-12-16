"""Side artwork registration and a background-free projection comparison."""
import numpy as np
from voxmodel import _ORG


def sample(src, shape):
    # Match pixel centres, without filtering the indexed colours.
    z, x = np.where(src != 255)
    a = src[z.min():z.max()+1, x.min():x.max()+1]
    h, w = shape
    result = a[np.ix_(((np.arange(h)+.5)*len(a)/h).astype(int),
                    ((np.arange(w)+.5)*a.shape[1]/w).astype(int))]


    # Remove transparent padding introduced by centre sampling thin outlines.
    zz,xx = np.where(result != 255)
    if not len(xx):
        raise ValueError('reference disappears at this resolution')
    if (xx.min(),xx.max(),zz.min(),zz.max()) != (0,w-1,0,h-1):
        result = result[zz.min():zz.max()+1,xx.min():xx.max()+1]
        result = result[np.ix_(((np.arange(h)+.5)*len(result)/h).astype(int),
                               ((np.arange(w)+.5)*result.shape[1]/w).astype(int))]
    return result


def register(m, img, name):
    """Restore the painted flanks on the outer surfaces of the sculpt.
    Preserve cross sections, hollow spaces, animation groups and top shading.
    """
    from scipy.ndimage import distance_transform_edt
    x, y, z = _ORG
    h,w = img.shape
    ink = img.T != 255
    # Put Classic geometry in the same coordinate space as the pickup. Each
    # column keeps its own lateral cross sections, colours and moving parts.
    lo,hi = np.where(m.occ.any(axis=1))
    left,right = lo.min(),lo.max()
    top,bottom = hi.min(),hi.max()
    sl = (slice(left,right+1),slice(None),slice(top,bottom+1))
    source = m.occ[sl]
    profile = source.any(1)
    axes = [np.rint(np.linspace(0,n-1,count)).astype(int)
            for count,n in zip((w,h),profile.shape)]
    u,v = np.meshgrid(*axes,indexing='ij')
    # Keep the centreline of each tube aligned along its length. Adapt the
    # outer envelope only where the reference has a different outline.
    if name in ('thompson','coach','pump','minigun','schofield','xl2','xpml21','raptor'):
        for i,col in enumerate(ink):
            dst = np.flatnonzero(col)
            src = np.flatnonzero(profile[axes[0][i]])
            if len(dst)>1 and len(src)>1:
                v[i,dst] = np.rint(np.interp(dst,[dst[0],dst[-1]],[src[0],src[-1]])).astype(int)
    nearest = distance_transform_edt(~profile,return_distances=False,return_indices=True)
    if name == 'thompson':
        # The drum occupies columns 59..63 in the 94-cell TC pickup.
        # Use full circular slices of the textured drum, without stretching
        # them across the adjacent hand grip or the receiver.
        wide = np.flatnonzero(source.any(2).sum(1) >= 15)
        if wide.size:
            u[59:64] = np.rint(np.linspace(wide.min(),wide.max(),5)).astype(int)[:,None]
            v[59:64] = axes[1]
    a,b = nearest[:,u,v]
    # Retain fine contours that disappear in a centre sample, such as a
    # one-pixel cord. Empty rows must not acquire a full-width extrusion.
    from scipy.ndimage import binary_dilation
    edge = profile[u,v] & ~ink & binary_dilation(ink)
    if edge.sum() <= .055*ink.sum():
        ink |= edge
    xx,zz = np.where(ink)
    src = (a[xx,zz]+left,slice(None),b[xx,zz]+top)
    dst = (xx+x,slice(None),zz+z)
    strips = m.occ[src]
    m.occ.fill(False)
    m.occ[dst] = strips
    for channel in (m.mat,m.fix,m.grp,m.glowm,m.rgb):
        channel[dst] = channel[src]
    occ = m.occ[x:x+w,:,z:z+h]
    # Register the scope endpoints in the fitted grid. Keep both ends
    # coaxial and clear the rear window for the engine's live image.
    if 'scope' in m.marks:
        def remap(value,start,end,count):
            return int(np.clip(round((value-start)*(count-1)/max(1,end-start)),0,count-1))
        front,eye = (remap(m.marks[k]['x'][0]+x,left,right,w) for k in ('scope','scope_eye'))
        level = remap(m.marks['scope']['z'][0]+z,top,bottom,h)
        level = max(1,level)
        m.mark('scope',x=front,y=0,z=level)
        m.mark('scope_eye',x=eye,y=0,z=level)
    if name == 'minigun':
        with m.group('rotor'):
            for angle in np.arange(6)*np.pi/3:
                centre = (round(4*np.sin(angle)),9+round(4*np.cos(angle)))
                m.cyl('x',centre,1.65,(0,2),'steel')
                m.cyl('x',centre,.95,(0,2),None)
                m.cyl('x',centre,.95,(3,3),'black',shade=0)
    if name == 'raptor':
        m.cyl('x',(0,2),2.1,(65,85),'gunmetal')
        for rim in (65,84):
            m.cyl('x',(0,2),2.7,(rim,rim+1),'black')
        m.cyl('x',(0,2),1.9,(85,86),None)
        m.cyl('x',(0,2),1.9,(84,84),'navy')
        m.mark('scope',x=65,y=0,z=2)
        m.mark('scope_eye',x=86,y=0,z=2)
    if name == 'thompson':
        # Keep the rolled rim round even where the two source views disagree.
        from relief import drum
        drum(m,61,15,8.3,2)
    if name in ('james_super','coach'):
        # Front caps of the paired tubes are visible end-on even when the
        # pickup is only two or three pixels thick.
        r,level = (3,5) if name=='james_super' else (2,2)
        from contextlib import nullcontext
        with m.group('hinge') if name=='coach' else nullcontext():
            for side in (-r,r):
                m.cyl('x',(side,level),r+.12,(0,2),'steel')
                m.cyl('x',(side,level),r-.67,(0,1),None)
                m.cyl('x',(side,level),r-.67,(2,2),'black',shade=0)
    if name in ('temp_rail','micky_kobra','jane_m14'):
        # Wider receiver and stepped side panels from the handheld art.
        for i,j in zip(*np.where(ink)):
            if .34*w < i < .78*w and h*.25 < j < h*.65:
                line = np.flatnonzero(occ[i,:,j])
                if len(line):
                    radius = 4 if .46*w<i<.68*w else 3
                    m.box(i,(-radius,radius),j,'bodytone')
        for i in range(round(.45*w),round(.70*w),3):
            j = np.where(ink[i])[0]
            if len(j):
                m.box(i,(-3,3),int(j[0]),'crown')
    if 'scope_eye' in m.marks:
        eye = m.marks['scope_eye']['x'][0]
        level = m.marks['scope_eye']['z'][0]
        front = m.marks['scope']['x'][0]
        if occ[eye+1:,y,level].any() or name in ('temp_rail','micky_kobra','jane_m14'):
            # Extend the rim to the back edge of the sight where it sits
            # over a raised stock. Keep the centre free for the live image.
            while level>1 and occ[eye+5:,y,level].any():
                level-=1
            behind = np.flatnonzero(occ[eye+1:,y,level])
            if len(behind):
                eye += int(behind[-1])+1
            eye = min(w-1,eye)
            base = int(np.argmax(ink[eye]))
            for side in (-2,2):
                m.box((eye-2,eye),side,(level-1,max(level+1,base)),'gunmetal')
            m.box((eye-2,eye),(-2,2),max(0,level-2),'black')
            m.box((eye-2,eye),(-2,2),level+2,'black')
            m.box(eye,(-1,1),(level-1,level+1),None)
            m.box(eye-1,(-1,1),(level-1,level+1),'navy')
            m.mark('scope',x=front,y=0,z=level)
            m.mark('scope_eye',x=eye,y=0,z=level)
    ink &= img.T != 255
    xx,zz = np.where(ink & occ.any(1))
    lines = occ[xx,:,zz]
    for yy in (lines.argmax(1), lines.shape[1]-1-lines[:,::-1].argmax(1)):
        idx = (xx+x,yy,zz+z)
        m.mat[idx] = -1
        m.rgb[idx] = m.palette[img[zz,xx]]
    m._log('side_art', pixels=len(xx))


def registered_reference(ref, shape, source):
    # A raised optic may extend above the original sprite. Keep the pickup
    # on its original grid, counting every extra pixel against overlap.
    height = source.get('reference_height', shape[0])
    top = source.get('reference_top', 0)
    target = sample(ref, (height,shape[1]))
    return np.pad(target, ((top,shape[0]-top-height),(0,0)), constant_values=255)


def compare(grid, palette, ref, source=None):
    """Same view at voxel resolution. Colour is 1 minus normalised RGB MAE
    over overlapping pixels. The separate IoU penalises all missing/extra area.
    """
    visible = grid >= 0
    mask = visible.any(1).T
    target = registered_reference(ref, mask.shape, source or {})
    ink = target != 255
    both = ink & mask
    # Match the depth shading actually displayed by voxview._axis.
    import voxview
    rendered = voxview._axis(grid,palette,1,False)
    error = np.abs(rendered[both].astype(float)-palette[target[both]].astype(float))
    return float(both.sum()/(ink|mask).sum()), float(1-error.mean()/255 if both.any() else 0)
