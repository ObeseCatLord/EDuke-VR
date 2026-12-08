"""Hand-modelling kit for original voxel weapons in the Voxel Duke style (pure numpy/scipy).

A recipe (recipes/<set>_<weapon>.py) builds a Model from
  * original parts: small source files authored by hand: parts/*.vox (MagicaVoxel files with the kit palette,
    see vox.py) or parts/*.json (the text format below);
  * procedural parts: boxes, cylinders, lathes, cones, ellipsoids, coils written in the recipe;
  * Voxel Duke parts: boxes cut from the player's own voxel_duke3d.zip at build time (Model.vd), turned,
    stretched and optionally recoloured to a material ramp. They keep their own (baked) colours.
The model is then shaded like Voxel Duke's sprites-turned-voxels: every material is a dark-to-light ramp of
Duke Nukem 3D palette indices; a surface voxel takes the ramp step of its lighting (top light, underside
dark), convex edges catch a highlight, creases and the lower outline go a step darker.

Coordinates are the KVX convention used by the whole builder: x grows from the MUZZLE (x small) to the rear,
y grows to the weapon's LEFT, z grows DOWN (z small = top). Units are voxels; any integers (negative too).
All ranges are inclusive (lo, hi) pairs.

Part file format ("voxpart 1", JSON):
  {"format": "voxpart 1", "about": "what it is",
   "legend": {"a": "steel", "b": ["steel", 5], "r": "red"},      char -> material, or [material, fixed ramp step]
   "layers": [{"plane": "xz",            side view (default): rows top to bottom, muzzle at the LEFT
               "at": [x, z],             where the rows' top-left cell goes (default [0, 0])
               "span": [-2, 2],          extent along the third axis (y for xz, z for xy, x for yz)
               "section": "flat",        flat  : every cell extruded over the whole span
                                         round : each vertical run of cells gets an elliptical section across the span
                                         lathe : each vertical run is a body of revolution about the model's
                                                 long (x) axis, centred on the span's middle (xz plane only)
                                         lathe_z: each horizontal run is revolved about the vertical axis
               "rows": ["..aaa..", ".abbba."]}, ...]}
  plane "xy" = top view (rows = y from the left side... first row is the weapon's LEFT, muzzle at the left),
  plane "yz" = front view seen from the muzzle (rows top to bottom, first column = the weapon's LEFT).
  '.' and ' ' are empty. Later layers overwrite earlier ones; a layer with "carve": true removes voxels.
"""
import json
from pathlib import Path
import numpy as np

HERE = Path(__file__).resolve().parent
PARTS = HERE / 'parts'

# Material ramps: Duke Nukem 3D palette indices, dark -> light. (The palette itself comes from the player's
# game data / Voxel Duke files at build time; only index numbers are stored here.)
MATERIALS = {
    'black':    [1, 2, 3, 4, 5, 6, 8],
    'gunmetal': [2, 4, 6, 8, 10, 12, 15],
    'steel':    [5, 8, 11, 14, 17, 20, 24],
    'silver':   [11, 14, 17, 20, 23, 26, 30],
    'white':    [17, 20, 23, 25, 27, 29, 31],
    'rubber':   [1, 2, 3, 4, 5, 6, 7],
    'wood':     [35, 37, 39, 41, 43, 45, 48],
    'tan':      [42, 45, 48, 51, 54, 57, 61],
    'cream':    [50, 53, 56, 58, 60, 62, 63],
    'lblue':    [64, 66, 68, 70, 73, 76, 79],
    'blue':     [86, 89, 92, 95, 65, 68, 71],
    'navy':     [81, 82, 84, 86, 88, 90, 92],
    'olive':    [99, 101, 103, 105, 108, 111, 114],
    'green':    [104, 108, 112, 116, 120, 124, 127],
    'red':      [130, 132, 134, 136, 138, 141, 143],
    'darkred':  [129, 130, 131, 132, 134, 136, 138],
    'gold':     [145, 147, 149, 151, 153, 156, 159],
    'yellow':   [149, 151, 153, 155, 157, 158, 159],
    'flesh':    [168, 171, 174, 177, 181, 185, 190],
    'warmgrey': [163, 166, 169, 172, 176, 180, 185],
    'orange':   [193, 195, 197, 199, 201, 203, 206],
    'amber':    [198, 200, 202, 208, 212, 216, 220],
    'pale':     [210, 213, 216, 218, 220, 222, 223],
    'purple':   [225, 226, 228, 229, 231, 232, 234],
    'magenta':  [229, 230, 231, 232, 233, 234, 235],
    'ember':    [224, 236, 237, 238, 239, 193, 208],
    'toyblue':  [89, 92, 95, 65, 67, 69, 72],       # bright moulded plastic
    'bamboo':   [144, 145, 146, 147, 148, 149, 151],
    'bamboodk': [96, 97, 98, 99, 144, 145, 146], # bamboo in shade, nodes, old cane
    'rope':     [42, 45, 48, 52, 56, 59, 62],
    'leaf':     [100, 102, 104, 106, 108, 110, 113],
}
# Palette row order of a .vox part whose .txt names none ("materials:" line): the first materials, as listed.
MATERIAL_ORDER = list(MATERIALS)[:31]
# Placeholder display colours of the materials in .vox files (mid tone; vox.kit_palette makes the eight shades).
# They are this kit's own neutral choices, NOT the Duke palette: a committed part carries no colour taken from a
# game or from Voxel Duke. The real colours come from the ramps above on the player's palette at build time.
DISPLAY = {
    'black': (40, 40, 44), 'gunmetal': (78, 80, 88), 'steel': (120, 124, 132), 'silver': (165, 168, 176),
    'white': (225, 225, 230), 'rubber': (30, 30, 30), 'wood': (120, 78, 44), 'tan': (176, 132, 90),
    'cream': (225, 200, 160), 'lblue': (140, 175, 225), 'blue': (60, 90, 170), 'navy': (34, 44, 96),
    'olive': (96, 104, 60), 'green': (90, 170, 70), 'red': (200, 50, 40), 'darkred': (120, 30, 26),
    'gold': (200, 160, 40), 'yellow': (235, 205, 50), 'flesh': (190, 140, 120), 'warmgrey': (150, 130, 124),
    'orange': (225, 120, 40), 'amber': (235, 170, 80), 'pale': (240, 215, 170), 'purple': (120, 50, 140),
    'magenta': (180, 50, 130), 'ember': (200, 70, 50), 'toyblue': (80, 125, 205), 'bamboo': (170, 140, 40),
    'bamboodk': (110, 90, 30), 'rope': (190, 150, 110), 'leaf': (90, 120, 60),
}
PART_RAMPS = {}                                   # materials declared by loaded parts (their .txt)
NOISY = {'wood': 0.9, 'tan': 0.5}                 # per-voxel variation (ramp steps) for organic materials

_GRID = (384, 160, 224)                           # working volume
_ORG = np.array([96, 80, 96])                     # model (0,0,0) sits here


def _rng(v):
    lo, hi = (v, v) if np.isscalar(v) else v
    return int(np.floor(min(lo, hi))), int(np.ceil(max(lo, hi)))


class Shape:
    """A loose block of voxels: occupancy, material id per voxel (-1 = baked rgb), fixed ramp step, rgb."""

    def __init__(self, shape):
        self.occ = np.zeros(shape, bool)
        self.mat = np.full(shape, -1, np.int16)
        self.fix = np.full(shape, -1, np.int8)
        self.rgb = np.zeros(tuple(shape) + (3,), np.uint8)
        self.carve = np.zeros(shape, bool)
        self.names = []                            # material names; mat = index into it

    def mat_id(self, name):
        if name not in self.names:
            self.names.append(name)
        return self.names.index(name)


def _runs(col):
    """[(start, end)] of consecutive true cells."""
    out, i, n = [], 0, len(col)
    while i < n:
        if col[i]:
            j = i
            while j + 1 < n and col[j + 1]:
                j += 1
            out.append((i, j))
            i = j + 1
        else:
            i += 1
    return out


