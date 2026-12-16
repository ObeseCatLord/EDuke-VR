#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Build an EDuke32 VR model pack as an ordinary mod folder or zip.

Usage: build_vr_pack.py ASSETS PACKDIR OUT [--release] [--glow] [--zip]

ASSETS is the duke-vr-assets checkout and PACKDIR one of its pack directories (one with a pack.json,
e.g. v7-original). The pack is written to OUT/<name>/, or to OUT/<name>.zip with --zip. Without --zip
the files are symlinks into ASSETS (quick to rebuild; for local use); the zip holds real copies (for
sharing; with --release it refuses non-redistributable packs).

Layout, like any mod:
  vrpack.def                 the models (EDuke32 DEF), Duke Nukem 3D and its add-ons
  vrpack_aa.def              the models for Alien Armageddon (when the assets have its arsenal)
  vrpack/pack.txt            name=, title=, filter=, redistributable=, autoload_games=, supersedes=
  vrpack/hand-rig.txt        VR hand rig, holds and full body (hand-rig-aa.txt for AA)
  vrpack/hud-model-map-aa.txt
  vrpack/autoload/*.zip      game data the pack brings (e.g. a voxel world), loaded with it
  vrpack/addons/NAME/        add-on overlay (NAME.zip in a zipped pack): vrpack.def, vrpack/hand-rig.txt and the
                             reskin models for the game with an official add-on loaded. pack.json "addons":
                             {"vacation": "VACA1.MAP"} names each overlay and a file only that add-on has;
                             the game puts the overlay in front of the pack when it finds that file.
  vr_*.md3/.png/...          model files referenced by the above

The game loads a pack from a "vrpacks/" folder on its search path ([Setup] VRModelPack in the config
or -vrpack NAME), or any pack given like another mod (-g PACK.zip, -j PACKDIR).
"""
import json
import shutil
import subprocess
import sys
import zipfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
SPECIAL = {'hand-rig.txt', 'hud-model-map.txt', 'pack-filter.txt', 'pack-autoload.txt'}
# Other games' overlays: a file only that game's data has (the game loads the overlay when it finds it).
GAME_SIGNATURES = {'awol': 'data/awol_names.con', 'fury': 'fury.def', 'dt': 'WGR2/WGR2GAME.CON', 'amc': 'AMCSQUAD.DEF',
                   'serioustc': 'DATA/SS3DCONS/SS3DVARS.CON'}


def run_builder(assets, data, packdir, aa, flags, addon='', game=''):
    data.mkdir(parents=True)
    command = [sys.executable, str(HERE / 'build_vr_def.py'), str(assets), str(data), f'--pack={packdir}', *flags]
    if addon:
        command.append(f'--addon={addon}')
    if game:
        command.append(f'--game={game}')
    if aa:
        command.append('--aa')
    result = subprocess.run(command, capture_output=True, text=True)
    if result.returncode:
        raise SystemExit(f'build_vr_pack: {packdir}{" (aa)" if aa else ""}: {result.stderr.strip()}')
    return result.stdout, result.stderr


def put(archive, name, payload, method=zipfile.ZIP_DEFLATED):
    # Do not invalidate voxel downloads when an export only changed mtimes.
    archive.writestr(zipfile.ZipInfo(name), payload, compress_type=method)


def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    if len(args) != 3:
        raise SystemExit(__doc__)
    assets, packdir, out = Path(args[0]).resolve(), args[1], Path(args[2])
    release, as_zip = '--release' in sys.argv, '--zip' in sys.argv
    flags = [f for f in ('--release', '--glow') if f in sys.argv]
    info = json.loads((assets / packdir / 'pack.json').read_text())
    name = info.get('name', packdir)
    if release and info.get('redistributable') is False:
        raise SystemExit(f'build_vr_pack: {packdir} is not redistributable')
    out.mkdir(parents=True, exist_ok=True)
    stage = out / f'.{name}.build'
    if stage.exists():
        shutil.rmtree(stage)
    pack = stage / 'pack'
    (pack / 'vrpack').mkdir(parents=True)

    files = {}   # pack file name -> real source path
    notes = []
    variants = [('vrpack.def', 'hand-rig.txt', False)]
    if (assets / 'aa-v1/metadata/arsenal_inventory.json').is_file() or (assets / 'v6-original/metadata/aa_inventory.json').is_file():
        variants.append(('vrpack_aa.def', 'hand-rig-aa.txt', True))
    autoload, texture_filter = [], ''
    for def_name, rig_name, aa in variants:
        data = stage / ('aa' if aa else 'duke3d')
        text, log = run_builder(assets, data, packdir, aa, flags)
        notes += [line for line in log.splitlines() if 'WARNING' in line]
        (pack / def_name).write_text(f'// EDuke32 VR model pack "{name}" ({"Alien Armageddon" if aa else "Duke Nukem 3D"}); '
                                     'built by build_vr_pack.py\n' + text)
        for entry in sorted(data.iterdir()):
            if entry.name in SPECIAL or not (entry.is_symlink() or entry.is_file()):
                continue
            files.setdefault(entry.name, entry.resolve())
        if (data / 'hand-rig.txt').is_file():
            (pack / 'vrpack' / rig_name).write_text((data / 'hand-rig.txt').read_text())
        if aa and (data / 'hud-model-map.txt').is_file():
            (pack / 'vrpack' / 'hud-model-map-aa.txt').write_text((data / 'hud-model-map.txt').read_text())
        if not aa:
            texture_filter = (data / 'pack-filter.txt').read_text().strip() if (data / 'pack-filter.txt').is_file() else ''
            if (data / 'pack-autoload.txt').is_file():
                autoload = [Path(line) for line in (data / 'pack-autoload.txt').read_text().splitlines() if line]
    for path in autoload:
        files[f'vrpack/autoload/{path.name}'] = path
    # Add-on overlays: the DEF and rig for the game with the add-on loaded, and the files only they use.
    addons = {n: sig for n, sig in info.get('addons', {}).items()
              if n.replace('_', '').replace('-', '').isalnum() and (assets / packdir / 'exports/eduke32/addons' / n).is_dir()}
    overlays = {}
    for addon in sorted(addons):
        data = stage / f'addon-{addon}'
        text, log = run_builder(assets, data, packdir, False, flags, addon)
        notes += [line for line in log.splitlines() if 'WARNING' in line]
        own = {'vrpack.def': f'// EDuke32 VR model pack "{name}" (Duke Nukem 3D with the add-on "{addon}"); '
                             'built by build_vr_pack.py\n' + text,
               'vrpack/hand-rig.txt': (data / 'hand-rig.txt').read_text() if (data / 'hand-rig.txt').is_file() else ''}
        links = {entry.name: entry.resolve() for entry in sorted(data.iterdir())
                 if entry.name not in SPECIAL and (entry.is_symlink() or entry.is_file()) and entry.name not in files}
        overlays[addon] = (own, links)
    # Game overlays (pack.json "game_overlays": {"awol": "data/awol_names.con"}): like an add-on overlay, loaded when
    # the named file is in the game's data, but with that game's own weapons, hand rig and HUD-tile map instead of Duke's.
    # A pack's games/<game> folder that pack.json does not list yet (a dev tree built before the game had models)
    # gets the known signature.
    known = {g: sig for g, sig in GAME_SIGNATURES.items()
             if any((assets / packdir / 'exports/eduke32/games' / g).rglob('*.md3'))}
    for gname, sig in sorted({**known, **info.get('game_overlays', {})}.items()):
        if not (assets / packdir / 'exports/eduke32/games' / gname).is_dir():
            continue
        data = stage / f'game-{gname}'
        text, log = run_builder(assets, data, packdir, False, flags, game=gname)
        notes += [line for line in log.splitlines() if 'WARNING' in line]
        own = {'vrpack.def': f'// EDuke32 VR model pack "{name}" ({gname}); built by build_vr_pack.py\n' + text,
               'vrpack/hand-rig.txt': (data / 'hand-rig.txt').read_text() if (data / 'hand-rig.txt').is_file() else '',
               'vrpack/hud-model-map.txt': (data / 'hud-model-map.txt').read_text() if (data / 'hud-model-map.txt').is_file() else ''}
        links = {entry.name: entry.resolve() for entry in sorted(data.iterdir())
                 if entry.name not in SPECIAL and (entry.is_symlink() or entry.is_file()) and entry.name not in files}
        overlays[gname] = (own, links)
        addons[gname] = sig
    games = info.get('games', ['duke3d', 'aa566'])
    (pack / 'vrpack' / 'pack.txt').write_text(
        f'name={name}\ntitle={info.get("title", name)}\nfilter={texture_filter}\n'
        f'redistributable={0 if info.get("redistributable") is False else 1}\n'
        + (f'autoload_games={",".join(games)}\n' if autoload else '')
        + (f'supersedes={",".join(info["supersedes"])}\n' if info.get('supersedes') else '')
        # A set made for one game only (the Ion Fury set, which VR Setup lists only while Ion Fury runs, by its name
        # voxel-fury); release_gate.py also refuses any pack marked so.
        + (f'only_game={info["only_game"]}\n' if info.get('only_game') else '')
        + ''.join(f'addon={addon} {addons[addon]}\n' for addon in sorted(overlays)))

    if as_zip:
        target = out / f'{name}.zip'
        tmp = out / f'.{name}.zip.part'
        with zipfile.ZipFile(tmp, 'w', zipfile.ZIP_DEFLATED) as archive:
            for path in sorted(pack.rglob('*')):
                if path.is_file():
                    put(archive, path.relative_to(pack).as_posix(), path.read_bytes())
            for rel, source in sorted(files.items()):
                put(archive, rel, Path(source).read_bytes())
            for addon, (own, links) in sorted(overlays.items()):
                inner = stage / f'{addon}.zip'
                with zipfile.ZipFile(inner, 'w', zipfile.ZIP_DEFLATED) as overlay:
                    for rel, text in sorted(own.items()):
                        put(overlay, rel, text)
                    for rel, source in sorted(links.items()):
                        put(overlay, rel, Path(source).read_bytes())
                put(archive, f'vrpack/addons/{addon}.zip', inner.read_bytes(), zipfile.ZIP_STORED)
        tmp.replace(target)
    else:
        for rel, source in files.items():
            (pack / rel).parent.mkdir(parents=True, exist_ok=True)
            (pack / rel).symlink_to(source)
        for addon, (own, links) in overlays.items():
            root = pack / 'vrpack/addons' / addon
            for rel, text in own.items():
                (root / rel).parent.mkdir(parents=True, exist_ok=True)
                (root / rel).write_text(text)
            for rel, source in links.items():
                (root / rel).symlink_to(source)
        target = out / name
        old = out / f'.{name}.old'
        if old.exists():
            shutil.rmtree(old)
        if target.exists():
            target.rename(old)
        pack.rename(target)
        if old.exists():
            shutil.rmtree(old)
    shutil.rmtree(stage)
    print(target)
    for note in notes:
        print(note, file=sys.stderr)


if __name__ == '__main__':
    main()
