#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Build the Ion Fury VR weapon models on the player's machine, from the player's own copy of Ion Fury.

Usage: build_fury_pack.py FURY_DIR_OR_GRP --out VRPACKS [--assets DUKE_VR_ASSETS] [--if-needed] [--jobs N] [--no-notify]
       build_fury_pack.py --version        (this builder's version: changes with the recipes and the builder code)
       build_fury_pack.py FURY --out VRPACKS --status   (prints built / stale / missing / failed / nogrp, builds nothing)

Ion Fury is a commercial game, so no model made from its art is ever shipped: the release carries only the code
(voxelpack/recipes/fury). This script makes "Voxel (Ion Fury)" from Ion Fury's own pickup voxels inside the
player's fury.grp (Loverboy, Penetrator, Disperser, grenade launcher, Chaingun, Ion Bow, Electrifryer: the
recipes marked RELEASE = True), with their moving parts keyed on Ion Fury's HUD tiles and the hand poses solved
for each, and writes VRPACKS/voxel-fury.zip, a model set the game loads for Ion Fury (its "fury" game overlay,
found by fury.def). The play scripts run it when Ion Fury is started and the set is missing or stale: built by
another version of this builder or its recipes, or from another fury.grp (an update of the game).

  --if-needed   do nothing when VRPACKS/voxel-fury.zip is up to date, or when the last build with the same
                builder and fury.grp failed (VRPACKS/voxel-fury.failed; delete it to try again)
  exit status   0 = the set is there and up to date, 1 = build failed, 3 = no fury.grp, 4 = Python modules missing