def part_notes(name):
    """parts/<name>.txt -> (origin, materials or None, about). Lines: "origin: x y z" (where the part's low x /
    low y / top corner sits when it is placed at (0, 0, 0), so a part keeps the coordinates it was drawn in),
    "materials: a b c" (the material of each palette row of the .vox, top row first), "ramp NAME: i ..." (a
    material of the part's own: Duke palette indices dark to light) and what the part is."""
    org, mats, about = np.zeros(3, int), None, ''
    note = PARTS / f'{name}.txt'
    if note.is_file():
        for line in note.read_text().splitlines():
            if line.startswith('origin:'):
                org = np.array([int(v) for v in line.split(':', 1)[1].split()])
            elif line.startswith('materials:'):
                mats = line.split(':', 1)[1].split()
            elif line.startswith('ramp '):          # "ramp NAME: i i i i i i i": a material of the part's own
                PART_RAMPS[line[5:].split(':', 1)[0].strip()] = [int(v) for v in line.split(':', 1)[1].split()]
            elif line.strip():
                about = (about + ' ' + line.strip()).strip()
    return org, mats, about


def load_vox_part(name, legend=None, palette=None):
    """parts/<name>.vox (MagicaVoxel; palette convention in vox.py) -> (Shape, origin offset, about).
    legend: {material: other material} recolours it. Plain-colour slots become baked colours (the nearest Duke
    palette colour at export)."""
    import vox
    idx, pal = vox.read_vox(PARTS / f'{name}.vox')
    org, order, about = part_notes(name)
    order = order or MATERIAL_ORDER
    idx = idx[:, :, ::-1]                              # z up -> z down
    sh = Shape(idx.shape)
    sh.occ = idx > 0
    for i in np.unique(idx[idx > 0]):
        m = idx == i
        ms = vox.unslot(order, i)
        if ms is None:
            sh.rgb[m] = pal[i, :3]
            continue
        mname = (legend or {}).get(ms[0], ms[0])
        sh.mat[m] = sh.mat_id(mname)
        sh.fix[m] = ms[1]
    return sh, org, about


def load_part(name, legend=None):
    """parts/<name>.vox or parts/<name>.json -> (Shape, origin offset): the shape's cell (0,0,0) is model
    offset `org`."""
    if (PARTS / f'{name}.vox').is_file():
        return load_vox_part(name, legend)
    spec = json.loads((PARTS / f'{name}.json').read_text())
    if spec.get('format') != 'voxpart 1':
        raise ValueError(f'{name}: not a voxpart 1 file')
    leg = dict(spec.get('legend', {}))
    leg.update(legend or {})
    boxes = []
    cells = []                                     # (layer, x, y, z arrays, char)
    for L in spec['layers']:
        plane = L.get('plane', 'xz')
        rows = [r.replace(' ', '.') for r in L['rows']]
        H, W = len(rows), max(len(r) for r in rows)
        a = np.array([list(r.ljust(W, '.')) for r in rows])       # [row, col]
        at = L.get('at', [0, 0])
        s0, s1 = _rng(L.get('span', [0, 0]))
        sec = L.get('section', 'flat')
        full = a != '.'
        pts = []                                   # (u, v, w, char): u = col, v = row, w = along the span
        if sec == 'flat':
            for v, u in np.argwhere(full):
                for w in range(s0, s1 + 1):
                    pts.append((u, v, w, a[v, u]))
        elif sec == 'round':
            mid, half = (s0 + s1) / 2, (s1 - s0 + 1) / 2
            for u in range(W):
                for v0, v1 in _runs(full[:, u]):
                    vc, vh = (v0 + v1) / 2, (v1 - v0 + 1) / 2
                    for v in range(v0, v1 + 1):
                        t = abs(v - vc) / vh
                        hw = half * np.sqrt(max(0.0, 1 - t * t))
                        hw = max(hw, 0.5)
                        for w in range(s0, s1 + 1):
                            if abs(w - mid) <= hw - 0.25 + 1e-9 or abs(w - mid) < 0.6:
                                pts.append((u, v, w, a[v, u]))
        elif sec == 'lathe':
            mid = (s0 + s1) / 2
            for u in range(W):
                for v0, v1 in _runs(full[:, u]):
                    vc, r = (v0 + v1) / 2, (v1 - v0 + 1) / 2
                    R = int(np.ceil(r))
                    for v in range(v0, v1 + 1):
                        for w in range(int(np.floor(mid - R - 1)), int(np.ceil(mid + R + 1)) + 1):
                            d = np.hypot(v - vc, w - mid)
                            if d <= r - 0.2:
                                # colour: the side view cell at the same radius, on this voxel's vertical side
                                vv = vc + np.sign(v - vc if v != vc else -1) * d
                                vv = int(np.clip(round(vv), v0, v1))
                                pts.append((u, v, w, a[vv, u]))
        elif sec == 'lathe_z':
            mid = (s0 + s1) / 2
            for v in range(H):
                for u0, u1 in _runs(full[v]):
                    uc, r = (u0 + u1) / 2, (u1 - u0 + 1) / 2
                    R = int(np.ceil(r))
                    for u in range(u0, u1 + 1):
                        for w in range(int(np.floor(mid - R - 1)), int(np.ceil(mid + R + 1)) + 1):
                            d = np.hypot(u - uc, w - mid)
                            if d <= r - 0.2:
                                uu = uc + np.sign(u - uc if u != uc else -1) * d
                                uu = int(np.clip(round(uu), u0, u1))
                                pts.append((u, v, w, a[v, uu]))
        else:
            raise ValueError(f'{name}: unknown section {sec!r}')
        for u, v, w, ch in pts:
            if plane == 'xz':
                p = (u + at[0], w, v + at[1])
            elif plane == 'xy':
                p = (u + at[0], v + at[1], w)
            elif plane == 'yz':
                p = (w, u + at[0], v + at[1])
            else:
                raise ValueError(f'{name}: unknown plane {plane!r}')
            cells.append((p, ch, bool(L.get('carve'))))
    if not cells:
        raise ValueError(f'{name}: empty part')
    P = np.array([c[0] for c in cells])
    lo = P.min(0)
    sh = Shape(tuple(P.max(0) - lo + 1))
    for p, ch, carve in cells:
        q = tuple(np.array(p) - lo)
        if carve:
            sh.occ[q] = False
            sh.carve[q] = True
            continue
        if ch not in leg:
            raise ValueError(f'{name}: char {ch!r} is not in the legend')
        m = leg[ch]
        mname, fix = (m, -1) if isinstance(m, str) else (m[0], int(m[1]))
        sh.occ[q] = True
        sh.carve[q] = False
        sh.mat[q] = sh.mat_id(mname)
        sh.fix[q] = fix
    return sh, lo, spec.get('about', '')


