// SPDX-License-Identifier: GPL-2.0-only
// "Solid pickup" held weapons (fat sprites): a weapon without a VR model is held as its pickup sprite's side view,
// extruded into a solid slab. Made at run time from the game's own tile (nothing of any game is shipped): the
// tile's pixels become a voxel slab whose depth grows from the outline inwards (rounded edges, thickest in the
// middle), with the sprite on both faces and a darker copy on the sides; a muzzle flash that opens on the shot
// frame. The model is written once to the user's cache (MD3 + TGA, keyed by the pixels) and loaded like a DEF model.
#ifdef USE_OPENXR
#include "duke3d.h"
#include "vrfat.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>
#include <sys/stat.h>
#include <cerrno>

namespace
{
constexpr int FatVersion=5;
constexpr float ModelUnits=64.f;   // model units per metre

struct Image
{
    int w=0, h=0;
    bool turned=false;             // stood on end (a melee weapon): turned to lie along the bore
    std::vector<int16_t> index;    // palette index, -1 transparent (row-major, y down)
    int at(int x,int y) const { return x<0 || y<0 || x>=w || y>=h ? -1 : index[y*w+x]; }
};

static bool readTile(int tile, Image &img)
{
    if ((unsigned)tile>=MAXTILES || tilesiz[tile].x<=0 || tilesiz[tile].y<=0 || !tileLoad(tile) || !waloff[tile]) return false;
    int const w=tilesiz[tile].x, h=tilesiz[tile].y;
    auto const pixels=(uint8_t const *)waloff[tile];
    // Large pictures are reduced (nearest) to at most 128 pixels across: plenty for a held object.
    int const step=std::max(1,(std::max(w,h)+127)/128);
    img.w=(w+step-1)/step; img.h=(h+step-1)/step;
    img.index.assign(img.w*img.h,-1);
    for (int y=0;y<img.h;++y)
        for (int x=0;x<img.w;++x)
        {
            uint8_t const c=pixels[(x*step)*h+y*step];   // tiles are stored in columns
            img.index[y*img.w+x]=c==255 ? -1 : c;
        }
    // Crop to the opaque pixels.
    int x0=img.w, x1=-1, y0=img.h, y1=-1;
    for (int y=0;y<img.h;++y)
        for (int x=0;x<img.w;++x)
            if (img.index[y*img.w+x]>=0) { x0=std::min(x0,x); x1=std::max(x1,x); y0=std::min(y0,y); y1=std::max(y1,y); }
    if (x1<0 || x1-x0<2 || y1-y0<1) return false;
    Image crop; crop.w=x1-x0+1; crop.h=y1-y0+1; crop.index.resize(crop.w*crop.h);
    for (int y=0;y<crop.h;++y) for (int x=0;x<crop.w;++x) crop.index[y*crop.w+x]=img.index[(y+y0)*img.w+x+x0];
    img=std::move(crop);
    // A picture standing on end (a sword, a staff): its long axis is the bore, so it is turned to lie along it
    // (its top towards the muzzle's side).
    if (img.h>img.w*6/5)
    {
        Image turned; turned.w=img.h; turned.h=img.w; turned.index.resize(turned.w*turned.h);
        for (int y=0;y<img.h;++y) for (int x=0;x<img.w;++x) turned.index[x*turned.w+(img.h-1-y)]=img.index[y*img.w+x];
        img=std::move(turned);
        img.turned=true;
    }
    return true;
}

struct Vertex { float x,y,z,u,v,nx,ny,nz; };
struct Mesh
{
    std::vector<Vertex> verts;
    std::vector<int> tris;
    std::vector<int> flash;   // vertices of the muzzle flash (collapsed to the muzzle at rest)
    void quad(Vertex a, Vertex b, Vertex c, Vertex d)   // counter-clockwise seen from outside
    {
        int const base=int(verts.size());
        verts.push_back(a); verts.push_back(b); verts.push_back(c); verts.push_back(d);
        int const t[6]={base,base+1,base+2,base,base+2,base+3};
        tris.insert(tris.end(),t,t+6);
    }
};

static uint16_t encodeNormal(float x, float y, float z)
{
    float const l=std::sqrt(x*x+y*y+z*z);
    if (l>0.f) { x/=l; y/=l; z/=l; }
    int const lat=int(std::lround(std::atan2(y,x)*255.f/(2.f*float(M_PI))))&255;
    int const lng=int(std::lround(std::acos(std::max(-1.f,std::min(1.f,z)))*255.f/(2.f*float(M_PI))))&255;
    return uint16_t((lat<<8)|lng);
}

template<typename T> static void put(std::vector<uint8_t> &out, T const &v)
{
    auto const p=reinterpret_cast<uint8_t const *>(&v);
    out.insert(out.end(),p,p+sizeof(T));
}
static void putName(std::vector<uint8_t> &out, char const *name, size_t size)
{
    std::vector<char> b(size,0);
    std::strncpy(b.data(),name,size-1);
    out.insert(out.end(),b.begin(),b.end());
}

struct Tag { char const *name; float p[3]; };

// MD3 (IDP3 v15), one surface; frame 0 "rest" (flash collapsed), frame 1 "fire_01" (flash open).
static bool writeMd3(std::string const &path, Mesh const &mesh, std::vector<Tag> const &tags, float const muzzle[3])
{
    int const nf=2, nv=int(mesh.verts.size()), nt=int(mesh.tris.size()/3), ntag=int(tags.size());
    if (nv<=0 || nv>65535) return false;
    std::vector<bool> isFlash(nv,false);
    for (int i:mesh.flash) isFlash[i]=true;
    std::vector<uint8_t> out;
    int const ofsFrames=108, ofsTags=ofsFrames+56*nf, ofsSurf=ofsTags+112*nf*ntag;
    int const otri=108, osh=otri+nt*12, ost=osh+68, oxyz=ost+nv*8, send=oxyz+nf*nv*8;
    int const end=ofsSurf+send;
    out.insert(out.end(),{'I','D','P','3'}); put(out,int32_t(15)); putName(out,"vrfat",64);
    int32_t const header[9]={0,nf,ntag,1,0,ofsFrames,ofsTags,ofsSurf,end};
    for (auto v:header) put(out,v);
    for (int f=0;f<nf;++f)
    {
        float lo[3]={1e9f,1e9f,1e9f}, hi[3]={-1e9f,-1e9f,-1e9f};
        for (auto const &v:mesh.verts) { float const q[3]={v.x,v.y,v.z}; for (int k=0;k<3;++k) { lo[k]=std::min(lo[k],q[k]); hi[k]=std::max(hi[k],q[k]); } }
        float c[3], r=0.f;
        for (int k=0;k<3;++k) c[k]=(lo[k]+hi[k])*.5f;
        for (auto const &v:mesh.verts) r=std::max(r,std::sqrt((v.x-c[0])*(v.x-c[0])+(v.y-c[1])*(v.y-c[1])+(v.z-c[2])*(v.z-c[2])));
        for (float x:lo) put(out,x);
        for (float x:hi) put(out,x);
        for (float x:c) put(out,x);
        put(out,r);
        putName(out,f ? "fire_01" : "rest",16);
    }
    for (int f=0;f<nf;++f)
        for (auto const &t:tags)
        {
            putName(out,t.name,64);
            for (float x:t.p) put(out,x);
            float const axis[9]={1,0,0,0,1,0,0,0,1};
            for (float x:axis) put(out,x);
        }
    out.insert(out.end(),{'I','D','P','3'}); putName(out,"vrfat",64);
    int32_t const surf[10]={0,nf,1,nv,nt,otri,osh,ost,oxyz,send};
    for (auto v:surf) put(out,v);
    for (int i:mesh.tris) put(out,int32_t(i));
    putName(out,"vrfat",64); put(out,int32_t(0));
    for (auto const &v:mesh.verts) { put(out,v.u); put(out,v.v); }
    for (int f=0;f<nf;++f)
        for (int i=0;i<nv;++i)
        {
            auto const &v=mesh.verts[i];
            float const q[3]={f==0 && isFlash[i] ? muzzle[0] : v.x,f==0 && isFlash[i] ? muzzle[1] : v.y,f==0 && isFlash[i] ? muzzle[2] : v.z};
            for (float x:q) put(out,int16_t(std::lround(std::max(-32767.f,std::min(32767.f,x*64.f)))));
            put(out,encodeNormal(v.nx,v.ny,v.nz));
        }
    if (int(out.size())!=end) return false;
    FILE *file=std::fopen((path+".part").c_str(),"wb");
    if (!file) return false;
    bool const good=std::fwrite(out.data(),1,out.size(),file)==out.size();
    std::fclose(file);
    return good && std::rename((path+".part").c_str(),path.c_str())==0;
}

// Uncompressed 24-bit TGA, top row first.
static bool writeTga(std::string const &path, int w, int h, std::vector<uint8_t> const &rgb)
{
    FILE *file=std::fopen((path+".part").c_str(),"wb");
    if (!file) return false;
    uint8_t header[18]={};
    header[2]=2; header[12]=uint8_t(w); header[13]=uint8_t(w>>8); header[14]=uint8_t(h); header[15]=uint8_t(h>>8);
    header[16]=24; header[17]=0x20;
    bool good=std::fwrite(header,1,18,file)==18;
    for (int i=0;good && i<w*h;++i) { uint8_t const bgr[3]={rgb[i*3+2],rgb[i*3+1],rgb[i*3]}; good=std::fwrite(bgr,1,3,file)==3; }
    std::fclose(file);
    return good && std::rename((path+".part").c_str(),path.c_str())==0;
}

static std::string cacheDir()
{
    char const *base=getenv("XDG_CACHE_HOME");
    std::string dir;
    if (base && *base) { Bmkdir(base,S_IRWXU); dir=std::string(base)+"/eduke32-vr"; }
    else if ((base=getenv("HOME")) && *base) dir=std::string(base)+"/.cache/eduke32-vr";
    else if ((base=getenv("LOCALAPPDATA")) && *base) dir=std::string(base)+"/eduke32-vr";
    else return "";
    std::string const fat=dir+"/fat";
    Bmkdir(dir.c_str(),S_IRWXU);
    Bmkdir(fat.c_str(),S_IRWXU);
    return fat;
}

struct Built { int modelid=-1; bool tried=false; };
static std::unordered_map<uint64_t,Built> builtModels;
} // namespace