Everything it extracts from fury.grp (voxels, palette, art) stays in a scratch folder next to the output and is
deleted afterwards; the finished set is marked not redistributable (pack.json), and the release builders refuse it.
Needs Python 3 with numpy, scipy and Pillow; CPU only.
"""
import argparse
import hashlib
import json
import os
import shutil
import signal
import subprocess
import sys
import time
import zipfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
SCRIPTS = HERE / 'voxelpack'
GAME = 'fury'
PACK = 'voxel-fury'
TITLE = 'Voxel (Ion Fury)'
SIGNATURE = 'fury.def'           # a file only Ion Fury's data has: the game loads the overlay when it finds it
# Bumped when this builder changes what it makes; the recipes and the voxel code are hashed into the version too.
BUILDER_VERSION = 1
# Shelly's hands: the character recipes/fury/_hands.py names (HANDS = '<build_hands.py CHARS key>'), when the
# modeller has made it; otherwise Duke's hands. EDUKE32_VR_FURY_HANDS=<key> overrides it (tests).
# Seconds a build took on the development machine (7 weapons, 12 cores, other jobs running), for the message.
TYPICAL_SECONDS = 240
PREFIX = 'EDuke VR: '
# How the steps run: -E (no PYTHON* variables) but not -I, which would also hide the user's site-packages, where
# "pip install --user numpy scipy pillow" puts them (the usual case on Windows and SteamOS). The steps run in the
# scratch folder, which holds no Python files.
STEP_FLAGS = ['-E']


def say(text):
    print(PREFIX + text, flush=True)


def code_files():
    """The files whose content decides what the build makes (the version hash)."""
    files = [Path(__file__), HERE / 'build_vr_pack.py', HERE / 'build_vr_def.py']
    files += sorted(SCRIPTS.glob('*.py')) + sorted((SCRIPTS / 'parts').rglob('*.json'))
    files += sorted((SCRIPTS / 'recipes' / GAME).rglob('*.py'))
    return [f for f in files if f.is_file() and '__pycache__' not in f.parts]


def version():
    digest = hashlib.sha256()
    for path in code_files():
        rel = path.relative_to(HERE).as_posix() if HERE in path.parents else path.name
        digest.update(rel.encode() + b'\0' + path.read_bytes().replace(b'\r\n', b'\n') + b'\0')
    return f'{BUILDER_VERSION}-{digest.hexdigest()[:12]}'


def find_grp(where):
    where = Path(where)
    if where.is_file():
        return where if where.name.lower() == 'fury.grp' else None
    if where.is_dir():
        for entry in where.iterdir():
            if entry.name.lower() == 'fury.grp' and entry.is_file():
                return entry
    return None


def grp_identity(grp):
    st = grp.stat()
    return f'{st.st_size}:{int(st.st_mtime)}'


def stamp(grp):
    return {'builder': version(), 'grp': grp_identity(grp)}


def read_json(path):
    try:
        return json.loads(Path(path).read_text())
    except (OSError, ValueError):
        return None


def status(grp, out):
    """built / stale / missing / failed (a failed build with this builder and fury.grp) / nogrp."""
    if grp is None:
        return 'nogrp'
    want = stamp(grp)
    if (out / f'{PACK}.zip').is_file() and read_json(out / f'{PACK}.built') == want:
        return 'built'
    if read_json(out / f'{PACK}.failed') == want:
        return 'failed'
    return 'stale' if (out / f'{PACK}.zip').is_file() else 'missing'


def modules_missing():
    """The modules the steps need that their interpreter (same flags) cannot import."""
    missing = []
    for name in ('numpy', 'scipy', 'PIL'):
        done = subprocess.run([sys.executable, *STEP_FLAGS, '-c', f'import {name}'], capture_output=True)
        if done.returncode:
            missing.append('Pillow' if name == 'PIL' else name)
    return missing


def notify(text):
    """A desktop notification where there is one (Linux: notify-send); the console text is always printed."""
    if os.environ.get('EDUKE32_VR_NOTIFY') == '0':   # (tests)
        return
    if sys.platform.startswith('linux') and shutil.which('notify-send'):
        try:
            subprocess.run(['notify-send', '-a', 'EDuke VR', 'EDuke VR', text], timeout=5,
                           stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        except (OSError, subprocess.SubprocessError):
            pass


def run(script, extra, cwd, env, label, step, steps):
    say(f'  [{step}/{steps}] {label}...')
    t0 = time.time()
    done = subprocess.run([sys.executable, *STEP_FLAGS, str(SCRIPTS / script), *extra], cwd=cwd, env=env,
                          capture_output=True, text=True)
    if done.returncode:
        raise RuntimeError(f'{script} failed:\n{done.stdout[-2500:]}{done.stderr[-2500:]}')
    say(f'        done in {time.time() - t0:.0f} s')
    return done.stdout


def hand_chars():
    """Duke's hands always (the fallback), plus the game's own character's (recipes/fury/_hands.py HANDS) when
    build_hands.py has that character."""
    import re
    want = os.environ.get('EDUKE32_VR_FURY_HANDS', '')
    hands = SCRIPTS / 'recipes' / GAME / '_hands.py'
    if not want and hands.is_file():
        match = re.search(r"^HANDS\s*=\s*['\"]([A-Za-z0-9_]+)['\"]", hands.read_text(), re.M)
        want = match.group(1) if match else ''
    if want and want != 'duke' and f"'{want}':" in (SCRIPTS / 'build_hands.py').read_text():
        return ['duke', want]
    return ['duke']


def build(grp, assets, out, jobs, scratch):
    """Builds into scratch/PACK, then OUT/PACK.zip. Raises RuntimeError on failure."""
    stub = os.environ.get('EDUKE32_VR_FURY_TEST_STUB')
    if stub:   # launcher tests (tools/vr/test_fury_launch.py): no real build, a token set or a failure
        if stub == 'fail':
            raise RuntimeError('test stub: failing as asked')
        with zipfile.ZipFile(out / f'{PACK}.zip', 'w') as z:
            z.writestr('vrpack/pack.txt', f'name={PACK}\nonly_game={GAME}\naddon={GAME} {SIGNATURE}\n')
            z.writestr(f'vrpack/addons/{GAME}.zip', b'')
        return 0
    stage = scratch / PACK
    for sub in ('exports/eduke32', 'metadata/assets'):
        (stage / sub).mkdir(parents=True, exist_ok=True)
    env = {k: v for k, v in os.environ.items() if not k.startswith(('EDUKE32_GAME', 'EDUKE32_AA', 'EDUKE32_VOXEL'))}
    env.update(EDUKE32_VOXEL_PACK=str(stage), EDUKE32_VR_ASSETS=str(assets), PYTHONDONTWRITEBYTECODE='1',
               EDUKE32_GAME_FURY=str(grp.parent), EDUKE32_GAME_CACHE=str(scratch / 'gamecache'),
               EDUKE32_VOXEL_RELEASE='1')   # only the recipes marked finished (RELEASE = True)
    with zipfile.ZipFile(grp) as game:
        signature = 'ashock.def' if 'ashock.def' in game.namelist() else SIGNATURE
    chars = hand_chars()
    steps = 7
    run('build_recipes.py', [f'sets={GAME}'], stage, env, "modelling Ion Fury's weapons from its own voxels", 1, steps)
    metas = sorted(p.stem for p in (stage / 'metadata/assets').glob(f'{GAME}_*.json'))
    if not metas:
        raise RuntimeError(f'no weapon was built (are the voxels in {grp}?)')
    run('build_hands.py', ['chars=' + ','.join(chars)], stage, env,
        'voxelising the hands' + (f' ({", ".join(chars[1:])})' if chars[1:] else ''), 2, steps)
    run('solve_holds.py', ['names=' + ','.join(metas), f'jobs={jobs}'], stage, env,
        f'solving the hand poses of {len(metas)} weapons', 3, steps)
    run('solve_supports.py', ['names=' + ','.join(metas)], stage, env, 'solving the off hand on the fore grips', 4, steps)
    info = {'name': PACK, 'title': TITLE, 'texture_filter': 'nearest', 'redistributable': False, 'standalone': True,
            'only_game': GAME, 'game_overlays': {GAME: signature}, 'builder_version': version(),
            'source': f"Built on this machine by build_fury_pack.py from Ion Fury's own voxels in the player's "
                      f"fury.grp ({grp_identity(grp)}): for the player's own use, never redistributable"}
    for char in chars[1:]:
        if (stage / 'exports/eduke32/characters' / char / 'hands').is_dir():
            info['game_hands'] = {GAME: f'characters/{char}/hands'}
    (stage / 'pack.json').write_text(json.dumps(info, indent=1) + '\n')
    (stage / 'README.txt').write_text('"Voxel (Ion Fury)": made on this machine from your copy of Ion Fury by '
                                      'build_fury_pack.py. Not redistributable.\n')
    run('validate.py', [], stage, env, 'checking the result', 5, steps)
    report = read_json(stage / 'metadata/validation.json') or {}
    report.pop('hand_poses_flat', None)
    problems = {k: r.get('errors') for k, r in report.items() if isinstance(r, dict) and r.get('errors')}
    if problems:
        raise RuntimeError('validation found problems: ' + json.dumps(problems)[:1500])
    say(f'  [6/{steps}] packing the model set...')
    done = subprocess.run([sys.executable, str(HERE / 'build_vr_pack.py'), str(assets), str(stage), str(scratch / 'zip'),
                           '--zip'], capture_output=True, text=True)
    if done.returncode or not (scratch / 'zip' / f'{PACK}.zip').is_file():
        raise RuntimeError(f'build_vr_pack.py failed:\n{done.stdout[-1500:]}{done.stderr[-1500:]}')
    with zipfile.ZipFile(scratch / 'zip' / f'{PACK}.zip') as z:
        names = z.namelist()
    if f'vrpack/addons/{GAME}.zip' not in names:
        raise RuntimeError('the set has no Ion Fury overlay')
    built = scratch / 'zip' / f'{PACK}.zip'
    say(f'  [7/{steps}] closing the hands round the grips...')
    fitted = scratch / 'fitted.zip'
    done = subprocess.run([sys.executable, *STEP_FLAGS, str(HERE / 'voxelpack/fit_grips.py'), str(built), '--out', str(fitted), '--jobs', str(jobs)],
                          capture_output=True, text=True)
    if done.returncode == 0 and fitted.is_file():
        built = fitted
    else:                                               # the solved poses still hold the weapons
        say(f'  the grips were left as solved ({(done.stderr or done.stdout).strip()[-300:]})')
    built.replace(out / f'{PACK}.zip')
    return len(metas)


def main():
    if sys.argv[1:] == ['--version']:
        print(version())
        return 0
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('fury', help='the Ion Fury install folder (with fury.grp) or fury.grp itself')
    parser.add_argument('--out', type=Path, required=True, help='the vrpacks folder the game reads')
    parser.add_argument('--assets', type=Path, default=HERE.parents[2] / 'duke-vr-assets',
                        help='a folder with v6-original and v7-original (the hand rig and hold contract)')
    parser.add_argument('--if-needed', action='store_true')
    parser.add_argument('--status', action='store_true')
    parser.add_argument('--jobs', type=int, default=max(1, min(8, (os.cpu_count() or 4) - 1)))
    parser.add_argument('--no-notify', action='store_true')
    args = parser.parse_args()
    out = args.out.resolve()
    grp = find_grp(args.fury)
    state = status(grp, out)
    if args.status:
        print(state)
        return 0
    if grp is None:
        say(f"fury.grp was not found in {args.fury}: Ion Fury's weapons are drawn as its own 2D sprites "
            '(no VR weapon models).')
        return 3
    if args.if_needed and state == 'built':
        return 0
    if args.if_needed and state == 'failed':
        say(f"building the Ion Fury VR weapon models failed last time ({out / (PACK + '.failed')}); Ion Fury's own 2D "
            'weapon sprites are used. Delete that file to try again.')
        return 1
    missing = modules_missing()
    if missing:
        say(f"to build the Ion Fury VR weapon models, install {', '.join(missing)} for Python 3 "
            f"(pip install {' '.join(m.lower() for m in missing)}). Playing with Ion Fury's own 2D weapon sprites.")
        return 4
    assets = args.assets.resolve()
    if not (assets / 'v6-original/metadata/hand_poses_flat.json').is_file() or not (assets / 'v7-original/exports/eduke32/hands').is_dir():
        say(f'{assets} does not hold the original model sets (v6-original, v7-original): cannot build the Ion Fury models.')
        return 1
    out.mkdir(parents=True, exist_ok=True)
    want = stamp(grp)
    why = {'stale': 'rebuilding them (the builder, its recipes or your fury.grp changed)', 'missing': 'first launch only'}
    minutes = max(1, round(TYPICAL_SECONDS / 60))
    say('=' * 72)
    say(f'Building Ion Fury VR weapon models from your copy of Ion Fury ({why.get(state, "once")}, about {minutes} '
        f'minutes; the game starts after).')
    say(f'  from {grp}')
    say(f"  Nothing of Ion Fury is shipped with EDuke VR: the models are made here from the game's own voxels.")
    say('=' * 72)
    if not args.no_notify:
        notify(f'Building the Ion Fury VR weapon models from your copy of Ion Fury (about {minutes} minutes, '
               'first launch only). The game starts after.')
    # A stale set is not used meanwhile: it may not match this fury.grp.
    for name in (f'{PACK}.zip', f'{PACK}.built'):
        (out / name).unlink(missing_ok=True)
    scratch = out / f'.{PACK}.build'
    shutil.rmtree(scratch, ignore_errors=True)
    signal.signal(signal.SIGTERM, lambda *_: sys.exit(1))    # cancelled (the Mods menu): the scratch folder still goes
    t0 = time.time()
    try:
        scratch.mkdir(parents=True)
        count = build(grp, assets, out, args.jobs, scratch)
    except (RuntimeError, OSError, zipfile.BadZipFile) as error:
        (out / f'{PACK}.failed').write_text(json.dumps(want))
        say(f'building the Ion Fury VR weapon models FAILED after {time.time() - t0:.0f} s:')
        print(str(error), flush=True)
        say("playing with Ion Fury's own 2D weapon sprites. The build is tried again when EDuke VR or your fury.grp "
            f"changes, or after you delete {out / (PACK + '.failed')}.")
        if not args.no_notify:
            notify("The Ion Fury VR weapon models could not be built (see the console); playing with the game's "
                   '2D weapon sprites.')
        return 1
    finally:
        shutil.rmtree(scratch, ignore_errors=True)     # the extracted Ion Fury data and the unpacked models
    (out / f'{PACK}.built').write_text(json.dumps(want))
    (out / f'{PACK}.failed').unlink(missing_ok=True)
    say(f'Ion Fury VR weapon models built: {count} weapons in {time.time() - t0:.0f} s -> {out / (PACK + ".zip")}')
    return 0


if __name__ == '__main__':
    sys.exit(main())
