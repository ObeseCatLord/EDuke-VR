#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Inspect packed MD3 grips, edit skeletal poses and export a separate VR pack.
python3 tools/vr/gripview.py PACK.zip [--audit report.json] [--edits adjustments.json] [--out NEW.zip]
Dependencies: numpy, scipy. Interactive mode also uses PyQt6 and PyOpenGL.
"""
import argparse, io, json, re, struct, zipfile, sys
from pathlib import Path
from functools import lru_cache
import numpy as np
from scipy.spatial.transform import Rotation as R
from scipy.spatial import cKDTree

# Joint index ranges in OpenXR order. Rotations propagate to descendants.
groups = {'Hand': (0,26), 'Thumb': (2,6), 'Index': (6,11), 'Middle':(11,16),
          'Ring':(16,21), 'Little':(21,26)}
for digit,(a,b) in list(groups.items())[1:]:
    for k in range(a+1,b-1):groups[digit+' joint '+str(k-a)]=(k,b)
W = np.array([[0,0,-1],[1,0,0],[0,1,0]])
def mesh(z,name):
    data=z.read(name)
    assert data[:4]==b'IDP3'
    off=struct.unpack_from('<i',data,100)[0]
    nv,nt,tri,_,_,vert=struct.unpack_from('<6i',data,off+80)
    return (np.frombuffer(data,'<i2',nv*4,off+vert).reshape(-1,4)[:,:3]/4096.,
            np.frombuffer(data,'<i4',nt*3,off+tri).reshape(-1,3))

def adjust(j,ops,weapon):
    j=j.copy()
    basis=W if weapon else np.eye(3)
    for label,v in ops.items():
        a,b=groups[label]
        sl=slice(a,b)
        pivot=j[a,:3].copy()
        rot=R.from_euler('xyz',v[3:],degrees=True)
        j[sl,:3]=rot.apply(j[sl,:3]-pivot)+pivot+np.array(v[:3])*.001
        j[sl,3:]=(R.from_matrix(basis.T@rot.as_matrix()@basis)*R.from_quat(j[sl,3:])).as_quat()
    return j

def smooth_web(points, skin):
    """Blend at the palm/web only. Recover the inverse binds from skin pairs."""
    points=points*64.
    a=skin.copy()
    ids=a[:,[0,5]].astype(int)
    weights=np.column_stack((a[:,1],1-a[:,1]))
    coords=a[:,[2,3,4,6,7,8]].reshape(-1,2,3)
    # The web bridges the wrist, thumb base and index knuckle. Never
    # transfer a distal fingertip's weights across an air gap.
    bones=np.array([1,2,3,7])
    mass=((ids[:,:,None]==bones)*weights[:,:,None]).sum(1)
    eligible=mass.sum(1)>.999
    if not eligible.any():return a
    inv=[]
    for b in bones:
        row,col=np.where(ids==b)
        if len(row)<4:return a
        src=points[row]; dst=coords[row,col]
        u,_,vt=np.linalg.svd((src-src.mean(0)).T@(dst-dst.mean(0)))
        rot=u@vt
        inv.append((points-src.mean(0))@rot+dst.mean(0))
    # Average coincident texture seams, then use a Gaussian neighbourhood.
    pts,ix=np.unique(points[eligible],axis=0,return_inverse=True)
    ix=ix.ravel()
    w=np.column_stack([np.bincount(ix,v) for v in mass[eligible].T])/np.bincount(ix)[:,None]
    dist,nn=cKDTree(pts).query(pts,k=min(32,len(pts)))
    falloff=np.exp(-.5*(dist/(.006*64))**2)
    w=np.einsum('ij,ijk->ik',falloff,w[nn])/falloff.sum(1)[:,None]
    best=np.argsort(-w,axis=1)[:,:2]
    vals=np.take_along_axis(w,best,axis=1)
    use=vals[ix,1]>.005
    pick=np.flatnonzero(eligible)[use]
    slot=ix[use]
    b,c=best[slot].T
    local=np.asarray(inv)
    a[pick,0]=bones[b];a[pick,5]=bones[c]
    a[pick,1]=vals[slot,0]/vals[slot].sum(1)
    a[pick,2:5]=local[b,pick]
    a[pick,6:9]=local[c,pick]
    return a


class Pack:
    def __init__(self,path):
        self.path=path
        self.zip=zipfile.ZipFile(path)
        self.zips={'base':self.zip}
        for n in self.zip.namelist():
            if n.startswith('vrpack/addons/') and n.endswith('.zip') and self.zip.getinfo(n).file_size:
                self.zips[Path(n).stem]=zipfile.ZipFile(io.BytesIO(self.zip.read(n)))
        self.rows={}
        self.rigs={}
        self.files={}
        for mod,z in self.zips.items():
            for rig in [n for n in z.namelist() if re.fullmatch(r'vrpack/hand-rig[^/]*\.txt',n)]:
                suffix=Path(rig).stem[8:]
                key=mod+suffix
                lines=z.read(rig).decode().splitlines()
                self.rigs[key]=lines
                self.files[key]=(mod,rig)
                defs=z.read('vrpack'+suffix.replace('-','_')+'.def').decode()
                tiles={tile:name for name,block in re.findall(r'model\s+"([^"]+)"([^\n]*(?:\n(?!model )[^\n]*)*)',defs)
                       for tile in re.findall(r'\btile\s+(\d+)',block)}
                if mod=="amc":tiles.update({str(int(k)-20400):v for k,v in tiles.items() if int(k)>=50400})
                poses={}; shells={}; chars={}; models=[]
                for i,line in enumerate(lines):
                    f=line.split()
                    if not f:continue
                    if f[0]=='pose': poses[f[1],f[2]]=i+1
                    if f[0]=='shell':shells[f[1]]=f[2:]
                    if f[0]=='charshell':chars[f[1],f[2]]=f[3:]
                    if f[0] in ('hold','support'):models.append((f[1],f[2]))
                    if f[0]=='shieldmodel':models.append((f[1],'shield'))
                for tile,label in models:
                    for hand in ('0','1'):
                        shield=label=='shield'
                        knight=shield or label.split('_')[-1] in ('hammer','greatsword','axe','morningstar','bow','shadowblade')
                        shell=chars.get(('1',hand),shells[hand]) if knight and mod=='dt' else shells[hand]
                        idx=poses.get((hand,label),poses.get((hand,'fist')) if shield else None)
                        if not idx or tile not in tiles or shell[0] not in tiles:raise ValueError((key,label,tile,shell))
                        name=key+'/'+label+('/R' if hand=='1' else '/L')
                        self.rows[name]=(key,idx,tiles[tile],tiles[shell[0]],shell[1],shield)
    def get(self,key,name):
        z=self.zips[self.files[key][0]]
        return z if name in z.namelist() else self.zip
    @lru_cache(maxsize=12)
    def skin(self,key,model,skin):
        m=mesh(self.get(key,model),model)
        a=np.fromstring(self.get(key,skin).read(skin).split(b'\n',1)[1],sep=' ').reshape(-1,9)
        assert len(a)==len(m[0])
        return m[1],a
    @lru_cache(maxsize=8)
    def geometry(self,key,name):
        return mesh(self.get(key,name),name)
    def joints(self,name,edits):
        key,i,_,_,_,shield=self.rows[name]
        j=np.array([list(map(float,l.split())) for l in self.rigs[key][i:i+26]])
        return adjust(j,edits.get(name,{}),not shield)
    def scene(self,name,edits):
        key,i,model,hand,skin,shield=self.rows[name]
        j=self.joints(name,edits)
        tris,a=self.skin(key,hand,skin)
        weapon,faces=self.geometry(key,model)
        if shield:
            sign=1 if name.endswith('/R') else -1
            weapon=weapon@np.array([[0,-1,0],[sign,0,0],[0,0,sign]])
        rot=R.from_quat(j[:,3:]).as_matrix()
        if not shield:rot=W@rot
        def joint(k):
            ids=a[:,k].astype(int)
            return j[ids,:3]+np.einsum('ijk,ik->ij',rot[ids],(a[:,2:5] if k==0 else a[:,6:9])/64.)
        verts=joint(0)*a[:,1:2]+joint(5)*(1-a[:,1:2])
        return (weapon,faces),(verts,tris),j
    def export(self,out,edits,smooth=False):
        if out.resolve()==self.path.resolve() or out.exists():raise ValueError('Choose a new output file')
        changes={k:{} for k in self.zips}
        if smooth:
            for key,z in self.zips.items():
                for name in z.namelist():
                    if not name.startswith('vr_hand_') or not name.endswith('.skin'):continue
                    model=name[:-5]+'.md3'
                    if model not in z.namelist():continue
                    header,data=z.read(name).split(b'\n',1)
                    if not header.startswith(b'skin 1 '):continue
                    vertices,_=mesh(z,model)
                    a=np.fromstring(data,sep=' ').reshape(-1,9)
                    if len(vertices)!=len(a):raise ValueError(name)
                    buf=io.BytesIO()
                    buf.write(header+b'\n')
                    np.savetxt(buf,smooth_web(vertices,a),fmt='%d %.6f %.6f %.6f %.6f %d %.6f %.6f %.6f')
                    changes[key][name]=buf.getvalue()
        updated={}
        seen=set()
        for name,ops in edits.items():
            if not ops:continue
            key,i,_,_,_,shield=self.rows[name]
            lines=updated.setdefault(key,self.rigs[key].copy())
            text=[' '.join(f'{v:.7f}' for v in a) for a in self.joints(name,edits)]
            if shield and 'shield' not in lines[i-1]:
                lines+= [lines[i-1].replace(' fist ',' shield ')]+text
            else:
                if (key,i) in seen:raise ValueError('Conflicting edits to a shared pose')
                lines[i:i+26]=text
                seen.add((key,i))
        for key,lines in updated.items():
            mod,rig=self.files[key]
            changes[mod][rig]=('\n'.join(lines)+'\n').encode()
        def write(key,dest):
            z=self.zips[key]
            with zipfile.ZipFile(dest,'w') as target:
                for e in z.infolist():
                    data=changes[key].get(e.filename)
                    target.writestr(e,z.read(e) if data is None else data)
        for key,c in changes.items():
            if key!='base' and c:
                buf=io.BytesIO();write(key,buf)
                changes['base']['vrpack/addons/'+key+'.zip']=buf.getvalue()
        with out.open('xb') as stream:write('base',stream)
    def audit(self,edits):
        result={}
        for name in self.rows:
            (v,t),(h,_),j=self.scene(name,edits)
            assert np.isfinite(h).all() and len(t)>0
            tree=cKDTree(np.vstack([v,v[t].mean(1)]))
            dist=tree.query(h)[0]
            gaps={}
            for label,(a,b) in list(groups.items())[1:6]:
                indices=cKDTree(h).query_ball_point(j[a+1:b,:3],.014)
                gaps[label]=round(1000*min((dist[k].min() for k in indices if len(k)),default=1.),2)
            result[name]=gaps
        return result

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('pack',type=Path)
    ap.add_argument('--audit',type=Path)
    ap.add_argument('--edits',type=Path)
    ap.add_argument('--out',type=Path)
    ap.add_argument('--smooth-web',action='store_true',help='blend palm and thumb base on export')
    ap.add_argument('--select',default='hold_dt_hammer/R')
    ap.add_argument('--sheet',type=Path)
    a=ap.parse_args()
    pack=Pack(a.pack)
    file=a.edits or a.pack.with_suffix('.grips.json')
    edits=json.loads(file.read_text()) if file.exists() else {}
    if a.audit:
        result=pack.audit(edits)
        a.audit.write_text(json.dumps(result,indent=2)+'\n')
        print(len(result),'poses')
    if a.out:pack.export(a.out,edits,a.smooth_web)
    if not a.audit and not a.out:gui(pack,file,edits,a)

def gui(pack,file,edits,args):
    from PyQt6 import QtWidgets as Q, QtCore as C, QtGui as G
    from PyQt6.QtOpenGLWidgets import QOpenGLWidget
    from OpenGL.GL import (glEnable, glClearColor, glClear, glMatrixMode, glLoadIdentity, glOrtho,
        glRotatef, glTranslatef, glEnableClientState, glVertexPointerf, glColorPointerf, glDrawArrays,
        GL_COLOR_BUFFER_BIT, GL_DEPTH_BUFFER_BIT, GL_DEPTH_TEST, GL_PROJECTION, GL_MODELVIEW,
        GL_VERTEX_ARRAY, GL_COLOR_ARRAY, GL_TRIANGLES)
    from OpenGL.raw.GL.VERSION.GL_1_1 import glVertexPointer, glColorPointer
    from OpenGL.GL import GL_FLOAT
    import ctypes
    fmt=G.QSurfaceFormat()
    fmt.setVersion(2,1);fmt.setDepthBufferSize(24)
    G.QSurfaceFormat.setDefaultFormat(fmt)
    app=Q.QApplication(sys.argv[:1])
    class View(QOpenGLWidget):
        yaw=-25; pitch=20; span=.165; data=[]; focus=np.zeros(3)
        def paintGL(self):
            glClearColor(.054,.074,.11,1)
            glEnable(GL_DEPTH_TEST);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT)
            glMatrixMode(GL_PROJECTION);glLoadIdentity()
            h=self.span; w=h*self.width()/max(1,self.height())
            glOrtho(-w,w,-h,h,-8,8)
            glMatrixMode(GL_MODELVIEW);glLoadIdentity()
            glRotatef(self.pitch-90,1,0,0);glRotatef(self.yaw,0,0,1)
            glTranslatef(*(-self.focus))
            glEnableClientState(GL_VERTEX_ARRAY);glEnableClientState(GL_COLOR_ARRAY)
            for i,(v,c) in enumerate(self.data):
                if visible[i].isChecked():
                    glVertexPointer(3,GL_FLOAT,0,ctypes.c_void_p(v.ctypes.data))
                    glColorPointer(3,GL_FLOAT,0,ctypes.c_void_p(c.ctypes.data))
                    glDrawArrays(GL_TRIANGLES,0,len(v))
        def mousePressEvent(self,e):self.start=e.position()
        def mouseMoveEvent(self,e):
            d=e.position()-self.start;self.start=e.position()
            self.yaw+=d.x()*.5;self.pitch+=d.y()*.5;self.update()
        def wheelEvent(self,e):self.span=np.clip(self.span*1.14**(-e.angleDelta().y()/120),.024,2);self.update()
        def orbit(self,y,p):self.yaw=y;self.pitch=p;self.update()
        def render(self):
            name=select.currentText()
            if name not in pack.rows:return
            m,h,j=pack.scene(name,edits)
            self.focus=j[6:23:5,:3].mean(0)
            self.data=[]
            for (v,t),color in zip((m,h),[(.46,.72,.93),(.99,.66,.39)]):
                tri=v[t]
                normal=np.cross(tri[:,1]-tri[:,0],tri[:,2]-tri[:,0])
                normal/=np.maximum(1e-12,np.linalg.norm(normal,axis=1)[:,None])
                shade=.36+.62*np.abs(normal@np.array([.35,-.43,.83]))
                c=np.repeat(shade[:,None]*color,3,axis=0)
                self.data.append((np.ascontiguousarray(tri.reshape(-1,3),dtype='f'),np.ascontiguousarray(c,dtype='f')))
            self.update()
    win=Q.QWidget();win.setWindowTitle('EDuke VR  /  Grip inspector')
    layout=Q.QHBoxLayout(win);view=View();layout.addWidget(view,1)
    panel=Q.QVBoxLayout();layout.addLayout(panel)
    def label(s):panel.addWidget(Q.QLabel(s))
    def btn(s,fn,row=panel):
        b=Q.QPushButton(s);b.clicked.connect(fn);row.addWidget(b)
    label('MODEL  /  HAND')
    select=Q.QComboBox();select.setEditable(True);select.setInsertPolicy(Q.QComboBox.InsertPolicy.NoInsert)
    select.addItems(sorted(pack.rows));select.setCurrentText(next((k for k in pack.rows if args.select in k),select.itemText(0)))
    select.completer().setFilterMode(C.Qt.MatchFlag.MatchContains)
    panel.addWidget(select)
    label('Drag to orbit   ·   Scroll to zoom')
    views=[('Front',-90,0),('Back',90,0),('Left',0,0),('Right',180,0),('Top',0,90),('Bottom',0,-90)]
    for i,(name,y,p) in enumerate(views):
        if not i%2:row=Q.QHBoxLayout();panel.addLayout(row)
        btn(name,lambda _,y=y,p=p:view.orbit(y,p),row)
    visible=[]
    for title in ('Model','Hand'):
        b=Q.QCheckBox(title);b.setChecked(True);b.toggled.connect(lambda _:view.update());visible.append(b);panel.addWidget(b)
    label('ADJUST  /  model axes')
    part=Q.QComboBox();part.addItems(groups);panel.addWidget(part)
    fields=[]
    def load():
        v=edits.get(select.currentText(),{}).get(part.currentText(),[0]*6)
        for f,x in zip(fields,v):f.blockSignals(True);f.setValue(x);f.blockSignals(False)
        view.render()
    def change():
        name=select.currentText()
        if name not in pack.rows:return
        edits.setdefault(name,{})[part.currentText()]=[f.value() for f in fields]
        view.render()
    for axis in ('X','Y','Z','Roll','Pitch','Yaw'):
        f=Q.QDoubleSpinBox();f.setPrefix(axis+'   ');f.setRange(-180,180)
        f.setSingleStep(.5 if len(axis)==1 else 1)
        f.setSuffix(' mm' if len(axis)==1 else '°');fields.append(f);panel.addWidget(f)
        f.valueChanged.connect(change)
    select.currentIndexChanged.connect(load);part.currentIndexChanged.connect(load)
    def reset():edits.get(select.currentText(),{}).pop(part.currentText(),None);load()
    def save():
        tmp=file.with_suffix('.tmp');tmp.write_text(json.dumps(edits,indent=2)+'\n');tmp.replace(file)
        status.setText('Saved '+file.name)
    def export():
        dest,_=Q.QFileDialog.getSaveFileName(win,'Export new pack',str(file.with_suffix('.zip')),'ZIP (*.zip)')
        if dest:
            try:pack.export(Path(dest),edits);save();status.setText('Exported '+Path(dest).name)
            except Exception as e:Q.QMessageBox.warning(win,'Could not export',str(e))
    btn('Reset selection',reset);btn('Save adjustments',save);btn('Export new pack…',export)
    status=Q.QLabel('Original pack stays unchanged');panel.addWidget(status);panel.addStretch()
    win.resize(1110,740);win.show();load()
    if args.sheet:
        app.processEvents()
        img=G.QImage(1080,600,G.QImage.Format.Format_RGB32)
        paint=G.QPainter(img)
        for i,(name,y,p) in enumerate(views):
            view.orbit(y,p);app.processEvents()
            paint.drawImage(C.QRect(i%3*360,i//3*300,360,300),view.grabFramebuffer())
            paint.setPen(G.QColor('white'));paint.drawText(i%3*360+10,i//3*300+22,name)
        paint.end()
        if not img.save(str(args.sheet)):raise RuntimeError('could not save sheet')
        return
    app.exec()

if __name__=='__main__':main()
