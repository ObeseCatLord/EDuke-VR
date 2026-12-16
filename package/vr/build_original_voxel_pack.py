#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Build "Voxel (original)", the voxel model set that ships with the port.

Usage: build_original_voxel_pack.py [--assets DUKE_VR_ASSETS] [--out VRPACKS] [--zip] [--release] [--aa AA_DIR]
                                    [--jobs N] [--update NAMES] [--no-holds]

Every model is built by code from this repository's own recipes and parts (voxelpack/recipes, parts): no Voxel
Duke data, no game art; its colours are the kit's own palette (voxelpack/kitpalette.py). Alien Armageddon
weapons whose recipes use pieces of AA's own voxels are built only with --aa (an Alien Armageddon 5.66 folder);
without it those weapons are simply not in the pack. The hand shells are voxelised from the original set's hand
(v7-original), whose frames, tags and hold contract (v6-original) the weapons follow, so ASSETS must hold both.

The pack is "standalone": a weapon, hand, foot or body it has no model for is drawn as the game's own sprite,
never as another set's model. It has no Duke body: other players, mirrors and the third-person view are the
normal sprites.

The pack lands in ASSETS/voxel-original/ (pack.json, exports/, metadata/) and, through build_vr_pack.py, in
VRPACKS (a linked folder, or voxel-original.zip with --zip). --update a,b rebuilds only those recipes
(set/name, e.g. base/pistol) in the existing pack folder and re-solves only their holds. make_release.py runs
this for the release.
"""
import argparse
import json
import os
import shutil
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
SCRIPTS = HERE / 'voxelpack'
BUILDER_VERSION = 1
ADDONS = {'vacation': 'VACA1.MAP'}
# Other games with weapon sets (recipes/<game>/) -> a file only that game's data has.
# (Demon Throne: its scripts' folder; AMC Squad: its main DEF. The game loads the overlay when the file is in its data.)
sys.path.insert(0, str(Path(__file__).resolve().parent))
from build_vr_pack import GAME_SIGNATURES  # noqa: E402


def run(script, extra, cwd, env, label):
    print(f'build_original_voxel_pack: {label}', flush=True)
    done = subprocess.run([sys.executable, '-I', str(SCRIPTS / script), *extra], cwd=cwd, env=env, capture_output=True, text=True)
    if done.returncode:
        raise SystemExit(f'build_original_voxel_pack: {script} failed:\n{done.stdout[-3000:]}{done.stderr[-3000:]}')
    return done.stdout


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    if sys.argv[1:] == ['--version']:
        print(BUILDER_VERSION)
        return
    parser.add_argument('--assets', type=Path, default=HERE.parents[2] / 'duke-vr-assets')
    parser.add_argument('--out', type=Path, default=Path(os.environ.get('XDG_DATA_HOME', Path.home() / '.local/share')) / 'eduke32-vr/vrpacks')
    parser.add_argument('--folder', default='voxel-original')
    parser.add_argument('--zip', dest='as_zip', action='store_true')
    parser.add_argument('--release', action='store_true', help='refuse anything not redistributable (passed to build_vr_pack.py)')
    parser.add_argument('--aa', type=Path, help='an Alien Armageddon 5.66 folder: also build the AA weapons that use pieces of its voxels')
    parser.add_argument('--game-data', type=Path, help='a folder with DUKE3D.GRP (and the add-on GRPs): recipes then TRACE their '
                        'pickup sprites, so the models match the sprites exactly; the built pack then holds sprite-derived '
                        'art of that game data (pack.json "sprite_traced")')
    parser.add_argument('--awol', type=Path, help='an A.W.O.L. install folder: also build its weapons (recipes/awol) from its loadout icons')
    parser.add_argument('--fury', type=Path, help='an Ion Fury install folder (fury.grp): also build its weapons (recipes/fury) from its pickup sprites')
    parser.add_argument('--dt', type=Path, help='a Demon Throne install folder (or its WGR2 folder): also build its weapons '
                        '(recipes/dt) from its own voxels and pickup sprites, and the gunslinger\'s foot')
    parser.add_argument('--tse', type=Path, help='Classic Second Encounter folder containing SE1_00.gro')
    parser.add_argument('--tfe', type=Path, help='Classic First Encounter folder containing 1_00c.gro')
    parser.add_argument('--serioustc', type=Path, help='SeriousTC folder with TILES*.ART and DATA/SS3DCONS')
    parser.add_argument('--amc', type=Path, help='an AMC Squad install folder (AMCART.GRP): also build its weapons and '
                        'characters\' hands (recipes/amc) from its own art')
    parser.add_argument('--sets', default='base,vacation,aa', help='recipe sets to build (default: all)')
    parser.add_argument('--jobs', type=int, default=max(1, min(12, (os.cpu_count() or 4) - 2)))
    parser.add_argument('--update', default='', help='comma-separated recipes (set/name) to rebuild in place')
    parser.add_argument('--no-holds', action='store_true', help='skip solving the hand poses (models keep the previous or v6 holds)')
    parser.add_argument('--no-pack', action='store_true', help='stop after the asset folder (no build_vr_pack.py)')
    args = parser.parse_args()
    if args.fury and args.release:
        raise SystemExit('build_original_voxel_pack: --fury with --release is refused: models made from Ion Fury\'s voxels are '
                         'never shipped (the play scripts build them from the player\'s fury.grp: build_fury_pack.py)')
    assets = args.assets.resolve()
    if not (assets / 'v6-original/exports/eduke32/vr_pistol.md3').is_file() or not (assets / 'v7-original/exports/eduke32/hands').is_dir():
        raise SystemExit(f'build_original_voxel_pack: {assets} does not hold the original model sets (v6-original, v7-original)')
    pack = assets / args.folder
    update = [n for n in args.update.split(',') if n]
    stage = pack if update else assets / f'.{args.folder}.build'
    if not update:
        if stage.exists():
            shutil.rmtree(stage)
    elif not (pack / 'pack.json').is_file():
        raise SystemExit(f'build_original_voxel_pack: --update needs an existing {pack}')
    for sub in ('exports/eduke32', 'metadata/assets'):
        (stage / sub).mkdir(parents=True, exist_ok=True)
    env = dict(os.environ, EDUKE32_VOXEL_PACK=str(stage), EDUKE32_VR_ASSETS=str(assets), PYTHONDONTWRITEBYTECODE='1')
    env.pop('EDUKE32_VOXEL_HD', None)
    env.pop('EDUKE32_GAME_DATA', None)
    if args.game_data:
        env['EDUKE32_GAME_DATA'] = str(args.game_data.resolve())
    if args.awol:
        env['EDUKE32_GAME_AWOL'] = str(args.awol.resolve())
        args.sets += ',awol'
    if args.dt:
        dt = args.dt.resolve()
        dt = dt / 'WGR2' if (dt / 'WGR2').is_dir() else dt
        if not (dt / 'michaelvoxels').is_dir():
            raise SystemExit(f'build_original_voxel_pack: {args.dt} is not a Demon Throne folder (no WGR2/michaelvoxels)')
        env['EDUKE32_GAME_DT'] = str(dt)
        args.sets += ',dt'
    if args.tse:
        if not (args.tse / 'SE1_00.gro').is_file():
            raise SystemExit(f'Missing SE1_00.gro under {args.tse}')
        env['EDUKE32_TSE'] = str(args.tse.resolve())
    if args.tfe:
        if not (args.tfe / '1_00c.gro').is_file():
            raise SystemExit(f'Missing 1_00c.gro under {args.tfe}')
        env['EDUKE32_TFE'] = str(args.tfe.resolve())
    if args.serioustc:
        root = args.serioustc.resolve()
        if not (root / GAME_SIGNATURES['serioustc']).is_file():
            raise SystemExit(f'No SeriousTC scripts under {root}')
        env['EDUKE32_GAME_SERIOUSTC'] = str(root)
        args.sets += ',serioustc'
    if args.amc:
        amc = args.amc.resolve()
        if not (amc / 'AMCART.GRP').is_file() and not list(amc.glob('tiles[0-9][0-9][0-9].art')):
            raise SystemExit(f'build_original_voxel_pack: {args.amc} is not an AMC Squad folder (no AMCART.GRP)')
        env['EDUKE32_GAME_AMC'] = str(amc)
        args.sets += ',amc'
    if args.release:          # other games' sets: only the recipes marked finished (RELEASE = True; build_recipes.recipes)
        env['EDUKE32_VOXEL_RELEASE'] = '1'
    if args.fury:
        env['EDUKE32_GAME_FURY'] = str(args.fury.resolve())
        args.sets += ',fury'
    aa = None
    if args.aa:
        sys.path.insert(0, str(SCRIPTS))
        import aaart
        aa = aaart.find_install(args.aa)
        if not aa:
            raise SystemExit(f'build_original_voxel_pack: {args.aa} is not an Alien Armageddon 5.66 folder')
        env.update(EDUKE32_AA_INSTALL=str(aa), EDUKE32_AA_PARTS='1')
    info = {'name': 'voxel-original', 'title': 'Voxel (original)', 'texture_filter': 'nearest', 'redistributable': True,
            'standalone': True, 'builder_version': BUILDER_VERSION,
            'source': 'Voxel models made for EDuke32 VR, built by build_original_voxel_pack.py from the recipes in '
                      'package/vr/voxelpack (no Voxel Duke data)'
                      + ('; some Alien Armageddon weapons use pieces of Alien Armageddon 5.66\'s own voxels' if aa else '')}
    sets = args.sets
    if update:
        out = run('build_recipes.py', ['names=' + ','.join(update)], stage, env, 'modelling ' + ', '.join(update))
    else:
        out = run('build_recipes.py', [f'sets={sets}'], stage, env, 'modelling the weapons from their recipes')
        run('build_boot.py', [], stage, env, 'modelling the Mighty Foot')
        if 'vacation' in sets.split(',') and any((stage / 'exports/eduke32/addons/vacation').glob('*.md3')):
            run('build_boot.py', ['addon=vacation'], stage, env, "modelling Life's a Beach's sandal foot")
        if 'serioustc' in sets.split(',') and any((stage / 'exports/eduke32/games/serioustc').glob('*.md3')):
            run('build_boot.py', ['game=serioustc'], stage, env, 'modelling Sam’s sneaker')
        if 'dt' in sets.split(',') and any((stage / 'exports/eduke32/games/dt').glob('*.md3')):
            run('build_boot.py', ['game=dt'], stage, env, "modelling Demon Throne's gunslinger's foot")
            run('build_gear.py', ['game=dt', 'item=boot_knight'], stage, env, "modelling Demon Throne's knight's armoured foot")
            run('build_gear.py', ['game=dt', 'item=shield'], stage, env, "modelling Demon Throne's knight's shield")
        run('build_hands.py', ['chars=all'], stage, env, "voxelising the hands (Duke, the Alien Armageddon characters, Ion Fury's Shelly)")
        if not args.serioustc or args.release:
            shutil.rmtree(stage / 'exports/eduke32/games/serioustc', ignore_errors=True)
            for record in (stage / 'metadata/assets').glob('serioustc_*hands.json'):
                record.unlink()
        if args.release and not args.fury:
            # Ion Fury's Shelly is built at launch from the player's fury.grp (build_fury_pack.py), never shipped.
            shutil.rmtree(stage / 'exports/eduke32/games/fury', ignore_errors=True)
            for record in (stage / 'metadata/assets').glob('fury_*.json'):
                record.unlink()
            chars = stage / 'metadata/characters.json'
            if chars.is_file():
                table = json.loads(chars.read_text())
                chars.write_text(json.dumps({k: v for k, v in table.items() if 'games/fury/' not in json.dumps(v)}, indent=1))
    print(''.join(line + '\n' for line in out.splitlines() if 'skipped' in line), end='')
    if not args.no_holds:
        metas = {p.stem: json.loads(p.read_text()) for p in (stage / 'metadata/assets').glob('*.json')}
        want = [n for n, m in metas.items() if m.get('solve_hold') and m.get('recipe')
                and (not update or f"{m['set']}/{m['weapon']}" in update)]
        base = [n for n in want if not n.startswith('aa_')]
        aa_names = [n[3:] for n in want if n.startswith('aa_')]
        if base:
            run('solve_holds.py', ['names=' + ','.join(base), f'jobs={args.jobs}'], stage, env, f'solving {len(base)} hand poses')
        if aa_names:
            run('solve_holds.py', ['aa=' + ','.join(aa_names), f'jobs={args.jobs}'], stage, env, f'solving {len(aa_names)} Alien Armageddon hand poses')
        if base:
            run('solve_supports.py', ['names=' + ','.join(base)], stage, env, 'solving the off hand on the supports')
            fitted = [n for n in base if '_arsenal.txt#' in metas[n]['recipe']]
            if fitted:
                run('fit_arsenal.py', [','.join(fitted), str(args.jobs)], stage, env, 'checking voxel hand clearance')
    if not (stage / 'metadata/hand_poses_flat.json').is_file():      # no holds solved yet: the contract's own
        shutil.copy2(assets / 'v6-original/metadata/hand_poses_flat.json', stage / 'metadata/hand_poses_flat.json')
    addons = {n: sig for n, sig in ADDONS.items() if any((stage / 'exports/eduke32/addons' / n).glob('*.md3'))}
    if addons:
        info['addons'] = addons
    # a game's weapons or only its own hands (games/<game>/hands, games/<game>/hands/<character>)
    overlays = {g: sig for g, sig in GAME_SIGNATURES.items() if any((stage / 'exports/eduke32/games' / g).rglob('*.md3'))}
    if overlays:
        info['game_overlays'] = overlays
    traced = sorted(p.stem for p in (stage / 'metadata/assets').glob('*.json')
                    if (json.loads(p.read_text()).get('source') or {}) and isinstance(json.loads(p.read_text()).get('source'), dict)
                    and json.loads(p.read_text())['source'].get('traces_sprites'))
    if traced:
        if any('_arsenal.txt#' in json.loads(p.read_text()).get('recipe', '')
               for p in (stage / 'metadata/assets').glob('*.json')):
            info['redistributable'] = False
        info['sprite_traced'] = traced           # models whose sides are the game's own pickup sprites
    (stage / 'pack.json').write_text(json.dumps(info, indent=1) + '\n')
    (stage / 'README.txt').write_text('"Voxel (original)" model set of EDuke32 VR, built by package/vr/build_original_voxel_pack.py.\n')
    run('validate.py', [], stage, env, 'checking the result')
    report = json.loads((stage / 'metadata/validation.json').read_text())
    report.pop('hand_poses_flat', None)
    problems = {stem: [e for e in r['errors'] if not (args.no_holds and e.startswith('no solved hold'))]
                for stem, r in report.items()}
    problems = {stem: errors for stem, errors in problems.items() if errors}
    if problems:
        raise SystemExit('build_original_voxel_pack: validation found problems:\n' + json.dumps(problems, indent=1)[:3000])
    if not update:
        old = assets / f'.{args.folder}.old'
        if old.exists():
            shutil.rmtree(old)
        if pack.exists():
            pack.rename(old)
        stage.rename(pack)
        if old.exists():
            shutil.rmtree(old)
    models = sorted(p.relative_to(pack / 'exports/eduke32').as_posix() for p in (pack / 'exports/eduke32').rglob('*.md3'))
    print(f'build_original_voxel_pack: {len(models)} models in {pack}')
    if args.no_pack:
        return
    built = subprocess.run([sys.executable, str(HERE / 'build_vr_pack.py'), str(assets), args.folder, str(args.out),
                            *(['--zip'] if args.as_zip else []), *(['--release'] if args.release else [])],
                           capture_output=True, text=True)
    if built.returncode:
        raise SystemExit(f'build_original_voxel_pack: build_vr_pack.py failed:\n{built.stderr}')
    print(f'build_original_voxel_pack: pack: {built.stdout.strip()}')


if __name__ == '__main__':
    main()
