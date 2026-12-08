#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Assemble a redistributable EDuke32 VR tree (nothing is uploaded).

Usage: make_release.py OUT [--binary eduke32-xr] [--binary-amc eduke32-xr-amc] [--assets DUKE_VR_ASSETS]

OUT receives:
  eduke32-vr/            launcher, DEF and pack builders (and build_voxel_pack.py, which makes
                         the Voxel Duke pack from the player's own copy of that mod; the launcher
                         runs it when voxel_duke3d.zip is put next to the game, and the pack is
                         then the default model set), AA
                         compatibility CON, docs,
                         GPL text, the binaries (eduke32-xr, and eduke32-xr-amc for AMC Squad,
                         when given or built), the per-game VR profiles (package/vr/games), a source
                         archive of the current commit (GPL source) and
                         vrpacks/original.zip and original-lowres.zip, the
                         original model set (and its low-res skins) as
                         ready-to-use mods
  duke-vr-assets/v7-original/, v6-original/
                         only the original models, skins, hand rig and
                         metadata the builders read (v6 supplies the parts v7
                         has not remade yet), plus README/manifest/pack.json

Only the original sets are copied. The release_excludes (private reference
tiles and renders, comparison sheets) are enforced, and the DEF builder is run
with --release against the assembled tree to prove it needs nothing else.
Game data (GRP/ART) is never included.
"""
import argparse
import fnmatch
import json
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
ASSET_METADATA = ('hand_poses_flat.json', 'aa_inventory.json', 'animation_mapping.json')


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('out', type=Path)
    parser.add_argument('--binary', type=Path, default=REPO / 'eduke32-xr')
    parser.add_argument('--binary-amc', type=Path, default=None,
                        help='AMC Squad engine build (optional; without it, REPO/eduke32-xr-amc is used only when --binary is also the default)')
    parser.add_argument('--assets', type=Path, default=REPO.parent / 'duke-vr-assets')
    parser.add_argument('--no-source', action='store_true', help='skip the git source archive')
    parser.add_argument('--aa', type=Path, help='an Alien Armageddon 5.66 folder: the voxel set then also gets the AA weapons '
                        'that are built from pieces of AA\'s own voxels')
    parser.add_argument('--game-data', type=Path, default=Path.home() / '.config/eduke32',
                        help='the release builder\'s own game data: a folder with DUKE3D.GRP (Atomic or World Tour) and, for '
                        'the add-on reskins, vacation.grp. The voxel set\'s models are traced from its pickup sprites, so '
                        'the shipped set carries art derived from them (the user\'s decision; docs/vr/PROVENANCE.md). '
                        'Default: ~/.config/eduke32')
    parser.add_argument('--awol', type=Path, default=Path.home() / 'LargeGames/Games/awol',
                        help='the release builder\'s A.W.O.L. install: its weapons are traced from its loadout icons into the '
                        'voxel set (left out, with a note, when the folder is missing)')
    parser.add_argument('--dt', type=Path, default=Path.home() / 'LargeGames/Games/demon_throne_303/Demon Throne v3.03',
                        help='the release builder\'s Demon Throne install: its finished weapons (recipes/dt, RELEASE = True) '
                        'and the gunslinger\'s foot go into the voxel set (left out, with a note, when the folder is missing)')
    parser.add_argument('--amc', type=Path, default=Path.home() / 'LargeGames/Games/amcsquad_522/AMCSquad-EP5-5.2.2',
                        help='the release builder\'s AMC Squad install: its finished weapons (recipes/amc, RELEASE = True) and '
                        'the characters\' hands go into the voxel set (left out, with a note, when the folder is missing)')
    parser.add_argument('--fury', type=Path, default=None, help=argparse.SUPPRESS)   # refused: see below
    parser.add_argument('--voxel-sets', default='base,vacation', help='recipe sets of the voxel set (default: the traced ones; '
                        'aa = the Alien Armageddon drafts, not traced yet)')
    parser.add_argument('--hand-modelled', action='store_true', help='build the voxel set without game data: the recipes\' '
                        'hand-modelled fallbacks (no sprite-derived art, lower fidelity)')
    parser.add_argument('--voxel-prebuilt', type=Path, help='a voxel-original asset folder already built by '
                        'build_original_voxel_pack.py (the hold solving takes most of an hour): packed and gated as it is')
    parser.add_argument('--no-voxel', action='store_true', help='skip building the "Voxel (original)" set (quick tree for tests)')
    args = parser.parse_args()
    if args.fury:
        # The user's decision (2026-12-07): Ion Fury is commercial, so no model made from its art is in a release.
        # The play scripts build them on the player's machine from the player's own fury.grp (build_fury_pack.py).
        sys.exit('make_release: --fury is refused: Ion Fury\'s weapon models are built at launch from the player\'s '
                 'fury.grp (build_fury_pack.py) and never shipped')
    out = args.out.resolve()
    if out.exists() and any(out.iterdir()):
        sys.exit(f'make_release: {out} is not empty')
    game = out / 'eduke32-vr'
    excludes = ['references/', 'previews/', 'masters/', 'work/']

    def excluded(rel):
        return any(rel.startswith(pattern) if pattern.endswith('/') else fnmatch.fnmatch(rel, pattern)
                   for pattern in excludes)

    # Engine side.
    (game / 'package/vr').mkdir(parents=True)
    for name in ('eduke32-vr-play', 'build_vr_def.py', 'build_vr_pack.py', 'build_voxel_pack.py', 'build_original_voxel_pack.py',
                 'build_fury_pack.py', 'money_wad.py'):
        shutil.copy2(REPO / 'package/vr' / name, game / 'package/vr' / name)
    # Code only: the Voxel Duke pack is built on the player's machine from their own download.
    shutil.copytree(REPO / 'package/vr/voxelpack', game / 'package/vr/voxelpack', ignore=shutil.ignore_patterns('__pycache__', '*.pyc'))
    shutil.copytree(REPO / 'package/vr/aa566', game / 'package/vr/aa566')
    shutil.copytree(REPO / 'package/vr/mods', game / 'package/vr/mods')
    shutil.copytree(REPO / 'package/vr/games', game / 'package/vr/games')   # per-game profiles (--game)
    (game / 'docs/vr').mkdir(parents=True)
    for doc in ('PLAYING.md', 'FULL_PITCH.md'):
        if (REPO / 'docs/vr' / doc).is_file():
            shutil.copy2(REPO / 'docs/vr' / doc, game / 'docs/vr' / doc)
    shutil.copy2(REPO / 'README-VR.md', game / 'README-VR.md')
    shutil.copy2(REPO / 'package/common/gpl-2.0.txt', game / 'gpl-2.0.txt')
    if args.binary.is_file():
        shutil.copy2(args.binary, game / 'eduke32-xr')
    amc = args.binary_amc
    if amc is None and args.binary == REPO / 'eduke32-xr' and (REPO / 'eduke32-xr-amc').is_file():
        amc = REPO / 'eduke32-xr-amc'   # resolved the same way as the normal binary
        if args.binary.is_file() and amc.stat().st_mtime < args.binary.stat().st_mtime - 86400:
            print(f'make_release: WARNING: {amc} is more than a day older than {args.binary}; pass --binary-amc to ship a fresh one', file=sys.stderr)
    if amc is not None and not amc.is_file():
        sys.exit(f'make_release: --binary-amc {amc} is not a file')
    if amc is not None:
        shutil.copy2(amc, game / 'eduke32-xr-amc')   # found by eduke32-vr-play next to eduke32-xr
    print(f'make_release: engine binaries: eduke32-xr {"yes" if args.binary.is_file() else "NO"}, '
          f'eduke32-xr-amc {"yes (" + str(amc) + ")" if amc is not None else "no"}')
    if not args.no_source:
        subprocess.run(['git', '-C', str(REPO), 'archive', '--format=tar.gz', '--prefix=eduke32-vr-source/',
                        '-o', str(game / 'eduke32-vr-source.tar.gz'), 'HEAD'], check=True)

    # Original assets only.
    copied = []
    for set_name in ('v7-original', 'v7-original-lowres', 'v6-original'):
        src, dst = args.assets.resolve() / set_name, out / 'duke-vr-assets' / set_name
        if not src.is_dir():
            continue
        if (src / 'manifest.json').is_file():
            excludes_set = excludes + json.loads((src / 'manifest.json').read_text()).get('release_excludes', [])
        else:
            excludes_set = excludes
        for path in sorted((src / 'exports/eduke32').rglob('*')):
            rel = path.relative_to(src).as_posix()
            if path.is_file() and path.suffix in ('.md3', '.png', '.skin', '.skel', '.anim', '.headverts', '.fphide',
                                                  '.handverts_l', '.handverts_r') \
                    and not any(rel.startswith(e) if e.endswith('/') else fnmatch.fnmatch(rel, e) for e in excludes_set):
                target = dst / rel
                target.parent.mkdir(parents=True, exist_ok=True)
                shutil.copy2(path, target)
                copied.append(f'{set_name}/{rel}')
        (dst / 'metadata').mkdir(parents=True, exist_ok=True)
        for name in ASSET_METADATA:
            if (src / 'metadata' / name).is_file():
                shutil.copy2(src / 'metadata' / name, dst / 'metadata' / name)
                copied.append(f'{set_name}/metadata/{name}')
        for name in ('README.md', 'manifest.json', 'pack.json'):
            if (src / name).is_file():
                shutil.copy2(src / name, dst / name)

    leaked = [f'{d.name}/{p.relative_to(d).as_posix()}' for d in (out / 'duke-vr-assets').iterdir()
              for p in d.rglob('*') if p.is_file() and excluded(p.relative_to(d).as_posix())]
    if leaked:
        sys.exit('make_release: excluded files in release: ' + ', '.join(leaked))

    # The assembled tree alone must satisfy the release DEF build.
    for aa in ([], ['--aa']):
        with tempfile.TemporaryDirectory() as data:
            run = subprocess.run([sys.executable, str(game / 'package/vr/build_vr_def.py'), str(out / 'duke-vr-assets'),
                                  data, '--release', *aa], capture_output=True, text=True, check=True)
            if 'WARNING' in run.stderr or ': none' in run.stderr:
                sys.exit('make_release: release DEF build incomplete:\n' + run.stderr)
    # The original set as a ready-to-use mod (drop into any "vrpacks" folder, or -g it).
    for set_name in ('v7-original', 'v7-original-lowres'):
        if (out / 'duke-vr-assets' / set_name / 'pack.json').is_file():
            subprocess.run([sys.executable, str(game / 'package/vr/build_vr_pack.py'), str(out / 'duke-vr-assets'), set_name,
                            str(game / 'vrpacks'), '--release', '--zip'], check=True, capture_output=True, text=True)
    # "Voxel (original)": the port's own voxel set and the default one, built here from the recipes in
    # voxelpack/ against the assembled tree (kit palette, no Voxel Duke data), and shipped ready to use.
    if not args.no_voxel:
        if not args.hand_modelled and not args.voxel_prebuilt and not any(args.game_data.glob('[Dd][Uu][Kk][Ee]3[Dd].[Gg][Rr][Pp]')):
            sys.exit(f'make_release: no DUKE3D.GRP in {args.game_data} (--game-data DIR; the voxel set is traced from it)')
        if args.voxel_prebuilt:
            shutil.copytree(args.voxel_prebuilt, out / 'duke-vr-assets/voxel-original',
                            ignore=shutil.ignore_patterns('previews', '.gamecache', '.*.lock'))
            run = subprocess.run([sys.executable, str(game / 'package/vr/build_vr_pack.py'), str(out / 'duke-vr-assets'),
                                  'voxel-original', str(game / 'vrpacks'), '--release', '--zip'], capture_output=True, text=True)
        else:
            run = subprocess.run([sys.executable, str(game / 'package/vr/build_original_voxel_pack.py'), '--assets',
                                  str(out / 'duke-vr-assets'), '--out', str(game / 'vrpacks'), '--zip', '--release',
                                  '--sets', args.voxel_sets + (',aa' if args.aa and 'aa' not in args.voxel_sets else ''),
                                  *(['--awol', str(args.awol)] if args.awol.is_dir() and not args.hand_modelled else []),
                                  *(['--dt', str(args.dt)] if args.dt.is_dir() and not args.hand_modelled else []),
                                  *(['--amc', str(args.amc)] if args.amc.is_dir() and not args.hand_modelled else []),
                                  *(['--aa', str(args.aa)] if args.aa else []),
                                  *([] if args.hand_modelled else ['--game-data', str(args.game_data)])], capture_output=True, text=True)
        if run.returncode:
            sys.exit('make_release: the voxel set did not build:\n' + run.stdout[-2000:] + run.stderr[-2000:])
        voxel = out / 'duke-vr-assets/voxel-original'
        # Gate: nothing in it may come from Voxel Duke (its models are never redistributed). Pieces of Alien
        # Armageddon's own voxels are allowed, and listed.
        sys.path.insert(0, str(REPO / 'package/vr'))
        import release_gate
        tainted, with_aa, with_game = [], [], []
        for meta in sorted((voxel / 'metadata/assets').glob('*.json')):
            record = json.loads(meta.read_text())
            source = record.get('source') if isinstance(record.get('source'), dict) else {}
            kinds = {part.get('kind', '') for part in record.get('parts', []) if isinstance(part, dict)}
            if source.get('uses_voxel_duke') or any(kind.startswith('voxel_duke') for kind in kinds) or 'PRIVATE' in str(record.get('source')):
                tainted.append(meta.stem)
            # Ion Fury's own voxels (or any other commercial game's): never in a release (built at launch instead).
            from_voxels = source.get('uses_game_voxels') or 'game_voxel' in kinds
            if record.get('game') == 'fury' or from_voxels and record.get('game') not in release_gate.FREE_GAME_VOXELS:
                tainted.append(meta.stem)
            elif from_voxels:
                with_game.append(meta.stem)   # a free mod's own voxels (Demon Throne), listed like AA's
            if source.get('uses_aa_voxels'):
                with_aa.append(meta.stem)
        traced = json.loads((voxel / 'pack.json').read_text()).get('sprite_traced', [])
        if not traced and not args.hand_modelled:
            sys.exit(f'make_release: no model was traced: is DUKE3D.GRP in {args.game_data}? (--game-data DIR, or '
                     '--hand-modelled for the fallbacks)')
        (voxel / 'SPRITE-TRACED.txt').write_text('Models of this set whose sides are traced from the game\'s pickup sprites:\n'
                                                 + ''.join(f'  {name}\n' for name in traced))
        if tainted or (voxel / 'source').exists() or (voxel / 'exports/eduke32/games/fury').exists():
            sys.exit('make_release: the voxel set holds Voxel Duke or Ion Fury data: ' + ', '.join(tainted))
        (voxel / 'AA-VOXELS.txt').write_text('Models of this set built with pieces of Alien Armageddon 5.66\'s own voxels:\n'
                                             + ''.join(f'  {name}\n' for name in with_aa) if with_aa else 'None of this set\'s models use Alien Armageddon voxel data.\n')
        (voxel / 'GAME-VOXELS.txt').write_text('Models of this set built from a free mod\'s own voxels (Demon Throne):\n'
                                               + ''.join(f'  {name}\n' for name in with_game) if with_game else 'None of this set\'s models use another game\'s voxel data.\n')
        shutil.rmtree(voxel / 'previews', ignore_errors=True)
        shutil.rmtree(voxel / '.gamecache', ignore_errors=True)
        # Gate: no game data anywhere in the release (a traced set holds art derived from sprites, never the art files).
        data_files = [p.relative_to(out).as_posix() for p in out.rglob('*') if p.is_file()
                      and (p.suffix.lower() in ('.art', '.grp', '.kvx', '.con') and 'package/vr' not in p.as_posix()
                           and 'games/' not in p.as_posix() and 'mods/' not in p.as_posix() or p.name.upper() == 'PALETTE.DAT')]
        if data_files:
            sys.exit('make_release: game data in the release: ' + ', '.join(data_files[:10]))
        for label, folder in (('Demon Throne', args.dt), ('AMC Squad', args.amc)):
            if not folder.is_dir():
                print(f'make_release: NOTE: no {label} install at {folder}: the voxel set has no {label} models', file=sys.stderr)
        if not args.awol.is_dir():
            print(f'make_release: NOTE: no A.W.O.L. install at {args.awol}: the voxel set has no A.W.O.L. weapons', file=sys.stderr)
        print(f'make_release: voxel set: {len(list((voxel / "exports/eduke32").rglob("*.md3")))} models, '
              f'{len(with_aa)} with Alien Armageddon voxel pieces, '
              f'{(game / "vrpacks/voxel-original.zip").stat().st_size / 1e6:.1f} MB zipped')
    # Gate: no Ion Fury data anywhere in the tree (the Ion Fury models are built at launch from the player's fury.grp).
    sys.path.insert(0, str(REPO / 'package/vr'))
    import release_gate
    leaks = release_gate.scan(out)
    if leaks:
        sys.exit('make_release: Ion Fury data in the release:\n  ' + '\n  '.join(leaks[:20]))
    print(json.dumps({'out': str(out), 'asset_files': len(copied), 'packs': sorted(p.name for p in (game / 'vrpacks').glob('*.zip')),
                      'binary': (game / 'eduke32-xr').is_file(), 'binary_amc': (game / 'eduke32-xr-amc').is_file(),
                      'source_archive': (game / 'eduke32-vr-source.tar.gz').is_file()}, indent=1))


if __name__ == '__main__':
    main()
