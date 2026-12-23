#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Fast held-weapon model viewer: the game's own VR model path, no headset runtime, no level.

    tools/vr/modelview.py --pack PACK --out OUT [--weapons pistol,shotgun,vacation:chaingun]
                          [--views eye,side,top,left,back,thumb,pickup,rear] [--frame fire_03 ...]
                          [--compare base=work/shots/rb --compare vacation=work/shots/rv] [--watch]
                          [--hands aa:bombshell|amc:james|dt:knight]

Other games' sets: fury:, awol:, aa:, dt: (Demon Throne) and amc: (AMC Squad, on the eduke32-xr-amc build), each
loading that game's own data and the pack's overlay for it (docs/vr/MODELVIEW.md).

PACK is a built model pack: a pack folder (with vrpack.def) or a pack zip, e.g.
work/release-1.0c/make_release/eduke32-vr/vrpacks/voxel-original.zip. Or give the modeller's asset tree with
--assets ASSETS --pack-dir voxel-original: the pack is built from it with build_vr_pack.py (symlinks, under a
second) on each run, exactly as the game's launcher builds it.

The binary (eduke32-xr, -vrmodelview SPEC: G_XRModelView in source/duke3d/src/vr.cpp) starts as the
flat game does, loads the pack's DEF and hand rig the normal way, then draws each weapon's model with the
VR held-model code (palm tag on the controller grip, the rig's hold pose for the trigger hand and the
support pose for the off hand, skinned hand shells) for synthetic head/controller poses, writes the views
and exits. Life's a Beach weapons (vacation:NAME) load vacation.grp so the pack's add-on overlay applies;
each game set runs in its own process, in parallel.

