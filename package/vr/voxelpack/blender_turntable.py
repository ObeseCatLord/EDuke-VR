"""Blender turntable of a built MD3 (held weapon, boot, hand shell): front, side, top, rear and 3/4, unlit so the
skin shows as it is, on one sheet. Scratch output (a model's look follows game art).

  __EGL_VENDOR_LIBRARY_FILENAMES=/usr/share/glvnd/egl_vendor.d/50_mesa.json LIBGL_ALWAYS_SOFTWARE=1 \\
  blender -b --gpu-backend opengl -P blender_turntable.py -- MODEL.md3 OUT.png [frame name] [more MODEL.md3 ...]
                                                              [views=name:x,y,z;name:x,y,z] [tiles=DIR]

views= replaces the standard seven with your own camera directions (the direction FROM the model TO the
camera, MD3 axes), e.g. the angle of a HUD frame: views=hud:-1,0.45,0.55. tiles=DIR also keeps every view as
DIR/<model>_<frame>_<view>.png with a transparent background (for modelsheet.py).

MD3 axes: +X muzzle, +Y the weapon's right (the files are stored that way), +Z up; 64 units per metre.
"""
import sys
from pathlib import Path
import bpy
import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
import md3np  # noqa: E402

VIEWS = [('3/4 front', (1.0, -1.25, 0.75)), ('side (left)', (0, -1, 0)), ('side (right)', (0, 1, 0)), ('top', (0, 0, 1)),
         ('front', (1, 0, 0)), ('rear', (-1, 0, 0)), ('3/4 rear (player)', (-1.0, 0.45, 0.55))]


def load(path, frame):
    m = md3np.read(path)
    s = m['surfaces'][0]
    names = [f['name'] for f in m['frames']]
    fi = names.index(frame) if frame in names else 0
    P = s['xyz'][fi] / 1.0
    mesh = bpy.data.meshes.new(Path(path).stem)
    mesh.from_pydata([tuple(p) for p in P], [], [tuple(int(i) for i in t[::-1]) for t in s['tris']])
    uv = mesh.uv_layers.new(name='uv')
    st = s['st']
    for poly in mesh.polygons:
        for li in poly.loop_indices:
            vi = mesh.loops[li].vertex_index
            uv.data[li].uv = (float(st[vi][0]), 1.0 - float(st[vi][1]))
    obj = bpy.data.objects.new(mesh.name, mesh)
    bpy.context.scene.collection.objects.link(obj)
    mat = bpy.data.materials.new(mesh.name)
    mat.use_nodes = True
    nt = mat.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    tex = nt.nodes.new('ShaderNodeTexImage')
    tex.image = bpy.data.images.load(str(Path(path).with_suffix('.png')))
    tex.interpolation = 'Closest'
    em = nt.nodes.new('ShaderNodeEmission')
    out = nt.nodes.new('ShaderNodeOutputMaterial')
    nt.links.new(tex.outputs['Color'], em.inputs['Color'])
    nt.links.new(em.outputs['Emission'], out.inputs['Surface'])
    mesh.materials.append(mat)
    return obj, P


def main():
    argv = sys.argv[sys.argv.index('--') + 1:]
    models = [a for a in argv if a.endswith('.md3')]
    out = next(a for a in argv if a.endswith('.png'))
    opts = dict(a.split('=', 1) for a in argv if '=' in a)
    frame = next((a for a in argv if not a.endswith(('.md3', '.png')) and '=' not in a), 'rest')
    views = VIEWS
    if opts.get('views'):
        views = [(v.split(':')[0], tuple(float(c) for c in v.split(':')[1].split(','))) for v in opts['views'].split(';')]
    keep = Path(opts['tiles']) if opts.get('tiles') else None
    if keep:
        keep.mkdir(parents=True, exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    try:
        scene.render.engine = 'BLENDER_WORKBENCH'
    except TypeError:
        pass
    sh = scene.display.shading
    sh.light = 'FLAT'
    sh.color_type = 'TEXTURE'
    scene.display.render_aa = 'OFF'
    scene.view_settings.view_transform = 'Standard'
    scene.render.film_transparent = True
    scene.render.image_settings.color_mode = 'RGBA'
    world = bpy.data.worlds.new('w')
    scene.world = world
    world.color = (0.045, 0.05, 0.07)
    cam_data = bpy.data.cameras.new('cam')
    cam_data.type = 'ORTHO'
    cam = bpy.data.objects.new('cam', cam_data)
    scene.collection.objects.link(cam)
    scene.camera = cam
    tiles = []
    for path in models:
        obj, P = load(path, frame)
        c = (P.min(0) + P.max(0)) / 2
        size = float(np.ptp(P, axis=0).max()) * 1.12
        for label, d in views:
            d = np.array(d, float)
            d /= np.linalg.norm(d)
            cam.location = tuple(c + d * size * 3)
            look = -d
            import mathutils
            cam.rotation_euler = mathutils.Vector(look).to_track_quat('-Z', 'Y').to_euler()
            cam_data.ortho_scale = size
            cam_data.clip_end = size * 10
            scene.render.resolution_x = scene.render.resolution_y = 420
            scene.render.filepath = f'{out}.{len(tiles):03d}.png'
            bpy.ops.render.render(write_still=True)
            tiles.append((scene.render.filepath, f'{Path(path).stem} [{frame}] {label}'))
        obj.hide_render = True
    # contact sheet with Blender's own image API (no Pillow in Blender's Python)
    n = len(views)
    rows = len(models)
    sheet = np.zeros((rows * 420, n * 420, 4), np.float32)
    for k, (f, _) in enumerate(tiles):
        im = bpy.data.images.load(f)
        a = np.array(im.pixels[:], np.float32).reshape(420, 420, 4)
        if keep:
            name = _.split(' [')[0] + '_' + frame + '_' + _.split('] ')[1].replace(' ', '_').replace('/', '').replace('(', '').replace(')', '')
            im.filepath_raw = str(keep / (name + '.png'))
            im.file_format = 'PNG'
            im.save()
        bgc = np.array([0.045, 0.05, 0.07, 1.0], np.float32)
        a = a[..., 3:4] * a + (1 - a[..., 3:4]) * bgc
        a[..., 3] = 1.0
        r, col = divmod(k, n)
        sheet[(rows - 1 - r) * 420:(rows - r) * 420, col * 420:(col + 1) * 420] = a
        Path(f).unlink()
    res = bpy.data.images.new('sheet', n * 420, rows * 420, alpha=True)
    res.pixels = sheet.reshape(-1).tolist()
    res.filepath_raw = out
    res.file_format = 'PNG'
    res.save()
    print('turntable', out, [t[1] for t in tiles][:n])
    print('views', [v[0] for v in views])


main()
