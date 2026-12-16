"""Build the mounted view locally from the player's Aftershock voxel."""
import numpy as np
from scipy.ndimage import distance_transform_edt
from kvx import read_kvx
from voxmesh import mesh_parts, save_png, signed_volume
from md3io import write_md3


def build_ride(src, folder):
    data = read_kvx(src)
    solid, grid = data['solid'], data['grid']
    # Centre the stem at the origin. The KVX faces +Y and measures Z down.
    x, y, z = np.ogrid[tuple(slice(n) for n in solid.shape)]
    side = abs(x - 124.5)
    stem = (y >= 128) & (y <= 150) & (z <= 18) & (side < 26)
    rgb = data['palette'][grid]
    # Colour newly exposed faces with the closest stored surface texel.
    hidden = solid & (grid < 0)
    if hidden.any():
        nearest = distance_transform_edt(grid < 0, return_distances=False, return_indices=True)
        rgb[hidden] = rgb[tuple(nearest[:, hidden])]
    chassis = solid & ~stem
    # Keep the screen on the chassis. Add a swivelling yoke, swept grips
    # and collars, leaving enough clearance for the hands at full lock.
    bars = solid & stem & (side < 16)
    post = (side < 4) & (abs(y-137) <= 3) & (z >= 6) & (z <= 23)
    axle = (side <= 34) & ((y-137)**2 + (z-6)**2 <= 3.5)
    cuffs = ((abs(side-20)<1) | (abs(side-34)<1)) & ((y-137)**2 + (z-6)**2 <= 8)
    bars |= post | axle | cuffs
    paint = rgb.copy()
    paint[post | axle] = [54, 59, 65]
    paint[axle & (side>20)] = [28, 29, 32]
    paint[axle & (side>20) & (x%3==0)] = [48, 49, 51]
    paint[cuffs] = [171, 43, 28]
    folder.mkdir(parents=True, exist_ok=True)
    build_dash(folder)
    transform = np.array([[0,1,0,-137.5],[-1,0,0,125],[0,0,-1,6.5]]) * .64
    for name, mask, colours in [('chassis',chassis,rgb), ('bars',bars,paint)]:
        mesh = mesh_parts([dict(solid=mask, rgb=colours, A=transform)])
        if signed_volume(mesh["pos"], mesh["tris"]) <= 0:
            raise ValueError("Invalid mounted mesh winding on " + name)
        # Reindex chunks independently for the renderer's 16-bit vertex indices.
        surfaces = []
        for i in range(0, len(mesh['tris']), 20000):
            tri = mesh['tris'][i:i+20000]
            ids, indices = np.unique(tri, return_inverse=True)
            surfaces.append(dict(name=name+str(i), shader=name, tris=indices.reshape(-1,3),
                                 st=mesh['st'][ids], pos=[mesh['pos'][ids]], nrm=[mesh['nrm'][ids]]))
        write_md3(folder / (name+'.md3'), name, ['rest'], surfaces, [])
        save_png(mesh['tex'], folder / (name+'.png'))


def build_dash(folder):
    """One opaque instrument mesh. The renderer selects lit quads once per XR frame."""
    from PIL import Image, ImageDraw, ImageFont
    atlas = Image.new('RGB', (1024, 512), '#08141c')
    draw = ImageDraw.Draw(atlas)
    cyan, gold, red = '#67f9ff', '#ffc24c', '#ff7271'
    draw.rounded_rectangle((2, 2, 1021, 317), 42, fill='#121c29', outline='#4d6471', width=9)
    draw.rounded_rectangle((15, 15, 1008, 304), 30, fill='#06121b', outline='#199baf', width=4)
    for x in (297, 727):
        draw.line((x, 72, x, 225), '#275365', width=4)
    def caption(x, y, label, colour, size):
        try:
            font = ImageFont.load_default(size=size)
        except TypeError:  # Pillow before 10.1 only ships a fixed-size bitmap font.
            mask = Image.new('L', (6 * len(label), 11))
            ImageDraw.Draw(mask).text((0, 0), label, fill=255, font=ImageFont.load_default())
            width = round(mask.width * size / mask.height)
            mask = mask.resize((width, size), Image.NEAREST)
            atlas.paste(colour, (x-width//2, y-size//2, x-width//2+width, y-size//2+size), mask)
            return
        draw.text((x, y), label, fill=colour, font=font, anchor='mm')

    for x, label, colour in [(156, 'HP', red), (512, 'SPEED', cyan), (868, 'AMMO', gold)]:
        caption(x, 62, label, colour, 34)
    caption(127, 264, 'BOOST', gold, 30)
    # Seven-segment shapes stay legible with nearest filtering.
    for row, colour in enumerate((cyan, red, gold)):
        y = 325+row*61
        for number, mask in enumerate((63,6,91,79,102,109,125,7,127,111)):
            x = number*48
            for bit, rect in enumerate(((7,1,33,6),(34,6,39,26),(34,31,39,51),
                                        (7,51,33,56),(1,31,6,51),(1,6,6,26),(7,26,33,31))):
                if mask & (1 << bit):
                    a,b,c,d = rect
                    draw.rectangle((x+a,y+b,x+c,y+d), fill=colour)
        draw.rectangle((515,y,540,y+25),fill=colour)
    atlas.save(folder/'dash.png')
    vertices, uv, faces = [], [], []
    def quad(x,y,w,h,u,v,tw,th,layer=True):
        i=len(vertices)
        for a,b in [(0,1),(1,1),(1,0),(0,0)]:
            right=(x+a*w-512)*.00034
            up=(160-y-b*h)*.00034
            vertices.append(((.135+.48*up-.002*layer)*64,-right*64,(.093+.877*up+.001*layer)*64))
            uv.append(((u+a*tw)/1024,(v+b*th)/512))
        faces.extend([(i,i+1,i+2),(i,i+2,i+3)])
    quad(0,0,1024,320,0,0,1023,319,False)
    for row,(centre,w,h) in enumerate(((512,96,134),(156,64,92),(868,64,92))):
        for slot in range(3):
            for digit in range(10):
                quad(centre+(slot-1)*(w+6)-w/2,154-h/2,w,h,digit*48,325+row*61,41,58)
    for k in range(26):
        quad(382+k*23,250,18,28,518,325+(2 if k>=22 else 0)*61,16,16)
    for k in range(3):
        quad(207+k*51,250,44,28,518,447,16,16)
    assert len(vertices)==480
    surface=dict(name='dash',shader='dash',tris=np.array(faces),st=np.array(uv),
                 pos=[np.array(vertices)],nrm=[np.tile([-.877,0,.48],(len(vertices),1))])
    write_md3(folder/'dash.md3','dash',['rest'],[surface],[])