int G_XRFatModel(int tile, float const palm[3], XRFatInfo *info)
{
    Image img;
    if (!readTile(tile,img)) return -1;
    // Key: the pixels, the palette's colours of them and the hold's palm (the geometry depends on all three).
    uint64_t key=1469598103934665603ull;
    auto mix=[&](uint64_t v) { key=(key^v)*1099511628211ull; };
    mix(FatVersion); mix(img.w); mix(img.h);
    for (int c:img.index) { mix(uint64_t(c+1)); if (c>=0) mix(curpalette[c].r|curpalette[c].g<<8|curpalette[c].b<<16); }
    for (int k=0;k<3;++k) mix(uint64_t(int64_t(std::lround(palm[k]*1000.f))));
    mix(uint64_t(std::lround(G_XRFatWidth()*100.f)));
    auto &built=builtModels[key];
    if (built.tried) { if (info) *info=XRFatInfo{}; return built.modelid; }
    built.tried=true;

    int const w=img.w, h=img.h;
    // The muzzle's end: the grip hangs below the rear, so the end whose lowest pixel is higher is the muzzle.
    auto lowest=[&](int xa,int xb) { int low=-1; for (int x=xa;x<xb;++x) for (int y=0;y<h;++y) if (img.at(x,y)>=0) low=std::max(low,y); return low; };
    int const third=std::max(1,w/3);
    // The muzzle's end is the slimmer one (a barrel against a stock or a grip): the opaque rows per column over the
    // outer tenth of each end; when they are alike, the end that reaches lower holds the grip.
    auto thickness=[&](int xa,int xb) { int n=0; for (int x=xa;x<xb;++x) for (int y=0;y<h;++y) n+=img.at(x,y)>=0; return float(n)/float(std::max(1,xb-xa)); };
    // (A melee weapon: its head is the heavier third.)
    int const tenth=img.turned ? third : std::max(1,w/10);
    float const leftEnd=thickness(0,tenth), rightEnd=thickness(w-tenth,w);
    bool muzzleRight=leftEnd>rightEnd*1.25f ? true : rightEnd>leftEnd*1.25f ? false : lowest(0,third)>lowest(w-third,w);
    // A melee weapon stood on end (sword, axe, hammer): held by its slim end, the head forward.
    if (img.turned && (leftEnd>rightEnd*1.25f || rightEnd>leftEnd*1.25f)) muzzleRight=!muzzleRight;
    auto modelX=[&](int x) { return muzzleRight ? float(x) : float(w-1-x); };   // sprite columns along the bore, muzzle +X

    // Distance (in pixels) of each opaque pixel to the outline, for the rounded depth.
    std::vector<int> dist(w*h,0);
    for (int y=0;y<h;++y) for (int x=0;x<w;++x) if (img.at(x,y)>=0) dist[y*w+x]=1000;
    for (int pass=0;pass<2;++pass)
        for (int i=0;i<w*h;++i)
        {
            int const x=pass ? w-1-i%w : i%w, y=pass ? h-1-i/w : i/w;
            int &d=dist[y*w+x];
            if (!d) continue;
            int const dx=pass ? 1 : -1;
            int const n1=x+dx<0 || x+dx>=w ? 0 : dist[y*w+x+dx], n2=y+dx<0 || y+dx>=h ? 0 : dist[(y+dx)*w+x];
            d=std::min(d,std::min(n1,n2)+1);
        }
    // Size: about 0.18 m for a stubby pistol picture up to 1 m for a long launcher, from the picture's aspect.
    float const aspect=float(w)/float(h);
    float const length=std::max(.18f,std::min(1.f,.25f+(aspect-1.5f)*.15f));
    float const s=length/float(w);                         // metres per pixel
    // Half thickness in the middle, times the player's width setting (vr_fatwidth, VR Setup "Solid pickup width").
    float const half=std::max(.004f,std::min(.035f,.12f*float(h)*s)*std::max(.25f,std::min(3.f,G_XRFatWidth())));
    auto halfDepth=[&](int x,int y) {
        int const d=dist[y*w+x];
        static float const ramp[5]={0.f,.55f,.78f,.92f,1.f};
        return half*ramp[std::min(d,4)];
    };
    // The grip: the rear 55 % of the picture, its lower 45 %: the centroid of those pixels.
    float gx=0.f, gy=0.f; int count=0;
    if (img.turned)   // a handle: the rear quarter's middle
        for (int y=0;y<h;++y) for (int x=0;x<w;++x) if (img.at(x,y)>=0 && modelX(x)>=.06f*w && modelX(x)<.25f*w) { gx+=modelX(x); gy+=float(y); ++count; }
    if (!count)
    for (int y=int(h*.55f);y<h;++y)
        for (int x=0;x<w;++x)
            if (img.at(x,y)>=0 && modelX(x)<.55f*w) { gx+=modelX(x); gy+=float(y); ++count; }
    if (!count) for (int y=0;y<h;++y) for (int x=0;x<w;++x) if (img.at(x,y)>=0 && modelX(x)<.5f*w) { gx+=modelX(x); gy+=float(y); ++count; }
    if (!count) return -1;
    gx/=float(count); gy/=float(count);
    int const gridX=std::max(0,std::min(w-1,int(std::lround(muzzleRight ? gx : w-1-gx)))), gridY=std::max(0,std::min(h-1,int(std::lround(gy))));
    float const gripHalf=img.at(gridX,gridY)>=0 ? halfDepth(gridX,gridY) : half*.78f;
    // Model space (metres): the grip's right face on the hold's palm tag (the palm joint 24 mm off the grip's face).
    float const tag[3]={palm[0],palm[1]-.024f,palm[2]};
    float const centreY=tag[1]-gripHalf;
    auto X=[&](float mx) { return (mx-gx)*s+tag[0]; };
    auto Z=[&](float iy) { return -(iy-gy)*s+tag[2]; };

    // Texture: the picture, a darker copy for the sides, a flash colour.
    int texW=1; while (texW<w) texW<<=1;
    int texH=1; while (texH<2*h+2) texH<<=1;
    std::vector<uint8_t> rgb(texW*texH*3,0);
    for (int y=0;y<h;++y)
        for (int x=0;x<w;++x)
        {
            int c=img.at(x,y);
            if (c<0) { int best=1000; for (int dy=-1;dy<=1;++dy) for (int dx=-1;dx<=1;++dx) if (img.at(x+dx,y+dy)>=0 && std::abs(dx)+std::abs(dy)<best) { best=std::abs(dx)+std::abs(dy); c=img.at(x+dx,y+dy); } }
            if (c<0) continue;
            uint8_t const col[3]={curpalette[c].r,curpalette[c].g,curpalette[c].b};
            for (int k=0;k<3;++k) { rgb[(y*texW+x)*3+k]=col[k]; rgb[((h+y)*texW+x)*3+k]=uint8_t(col[k]*.68f); }
        }
    for (int x=0;x<std::min(texW,4);++x) for (int y=2*h;y<std::min(texH,2*h+2);++y) { rgb[(y*texW+x)*3]=255; rgb[(y*texW+x)*3+1]=226; rgb[(y*texW+x)*3+2]=120; }
    auto U=[&](float x) { return x/float(texW); };
    auto V=[&](float y) { return y/float(texH); };

    Mesh mesh;
    // Front (+Y, right) and back (-Y) faces: runs of equal depth along each row, the picture on them.
    for (int y=0;y<h;++y)
        for (int x=0;x<w;)
        {
            if (img.at(x,y)<0) { ++x; continue; }
            float const d=halfDepth(x,y);
            int e=x+1;
            while (e<w && img.at(e,y)>=0 && halfDepth(e,y)==d) ++e;
            // columns x..e-1 in picture space: model X of the left and right picture edges
            float const xa=X(modelX(x)+(muzzleRight ? -.5f : .5f)), xb=X(modelX(e-1)+(muzzleRight ? .5f : -.5f));
            float const zt=Z(y-.5f), zb=Z(y+.5f);
            float const ua=U(float(x)), ub=U(float(e)), vt=V(float(y)), vb=V(float(y+1));
            float const yr=centreY+d, yl=centreY-d;
            // picture left edge (xa, ua) .. right edge (xb, ub)
            Vertex const r0{xa,yr,zb,ua,vb,0,1,0}, r1{xb,yr,zb,ub,vb,0,1,0}, r2{xb,yr,zt,ub,vt,0,1,0}, r3{xa,yr,zt,ua,vt,0,1,0};
            Vertex const l0{xa,yl,zb,ua,vb,0,-1,0}, l1{xb,yl,zb,ub,vb,0,-1,0}, l2{xb,yl,zt,ub,vt,0,-1,0}, l3{xa,yl,zt,ua,vt,0,-1,0};
            bool const mirrored=!muzzleRight;   // picture x runs against model X: flip the winding
            if (!mirrored) { mesh.quad(r3,r2,r1,r0); mesh.quad(l0,l1,l2,l3); }
            else { mesh.quad(r0,r1,r2,r3); mesh.quad(l3,l2,l1,l0); }
            x=e;
        }
    // Sides: where a pixel stands deeper than its neighbour (or the outside), the step between them, the dark copy.
    for (int y=0;y<h;++y)
        for (int x=0;x<w;++x)
        {
            if (img.at(x,y)<0) continue;
            float const d=halfDepth(x,y);
            float const u=U(x+.5f), v=V(h+y+.5f);
            static int const nb[4][2]={{-1,0},{1,0},{0,-1},{0,1}};
            for (auto const &n:nb)
            {
                int const ox=x+n[0], oy=y+n[1];
                float const od=img.at(ox,oy)>=0 ? halfDepth(ox,oy) : -d;   // the outside: the whole side
                if (od>=d) continue;
                // the edge between the two pixels, in model space
                float ex0, ex1, ez0, ez1;
                if (n[0])
                {
                    float const edgeX=X(modelX(x)+(muzzleRight ? .5f : -.5f)*float(n[0]));
                    ex0=ex1=edgeX; ez0=Z(y-.5f); ez1=Z(y+.5f);
                }
                else
                {
                    float const ez=Z(y+.5f*float(n[1]));
                    ez0=ez1=ez; ex0=X(modelX(x)-.5f); ex1=X(modelX(x)+.5f);
                }
                float const nx=n[0] ? (muzzleRight ? float(n[0]) : -float(n[0])) : 0.f, nz=n[1] ? -float(n[1]) : 0.f;
                auto band=[&](float ya, float yb) {
                    Vertex a{ex0,ya,ez0,u,v,nx,0,nz}, b{ex1,ya,ez1,u,v,nx,0,nz}, c{ex1,yb,ez1,u,v,nx,0,nz}, e{ex0,yb,ez0,u,v,nx,0,nz};
                    // outward winding: test against the normal
                    float const ux=b.x-a.x, uy=b.y-a.y, uz=b.z-a.z, vx=e.x-a.x, vy=e.y-a.y, vz=e.z-a.z;
                    float const cx=uy*vz-uz*vy, cy=uz*vx-ux*vz, cz=ux*vy-uy*vx;
                    if (cx*nx+cy*0.f+cz*nz>=0.f) mesh.quad(a,b,c,e); else mesh.quad(e,c,b,a);
                    (void)cy;
                };
                if (od<0.f && od==-d) band(centreY-d,centreY+d);
                else { band(centreY+od,centreY+d); band(centreY-d,centreY-od); }
            }
        }
    // The muzzle: the front columns' middle; the flash: two crossed quads ahead of it.
    float mz=0.f; int mc=0; float front=-1e9f;
    for (int y=0;y<h;++y) for (int x=0;x<w;++x) if (img.at(x,y)>=0) front=std::max(front,modelX(x));
    for (int y=0;y<h;++y) for (int x=0;x<w;++x) if (img.at(x,y)>=0 && modelX(x)>=front-1.f) { mz+=float(y); ++mc; }
    mz=mc ? mz/float(mc) : gy;
    float const muzzle[3]={X(front+.5f),centreY,Z(mz)};
    float const fs=std::max(.03f,half*2.f);
    float const fu=U(1.f), fv=V(2.f*h+1.f);
    auto flashQuad=[&](Vertex a, Vertex b, Vertex c, Vertex d) {
        int const base=int(mesh.verts.size());
        mesh.quad(a,b,c,d); mesh.quad(d,c,b,a);
        for (int i=0;i<8;++i) mesh.flash.push_back(base+i);
    };
    float const mx=muzzle[0], my=muzzle[1], mz3=muzzle[2];
    flashQuad({mx,my,mz3-fs,fu,fv,0,1,0},{mx+fs*2.f,my,mz3-fs,fu,fv,0,1,0},{mx+fs*2.f,my,mz3+fs,fu,fv,0,1,0},{mx,my,mz3+fs,fu,fv,0,1,0});
    flashQuad({mx,my-fs,mz3,fu,fv,0,0,1},{mx+fs*2.f,my-fs,mz3,fu,fv,0,0,1},{mx+fs*2.f,my+fs,mz3,fu,fv,0,0,1},{mx,my+fs,mz3,fu,fv,0,0,1});
    if (mesh.verts.size()>65535) { LOG_F(WARNING,"Solid pickup: tile %d is too detailed (%zu vertices).",tile,mesh.verts.size()); return -1; }
    for (auto &v:mesh.verts) { v.x*=ModelUnits; v.y*=ModelUnits; v.z*=ModelUnits; }
    float const muzzleUnits[3]={muzzle[0]*ModelUnits,muzzle[1]*ModelUnits,muzzle[2]*ModelUnits};
    std::vector<Tag> const tags={
        {"tag_muzzle",{muzzleUnits[0],muzzleUnits[1],muzzleUnits[2]}},
        {"tag_grip",{tag[0]*ModelUnits,(centreY+gripHalf)*ModelUnits,tag[2]*ModelUnits}},
        {"tag_palm_right",{tag[0]*ModelUnits,(centreY+gripHalf)*ModelUnits,tag[2]*ModelUnits}},
        {"tag_palm_left",{tag[0]*ModelUnits,(centreY-gripHalf)*ModelUnits,tag[2]*ModelUnits}}};

    std::string const dir=cacheDir();
    if (dir.empty()) return -1;
    char name[64];
    Bsnprintf(name,sizeof(name),"/fat-%016llx",(unsigned long long)key);
    std::string const md3=dir+name+".md3", tga=dir+name+".tga";
    struct Bstat st;
    if (Bstat(md3.c_str(),&st)!=0 && !writeMd3(md3,mesh,tags,muzzleUnits))
    { LOG_F(WARNING,"Solid pickup: cannot write %s (%s).",md3.c_str(),strerror(errno)); return -1; }
    if (Bstat(tga.c_str(),&st)!=0 && !writeTga(tga,texW,texH,rgb))
    { LOG_F(WARNING,"Solid pickup: cannot write %s (%s).",tga.c_str(),strerror(errno)); return -1; }
    // Loaded through the search path (the cache folder is added to it once), as DEF models are.
    static std::string searched;
    if (searched!=dir) { addsearchpath(dir.c_str()); searched=dir; }
    std::string const md3Name=std::string(name+1)+".md3", tgaName=std::string(name+1)+".tga";
    int const modelid=md_loadmodel(md3Name.c_str());
    if (modelid<0) { LOG_F(WARNING,"Solid pickup: cannot load %s.",md3.c_str()); return -1; }
    md_setmisc(modelid,1.f,0,0.f,0.f,0);
    md_defineskin(modelid,tgaName.c_str(),0,0,0,0.f,1.f,1.f,0);
    built.modelid=modelid;
    LOG_F(INFO,"Solid pickup: tile %d -> %dx%d picture, %.2f m long, %.1f cm thick, muzzle %s, %zu vertices (%s).",tile,w,h,length,
          half*200.f,muzzleRight ? "right" : "left",mesh.verts.size(),md3.c_str());
    if (info) { info->length=length; info->thickness=half*2.f; info->vertices=int(mesh.verts.size()); }
    return modelid;
}
#endif