class Model:
    def __init__(self, palette, vd_root=None, aa_root=None):
        self.palette = np.asarray(palette, np.uint8)
        self.vd_root = vd_root                     # <pack>/source/voxels (Voxel Duke, the player's copy)
        self.aa_root = aa_root                     # the player's Alien Armageddon install (its voxels/AA_voxels)
        self.occ = np.zeros(_GRID, bool)
        self.mat = np.full(_GRID, -1, np.int16)    # material id, -1 = baked rgb
        self.fix = np.full(_GRID, -1, np.int8)     # fixed ramp step or -1 (shaded)
        self.rgb = np.zeros(_GRID + (3,), np.uint8)
        self.glowm = np.zeros(_GRID, bool)
        self.grp = np.zeros(_GRID, np.int8)        # moving group of each voxel (0 = the body)
        self.groups = ['body']
        self._cur = 0
        self.anim = {}                             # group name (or 'all') -> {counter: transform}
        self.anim_alt = {}                         # the same for the alternate cycle (frames alt_NN)
        self.ranked = set()                        # materials shaded by lighting rank (sprite ramps)
        self.tiles = None                          # the game's tiles (index images), set by the builder when it has game data
        self.traced = []                           # tiles traced into the model
        self.names = []
        self.ramps = {k: list(v) for k, v in MATERIALS.items()}
        self.marks = {}
        self.record = []                           # every part used, for metadata/assets/<name>.json
        self.options = {}

    # ---------------------------------------------------------------- helpers
    def material(self, name, ramp, sprite=False):
        """Define / override a material: palette indices dark -> light (3 or more). sprite=True: the ramp was sampled from the weapon's sprite (spritecolour.py: the
        region's pixels at even brightness percentiles), and the builder spreads the material's surface voxels
        evenly over its steps by their lighting rank, so the model has the sprite's own brightness distribution
        (few highlights, mostly mid and dark tones) instead of a top-lit clean ramp."""
        self.ramps[name] = [int(i) for i in ramp]
        (self.ranked.add if sprite else self.ranked.discard)(name)

    def _mid(self, name):
        if name not in self.ramps and name in PART_RAMPS:
            self.ramps[name] = list(PART_RAMPS[name])
        if name not in self.ramps:
            raise KeyError(f'unknown material {name!r}')
        if name not in self.names:
            self.names.append(name)
        return self.names.index(name)

    def _put(self, mask_idx, mat, shade=None):
        """mask_idx: integer model coords [n, 3]. mat None = carve."""
        if len(mask_idx) == 0:
            return
        g = np.asarray(mask_idx, int) + _ORG
        ok = ((g >= 0) & (g < np.array(_GRID))).all(1)
        if not ok.all():
            raise ValueError('voxels outside the working volume (keep within about -90..280, -75..75, -90..120)')
        t = tuple(g.T)
        if mat is None:
            self.occ[t] = False
            self.glowm[t] = False
            return
        self.occ[t] = True
        self.mat[t] = self._mid(mat)
        self.fix[t] = -1 if shade is None else int(shade)
        self.grp[t] = self._cur

    # ---------------------------------------------------------------- tracing the weapon's own sprite
    def sprite(self, tile):
        """The game's tile as an index image [rows, columns] (255 = transparent), read from the game data the
        build was given; None without game data (the recipe then models without it)."""
        if not self.tiles or tile not in self.tiles:
            return None
        t = self.tiles[tile]
        return t[0] if isinstance(t, tuple) else t

    def trace(self, tile, parts, at=(0, 0), scale=1, flip=False):
        """Build the model's side from its pickup sprite: every sprite pixel becomes the visible surface voxel at
        that place with exactly that palette colour (one pixel = one voxel in the side view: x = column from the
        muzzle, z = row from the top), so the model seen from the sprite's side IS the sprite. Depth comes from
        `parts`, hand-set cross-sections across the width (y), the first part whose box holds a pixel owns it:

          dict(x=(x0, x1), z=(z0, z1),   the part's box in sprite pixels (either may be left out)
               section='round',          round: each vertical run of pixels is an ellipse across the width, as wide
                                         as `half` (default: as wide as it is high: a tube, a barrel, a grip);
                                         'box': `half` wide with `chamfer` voxels cut off its top and bottom edges
               half=3.5, chamfer=2,      half applies to the tallest run of a column; shorter runs in the same
               small=2,                  column (a grip under a tube, a sight above it) are `small` wide
               mask=lambda x, z: ...,    only the pixels for which this is true (a slanted split, e.g. a slide)
               under='mirror',           no dark underside: the lower half is coloured like the upper (an item seen all round)
               crest='round',            a round part's top: lit along the crest only, the sprite's middle rows toward the sides
               crest_shift=4,            with crest='round': the lit flank starts this many sprite rows lower (below a
                                         pale highlight band the sprite draws on the tube), on the whole upper half
               y=(-4, 0, 4),             one copy per centre across the width (three barrels side by side)
               group=('a', 'b', 'c'))    moving part of each copy (Model.group)

        scale=2 traces at twice the linear resolution (each pixel 2 x 2 voxels, the sections rounder).
        flip=True: the sprite shows the weapon with its muzzle to the right (its right side); it is mirrored so
        that x still runs from the muzzle.
        Returns False (and builds nothing) when the build has no game data."""
        img = self.sprite(tile)
        if img is None:
            return False
        if flip:
            img = img[:, ::-1]
        if scale > 1:
            img = np.repeat(np.repeat(img, scale, 0), scale, 1)
        H, W = img.shape
        owner = np.full((H, W), -1, int)
        opaque = img != 255
        for k, part in enumerate(parts):
            (x0, x1), (z0, z1) = part.get('x', (0, W // scale)), part.get('z', (0, H // scale))
            box = np.zeros((H, W), bool)
            box[z0 * scale:(z1 + 1) * scale, x0 * scale:(x1 + 1) * scale] = True
            if part.get('mask'):
                zz, xx = np.indices((H, W)) // scale
                box &= np.vectorize(part['mask'])(xx, zz).astype(bool)
            owner[box & opaque & (owner < 0)] = k
        owner[opaque & (owner < 0)] = len(parts)                  # anything left: a thin default slab
        parts = list(parts) + [dict(section='box', half=1.5)]
        for k, part in enumerate(parts):
            mine = owner == k
            if not mine.any():
                continue
            sec, chamfer = part.get('section', 'round'), part.get('chamfer', 0) * scale
            px0, px1 = part.get('x', (0, W // scale))
            ys = part.get('y', (0,))
            ys = (ys,) if np.isscalar(ys) else ys
            groups = part.get('group')
            groups = (groups,) * len(ys) if groups is None or isinstance(groups, str) else groups
            px = img[mine]
            lum = self.palette[px.astype(int)].astype(float) @ np.array([0.299, 0.587, 0.114])
            darkest = px[np.argsort(lum, kind='stable')][:max(1, len(px) // 8)]
            for col in range(W):
                col_runs = _runs(mine[:, col])
                tallest = max((b_ - a_ for a_, b_ in col_runs), default=0)
                for r0, r1 in col_runs:
                    zc, hh = (r0 + r1) / 2, (r1 - r0 + 1) / 2
                    minor = r1 - r0 < tallest and 'small' in part
                    for row in range(r0, r1 + 1):
                        if minor:
                            half = part['small'] * scale
                            hw = half
                        elif isinstance(part.get('half'), (tuple, list)):     # a width that runs out along the part (plan taper)
                            t_ = (col / scale - px0) / max(1, px1 - px0)
                            half = (part['half'][0] + (part['half'][1] - part['half'][0]) * min(1.0, max(0.0, t_))) * scale
                            edge = min(row - r0, r1 - row)
                            hw = half * np.sqrt(max(0.0, 1 - ((row - zc) / hh) ** 2)) if sec == 'round' else half - max(0, chamfer - edge)
                        elif sec == 'round':
                            half = part.get('half', hh / scale) * scale
                            hw = half * np.sqrt(max(0.0, 1 - ((row - zc) / hh) ** 2))
                        if not minor and sec != 'round' and not isinstance(part.get('half'), (tuple, list)):
                            half = part.get('half', 3) * scale
                            edge = min(row - r0, r1 - row)
                            hw = half - max(0, chamfer - edge)
                        hw = max(hw, 0.5)
                        for yc, gname in zip(ys, groups):
                            yc = yc * scale + (scale - 1) * 0.5
                            ya, yb = int(np.ceil(yc - hw)), int(np.floor(yc + hw))
                            if yb < ya:
                                ya = yb = int(round(yc))
                            if gname and gname not in self.groups:
                                self.groups.append(gname)
                            yy = np.arange(ya, yb + 1)
                            # Colour. The two side faces are the sprite pixel itself. Across the width the
                            # sprite's own texture is carried round the section the way Voxel Duke's models
                            # look: the same rows of the sprite (light crest, darker flanks, dark underneath),
                            # dropping a row or two toward the edges of a flat top / underside and shifted a
                            # little along the weapon from line to line, so it reads as the sprite's mottle
                            # and not as stripes across the gun.
                            tt = np.abs(yy - yc) / max(half, 1.0)
                            drop = np.round(tt * min(2 * scale, hh / 2)).astype(int)
                            src_row = np.clip(np.where(row < zc, row + drop, row - drop), r0, r1)
                            if row - r0 < scale and r1 - r0 >= 3 * scale:
                                # the top face: not the sprite's dark outline row but the lightest of the rows
                                # just under it (Voxel Duke's tops are lit)
                                cand = np.arange(r0, min(r1, r0 + 3 * scale) + 1)
                                lum_c = self.palette[img[cand, col].astype(int)].astype(float) @ np.array([0.299, 0.587, 0.114])
                                lum_c[img[cand, col] == 255] = -1
                                pick_c = int(np.argmax(lum_c))
                                if part.get('crest_shift'):            # a tube drawn with a pale highlight: a mid-tone crest
                                    okc = np.flatnonzero(lum_c >= 0)
                                    pick_c = int(okc[np.argsort(lum_c[okc])[len(okc) // 2]]) if len(okc) else pick_c
                                src_row = np.full(len(yy), cand[pick_c])
                            # No shift along the weapon from line to line: seen from above (the player's view of a held
                            # gun) a shifted texture reads as pale camouflage blotches; straight across, the sprite's
                            # own column shading gives clean bands and rings, as on Voxel Duke's tops.
                            dx = np.zeros(len(yy), int)
                            src_col = np.clip(col + dx, 0, W - 1)
                            src = img[src_row, src_col]
                            bad = (src == 255) | (owner[src_row, src_col] != k)
                            src = np.where(bad, img[row, col], src)
                            if sec == 'round' and not minor and hh >= 4 * scale and len(yy) > 2:
                                # A round section seen from above shows, row by row, the voxels the row above does
                                # not cover. Their outermost pair is the sprite's own pixel (the side view); the
                                # rest would repeat the sprite's top rows, which are its dark OUTLINE, and the
                                # crest would be a dark band along the tube. They take the rows a little further
                                # in instead (the tube's lit upper flank), as Voxel Duke's round tops look.
                                inset = max(2 * scale, int(round(0.22 * hh)))
                                inner = (np.arange(len(yy)) > 0) & (np.arange(len(yy)) < len(yy) - 1)
                                if row > r0 and part.get('crest') == 'round' and (row - r0 <= 0.3 * hh or (part.get('crest_shift') and row < zc)):
                                    # crest='round': only the crest line is the lit upper flank; toward the tube's
                                    # sides the top takes the sprite's rows further round (down to its middle row),
                                    # so a tube whose sprite has a pale highlight is not pale right across from above
                                    lit = min(row + inset + int(part.get('crest_shift', 0)) * scale, zc)
                                    alt = np.clip(np.round(lit + np.clip(tt * 1.4, 0, 1) * (zc + 0.25 * hh - lit)).astype(int), r0, r1)
                                    okk = inner & (img[alt, col] != 255) & (owner[alt, col] == k)
                                    src = np.where(okk, img[alt, col], src)
                                elif row - r0 <= 0.3 * hh and row > r0:
                                    alt_row = int(min(row + inset, zc))
                                    if img[alt_row, col] != 255 and owner[alt_row, col] == k:
                                        src = np.where(inner, img[alt_row, col], src)
                                elif part.get('under') == 'mirror' and r1 - row <= 0.3 * hh:
                                    alt_row = int(max(row - inset, zc))
                                    if img[alt_row, col] != 255 and owner[alt_row, col] == k:
                                        src = np.where(inner, img[alt_row, col], src)
                            if part.get('under') == 'mirror':
                                pass                                          # an item with no underside (held upright, seen all round)
                            elif (r1 - row < scale or (sec == 'round' and not minor and row > zc + 0.45 * hh)) and len(yy) > 2:   # the underside: the part's darkest tones
                                pick = (yy * 5 + col * 3) % len(darkest)
                                src = np.where((np.arange(len(yy)) > 0) & (np.arange(len(yy)) < len(yy) - 1), darkest[pick], src)
                            src[0] = src[-1] = img[row, col]                  # the faces the side views show
                            g = np.stack([np.full(len(yy), col + at[0] * scale), yy, np.full(len(yy), row + at[1] * scale)], 1) + _ORG
                            t = tuple(g.T)
                            self.occ[t] = True
                            self.mat[t] = -1
                            self.fix[t] = -1
                            self.rgb[t] = self.palette[src.astype(int)]
                            self.grp[t] = self.groups.index(gname) if gname else self._cur
        self.traced.append(int(tile))
        self._log('sprite_trace', tile=int(tile), scale=scale, flip=flip, parts=[{k_: v for k_, v in p.items() if k_ != 'mask'} for p in parts[:-1]],
                  note='the pickup sprite of the player\'s own game data, traced at build time')
        return True

    def stand_up(self):
        """Turn the whole model so that its length (x) becomes its height: a traced item that is held upright
        (a pipe bomb in the fist). The muzzle end (x = 0) becomes the top."""
        idx = np.argwhere(self.occ)
        vals = [arr[tuple(idx.T)].copy() for arr in (self.mat, self.fix, self.rgb, self.glowm, self.grp)]
        self.occ[:] = False
        p = idx - _ORG
        q = np.stack([-(p[:, 2] - p[:, 2].min()), p[:, 1], p[:, 0]], 1) + _ORG
        t = tuple(q.T)
        self.occ[t] = True
        for arr, v in zip((self.mat, self.fix, self.rgb, self.glowm, self.grp), vals):
            arr[t] = v

    def lay_flat(self):
        """Turn the whole model so that the traced sprite faces up: its rows (z) run across the width (y, the
        sprite's top row to the weapon's left) and its thickness becomes its height. For a flat item that is
        seen from above (a ring on the back of the hand); it is then centred on y = 0, its top at z = 0."""
        self.options['sprite_view'] = 'top'            # spritematch.py scores it from above
        idx = np.argwhere(self.occ)
        vals = [arr[tuple(idx.T)].copy() for arr in (self.mat, self.fix, self.rgb, self.glowm, self.grp)]
        self.occ[:] = False
        p = idx - _ORG
        zc = (p[:, 2].min() + p[:, 2].max()) // 2
        q = np.stack([p[:, 0], zc - p[:, 2], p[:, 1] - p[:, 1].min()], 1) + _ORG
        t = tuple(q.T)
        self.occ[t] = True
        for arr, v in zip((self.mat, self.fix, self.rgb, self.glowm, self.grp), vals):
            arr[t] = v

    # ---------------------------------------------------------------- moving parts
    def group(self, name):
        """`with m.group('slide'):` everything modelled inside belongs to the moving part `name` (a slide, a
        pump, a magazine, a barrel cluster). The builder meshes each group as its own shell and moves it per
        frame as `animate` says. Voxels outside any group are the body."""
        import contextlib

        @contextlib.contextmanager
        def ctx():
            if name not in self.groups:
                self.groups.append(name)
            old, self._cur = self._cur, self.groups.index(name)
            try:
                yield self
            finally:
                self._cur = old
        return ctx()

    def assign(self, name, x, y, z):
        """Put the EXISTING voxels of a box into the moving part `name`."""
        if name not in self.groups:
            self.groups.append(name)
        g = self._grid(x, y, z) + _ORG
        g = g[self.occ[tuple(g.T)]]
        self.grp[tuple(g.T)] = self.groups.index(name)

    def animate(self, name, keys, alt=False):
        """How the moving part `name` (or 'all': the whole weapon) sits at the weapon's animation counters
        (the game's kickback_pic: frame fire_NN = counter NN, the counters the HUD sprite frames change at):
        keys = {counter: dict(move=(dx, dy, dz) voxels, rot=(axis, degrees, (px, py, pz)), hide=True)}.
        A key holds until the next one (stepped, like the HUD sprite); counter 0 is rest and is always the
        modelled position. rot turns the part about the model axis 'x' / 'y' / 'z' through the pivot point.
        alt=True: the weapon's alternate cycle (frames alt_NN), shown when the game alternates between two
        HUD cycles on the same counters (the devastator's right pod: hbomb_hold_delay)."""
        (self.anim_alt if alt else self.anim).setdefault(name, {}).update({int(c): dict(v) for c, v in keys.items()})

    @staticmethod
    def _grid(xr, yr, zr):
        (x0, x1), (y0, y1), (z0, z1) = _rng(xr), _rng(yr), _rng(zr)
        return np.stack(np.meshgrid(np.arange(x0, x1 + 1), np.arange(y0, y1 + 1), np.arange(z0, z1 + 1),
                                    indexing='ij'), -1).reshape(-1, 3)

    def _log(self, kind, **kw):
        self.record.append(dict(kind=kind, **kw))

    # ---------------------------------------------------------------- procedural primitives
    def box(self, x, y, z, mat, shade=None, note=None):
        """Solid box over inclusive ranges. mat=None carves."""
        self._put(self._grid(x, y, z), mat, shade)
        self._log('box', x=_rng(x), y=_rng(y), z=_rng(z), material=mat, note=note)

    def cyl(self, axis, c, r, span, mat, r2=None, hollow=None, shade=None, squash=1.0, note=None):
        """Cylinder (or cone when r2 is given: radius r at span[0], r2 at span[1]) along `axis` ('x','y','z').
        c = centre in the two other axes, in axis order (e.g. axis 'x' -> (y, z)); may be fractional (n + 0.5
        centres an even width). hollow = inner radius left empty. squash scales the SECOND cross axis."""
        ax = 'xyz'.index(axis)
        o = [i for i in range(3) if i != ax]
        s0, s1 = _rng(span)
        rm = max(r, r2 or r)
        R = int(np.ceil(rm * max(1.0, squash))) + 1
        pts = []
        for s in range(s0, s1 + 1):
            rr = r if r2 is None or s1 == s0 else r + (r2 - r) * (s - s0) / (s1 - s0)
            for a in range(int(np.floor(c[0])) - R, int(np.ceil(c[0])) + R + 1):
                for b in range(int(np.floor(c[1])) - R, int(np.ceil(c[1])) + R + 1):
                    d = np.hypot(a - c[0], (b - c[1]) / squash)
                    if d <= rr and (hollow is None or d > hollow):
                        p = [0, 0, 0]
                        p[ax], p[o[0]], p[o[1]] = s, a, b
                        pts.append(p)
        self._put(np.array(pts).reshape(-1, 3), mat, shade)
        self._log('cylinder' if r2 is None else 'cone', axis=axis, centre=list(c), r=r, r2=r2, span=[s0, s1],
                  hollow=hollow, material=mat, note=note)

    def lathe(self, axis, c, profile, mat, shade=None, hollow=None, note=None):
        """Body of revolution about `axis` through c: profile = [(position along the axis, radius), ...],
        linearly interpolated (a nozzle, a tank with domed ends, a bottle)."""
        prof = sorted(profile)
        for (p0, r0), (p1, r1) in zip(prof[:-1], prof[1:]):
            a0, a1 = int(round(p0)), int(round(p1))
            for s in range(a0, a1 + (1 if (p1, r1) == prof[-1] else 0)):
                t = 0 if a1 == a0 else (s - a0) / (a1 - a0)
                rr = r0 + (r1 - r0) * t
                if rr > 0:
                    rec = self.record
                    self.record = []
                    self.cyl(axis, c, rr, (s, s), mat, hollow=hollow, shade=shade)
                    self.record = rec
        self._log('lathe', axis=axis, centre=list(c), profile=[list(p) for p in prof], hollow=hollow, material=mat, note=note)

    def ellipsoid(self, c, radii, mat, shade=None, note=None):
        r = np.array(radii, float)
        lo, hi = np.floor(np.array(c) - r).astype(int), np.ceil(np.array(c) + r).astype(int)
        g = self._grid((lo[0], hi[0]), (lo[1], hi[1]), (lo[2], hi[2]))
        d = (((g - np.array(c)) / r) ** 2).sum(1)
        self._put(g[d <= 1.0], mat, shade)
        self._log('ellipsoid', centre=list(c), radii=list(radii), material=mat, note=note)

    def wedge(self, x, y, z, mat, slope, shade=None, note=None):
        """A box cut by a sloped plane. slope = (axis_along, axis_cut, cut_at_lo, cut_at_hi): along `axis_along`
        the box's extent on `axis_cut` shrinks from its low end: the lower bound of axis_cut moves from
        cut_at_lo (at the low end of axis_along) to cut_at_hi (at its high end). Negative values cut from the
        other side (the upper bound moves from hi+value)."""
        g = self._grid(x, y, z)
        a, b = 'xyz'.index(slope[0]), 'xyz'.index(slope[1])
        ra, rb = _rng((x, y, z)[a]), _rng((x, y, z)[b])
        t = (g[:, a] - ra[0]) / max(1, ra[1] - ra[0])
        cut = slope[2] + (slope[3] - slope[2]) * t
        if slope[2] >= 0 and slope[3] >= 0:
            keep = g[:, b] >= rb[0] + np.round(cut)
        else:
            keep = g[:, b] <= rb[1] + np.round(cut)
        self._put(g[keep], mat, shade)
        self._log('wedge', x=_rng(x), y=_rng(y), z=_rng(z), slope=list(slope), material=mat, note=note)

    def line(self, p0, p1, r, mat, shade=None, note=None):
        """A rod of radius r between two points (a strap, a hose, a wire, a slanted grip)."""
        p0, p1 = np.array(p0, float), np.array(p1, float)
        lo = np.floor(np.minimum(p0, p1) - r - 1).astype(int)
        hi = np.ceil(np.maximum(p0, p1) + r + 1).astype(int)
        g = self._grid((lo[0], hi[0]), (lo[1], hi[1]), (lo[2], hi[2]))
        d = p1 - p0
        L2 = max(float(d @ d), 1e-9)
        t = np.clip(((g - p0) @ d) / L2, 0, 1)
        dist = np.linalg.norm(g - (p0 + t[:, None] * d), axis=1)
        self._put(g[dist <= r], mat, shade)
        self._log('rod', p0=p0.tolist(), p1=p1.tolist(), r=r, material=mat, note=note)

    def coil(self, axis, c, r, span, mat, wire=1.0, pitch=4.0, shade=None, note=None):
        """A helix of wire radius `wire` wound at radius r around `axis` (hoses, springs, heating coils)."""
        ax = 'xyz'.index(axis)
        o = [i for i in range(3) if i != ax]
        s0, s1 = _rng(span)
        n = int((s1 - s0) * 8) + 1
        rec = self.record
        self.record = []
        prev = None
        for i in range(n + 1):
            s = s0 + (s1 - s0) * i / n
            ang = 2 * np.pi * (s - s0) / pitch
            p = [0.0, 0.0, 0.0]
            p[ax], p[o[0]], p[o[1]] = s, c[0] + r * np.cos(ang), c[1] + r * np.sin(ang)
            if prev is not None:
                self.line(prev, p, wire, mat, shade)
            prev = p
        self.record = rec
        self._log('coil', axis=axis, centre=list(c), r=r, span=[s0, s1], wire=wire, pitch=pitch, material=mat, note=note)

    # ---------------------------------------------------------------- surface detail
    def paint(self, x, y, z, mat, shade=None, only=None, note=None):
        """Recolour the EXISTING voxels inside a box (labels, stripes, screws, LEDs). only = material name(s)
        to restrict it to."""
        g = self._grid(x, y, z) + _ORG
        t = tuple(g.T)
        sel = self.occ[t]
        if only is not None:
            ids = [self.names.index(n) for n in ([only] if isinstance(only, str) else only) if n in self.names]
            sel &= np.isin(self.mat[t], ids)
        g = g[sel]
        t = tuple(g.T)
        self.mat[t] = self._mid(mat)
        self.fix[t] = -1 if shade is None else int(shade)
        self._log('paint', x=_rng(x), y=_rng(y), z=_rng(z), material=mat, shade=shade, note=note)

    def stripes(self, x, y, z, mats, width=2, diagonal=True, shade=None, note=None):
        """Alternating stripes (hazard bands) over the existing voxels in a box; diagonal across x+y (top
        decks) / x+z when the box is one voxel thick in y."""
        g = self._grid(x, y, z) + _ORG
        g = g[self.occ[tuple(g.T)]]
        thin_y = _rng(y)[0] == _rng(y)[1]
        k = (g[:, 0] + (g[:, 2] if thin_y else g[:, 1]) if diagonal else g[:, 0]) // width % len(mats)
        for i, mname in enumerate(mats):
            t = tuple(g[k == i].T)
            self.mat[t] = self._mid(mname)
            self.fix[t] = -1 if shade is None else int(shade)
        self._log('stripes', x=_rng(x), y=_rng(y), z=_rng(z), materials=list(mats), width=width, note=note)

    def decal(self, face, at, rows, legend, note=None, keep_side=False):
        """Pixel art on the model's surface (a label, a gauge face, panel lines, a logo): rows of chars painted
        onto the OUTERMOST existing voxel seen from `face`:
          'left' / 'right' : side views, rows top to bottom, muzzle at the LEFT of each row; at = (x, z)
          'both'           : the same on both sides
          'top' / 'under'  : rows run from the weapon's left (first row) to its right, muzzle at the left; at = (x, y)
          'back' / 'front' : seen from behind / from the muzzle, first column = the weapon's left; at = (y, z)
        legend: char -> material or [material, ramp step]; '.' and ' ' leave the voxel as it is.
        keep_side=True (top / under / back / front of a traced model): a voxel that is also the first or last of
        its line across the width is left alone, so the side view stays the sprite."""
        faces = ['left', 'right'] if face == 'both' else [face]
        for fc in faces:
            ax, pick_hi = {'left': (1, True), 'right': (1, False), 'top': (2, False), 'under': (2, True),
                           'back': (0, True), 'front': (0, False)}[fc]
            o = [i for i in range(3) if i != ax]
            for v, row in enumerate(rows):
                for u, ch in enumerate(row):
                    if ch in '. ':
                        continue
                    mname, fix = (legend[ch], -1) if isinstance(legend[ch], str) else (legend[ch][0], int(legend[ch][1]))
                    g = [0, 0, 0]
                    g[o[0]] = at[0] + u + _ORG[o[0]]
                    g[o[1]] = at[1] + v + _ORG[o[1]]
                    sl = [g[0], g[1], g[2]]
                    sl[ax] = slice(None)
                    col = np.nonzero(self.occ[tuple(sl)])[0]
                    if not len(col):
                        continue
                    g[ax] = int(col.max() if pick_hi else col.min())
                    t = tuple(g)
                    if keep_side and ax != 1:
                        line = np.nonzero(self.occ[g[0], :, g[2]])[0]
                        if g[1] in (line.min(), line.max()):
                            continue
                    self.mat[t] = self._mid(mname)
                    self.fix[t] = fix
        self._log('decal', face=face, at=list(at), rows=list(rows), legend=legend, note=note)

    def glow_material(self, *names):
        """Every voxel of these materials is fullbright (energy cells, LEDs, plasma, blades)."""
        self.options.setdefault('glow_materials', [])
        self.options['glow_materials'] += list(names)

    def glow(self, x, y, z):
        """Mark the existing voxels in a box as fullbright (glow map): LEDs, energy cells, lit gauges."""
        g = self._grid(x, y, z) + _ORG
        g = g[self.occ[tuple(g.T)]]
        self.glowm[tuple(g.T)] = True

    def mirror_y(self, about=0.0, x=None, z=None, from_side=1):
        """Copy the voxels on one side of the plane y = about to the other (from_side 1: +y -> -y)."""
        idx = np.argwhere(self.occ) - _ORG
        sel = (idx[:, 1] - about) * from_side > 0
        if x is not None:
            sel &= (idx[:, 0] >= _rng(x)[0]) & (idx[:, 0] <= _rng(x)[1])
        if z is not None:
            sel &= (idx[:, 2] >= _rng(z)[0]) & (idx[:, 2] <= _rng(z)[1])
        src = idx[sel]
        dst = src.copy()
        dst[:, 1] = np.round(2 * about - src[:, 1]).astype(int)
        s, d = tuple((src + _ORG).T), tuple((dst + _ORG).T)
        for arr in (self.occ, self.mat, self.fix, self.rgb, self.glowm, self.grp):
            arr[d] = arr[s]
        self._log('mirror_y', about=about)

    # ---------------------------------------------------------------- parts
    def _paste(self, sh, at, under=False):
        idx = np.argwhere(sh.occ)
        g = idx + np.asarray(at, int) + _ORG
        if len(g) and not ((g >= 0) & (g < np.array(_GRID))).all():
            raise ValueError('part placed outside the working volume')
        cv = np.argwhere(sh.carve) + np.asarray(at, int) + _ORG
        if len(cv):
            self.occ[tuple(cv.T)] = False
        t = tuple(g.T)
        if under:
            keep = ~self.occ[t]
            g, idx = g[keep], idx[keep]
            t = tuple(g.T)
        s = tuple(idx.T)
        self.occ[t] = True
        self.grp[t] = self._cur
        ids = np.array([self._mid(n) for n in sh.names] + [-1])
        self.mat[t] = ids[sh.mat[s]]
        self.fix[t] = sh.fix[s]
        self.rgb[t] = sh.rgb[s]
        self.glowm[t] = False

    def part(self, name, at=(0, 0, 0), flip='', legend=None, under=False, orient=None, note=None):
        """Place parts/<name>.json. Its layer coordinates are offset by `at`. orient: three letters naming the
        part axis that becomes the model's x, y, z (e.g. 'xzy' lays a side-view part flat; 'zyx' stands a long
        part upright); then flip: any of 'x', 'y', 'z' mirrors the part about its own origin (coordinate
        c -> -c). legend overrides the part's char -> material map (a shared grip in another plastic)."""
        sh, lo, about = load_part(name, legend)
        lo = np.array(lo)
        if orient:
            perm = tuple('xyz'.index(c) for c in orient)
            if sorted(perm) != [0, 1, 2]:
                raise ValueError(f'orient {orient!r} must be a permutation of xyz')
            for arr_name in ('occ', 'mat', 'fix', 'carve'):
                setattr(sh, arr_name, np.ascontiguousarray(np.transpose(getattr(sh, arr_name), perm)))
            sh.rgb = np.ascontiguousarray(np.transpose(sh.rgb, perm + (3,)))
            lo = lo[list(perm)]
        for a in flip:
            ax = 'xyz'.index(a)
            n = sh.occ.shape[ax]
            for arr_name in ('occ', 'mat', 'fix', 'rgb', 'carve'):
                setattr(sh, arr_name, np.flip(getattr(sh, arr_name), ax))
            lo[ax] = -(lo[ax] + n - 1)
        self._paste(sh, np.asarray(at, int) + lo, under)
        self._log('part', file=f"parts/{name}.{'vox' if (PARTS / f'{name}.vox').is_file() else 'json'}", about=about, at=list(at), flip=flip, orient=orient, legend=legend, note=note,
                  voxels=int(sh.occ.sum()))

    def _piece(self, root, rel, box, at, orient, flip, stretch, drop, recolour, keep, under, downsample, fix_magenta):
        from kitbash import Piece
        p = Piece(root, rel, box=[tuple(b) for b in box] if box else None,
                  keep=(lambda rgb, idx: keep(rgb.astype(int))) if keep else None)
        if fix_magenta:                            # AA's editor marker colour: take the nearest real voxel's colour
            from scipy import ndimage
            c = p.rgb.astype(int)
            bad = p.occ & (c[..., 0] > 180) & (c[..., 1] < 80) & (c[..., 2] > 180)
            good = p.occ & ~bad
            if bad.any() and good.any():
                _, ind = ndimage.distance_transform_edt(~good, return_indices=True)
                p.rgb = np.where(bad[..., None], p.rgb[tuple(ind)], p.rgb)
        if downsample:
            p.downsample(int(downsample), occ_frac=0.4)
        if orient:
            p.orient(['xyz'.index(c) for c in orient] if isinstance(orient, str) else orient, flip)
        elif flip:
            p.orient((0, 1, 2), flip)
        for ax, lo, hi, times in stretch:
            p.stretch(ax, lo, hi, times)
        for ax, lo, hi in drop:
            p.drop(ax, lo, hi)
        rgb = p.rgb
        if recolour:
            ramp = self.palette[np.array(self.ramps[recolour])].astype(int)
            lum = rgb.astype(int).sum(-1)
            occl = lum[p.occ]
            lo_, hi_ = (np.percentile(occl, 3), np.percentile(occl, 97)) if len(occl) else (0, 1)
            q = np.clip((lum - lo_) / max(1.0, hi_ - lo_) * (len(ramp) - 1) + 0.5, 0, len(ramp) - 1).astype(int)
            rgb = ramp[q].astype(np.uint8)
        sh = Shape(p.occ.shape)
        sh.occ, sh.rgb = p.occ.copy(), rgb
        self._paste(sh, at, under)
        return p

    def vd(self, rel, box=None, at=(0, 0, 0), orient=None, flip=(), stretch=(), drop=(), recolour=None, keep=None,
           under=False, downsample=None, note=None):
        """A piece of a Voxel Duke voxel (the player's copy): file `rel` under voxels/ without .kvx (e.g.
        'weapons/28_SHOTGUN'), `box` = [(x0,x1),(y0,y1),(z0,z1)] in the file's own indices, pasted with its
        (0,0,0) at `at`. orient = axis permutation (three letters or indices: new axis i = old axis), flip = new
        axes (indices) to mirror, stretch = [(axis, lo, hi, times)], drop = [(axis, lo, hi)], downsample = n
        (n^3 blocks -> one voxel). recolour = material name: every voxel takes the ramp step of its own
        brightness (keeps the artist's shading in another colour). keep = callable(rgb int array) -> bool mask.
        The voxels keep their baked colours (no reshading)."""
        if self.vd_root is None:
            raise RuntimeError('Voxel Duke voxels are not available (and never in the redistributable pack)')
        p = self._piece(self.vd_root, rel, box, at, orient, flip, stretch, drop, recolour, keep, under, downsample, False)
        self._log('voxel_duke', file=f'voxels/{rel}.kvx', box=[list(b) for b in box] if box else None, at=list(at),
                  ops=p.log['ops'], recolour=recolour, note=note, voxels=int(p.occ.sum()),
                  credit='Voxel Duke Nukem 3D by Cheello (the player\'s copy; never redistributed)')
        return p.occ.shape

    def aa(self, name, box=None, at=(0, 0, 0), orient=None, flip=(), stretch=(), drop=(), recolour=None, keep=None,
           under=False, downsample=None, note=None):
        """A piece of one of Alien Armageddon's own voxels (the player's install): voxels/AA_voxels/<name>.kvx,
        with the same arguments as vd(). AA recipes only (the builder skips them without an AA install)."""
        if self.aa_root is None:
            raise RuntimeError("Alien Armageddon's voxels are not available (and never in the redistributable pack)")
        p = self._piece(Path(self.aa_root) / 'voxels' / 'AA_voxels', name, box, at, orient, flip, stretch, drop, recolour,
                        keep, under, downsample, True)
        self._log('aa_voxel', file=f'voxels/AA_voxels/{name}.kvx', box=[list(b) for b in box] if box else None, at=list(at),
                  ops=p.log['ops'], recolour=recolour, note=note, voxels=int(p.occ.sum()),
                  credit='Alien Armageddon 5.66 (the player\'s install; never redistributed)')
        return p.occ.shape

    def game_voxel(self, name, box=None, at=(0, 0, 0), centre_y=True, orient=None, flip=(), stretch=(), drop=(),
                   recolour=None, keep=None, under=False, note=None):
        """Another game's own voxel model (Ion Fury's pickup voxels inside fury.grp, extracted from the player's
        install into the game cache: build_recipes.game_voxels), with the arguments of vd(). Those KVX files already
        follow the kit's convention (x from the muzzle, y to the left, z down, one sprite pixel per voxel), so with
        centre_y the voxel is pasted as it is, centred across its width on y = 0 like a traced model."""
        if getattr(self, 'game_voxels', None) is None:
            raise RuntimeError("the game's voxels are not available (EDUKE32_GAME_<GAME>)")
        root, game = self.game_voxels
        if centre_y and box is None:
            from kitbash import load
            w = load(root, name)['grid'].shape[1]
            at = (at[0], at[1] - (w - 1) // 2, at[2])
        p = self._piece(root, name, box, at, orient, flip, stretch, drop, recolour, keep, under, None, False)
        self._log('game_voxel', file=f'voxels/{name}.kvx', game=game, box=[list(b) for b in box] if box else None,
                  at=list(at), ops=p.log['ops'], recolour=recolour, note=note, voxels=int(p.occ.sum()),
                  credit=f'{game}: the game\'s own voxel model (the player\'s install)')
        return p.occ.shape

    def save_vox(self, path, x=None, y=None, z=None, display=None):
        """Write the model (or the voxels inside a box) as a MagicaVoxel .vox with the kit palette (vox.py):
        to look at it or edit it in MagicaVoxel, or to keep a piece as parts/<name>.vox. One palette row per
        material the model uses, in order of first use (at most 31). Voxel Duke pieces (baked colours) and
        materials past the 31st go to the plain-colour slots; never commit a file that holds baked colours.
        -> (model coordinates of the file's low x / low y / top corner, the palette rows' materials)."""
        import vox
        idx = np.argwhere(self.occ) - _ORG
        for ax, r in enumerate((x, y, z)):
            if r is not None:
                idx = idx[(idx[:, ax] >= _rng(r)[0]) & (idx[:, ax] <= _rng(r)[1])]
        if not len(idx):
            raise ValueError('nothing to save')
        lo, hi = idx.min(0), idx.max(0)
        g = np.zeros(tuple(hi - lo + 1), np.uint8)
        t = tuple((idx + _ORG).T)
        mat, fix, rgb = self.mat[t], self.fix[t], self.rgb[t]
        order = [self.names[i] for i in dict.fromkeys(int(v) for v in mat if v >= 0)][:31]
        disp = {n: (display or DISPLAY).get(n, tuple(int(v) for v in self.palette[self.ramps[n][len(self.ramps[n]) // 2]])) for n in order}
        pal = vox.kit_palette(order, disp)
        free = list(range(1 + 8 * len(order), 256))
        plain = {}
        out = np.zeros(len(idx), np.uint8)
        for i in range(len(idx)):
            name = self.names[mat[i]] if mat[i] >= 0 else None
            if name in order:
                out[i] = vox.slot(order, name, fix[i])
                continue
            if name is not None:
                ramp = self.ramps[name]
                c = tuple(int(v) for v in self.palette[ramp[fix[i] if fix[i] >= 0 else len(ramp) // 2]])
            else:
                c = tuple(int(v) & 0xF8 for v in rgb[i])
            if c not in plain:
                if free:
                    plain[c] = free.pop(0)
                    pal[plain[c]] = c
                else:                              # out of slots: the nearest plain colour already there
                    ks = np.array(list(plain))
                    plain[c] = plain[tuple(ks[np.abs(ks - np.array(c)).sum(1).argmin()])]
            out[i] = plain[c]
        q = idx - lo
        g[q[:, 0], q[:, 1], hi[2] - lo[2] - q[:, 2]] = out
        vox.write_vox(path, g, pal)
        return lo, order

    def carve_inside(self, x, y, z, axis='y'):
        """Carve a box out of the INSIDE of the model without changing its outline seen along `axis` ('y': the
        side view a traced model owes to its sprite; 'z': the plan): a voxel goes only where the line through it
        along that axis keeps a voxel on both sides of the box. For chambers, slots, mouths and channels cut into
        a traced model. Returns the number of voxels removed."""
        ax = AX[axis] if 'AX' in globals() else {'x': 0, 'y': 1, 'z': 2}[axis]
        g = self._grid(x, y, z) + _ORG
        g = g[self.occ[tuple(g.T)]]
        if not len(g):
            return 0
        lo, hi = g[:, ax].min(), g[:, ax].max()
        o = np.moveaxis(self.occ, ax, 2)
        other = [i for i in range(3) if i != ax]
        before, after = o[:, :, :lo].any(2), o[:, :, hi + 1:].any(2)
        keep = before[g[:, other[0]], g[:, other[1]]] & after[g[:, other[0]], g[:, other[1]]]
        g = g[keep]
        self.occ[tuple(g.T)] = False
        self._log('carve_inside', x=list(_rng(x)), y=list(_rng(y)), z=list(_rng(z)), axis=axis)
        return len(g)

    # ---------------------------------------------------------------- sights
    def iron_sights(self, front, rear, depth=2, channel=True, zero_m=None, colour='black'):
        """Real iron sights on a traced model, cut and built ACROSS the width so the side view stays the sprite:
        front = dict(x=(x0, x1), top=row[, depth=rows]): a post one voxel thick on the centre line, its top on that row;
        rear = dict(x=(x0, x1), top=row): two posts either side of a one-voxel notch `depth` rows deep;
        channel: the centre line is cleared for those rows from the front sight to the back of the weapon (a carry
        handle's groove, a folded stock), wherever voxels remain on both sides to keep the outline; channel='line':
        a groove between the sights down to a row under the line from the notch's bottom to the post's top (a sprite whose slide
        stands higher than that line would hide the post).
        Put `top` on rows the sprite already has there and nothing is added to the outline: the sights are cut
        out of the sprite's own top rows. Marks sight_front / sight_rear (their tops are the sight line);
        zero_m = the range the line meets the shot."""
        m = self
        occ = m.occ

        def has(x, y, z):
            return bool(occ[x + _ORG[0], y + _ORG[1], z + _ORG[2]])

        def span(x, z):
            ys = np.nonzero(occ[x + _ORG[0], :, z + _ORG[2]])[0] - _ORG[1]
            return (int(ys.min()), int(ys.max())) if len(ys) else None

        xs_all = np.nonzero(occ.any((1, 2)))[0] - _ORG[0]
        fx, rx = front['x'], rear['x']
        # the front post: only the centre line stays; filled up to its top
        for x in range(fx[0], fx[1] + 1):
            for z in range(front['top'], front['top'] + front.get('depth', depth)):
                sp = span(x, z)
                if sp and sp != (0, 0):
                    m.box((x, x), (sp[0], -1), (z, z), None)
                    m.box((x, x), (1, sp[1]), (z, z), None)
                if not has(x, 0, z):
                    m.box((x, x), (0, 0), (z, z), colour, shade=5 if z == front['top'] else 2)
        # the rear sight: posts at y = -1 and 1 (and what the sprite has beyond them), the centre open
        for x in range(rx[0], rx[1] + 1):
            for z in range(rear['top'], rear['top'] + depth):
                for y in (-1, 1):
                    if not has(x, y, z):
                        m.box((x, x), (y, y), (z, z), colour, shade=2)
                m.box((x, x), (0, 0), (z, z), None)
        if channel == 'line':
            # a sighting groove: between the sights the centre line is cleared down to the line from the rear
            # notch's bottom to the front post's top, so a slide drawn higher than that line (a sprite drawn muzzle
            # low, levelled by pitch_deg) does not hide the post; only where voxels remain on both sides
            x0, z0 = rx[0], rear['top'] + depth
            x1, z1 = fx[1], front['top']
            for x in range(x1 + 1, x0):
                line = z1 + (z0 - z1) * (x - x1) / (x0 - x1)
                for z in range(int(np.floor(line)) + 2):        # a row under the line: the post shows whole
                    sp = span(x, z)
                    if sp and has(x, 0, z) and sp[0] < 0 < sp[1]:
                        m.box((x, x), (0, 0), (z, z), None)
        elif channel:
            rows = range(min(front['top'], rear['top']), rear['top'] + depth)
            for x in range(fx[1] + 1, int(xs_all.max()) + 1):
                if rx[0] <= x <= rx[1]:
                    continue
                for z in rows:
                    sp = span(x, z)
                    if sp and has(x, 0, z) and (sp[0] < 0 or sp[1] > 0):
                        wide = 1 if x > rx[1] and sp[0] <= -2 and sp[1] >= 2 else 0     # behind the rear sight: three wide
                        m.box((x, x), (-wide, wide), (z, z), None)
        m.mark('sight_front', x=fx, y=(0, 0), z=(front['top'], front['top']))
        m.mark('sight_rear', x=rx, y=(-1, 1), z=(rear['top'], rear['top']))
        if zero_m:
            m.option(sight_zero_m=zero_m)

    # ---------------------------------------------------------------- marks
    def mark(self, name, x=None, y=None, z=None):
        """Named box for the builder: 'grip' (required: the voxels the trigger hand wraps), 'trigger',
        'muzzle' (region whose front-most slab is the muzzle), 'support' (off-hand hold), 'flash2' ..."""
        self.marks[name] = {a: _rng(v) for a, v in (('x', x), ('y', y), ('z', z)) if v is not None}

    def option(self, **kw):
        """Builder options: handlebar=True, grip_axis=(dx, dz), flash_colours=((core rgb), (outer rgb)),
        support='v6', muzzle='v6', length_m=..., scale_axis=2, palm_grid=..."""
        self.options.update(kw)

    # ---------------------------------------------------------------- shading and export
    def bounds(self):
        idx = np.argwhere(self.occ) - _ORG
        return idx.min(0), idx.max(0)

    def _shade(self):
        """Palette index per voxel (the Voxel Duke look, see the module docstring)."""
        from scipy import ndimage
        from kvx import fill_solid
        idx = np.argwhere(self.occ)
        lo, hi = idx.min(0), idx.max(0) + 1
        sl = tuple(slice(max(0, a - 3), b + 3) for a, b in zip(lo, hi))
        occ = self.occ[sl]
        solid = fill_solid(occ)
        f = solid.astype(float)
        g1 = ndimage.gaussian_filter(f, 1.1)
        gx, gy, gz = np.gradient(g1)
        n = -np.stack([gx, gy, gz], -1)
        n /= np.maximum(np.linalg.norm(n, axis=-1, keepdims=True), 1e-6)
        ao = ndimage.gaussian_filter(f, 2.0)
        # light from above (z up = -z), a little from the front (-x); both sides alike
        b = 0.50 + 0.36 * (-n[..., 2]) + 0.07 * (-n[..., 0]) + 0.05 * np.abs(n[..., 1])
        b += (0.5 - ao) * 0.55                          # convex edges lighter, creases darker
        # the lower outline of the side view: one step darker, like the sprites' outlines
        low_xy = np.where(solid, np.arange(solid.shape[2])[None, None, :], -1).max(2)    # lowest voxel per column
        low_x = low_xy.max(1)                                                            # the side view's lower edge
        X, Y = np.nonzero((low_xy >= 0) & (low_xy == low_x[:, None]))
        edge = np.zeros_like(solid)
        edge[X, Y, low_xy[X, Y]] = True
        b = b - 0.10 * edge
        h = (np.indices(occ.shape).transpose(1, 2, 3, 0) * np.array([73856093, 19349663, 83492791])).sum(-1)
        noise = ((h ^ (h >> 13)) % 1000) / 1000.0 - 0.5
        out = np.full(occ.shape, -1, np.int16)
        inner = ndimage.binary_erosion(occ)
        soft = ndimage.gaussian_filter(noise, 1.3)
        soft = soft / max(1e-6, float(np.abs(soft).max()))
        mat, fix = self.mat[sl], self.fix[sl]
        for i, name in enumerate(self.names):
            ramp = np.array(self.ramps[name])
            m = occ & (mat == i)
            if not m.any():
                continue
            if name in self.ranked:                 # even use of the ramp's steps, darkest lighting -> step 0
                key = b[m] + soft[m] * 0.16 + noise[m] * 0.02   # ties: soft blotches, like a sprite's mottle
                surf = (occ & ~inner)[m]
                order = np.sort(key[surf]) if surf.any() else np.sort(key)
                q = np.searchsorted(order, key, side='right') / max(1, len(order))
                step = np.clip((q * len(ramp)).astype(int), 0, len(ramp) - 1)
            else:
                v = b[m] * (len(ramp) - 1) + noise[m] * (0.55 + NOISY.get(name, 0.0))
                step = np.clip(np.round(v), 0, len(ramp) - 1).astype(int)
            fx = fix[m]
            step = np.where(fx >= 0, np.clip(fx, 0, len(ramp) - 1), step)
            out[m] = ramp[step]
        baked = occ & (mat < 0)
        if baked.any():
            from kitbash import nearest_index
            out[baked] = nearest_index(self.rgb[sl][baked], self.palette[:255])
        return out, sl

    def export(self):
        """-> (read_kvx-like dict, marks shifted into its indices, glow mask)."""
        from scipy import ndimage
        from kvx import fill_solid
        if not self.occ.any():
            raise ValueError('empty model')
        pal_idx, sl = self._shade()
        occ = self.occ[sl]
        idx = np.argwhere(occ)
        lo, hi = idx.min(0), idx.max(0) + 1
        crop = tuple(slice(a, b) for a, b in zip(lo, hi))
        g = np.where(occ, pal_idx, -1)[crop].astype(np.int16)
        solid = fill_solid(g >= 0)
        _, ind = ndimage.distance_transform_edt(g < 0, return_indices=True)
        g = np.where(solid, g[tuple(ind)], -1).astype(np.int16)
        origin = np.array([s.start for s in sl]) + lo - _ORG            # model coords of grid cell (0,0,0)
        marks = {}
        for name, box in self.marks.items():
            marks[name] = {a: (max(0, v[0] - int(origin[i])), min(g.shape[i] - 1, v[1] - int(origin[i])))
                           for i, a in enumerate('xyz') if (v := box.get(a)) is not None}
        glow = self.glowm[sl][crop].copy()
        for name in self.options.get('glow_materials', []):
            if name in self.names:
                glow |= (self.mat[sl][crop] == self.names.index(name)) & occ[crop]
        glow &= solid
        k = dict(grid=g, solid=solid, palette=self.palette, size=tuple(int(v) for v in g.shape),
                 pivot=tuple(float(v) / 2 for v in g.shape), shift=(-origin).tolist())
        grp = np.where(solid, self.grp[sl][crop][tuple(ind)], 0)       # interior cells follow the nearest voxel
        k['groups'] = [(name, grp == i) for i, name in enumerate(self.groups) if i and (grp == i).any()]
        k['anim'] = {n: dict(v) for n, v in self.anim.items()}
        k['anim_alt'] = {n: dict(v) for n, v in self.anim_alt.items()}
        return k, marks, glow