Views (default all): the lab's mkscene2 poses with the lab's left-eye field of view, so a view matches a
lab capture of the same name (eye = the lab's "fp"): eye, side, top, left, back, thumb; and auto-framed
close views: pickup (the weapon alone from its left, muzzle left, as the pickup sprite shows it; the
sprite is put beside it and the silhouette IoU reported), rear (grip, thumb and forearm from behind),
under (from below). --frame NAME adds eye and side views of that model frame (fire_NN, reload_NN, alt_NN).

Output: OUT/<weapon>-<view>.png, OUT/<weapon>.png (sheet with the numbers), OUT/<weapon>.txt (the
engine's report: frames, tags in metres, hold and support, measured angles), OUT/summary.json.

GPU safety: everything runs in bwrap with a bare /dev (no /dev/dri, no /dev/nvidia*), a private /tmp,
PID and network namespace, Mesa llvmpipe only, under a private Xvfb; the tool refuses to run if any GPU
device node is visible inside, and audits the game's and Xvfb's mapped libraries and open files while
they run (as software_xr_lab.py does). It never needs the lab lock.
"""
import argparse
import json
import os
import select
import shutil
import struct
import subprocess
import sys
import time
from pathlib import Path
import resource as _resource
# No core dumps from anything this tool starts: lab teardown crashes wrote 100+ MB cores each into
# /var/lib/systemd/coredump and filled the disk. Children inherit the limit (systemd-coredump honours it).
try:
    _resource.setrlimit(_resource.RLIMIT_CORE, (0, 0))
except (ValueError, OSError):
    pass

HERE = Path(__file__).resolve().parent
REPO = HERE.parent.parent

# name -> (native weapon number, held model tile, pickup sprite tile (spritematch.py))
WEAPONS = {'pistol': (1, 21, 21), 'shotgun': (2, 30022, 28), 'chaingun': (3, 30023, 22), 'rpg': (4, 30024, 23),
           'pipebomb': (5, 30025, 26), 'shrinker': (6, 30026, 25), 'devastator': (7, 30027, 29),
           'tripbomb': (8, 30028, 27), 'freezer': (9, 30029, 24), 'detonator': (10, 30030, -1),
           'expander': (11, 30031, 32), 'flamethrower': (12, 30032, 5134)}
ADDONS = {'vacation': 'vacation.grp', 'dukedc': 'dukedc.grp', 'nwinter': 'nwinter.grp'}
# Games on EDuke32, started as eduke32-vr-play starts them (the pack's game overlay / AA set loads with them):
# install folder option, default folder, main data file.
GAMES = {'fury': ('--fury-dir', Path.home() / '.local/share/Steam/steamapps/common/Ion Fury', 'fury.grp'),
         'serioustc': ('--serioustc-dir', Path.home() / 'LargeGames/Games/EDuke VR/serioustc/SERIOUSTC',
                       'DATA/SS3DCONS/SS3DVARS.CON'),
         'awol': ('--awol-dir', Path.home() / 'LargeGames/Games/awol', 'awol.grp'),
         'aa': ('--aa-dir', Path.home() / 'LargeGames/Games/alien_armageddon_566', 'AA.grp'),
         'dt': ('--dt-dir', Path.home() / 'LargeGames/Games/demon_throne_303/Demon Throne v3.03', 'WGR2.grp'),
         'amc': ('--amc-dir', Path.home() / 'LargeGames/Games/amcsquad_522/AMCSquad-EP5-5.2.2', 'AMCSQUAD.GRP')}
# The game's VR profile folder (package/vr/games/<folder>) where it is not named like the set.
PROFILE = {'dt': 'demonthrone'}
# Sets whose player picks a character with its own hands (a bare --hands NAME applies to these).
CHARACTER_SETS = ('aa', 'amc', 'dt')
# work/vx2/mkscene2.py, the lab's close looks: [x, y, z, yaw, pitch, roll] (smoke_xr_scene.py quat()).
GRIP = [0.15, 1.30, -0.40, 0, 0, 0]
OFFHAND = [-0.45, 0.9, 0.1, 0, 0, 0]
LAB_VIEWS = {'eye': [0, 1.62, 0.0, 0, -28, 0], 'side': [0.62, 1.33, -0.42, 90, 0, 0],
             'top': [0.15, 1.85, -0.36, 0, -88, 0], 'left': [-0.32, 1.36, -0.42, -90, -5, 0],
             'thumb': [-0.08, 1.31, -0.44, -90, -3, 0], 'back': [0.15, 1.36, 0.25, 0, -6, 0]}
LAB_NAMES = {'eye': 'fp'}   # lab capture names that differ
LAB_FOV = [-0.74, 0.74, 0.78, -0.78]   # the lab's remote HMD (OpenXR angles, radians)
# Auto-framed views: (yaw, pitch, vertical field of view in degrees, hands)
ORBIT_VIEWS = {'pickup': (-90, 0, 10, 0), 'rear': (0, -12, 16, 1), 'under': (-30, 70, 16, 1)}
# Down the sights: the eye on the sight line (iron sights) or the scope's axis, metres behind it, field of view.
SIGHT_VIEWS = {'sights': ('sights', .25, 24), 'scope': ('scope', .07, 24)}
DEFAULT_VIEWS = list(LAB_VIEWS) + list(ORBIT_VIEWS)
# Hardware drivers (vendor-neutral libGL/libEGL dispatch is fine; the vendor libraries are not):
# NVIDIA's GLX/EGL vendor libraries are libGLX_nvidia / libEGL_nvidia, hence '_nvidia'.
FORBIDDEN = ('libnvidia', '_nvidia', 'libcuda', 'libvulkan_intel', 'libvulkan_radeon', 'libvulkan_nouveau', 'libvulkan_amd',
             'libvulkan_dzn', 'libanv', 'libradv')
KEY = (255, 0, 255)
BACKGROUND = (58, 60, 66)


class Refused(RuntimeError):
    pass


def gpu_visible():
    return Path('/dev/dri').exists() or any(Path('/dev').glob('nvidia*'))


def parse():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--pack', type=Path, help='built pack folder or zip')
    p.add_argument('--assets', type=Path, help='duke-vr-assets tree to build the pack from (with --pack-dir)')
    p.add_argument('--pack-dir', default='voxel-original', help='pack directory inside --assets')
    p.add_argument('--out', type=Path, required=True)
    p.add_argument('--weapons', default='pistol,shotgun,chaingun,vacation:chaingun',
                   help='comma list: NAME, ADDON:NAME (vacation, dukedc, nwinter) or tile=N (a held-model tile)')
    p.add_argument('--views', default=','.join(DEFAULT_VIEWS))
    p.add_argument('--scope-for', default='', help='also capture the scope view on these comma-separated SET:NAME holds')
    p.add_argument('--frame', action='append', default=[], help='extra model frame to show (eye + side)')
    p.add_argument('--grp', type=Path, default=Path.home() / '.config/eduke32/DUKE3D.GRP')
    p.add_argument('--binary', type=Path, default=REPO / 'eduke32-xr')
    p.add_argument('--binary-amc', type=Path, default=REPO / 'eduke32-xr-amc', help='the AMC Squad engine build (amc: set)')
    p.add_argument('--hands', action='append', default=[],
                   help='a character\'s own hands: NAME for the aa, amc and dt sets of the run, or SET:NAME (aa:bombshell, '
                        'amc:james, dt:gunslinger); SET:list shows the names a set has')
    for game, (option, folder, _) in GAMES.items():
        p.add_argument(option, type=Path, default=folder, help=f'{game} install folder')
    p.add_argument('--size', default='1280x800', help='image size (the lab captures are 1280x800)')
    p.add_argument('--shade', type=int, default=0, help='model shade (the game uses the player sector\'s, up to 24)')
    p.add_argument('--trigger', type=float, default=0.0, help='trigger pull 0..1 (index finger curl)')
    p.add_argument('--offset', default='0,0,0', help='X,Y,Z metres added to the controller and every lab head pose '
                   '(moves the whole scene by less than a Build unit: the game rounds positions to whole units)')
    p.add_argument('--left-hand', action='store_true', help='hold the weapons in the left hand')
    p.add_argument('--no-support', action='store_true', help='no off-hand support grip on two-handed models')
    p.add_argument('--offhand', action='store_true', help='draw the off hand relaxed at the lab\'s controller spot '
                   'when it does not support the weapon (as the lab captures show it)')
    p.add_argument('--compare', action='append', default=[], help='SET=DIR of lab captures (SET base, vacation...)')
    p.add_argument('--watch', action='store_true', help='re-render whenever the pack (or assets) change')
    p.add_argument('--keep-ppm', action='store_true')
    p.add_argument('--timeout', type=float, default=180)
    p.add_argument('--_inside', action='store_true', help=argparse.SUPPRESS)
    return p.parse_args()


def frame_label(frame):
    return frame.replace(':', '')   # hud:5153 -> hud5153 in file names


def weapon_list(text):
    """-> items: set (base, an add-on or a game), label, name, what (the engine's model spec), sprite.

    NAME / ADDON:NAME for the base weapons; gear=shield / shieldguard / boot / bootN (worn gear: the set's shield on
    the off hand, its kick boot, character N's boot); for any set also hold:NAME, i.e. a bare name the set's hand rig
    holds as hold_NAME (e.g. fury:loverboy, aa:glock, awol:beretta), hud=N (the model and frame HUD tile N
    shows) or tile=N; a /N suffix names the pickup sprite tile to compare (fury:loverboy/210)."""
    out = []
    for item in [w.strip() for w in text.split(',') if w.strip()]:
        prefix, _, name = item.rpartition(':')
        if prefix and prefix not in ADDONS and prefix not in GAMES:
            raise SystemExit(f'modelview: unknown set {prefix!r} (add-ons: {", ".join(ADDONS)}; games: {", ".join(GAMES)})')
        name, _, sprite_text = name.partition('/')
        sprite = int(sprite_text) if sprite_text else -1
        dash = f'{prefix}-' if prefix else ''
        if name == 'list':   # only the set's list file (held models by hold name, HUD-tile map)
            what, label = None, f'{dash}list'
        elif name.startswith('tile='):
            what, label = name[5:], f'{dash}tile{name[5:]}'
        elif name.startswith('fat='):   # a tile's solid pickup (the engine's vr_fatsprites fallback)
            what, label = f'fat:{name[4:]}', f'{dash}fat{name[4:]}'
            sprite = int(name[4:]) if sprite < 0 else sprite
        elif name.startswith('gear='):   # worn gear: gear=shield, gear=shieldguard, gear=boot, gear=bootN (character N's)
            g = name[5:]
            spec = {'shield': 'shield', 'shieldguard': 'shield-guard', 'boot': 'boot'}.get(g)
            if spec is None and g.startswith('boot') and g[4:].isdigit():
                spec = f'boot={g[4:]}'
            if spec is None:
                raise SystemExit(f'modelview: bad gear {item!r} (shield, shieldguard, boot, bootN)')
            what, label = f'gear:{spec}', f'{dash}gear-{g}'
        elif name.startswith('hud='):
            what, label = f'hud:{name[4:]}', f'{dash}hud{name[4:]}'
        elif name in WEAPONS and prefix not in GAMES:
            _, tile, stock = WEAPONS[name]
            what, label = str(tile), f'{dash}{name}'
            sprite = stock if sprite < 0 else sprite   # an add-on's GRP carries its own pickup art on the stock tile
        elif name.replace('_', '').isalnum():
            what, label = f'hold:{name}', f'{dash}{name}'
        else:
            raise SystemExit(f'modelview: bad weapon {item!r}')
        out.append(dict(set=prefix or 'base', label=label, name=name, what=what, sprite=sprite))
    return out


def apply_hands(items, hands):
    """--hands NAME (every game set) / SET:NAME: each item's 'hands', its label suffixed with the name."""
    chosen = {}
    for h in hands:
        prefix, _, name = h.rpartition(':')
        if prefix and prefix not in GAMES:
            raise SystemExit(f'modelview: --hands {h}: {prefix!r} is not a game set ({", ".join(GAMES)})')
        if not name.replace('_', '').isalnum():
            raise SystemExit(f'modelview: bad --hands {h!r}')
        for game in ([prefix] if prefix else CHARACTER_SETS):
            chosen[game] = name
    for item in items:
        item['hands'] = chosen.get(item['set'], '')
        if item['hands'] and item['what']:
            item['label'] += f'-{item["hands"]}'
    return items


# ---------------------------------------------------------------- outside the sandbox

def prepare_pack(args, root):
    """-> (pack name, seconds). Pack files land in OUT/.mv/root/vrpacks (bound into the sandbox)."""
    vrpacks = root / 'vrpacks'
    if vrpacks.is_symlink() or vrpacks.is_file():
        vrpacks.unlink()
    if vrpacks.exists():
        shutil.rmtree(vrpacks)
    vrpacks.mkdir(parents=True)
    start = time.monotonic()
    if args.assets:
        result = subprocess.run([sys.executable, str(REPO / 'package/vr/build_vr_pack.py'), str(args.assets.resolve()),
                                 args.pack_dir, str(vrpacks)], capture_output=True, text=True)
        if result.returncode:
            raise SystemExit(f'modelview: build_vr_pack failed: {result.stderr.strip() or result.stdout.strip()}')
        built = [p for p in vrpacks.iterdir()]
        if len(built) != 1:
            raise SystemExit(f'modelview: build_vr_pack made {built}')
        return built[0].name, time.monotonic() - start
    pack = args.pack.resolve()
    if pack.is_file() and pack.suffix == '.zip':
        (vrpacks / pack.name).symlink_to(pack)
        return pack.stem, 0.0
    if (pack / 'vrpack.def').is_file():
        (vrpacks / pack.name).symlink_to(pack)
        return pack.name, 0.0
    raise SystemExit(f'modelview: {pack} is neither a pack folder (vrpack.def) nor a pack zip')


def sandbox_command(out, extra_ro):
    command = ['bwrap', '--ro-bind', '/', '/', '--dev', '/dev', '--proc', '/proc', '--tmpfs', '/tmp',
               '--tmpfs', '/run/user', '--unshare-pid', '--unshare-net', '--die-with-parent']
    for path in extra_ro:   # inputs under /tmp would be hidden by the private /tmp
        if str(path).startswith('/tmp/') and path.exists():
            command += ['--ro-bind', str(path), str(path)]
    command += ['--bind', str(out), str(out), '--chdir', str(out), '--clearenv']
    for name in ('PATH', 'LANG', 'LC_ALL', 'HOME'):
        if name in os.environ:
            command += ['--setenv', name, os.environ[name]]
    return command


def run_once(args, out):
    inputs = [p.resolve() for p in (args.pack, args.assets, args.grp, args.binary) if p]
    inner = [sys.executable, '-I', str(Path(__file__).resolve()), '--_inside', '--out', str(out)]
    for key in ('weapons', 'views', 'size', 'shade', 'trigger', 'timeout', 'offset', 'pack_dir', 'scope_for'):
        inner.append(f'--{key.replace("_", "-")}={getattr(args, key)}')   # '=': values may start with '-'
    # The pack is built (--assets) or linked inside the sandbox, where only OUT is writable.
    inner += ['--assets', str(args.assets.resolve())] if args.assets else ['--pack', str(args.pack.resolve())]
    for f in args.frame:
        inner += ['--frame', f]
    for c in args.compare:
        s, _, d = c.partition('=')
        inner += ['--compare', f'{s}={Path(d).resolve()}']
        inputs.append(Path(d).resolve())
    inner += ['--grp', str(args.grp.resolve()), '--binary', str(args.binary.resolve()), '--binary-amc', str(args.binary_amc.resolve())]
    inputs.append(args.binary_amc.resolve())
    for h in args.hands:
        inner += ['--hands', h]
    for game, (option, _, _) in GAMES.items():
        folder = getattr(args, option[2:].replace('-', '_'))
        inner.append(f'{option}={folder.resolve()}')
        inputs.append(folder.resolve())
    inner += [flag for flag, on in (('--no-support', args.no_support), ('--left-hand', args.left_hand), ('--offhand', args.offhand),
                                    ('--keep-ppm', args.keep_ppm)) if on]
    start = time.monotonic()
    result = subprocess.run(sandbox_command(out, inputs) + inner)
    summary_path = out / 'summary.json'
    if summary_path.exists():
        summary = json.loads(summary_path.read_text())
        summary['wall_seconds_with_sandbox'] = round(time.monotonic() - start, 2)
        summary_path.write_text(json.dumps(summary, indent=1))
        print(f'modelview: {summary["wall_seconds_with_sandbox"]:.1f} s in all (pack build '
              f'{summary.get("pack_build_seconds", 0):.1f} s) -> {out}', flush=True)
    return result.returncode


def signature(paths):
    newest, count = 0.0, 0
    for base in paths:
        for dirpath, _, files in os.walk(base, followlinks=True):
            if '.git' in dirpath or '.mv' in dirpath:
                continue
            for f in files:
                try:
                    newest = max(newest, os.stat(os.path.join(dirpath, f)).st_mtime)
                    count += 1
                except OSError:
                    pass
    return newest, count


def outside(args):
    if not args.pack and not args.assets:
        raise SystemExit('modelview: give --pack PACK or --assets ASSETS [--pack-dir NAME]')
    if not args.binary.is_file():
        raise SystemExit(f'modelview: no binary {args.binary} (build eduke32-xr first)')
    if any(i['set'] == 'amc' for i in weapon_list(args.weapons)) and not args.binary_amc.is_file():
        raise SystemExit(f'modelview: AMC Squad needs its engine build {args.binary_amc} (make ... AMCSQUAD=1, --binary-amc)')
    if not shutil.which('bwrap') or not shutil.which('Xvfb'):
        raise SystemExit('modelview: needs bwrap and Xvfb')
    apply_hands(weapon_list(args.weapons), args.hands)   # validate early
    out = args.out.resolve()
    if ' ' in str(out):
        raise SystemExit('modelview: the output path must not contain spaces')
    if out.is_dir() and any(out.iterdir()) and not (out / '.mv').is_dir():
        raise SystemExit(f'modelview: {out} is not empty and not an earlier modelview output (it would overwrite '
                         'files named like the views, e.g. lab captures): give a new or empty folder')
    out.mkdir(parents=True, exist_ok=True)
    (out / '.mv').mkdir(exist_ok=True)
    code = run_once(args, out)
    if not args.watch:
        return code
    watched = [(args.assets / args.pack_dir) if args.assets else args.pack]
    watched = [p.resolve() for p in watched]
    last = signature(watched)
    print(f'modelview: watching {", ".join(map(str, watched))} (Ctrl+C to stop)', flush=True)
    try:
        while True:
            time.sleep(0.5)
            now = signature(watched)
            if now != last:
                time.sleep(0.5)   # let a writer finish
                last = signature(watched)
                run_once(args, out)
    except KeyboardInterrupt:
        return 0


# ---------------------------------------------------------------- inside the sandbox

def descendants(roots):
    parent_of = {}
    for entry in Path('/proc').iterdir():
        if entry.name.isdigit():
            try:
                parent_of[int(entry.name)] = int((entry / 'stat').read_text().rsplit(') ', 1)[1].split()[1])
            except (OSError, IndexError, ValueError):
                pass
    found, changed = set(roots), True
    while changed:
        changed = False
        for pid, parent in parent_of.items():
            if parent in found and pid not in found:
                found.add(pid)
                changed = True
    return found


def audit(pids):
    """software_xr_lab.py's audit: no GPU device nodes, no hardware driver mapped or opened."""
    if gpu_visible():
        raise Refused('GPU device nodes are visible inside the sandbox')
    for pid in descendants(pids):
        proc = Path('/proc') / str(pid)
        try:
            maps = (proc / 'maps').read_text(errors='replace').lower()
            fds = list((proc / 'fd').iterdir())
        except OSError:
            continue
        if any(token in maps for token in FORBIDDEN):
            raise Refused(f'pid {pid} mapped a hardware GPU driver')
        for fd in fds:
            try:
                target = os.readlink(fd)
            except OSError:
                continue
            if '/dev/dri' in target or '/dev/nvidia' in target:
                raise Refused(f'pid {pid} opened a GPU device: {target}')


def write_map(path):
    """One square sector around the origin, 85 m wide and 1.4 km tall: room for any view."""
    r, z = 16384, 1 << 22
    sector = struct.pack('<hhiiHHhhbBBBhhbBBBBBhhh', 0, 4, -z, z, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1)
    corners = [(-r, -r), (r, -r), (r, r), (-r, r)]
    walls = b''.join(struct.pack('<iihhhHhhbBBBBBhhh', x, y, (i + 1) % 4, -1, -1, 0, 0, 0, 0, 0, 8, 8, 0, 0, 0, 0, -1)
                     for i, (x, y) in enumerate(corners))
    header = struct.pack('<iiiihhh', 7, 0, 0, 0, 0, 0, 1)
    path.write_bytes(header + sector + struct.pack('<h', 4) + walls + struct.pack('<h', 0))


def spec_text(args, out_dir, items, width, height):
    lines = [f'size {width} {height}', f'out {out_dir}', f'list {out_dir}/{items[0]["set"]}-list.txt', 'map modelview.map', f'shade {args.shade}',
             f'hand {0 if args.left_hand else 1}',
             'eye left', 'ipd 0.063', f'key {KEY[0]} {KEY[1]} {KEY[2]}']
    if items[0].get('hands'):
        lines.append(f'hands {items[0]["hands"]}')
    views = [v.strip() for v in args.views.split(',') if v.strip()]
    scoped = set(args.scope_for.split(','))
    shift = [float(v) for v in args.offset.split(',')]
    if len(shift) != 3:
        raise SystemExit('modelview: --offset takes X,Y,Z')
    moved = lambda pose: [pose[0] + shift[0], pose[1] + shift[1], pose[2] + shift[2]] + list(pose[3:])  # noqa: E731
    for item in [i for i in items if i['what']]:
        extra = ['scope'] if f"{item['set']}:{item['name']}" in scoped and 'scope' not in views else []
        frames = [('rest', item['label'], views + extra)] + [(f, f'{item["label"]}@{frame_label(f)}',
                                                       [v for v in ('eye', 'side') if v in views] or ['eye']) for f in args.frame]
        for frame, label, frame_views in frames:
            lines += [f'weapon {label} {item["what"]} {frame}', 'grip ' + ' '.join(map(str, moved(GRIP))),
                      f'support {0 if args.no_support else 1}', f'trigger {args.trigger}']
            if args.offhand:
                lines.append('offhand ' + ' '.join(map(str, moved(OFFHAND))))
            if item['sprite'] >= 0 and frame == 'rest' and 'pickup' in frame_views:
                lines.append(f'sprite {item["sprite"]}')
            for v in frame_views:
                if v in LAB_VIEWS:
                    lines.append(f'view {v} head ' + ' '.join(map(str, moved(LAB_VIEWS[v]) + LAB_FOV)) + ' 1')
                elif v in SIGHT_VIEWS:
                    kind, relief, fov = SIGHT_VIEWS[v]
                    lines.append(f'view {v} {kind} {relief} {fov} 1')
                elif v.startswith(('sights:', 'scope:')) and len(v.split(':')) == 3:   # sights:RELIEF:FOV
                    kind, relief, fov = v.split(':')
                    lines.append(f'view {v.replace(":", "_")} {kind} {float(relief)} {float(fov)} 1')
                elif v in ORBIT_VIEWS:
                    yaw, pitch, fov, hands = ORBIT_VIEWS[v]
                    lines.append(f'view {v} orbit {yaw} {pitch} {fov} {hands}')
                elif v.startswith('head:') and len(v.split(':')) == 7:   # head:X:Y:Z:YAW:PITCH:ROLL, the lab's eye
                    pose = [float(x) for x in v.split(':')[1:]]
                    lines.append(f'view {v.replace(":", "_")} head ' + ' '.join(map(str, moved(pose) + LAB_FOV)) + ' 1')
                elif v.startswith('orbit:') and len(v.split(':')) == 5:   # orbit:YAW:PITCH:FOV:HANDS
                    yaw, pitch, fov, hands = (float(x) for x in v.split(':')[1:])
                    lines.append(f'view {v.replace(":", "_")} orbit {yaw} {pitch} {fov} {int(hands)}')
                else:
                    raise SystemExit(f'modelview: unknown view {v!r} (known: {", ".join(DEFAULT_VIEWS + list(SIGHT_VIEWS))})')
    return '\n'.join(lines) + '\n'


# Mesa software rendering only, for every process (Xvfb's GLX too: without these it loads NVIDIA's EGL).
SOFTWARE_GL = {'LIBGL_ALWAYS_SOFTWARE': '1', 'GALLIUM_DRIVER': 'llvmpipe', '__GLX_VENDOR_LIBRARY_NAME': 'mesa',
               '__EGL_VENDOR_LIBRARY_FILENAMES': '/usr/share/glvnd/egl_vendor.d/50_mesa.json',
               'VK_LOADER_LAYERS_DISABLE': '~implicit~'}


def start_xvfb(work):
    Path('/tmp/.X11-unix').mkdir(mode=0o1777, exist_ok=True)   # the sandbox's private /tmp
    os.chmod('/tmp/.X11-unix', 0o1777)
    read, write = os.pipe()
    xvfb = subprocess.Popen(['Xvfb', '-displayfd', str(write), '-screen', '0', '1920x1200x24', '-nolisten', 'tcp', '-noreset',
                             '-ac'], pass_fds=(write,), env=dict(os.environ, **SOFTWARE_GL),
                            stdout=subprocess.DEVNULL, stderr=(work / 'xvfb.log').open('w'))
    os.close(write)
    # Read up to the newline and keep the pipe open while Xvfb runs: Xvfb may write the number and the newline
    # separately, and a closed pipe makes its second write fatal ("Cannot write display number").
    text, limit = b'', time.monotonic() + 10
    while not text.endswith(b'\n') and time.monotonic() < limit:
        ready, _, _ = select.select([read], [], [], max(0.0, limit - time.monotonic()))
        chunk = os.read(read, 16) if ready else b''
        if not chunk:
            break
        text += chunk
    xvfb.displayfd = read   # closed with the process (the sandbox ends)
    number = text.decode().strip()
    if not number.isdigit():
        xvfb.kill()
        raise RuntimeError('Xvfb did not start')
    return xvfb, f':{number}'


def run_set(args, out, set_name, items, display, width, height, procs):
    work = out / '.mv' / f'run-{set_name}'
    if work.exists():
        shutil.rmtree(work)
    (work / 'grp').mkdir(parents=True)
    write_map(work / 'modelview.map')
    config = f'[Screen Setup]\nScreenBPP = 32\nScreenHeight = {height}\nScreenMode = 0\nScreenWidth = {width}\n'
    (work / 'eduke32.cfg').write_text(config)
    grp = args.grp
    (work / 'grp' / grp.name).symlink_to(grp)
    # The game data, as eduke32-vr-play passes it (package/vr/games/<game> is the game's VR profile).
    data = ['-j', str(work / 'grp'), '-gamegrp', grp.name]
    if set_name in ADDONS:
        addon = grp.parent / ADDONS[set_name]
        if not addon.is_file():
            raise SystemExit(f'modelview: {set_name} needs {addon}')
        (work / 'grp' / addon.name).symlink_to(addon)
        data += ['-grp', addon.name]
    elif set_name == 'aa':
        folder = getattr(args, 'aa_dir')
        if not (folder / 'AA.grp').is_file():
            raise SystemExit(f'modelview: no AA.grp in {folder} (--aa-dir)')
        data += ['-j', str(folder), '-j', str(REPO / 'package/vr/aa566'), '-g', str(folder / 'AA.grp'), '-x', 'eduke32_vr_aa566.con']
    elif set_name in GAMES:
        folder = getattr(args, f'{set_name}_dir')
        main = GAMES[set_name][2]
        if not (folder / main).is_file():
            raise SystemExit(f'modelview: no {main} in {folder} ({GAMES[set_name][0]})')
        profile = REPO / 'package/vr/games' / PROFILE.get(set_name, set_name)
        if set_name == 'amc':
            # AMC Squad runs from its own folder and writes there (cfg, DATA/): a folder of links to the install.
            link = work / 'game'
            link.mkdir()
            for entry in sorted(folder.iterdir()):
                if entry.is_file() and entry.suffix.lower() in ('.cfg', '.ini'):
                    continue
                if entry.is_dir() and entry.name in ('DATA', 'savegames'):
                    shutil.copytree(entry, link / entry.name, symlinks=True)
                else:
                    (link / entry.name).symlink_to(entry)
            folder = link
        data = ['-j', str(folder)]
        if set_name == 'dt':
            data += ['-j', str(folder / 'WGR2')]   # its scripts include files from WGR2/ (as eduke32-vr-play)
        data += ['-j', str(profile)] if profile.is_dir() else []
        if set_name == 'amc' and (profile / 'amc_vr_fixes.con').is_file():
            data += ['-mx', 'amc_vr_fixes.con']
        if set_name == 'serioustc':
            data += ['-j', str(folder / 'DATA'), '-j', str(work / 'grp'), '-gamegrp', grp.name, '-h', 'ss3ddefs.def']
        else:
            data += ['-gamegrp', main]
    (work / 'spec.txt').write_text(spec_text(args, out, items, width, height))
    env = {'PATH': os.environ.get('PATH', '/usr/bin:/bin'), 'HOME': os.environ.get('HOME', str(work)), 'DISPLAY': display,
           'SDL_VIDEODRIVER': 'x11', 'SDL_AUDIODRIVER': 'dummy', 'XDG_SESSION_TYPE': 'x11',
           'WAYLAND_DISPLAY': 'modelview-no-wayland', 'XDG_RUNTIME_DIR': str(work), 'XDG_CONFIG_HOME': str(work),
           'XDG_CACHE_HOME': str(out / '.mv' / 'cache'), 'MESA_SHADER_CACHE_DIR': str(out / '.mv' / 'mesa-cache'),
           **SOFTWARE_GL, 'EDUKE32_TEST_PRIVATE_WINDOW': '1', 'EDUKE32_XR_MODELS': '1'}
    binary, cwd = args.binary, work
    if set_name == 'amc':
        binary, cwd = args.binary_amc, work / 'game'
        for name in ('eduke32.cfg', 'amcsquad.cfg'):
            (cwd / name).write_text(config)
    command = [str(binary), '-usecwd', '-nosetup', '-noautoload', '-nologo', '-ns', '-nm',
               '-j', str(out / '.mv' / 'root'), '-j', str(work), *data,
               '-vrpack', args.pack_name, '-vrmodelview', str(work / 'spec.txt')]
    log = (work / 'game.log').open('w')
    proc = subprocess.Popen(command, cwd=cwd, env=env, stdin=subprocess.DEVNULL, stdout=log, stderr=subprocess.STDOUT)
    procs.append(proc)
    return proc, work


def read_report(path):
    report = {}
    if not path.exists():
        return {'error': 'no report'}
    for line in path.read_text().splitlines():
        key, _, rest = line.partition(' ')
        if key == 'view':
            report.setdefault('views', {})[rest.split(' ', 1)[0]] = rest.split(' ', 1)[1] if ' ' in rest else ''
        elif key in report and key.endswith('_from'):   # one line per tag
            report[key] += '; ' + rest
        else:
            report[key] = rest
    return report


def to_png(ppm, png, keep):
    from PIL import Image
    import numpy as np
    image = np.asarray(Image.open(ppm).convert('RGB')).copy()
    mask = (image == KEY).all(2)
    image[mask] = BACKGROUND
    Image.fromarray(image).save(png)
    if not keep:
        ppm.unlink()
    return image, ~mask


def _best_overlap(a, b, reach=2):
    """IoU of two boolean silhouettes, the best over small shifts (both start at the top-left)."""
    import numpy as np
    H, W = max(a.shape[0], b.shape[0]) + 2 * reach, max(a.shape[1], b.shape[1]) + 2 * reach
    B = np.zeros((H, W), bool)
    B[reach:reach + b.shape[0], reach:reach + b.shape[1]] = b
    total_a, best = int(a.sum()), 0.0
    for dy in range(0, H - a.shape[0] + 1):
        for dx in range(0, W - a.shape[1] + 1):
            inter = int((B[dy:dy + a.shape[0], dx:dx + a.shape[1]] & a).sum())
            best = max(best, inter / max(1, total_a + int(B.sum()) - inter))
    return best


def pickup_panel(render, solid, sprite_ppm, png):
    """The weapon from its left beside the pickup sprite. The traced model is built level (bore along +X)
    while a pickup sprite may show the gun turned or from its other side: the silhouette is compared at
    the sprite's size over turns of -90..90 degrees and both sides; the best fit is reported (IoU and
    the sprite's turn) and the panel shows the render at that turn beside the sprite."""
    from PIL import Image
    import numpy as np
    sprite = np.asarray(Image.open(sprite_ppm).convert('RGB'))
    smask = ~(sprite == KEY).all(2)
    ys, xs = np.nonzero(solid)
    sy, sx = np.nonzero(smask)
    if not len(xs) or not len(sx):
        return None
    scrop = smask[sy.min():sy.max() + 1, sx.min():sx.max() + 1]
    rc = render[ys.min():ys.max() + 1, xs.min():xs.max() + 1].copy()
    mc = solid[ys.min():ys.max() + 1, xs.min():xs.max() + 1]
    rc[~mc] = BACKGROUND

    def fit(flip, angle):
        m = Image.fromarray((mc[:, ::-1] if flip else mc).astype(np.uint8) * 255).rotate(angle, Image.NEAREST, expand=True)
        m = np.asarray(m) > 127
        yy, xx = np.nonzero(m)
        m = m[yy.min():yy.max() + 1, xx.min():xx.max() + 1]
        h = max(1, round(m.shape[0] * scrop.shape[1] / m.shape[1]))
        small = np.asarray(Image.fromarray(m.astype(np.uint8) * 255).resize((scrop.shape[1], h), Image.NEAREST)) > 127
        return _best_overlap(small, scrop)
    # Coarse turns (an item may be stood on end: +-90), then the best one refined to a degree.
    coarse = [(fit(flip, a), a, flip) for flip in (False, True) for a in range(-90, 91, 5)]
    _, centre, side = max(coarse)
    iou, angle, flip = max((fit(side, a), a, side) for a in range(centre - 4, centre + 5))
    shown = Image.fromarray(rc[:, ::-1] if flip else rc).rotate(angle, Image.NEAREST, expand=True, fillcolor=BACKGROUND)
    shown = np.asarray(shown)
    sc = sprite[sy.min():sy.max() + 1, sx.min():sx.max() + 1].copy()
    sc[~scrop] = BACKGROUND
    keep = ~(shown == BACKGROUND).all(2)
    yy, xx = np.nonzero(keep)
    shown = shown[yy.min():yy.max() + 1, xx.min():xx.max() + 1]
    sc = np.asarray(Image.fromarray(sc).resize((shown.shape[1], max(1, round(scrop.shape[0] * shown.shape[1] / scrop.shape[1]))),
                                               Image.NEAREST))
    pad = 24
    height = max(shown.shape[0], sc.shape[0]) + 2 * pad
    panel = np.zeros((height, shown.shape[1] * 2 + 3 * pad, 3), np.uint8)
    panel[:] = BACKGROUND
    panel[height - pad - shown.shape[0]:height - pad, pad:pad + shown.shape[1]] = shown
    panel[height - pad - sc.shape[0]:height - pad, 2 * pad + shown.shape[1]:2 * pad + 2 * shown.shape[1]] = sc
    Image.fromarray(panel).save(png)
    return {'iou': round(iou, 3), 'sprite_turn_degrees': angle, 'sprite_shows_right_side': flip}


def compare(ours, solid, lab_png, out_png):
    """Our render against a lab capture of the same view: inside our silhouette, the lab pixels should be
    the same model (only its shade / fog differ: a per-channel gain is fitted). The best alignment
    should be at no shift."""
    from PIL import Image
    import numpy as np
    lab = np.asarray(Image.open(lab_png).convert('RGB')).astype(np.float32)
    if lab.shape != ours.shape:
        return {'error': f'size {lab.shape} vs {ours.shape}'}
    mine = ours.astype(np.float32)
    ys, xs = np.nonzero(solid)
    if not len(xs):
        return {'error': 'empty render'}
    # Only the silhouette's neighbourhood matters (and keeps the 289 shifts quick).
    y0, y1, x0, x1 = max(0, ys.min() - 12), ys.max() + 13, max(0, xs.min() - 12), xs.max() + 13
    full_lab, full_mine, full_solid = lab, mine, solid
    lab, mine, solid = lab[y0:y1, x0:x1], mine[y0:y1, x0:x1], solid[y0:y1, x0:x1]
    inner = solid.copy()
    inner[:, 1:] &= solid[:, :-1]; inner[:, :-1] &= solid[:, 1:]; inner[1:] &= solid[:-1]; inner[:-1] &= solid[1:]
    results = {}
    iy, ix = np.nonzero(inner)
    a = mine[iy, ix]
    for dy in range(-8, 9):
        for dx in range(-8, 9):   # the lab image moved by (dy, dx): pixel (y, x) shows lab (y-dy, x-dx)
            b = lab[np.clip(iy - dy, 0, lab.shape[0] - 1), np.clip(ix - dx, 0, lab.shape[1] - 1)]
            gain = (a * b).sum(0) / np.maximum(1, (a * a).sum(0))
            results[(dy, dx)] = float(np.abs(a * gain - b).mean())
    best = min(results, key=results.get)
    a, b = mine[inner], lab[inner]
    gain = (a * b).sum(0) / np.maximum(1, (a * a).sum(0))
    diff = np.zeros_like(full_mine)
    diff[full_solid] = np.abs(full_mine[full_solid] * gain - full_lab[full_solid])
    # lab | ours (gain applied) | difference x3 inside our silhouette
    panel = np.concatenate([full_lab, np.where(full_solid[..., None], full_mine * gain, BACKGROUND), np.clip(diff * 3, 0, 255)], 1)
    Image.fromarray(panel.astype(np.uint8)).resize((panel.shape[1] // 2, panel.shape[0] // 2)).save(out_png)
    return {'pixels': int(solid.sum()), 'mean_abs_diff_at_0': round(results[(0, 0)], 2),
            'best_shift_yx': list(best), 'mean_abs_diff_best': round(results[best], 2),
            'gain_rgb': [round(float(g), 3) for g in gain],
            'mean_abs_diff_shift_4px': round(sum(results[k] for k in results if max(map(abs, k)) == 4) / 32, 2),
            'mean_abs_diff_shift_8px': round(sum(results[k] for k in results if max(map(abs, k)) == 8) / 64, 2)}


def sheet(label, pngs, numbers, path):
    from PIL import Image, ImageDraw
    tiles = []
    for name, png in pngs:
        im = Image.open(png).convert('RGB')
        im.thumbnail((480, 300))
        canvas = Image.new('RGB', (480, 320), BACKGROUND)
        canvas.paste(im, ((480 - im.width) // 2, 20 + (300 - im.height) // 2))
        ImageDraw.Draw(canvas).text((6, 4), name, fill=(235, 235, 235))
        tiles.append(canvas)
    columns = 4
    rows = (len(tiles) + columns - 1) // columns
    text = [label] + [f'{k}: {v}' for k, v in numbers.items()]
    out = Image.new('RGB', (480 * columns, 320 * rows + 14 * len(text) + 12), (30, 31, 34))
    for i, t in enumerate(tiles):
        out.paste(t, ((i % columns) * 480, (i // columns) * 320))
    draw = ImageDraw.Draw(out)
    for i, line in enumerate(text):
        draw.text((8, 320 * rows + 6 + 14 * i), line, fill=(235, 235, 235))
    out.save(path)


def inside(args):
    if gpu_visible():
        raise Refused('GPU device nodes are visible inside the sandbox: refusing to run')
    out = args.out
    width, height = (int(v) for v in args.size.split('x'))
    items = apply_hands(weapon_list(args.weapons), args.hands)
    sets = {}
    for item in items:
        sets.setdefault(item['set'], []).append(item)
    compare_dirs = dict(c.split('=', 1) for c in args.compare)
    work0 = out / '.mv'
    work0.mkdir(parents=True, exist_ok=True)
    args.pack_name, build_seconds = prepare_pack(args, work0 / 'root')
    for item in items:   # no stale views or reports from an earlier run
        for old in list(out.glob(f'{item["label"]}-*')) + list(out.glob(f'{item["label"]}.*')) + list(out.glob(f'{item["label"]}@*')):
            old.unlink()
    start = time.monotonic()
    xvfb, display = start_xvfb(work0)
    audit([xvfb.pid])
    procs, runs = [], {}
    summary = {'sets': {}, 'weapons': {}}
    try:
        for set_name, set_items in sets.items():
            runs[set_name] = run_set(args, out, set_name, set_items, display, width, height, procs)
        deadline = time.monotonic() + args.timeout
        pending = dict(runs)
        while pending:
            audit([xvfb.pid] + [p.pid for p in procs])
            for set_name, (proc, work) in list(pending.items()):
                if proc.poll() is not None:
                    summary['sets'][set_name] = {'exit': proc.returncode, 'seconds': round(time.monotonic() - start, 2),
                                                 'log': str(work / 'game.log')}
                    del pending[set_name]
            if time.monotonic() > deadline:
                for proc, _ in pending.values():
                    proc.kill()
                raise RuntimeError(f'timed out: {", ".join(pending)}')
            time.sleep(0.05)
    finally:
        for proc in procs:
            if proc.poll() is None:
                proc.kill()
        xvfb.kill()
    render_seconds = time.monotonic() - start
    for set_name, (proc, work) in runs.items():
        log = (work / 'game.log').read_text(errors='replace')
        for line in log.splitlines():
            if 'Model view' in line or 'ERROR' in line or 'OpenGL driver' in line:
                summary['sets'][set_name].setdefault('log_lines', []).append(line.strip())
        if 'OpenGL driver: llvmpipe' not in log:   # the game must have rendered in software
            summary['sets'][set_name]['exit'] = summary['sets'][set_name]['exit'] or 4
            summary['sets'][set_name]['error'] = 'the game did not report the llvmpipe software renderer'
    for item in [i for i in items if i['what']]:
        labels = [item['label']] + [f'{item["label"]}@{frame_label(f)}' for f in args.frame]
        for label in labels:
            report = read_report(out / f'{label}.txt')
            if 'skipped' in report:   # --frame hud:N of another weapon
                (out / f'{label}.txt').unlink()
                continue
            entry = {'report': str(out / f'{label}.txt')}
            pngs = []
            for view, value in report.get('views', {}).items():   # (orbit:... views are named orbit_...)
                ppm = out / f'{label}-{view}.ppm'
                if not ppm.exists():
                    entry.setdefault('errors', []).append(f'{view}: {value}')
                    continue
                png = out / f'{label}-{view}.png'
                image, solid = to_png(ppm, png, args.keep_ppm)
                pngs.append((view, png))
                if view == 'pickup' and (out / f'{label}-sprite.ppm').exists():
                    fit = pickup_panel(image, solid, out / f'{label}-sprite.ppm', out / f'{label}-pickup-vs-sprite.png')
                    if fit:
                        entry['pickup_silhouette_iou'] = fit['iou']
                        entry['pickup_fit'] = fit
                    pngs.append(('pickup vs sprite', out / f'{label}-pickup-vs-sprite.png'))
                lab_dir = compare_dirs.get(item['set'])
                lab_png = Path(lab_dir) / f'{item["name"]}-{LAB_NAMES.get(view, view)}.png' if lab_dir else None
                if lab_png and lab_png.exists() and label == item['label']:
                    entry.setdefault('compare', {})[view] = dict(lab=str(lab_png), **compare(
                        image, solid, lab_png, out / f'{label}-{view}-vs-lab.png'))
            if (out / f'{label}-sprite.ppm').exists() and not args.keep_ppm:
                (out / f'{label}-sprite.ppm').unlink()
            numbers = {k: report[k] for k in ('frame', 'hands', 'hold', 'support', 'measure', 'palm_from', 'support_palm_from', 'time', 'error')
                       if k in report}
            if 'pickup_silhouette_iou' in entry:
                fit = entry['pickup_fit']
                numbers['pickup vs sprite'] = (f'silhouette IoU {fit["iou"]} with the sprite turned {fit["sprite_turn_degrees"]} deg'
                                               + (', mirrored' if fit['sprite_shows_right_side'] else ''))
            entry.update(numbers)
            if pngs:
                sheet(label, pngs, numbers, out / f"{label}.png")
            summary['weapons'][label] = entry
    summary['render_seconds'] = round(render_seconds, 2)
    summary['pack_build_seconds'] = round(build_seconds, 2)
    summary['total_seconds_inside'] = round(time.monotonic() - start, 2)
    (out / 'summary.json').write_text(json.dumps(summary, indent=1))
    for label, entry in summary['weapons'].items():
        print(f'{label:22s} {entry.get("measure", entry.get("error", ""))}  palm-from {entry.get("palm_from", "-")}'
              + (f'  pickup IoU {entry["pickup_silhouette_iou"]}' if 'pickup_silhouette_iou' in entry else ''))
        for view, c in entry.get('compare', {}).items():
            print(f'  vs lab {view}: diff {c.get("mean_abs_diff_at_0")} at 0 px, best {c.get("best_shift_yx")} '
                  f'({c.get("mean_abs_diff_best")}), 4 px off {c.get("mean_abs_diff_shift_4px")}')
    for set_name, s in summary['sets'].items():
        print(f'set {set_name}: exit {s["exit"]} after {s["seconds"]} s')
    return 0 if all(s['exit'] == 0 for s in summary['sets'].values()) else 1


def main():
    args = parse()
    if sys.platform != 'linux':
        raise SystemExit('modelview: Linux only')
    try:
        return inside(args) if args._inside else outside(args)
    except Refused as exc:
        print(f'modelview: REFUSED: {exc}', file=sys.stderr)
        return 3


if __name__ == '__main__':
    sys.exit(main())
