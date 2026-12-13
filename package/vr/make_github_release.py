#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Build the public EDuke VR release archives for GitHub (nothing is uploaded).

    make_github_release.py OUT --version vX.Y.Z --windows-dir WINDIR [--linux-binary BIN] [--linux-amc-binary BIN]
                           [--release DIR]

OUT receives
  EDuke-VR-<version>-linux-x86_64.tar.gz   EDuke-VR/ with linux/ (game + libraries), play/join/
                                           install/update .sh
  EDuke-VR-<version>-windows-x64.zip       EDuke-VR/ with windows/ (game + DLLs), play/join .bat,
                                           install/update .ps1
  EDuke-VR-<version>-linux-arm64.tar.gz    (with --linux-arm64-dir) EDuke-VR/ with linux-arm64/ (the
                                           64-bit ARM build: Steam Frame, other arm64 Linux) and
                                           the .sh scripts
  EDuke-VR-voxels.zip                     shared model set, parts and builder assets
Platform launchers and updaters install the shared asset only when file hashes differ.
The player builds optional Voxel Duke and Ion Fury models locally.
No game data and no private model sets. The builder's assets come from make_release.py (run here
unless --release names its output), which copies only the original sets and enforces their release
excludes. The money wad (cut from the player's GRP) is not included. The archives have the
personal bundle's layout, so update.sh/ps1 in either lays a release over an install and keeps
everything else (GRPs, expansions, Voxel Duke, settings, saves).

The Linux binary should be built portable: make NETCODE=1 USE_OPENXR=1 PORTABLE_GLIBC=1 LTO=0
(it then needs glibc 2.38 and GCC 13's libstdc++ with the bundled libraries). AMC Squad needs its own
engine build, the same make line plus AMCSQUAD=1 obj=obj-xr-amc-portable duke3d_game=eduke32-xr-amc-portable
(--linux-amc-binary, default eduke32-xr-amc-portable); it is shipped as linux/eduke32-vr-amc,
windows/eduke32-vr-amc.exe (in --windows-dir, from build_windows.sh) and linux-arm64/eduke32-vr-amc
(in --linux-arm64-dir, from build_linux_arm64.sh), and play-game.sh/.bat pick it for AMCSQUAD.GRP.
"""
import argparse
import hashlib
import zipfile
import json
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[1]
sys.path.insert(0, str(HERE))
import make_personal_bundle as mpb  # noqa: E402  (shared scripts and copy helpers)
import release_gate  # noqa: E402  (no Ion Fury data in a release)

# The Voxel Duke builder and the original-set files it reads (skeleton, hand rig, poses).
BUILDER_SCRIPTS = ('build_voxel_pack.py', 'build_fury_pack.py', 'build_vr_pack.py', 'build_vr_def.py', 'money_wad.py')
BUILDER_ASSETS = ('v6-original', 'v7-original')
# Third-party license texts on the build host (Arch Linux packages), by bundled component.
LINUX_LICENSES = {
    'OpenXR-loader-Apache-2.0.txt': '/usr/share/licenses/spdx/Apache-2.0.txt',
    'opus-COPYING.txt': '/usr/share/licenses/opus/COPYING',
    'libvpx-LICENSE.txt': '/usr/share/licenses/libvpx/LICENSE',
    'flac-COPYING.Xiph.txt': '/usr/share/licenses/flac/COPYING.Xiph',
    'libogg-COPYING.txt': '/usr/share/licenses/libogg/COPYING',
    'jsoncpp-LICENSE.txt': '/usr/share/licenses/jsoncpp/LICENSE',
    'libatomic-GPL-3.0.txt': '/usr/share/licenses/spdx/GPL-3.0-or-later.txt',
    'libatomic-RUNTIME.LIBRARY.EXCEPTION.txt': '/usr/share/licenses/libatomic/RUNTIME.LIBRARY.EXCEPTION',
}
ARM64_LICENSES = {
    'OpenXR-loader-Apache-2.0.txt': '/usr/share/licenses/spdx/Apache-2.0.txt',
    'jsoncpp-LICENSE.txt': '/usr/share/licenses/jsoncpp/LICENSE',
    'opus-COPYING.txt': '/usr/share/licenses/opus/COPYING',
    'libvpx-LICENSE.txt': '/usr/share/licenses/libvpx/LICENSE',
    'flac-COPYING.Xiph.txt': '/usr/share/licenses/flac/COPYING.Xiph',
    'libogg-COPYING.txt': '/usr/share/licenses/libogg/COPYING',
}
WINDOWS_LICENSES = {
    'OpenXR-loader-Apache-2.0.txt': '/usr/share/licenses/spdx/Apache-2.0.txt',
    'opus-COPYING.txt': '/usr/share/licenses/opus/COPYING',
    'SDL2-zlib-LICENSE.txt': '/usr/share/licenses/sdl2-compat/LICENSE.txt',
    'libvpx-LICENSE.txt': '/usr/share/licenses/libvpx/LICENSE',
}

README = '''EDuke VR {version}
Duke Nukem 3D in VR (OpenXR) and on the desktop, based on EDuke32.
https://github.com/@REPO@

You need your own copy of Duke Nukem 3D. Put its DUKE3D.GRP in data/grp/, or have the game
installed (Steam: 20th Anniversary World Tour or Megaton; GOG), where EDuke32 finds it itself.

{platform}
Update:  {update}
         Downloads the latest release for this system from GitHub and lays it over this folder. Files the release
         does not carry stay: your game data, other model sets, settings and saved games.

In VR: Options > VR Setup (model set, snap turn, hand used for weapons, voice chat...).
The first launch fetches EDuke-VR-voxels.zip automatically. Updates reuse matching files.
To install offline, put the matching ZIP beside the play script. Run install-voxels.sh (Linux,
needs curl, sha256sum and unzip) or install-voxels.ps1 (Windows) to retry or repair.
Hands and 3D weapons use the "Voxel (original)" model set (data/vrpacks), the default, for
Duke Nukem 3D and its expansions, Alien Armageddon, Demon Throne, A.W.O.L., AMC Squad and Serious Sam TC. A weapon
it has no model for is held as a solid object made from its pickup picture (VR Setup > Weapons without a
model: Solid pickup, or 2D sprite), and "2D sprites (no models)" in VR Setup > Models turns the models off.
Melee by swinging, hand throws, akimbo guns, Ion Fury's revolver fanning and automatic aim-down-sights each
have a VR Setup option with a button fallback. Optional, for a voxel world and Duke's full voxel body: put your copy of
Voxel Duke Nukem 3D (voxel_duke3d.zip, https://www.moddb.com/mods/voxel-duke-nukem-3d) next to the play
script, in data/ or in Downloads. The play script builds a "Voxel Duke" model set from it once (about
half an hour; needs Python 3 with numpy, scipy and Pillow); choose it in VR Setup > Models.
All your games in one place: put this folder and your game and mod folders (Duke Nukem 3D with its add-on GRPs,
Alien Armageddon, Demon Throne, AMC Squad, A.W.O.L., Ion Fury) in one folder, or put them inside this one, and run
play-game with no arguments: it lists every game it finds and starts the one whose number you type.
Ion Fury (play-game with its install folder): its 3D weapons are built on this computer from your own
fury.grp the first time you start it (a few minutes; the same Python 3 with numpy, scipy and Pillow as Voxel
Duke); no Ion Fury art is included in EDuke VR. Without them Ion Fury draws its own 2D weapons.
Multiplayer: all players need the same version (the server too) and the same game data.
SeriousTC co-op requires the same TC and Atomic DUKE3D.GRP on every machine. Start the server at E1L4.
Join with play-game.sh or play-game.bat followed by "SERIOUSTC_FOLDER" vr -connect HOST:PORT.

Licenses: EDuke32 and EDuke VR are under the GNU GPL version 2 (licenses/gpl-2.0.txt). The Build
engine source is under Ken Silverman's BUILD license (licenses/buildlic.txt: non-commercial use).
The bundled third-party libraries keep their own licenses (licenses/THIRD-PARTY.txt). Duke Nukem 3D
is a trademark of Gearbox Software; no game data is included. Source code: the repository above,
tag {version} (GitHub's "Source code" downloads of this release).
'''
ARM64_TEXT = '''Linux on 64-bit ARM (Steam Frame running SteamOS, other arm64 Linux):
         ./play.sh vr | ./play.sh desktop        ./join.sh HOST[:PORT] [vr|desktop]
         Portable: run it from this folder. On SteamOS, add play.sh as a non-Steam game to start
         it from the Steam library.
         Needs glibc 2.31+, SDL2 and, for VR, an OpenXR runtime with OpenGL support.'''
LINUX_TEXT = '''Linux:   ./play.sh vr | ./play.sh desktop        ./join.sh HOST[:PORT] [vr|desktop]
         Portable: run it from this folder, nothing to install. Needs glibc 2.38+ (Ubuntu 24.04, Debian 13, Fedora 39, Arch...), SDL2 (installed with
         Steam) and, for VR, an OpenXR runtime (SteamVR, Monado/Envision, WiVRn).'''
WINDOWS_TEXT = '''Windows: play.bat vr | play.bat desktop          join.bat HOST[:PORT] [vr|desktop]
         Portable: run it from this folder, nothing to install.
         VR needs an OpenXR runtime (SteamVR, Oculus/Meta, WMR, Virtual Desktop/VDXR).'''
THIRD_PARTY = '''Third-party components bundled with EDuke VR {version}

EDuke VR (this port) and EDuke32: GNU GPL v2 (gpl-2.0.txt); Build engine: BUILD license
(buildlic.txt). EDuke32 also contains code under other free licenses (see its source tree).

{items}
'''
LINUX_ITEMS = '''linux/lib/libopenxr_loader.so.1   Khronos OpenXR loader, Apache License 2.0 (OpenXR-loader-Apache-2.0.txt)
linux/lib/libopus.so.0            Opus, BSD 3-clause (opus-COPYING.txt)
linux/lib/libvpx.so.12            libvpx, BSD 3-clause (libvpx-LICENSE.txt)
linux/lib/libFLAC.so.14           FLAC, BSD 3-clause (flac-COPYING.Xiph.txt)
linux/lib/libogg.so.0             libogg, BSD 3-clause (libogg-COPYING.txt)
linux/lib/libjsoncpp.so.27        JsonCpp, MIT (jsoncpp-LICENSE.txt)
linux/lib/libatomic.so.1          GCC libatomic, GPL v3 with the GCC Runtime Library Exception
                                  (libatomic-GPL-3.0.txt, libatomic-RUNTIME.LIBRARY.EXCEPTION.txt)'''
ARM64_ITEMS = '''linux-arm64/lib/libopenxr_loader.so.1   Khronos OpenXR loader 1.1.60 built from source, Apache License 2.0
                                        (OpenXR-loader-Apache-2.0.txt); it contains JsonCpp, MIT (jsoncpp-LICENSE.txt)
linux-arm64/lib/libopus.so.0            Opus, BSD 3-clause (opus-COPYING.txt)
linux-arm64/lib/libvpx.so.6             libvpx, BSD 3-clause (libvpx-LICENSE.txt)
linux-arm64/lib/libFLAC.so.8            FLAC, BSD 3-clause (flac-COPYING.Xiph.txt)
linux-arm64/lib/libogg.so.0             libogg, BSD 3-clause (libogg-COPYING.txt)'''
WINDOWS_ITEMS = '''windows/openxr_loader.dll         Khronos OpenXR loader, Apache License 2.0 (OpenXR-loader-Apache-2.0.txt)
windows/libopus-0.dll             Opus, BSD 3-clause (opus-COPYING.txt)
windows/eduke32-vr.exe            statically links SDL2 (zlib license, SDL2-zlib-LICENSE.txt) and
                                  libvpx (BSD 3-clause, libvpx-LICENSE.txt)'''
WINDOWS_AMC_ITEM = '''
windows/eduke32-vr-amc.exe        the same, built for AMC Squad'''   # listed only when shipped


def licenses(dest, table, items, version):
    dest.mkdir(parents=True)
    shutil.copy2(REPO / 'package/common/gpl-2.0.txt', dest / 'gpl-2.0.txt')
    shutil.copy2(REPO / 'package/common/buildlic.txt', dest / 'buildlic.txt')
    for name, source in table.items():
        shutil.copy2(source, dest / name)
    (dest / 'THIRD-PARTY.txt').write_text(THIRD_PARTY.format(version=version, items=items))


def shared_voxels(out, release):
    """Keep builder code in platform updates. Only model data changes invalidate the cache."""
    game = release / 'eduke32-vr'
    roots = [(release / 'duke-vr-assets' / name, 'voxelbuilder/duke-vr-assets/' + name)
             for name in BUILDER_ASSETS]
    parts = game / 'package/vr/voxelpack/parts'
    files = [(path, prefix + '/' + path.relative_to(root).as_posix())
             for root, prefix in roots for path in sorted(root.rglob('*')) if path.is_file()]
    files.extend((path, 'voxelbuilder/package/vr/voxelpack/parts/' + path.name)
                 for path in sorted(parts.iterdir()) if path.suffix in ('.vox', '.txt'))
    files.append((game / 'vrpacks/voxel-original.zip', 'data/vrpacks/voxel-original.zip'))
    target = out / 'EDuke-VR-voxels.zip'
    manifest = []
    with zipfile.ZipFile(target, 'w') as archive:
        for path, name in files:
            data = path.read_bytes()
            manifest.append(f'{hashlib.sha256(data).hexdigest()}  {name}\n')
            # Fixed timestamps and order make repeated packaging reproducible.
            method = zipfile.ZIP_STORED if name.endswith('.zip') else zipfile.ZIP_DEFLATED
            archive.writestr(zipfile.ZipInfo(name), data, compress_type=method)
    return ''.join(manifest), hashlib.sha256(target.read_bytes()).hexdigest()


def tree(root, version, platform, binary, windir, release, voxels, arm64dir=None, amc_binary=None):
    """One platform's EDuke-VR/ folder."""
    out = root / 'EDuke-VR'
    data = out / 'data'
    builder = out / 'voxelbuilder'
    (builder / 'package/vr').mkdir(parents=True)
    for name in BUILDER_SCRIPTS:
        shutil.copy2(release / 'eduke32-vr/package/vr' / name, builder / 'package/vr' / name)
    def skip_assets(folder, entries):
        patterns = ['__pycache__', '*.pyc']
        if Path(folder).name == 'parts':
            patterns.extend(['*.vox', '*.txt'])
        return shutil.ignore_patterns(*patterns)(folder, entries)

    shutil.copytree(release / 'eduke32-vr/package/vr/voxelpack', builder / 'package/vr/voxelpack',
                    ignore=skip_assets)
    manifest, digest = voxels
    mpb.write(out / 'voxels.sha256', manifest)
    windows = platform == 'windows'
    helper = 'install-voxels.ps1' if windows else 'install-voxels.sh'
    script = (HERE / helper).read_text().replace('@TAG@', version).replace('@SHA256@', digest)
    mpb.write(out / helper, script, executable=not windows, crlf=windows)
    mpb.copy_mods(data / 'mods')
    mpb.copy_games(data / 'games')
    (data / 'vrpacks').mkdir(parents=True, exist_ok=True)
    (data / 'grp').mkdir(parents=True)
    (data / 'grp/PUT DUKE3D.GRP HERE.txt').write_text('Optional: put your DUKE3D.GRP here (else an installed copy is found).\n')
    mpb.write(out / 'VERSION', version + '\n')
    if platform in ('linux', 'linux-arm64'):
        if platform == 'linux':
            mpb.copy_linux_build(binary, out / 'linux', amc_binary)
        else:
            shutil.copytree(arm64dir, out / 'linux-arm64')
        mpb.write(out / 'play.sh', mpb.SH_PLAY, True)
        mpb.write(out / 'play-game.sh', mpb.SH_GAME, True)
        mpb.write(out / 'join.sh', mpb.SH_JOIN_ANY, True)
        mpb.write(out / 'update.sh', mpb.SH_UPDATE, True)
        if platform == 'linux':
            licenses(out / 'licenses', LINUX_LICENSES, LINUX_ITEMS, version)
            text = LINUX_TEXT
        else:
            licenses(out / 'licenses', ARM64_LICENSES, ARM64_ITEMS, version)
            text = ARM64_TEXT
        update = './update.sh'
    else:
        mpb.copy_windows_build(windir, out / 'windows')
        mpb.write(out / 'play.bat', mpb.BAT_PLAY, crlf=True)
        mpb.write(out / 'play-game.bat', mpb.BAT_GAME, crlf=True)
        mpb.write(out / 'join.bat', mpb.BAT_JOIN_ANY, crlf=True)
        mpb.write(out / 'update.ps1', mpb.PS_UPDATE, crlf=True)
        licenses(out / 'licenses', WINDOWS_LICENSES,
                 WINDOWS_ITEMS + (WINDOWS_AMC_ITEM if (out / 'windows/eduke32-vr-amc.exe').is_file() else ''), version)
        text, update = WINDOWS_TEXT, 'powershell -ExecutionPolicy Bypass -File update.ps1'
    mpb.write(out / 'README.txt', README.format(version=version, platform=text, update=update),
              crlf=platform == 'windows')
    return out


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('out', type=Path)
    parser.add_argument('--version', required=True, help='release tag, e.g. v0.1.0')
    parser.add_argument('--linux-binary', type=Path, default=REPO / 'eduke32-xr-portable')
    parser.add_argument('--linux-amc-binary', type=Path, default=REPO / 'eduke32-xr-amc-portable', help='the AMC Squad engine build (skipped, with a warning, when missing)')
    parser.add_argument('--windows-dir', type=Path, required=True, help='eduke32-vr.exe, openxr_loader.dll, libopus-0.dll')
    parser.add_argument('--linux-arm64-dir', type=Path, help='prebuilt 64-bit ARM build: eduke32-vr and lib/ (package/vr/build_linux_arm64.sh)')
    parser.add_argument('--release', type=Path, help='an existing make_release.py output (else one is made)')
    args = parser.parse_args()
    out = args.out.resolve()
    if out.exists() and any(out.iterdir()):
        sys.exit(f'make_github_release: {out} is not empty')
    out.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=out) as scratch:
        scratch = Path(scratch)
        release = args.release
        if release is None:
            release = scratch / 'release'
            subprocess.run([sys.executable, str(HERE / 'make_release.py'), str(release), '--no-source',
                            '--binary', str(args.linux_binary)], check=True, stdout=subprocess.DEVNULL)
        voxels = shared_voxels(out, release)
        name = f'EDuke-VR-{args.version}'
        amc = mpb.amc_binary_or_none(args.linux_amc_binary)
        lin = tree(scratch / 'linux', args.version, 'linux', args.linux_binary, None, release, voxels, amc_binary=amc)
        subprocess.run(['tar', '-czf', str(out / f'{name}-linux-x86_64.tar.gz'), '-C', str(lin.parent), lin.name], check=True)
        if args.linux_arm64_dir:
            arm = tree(scratch / 'arm64', args.version, 'linux-arm64', None, None, release, voxels, args.linux_arm64_dir)
            subprocess.run(['tar', '-czf', str(out / f'{name}-linux-arm64.tar.gz'), '-C', str(arm.parent), arm.name], check=True)
        win = tree(scratch / 'windows', args.version, 'windows', None, args.windows_dir, release, voxels)
        subprocess.run(['zip', '-qr', str(out / f'{name}-windows-x64.zip'), win.name], cwd=win.parent, check=True)
    archives = sorted(str(p) for p in out.iterdir())
    # Gate: Ion Fury's weapon models are built on the player's machine from their fury.grp, never shipped. Nothing
    # made from it (or the game's data) may be in any archive, nor in a model set or overlay zipped inside one.
    leaks = [item for archive in archives for item in release_gate.scan(archive)]
    if leaks:
        for archive in archives:
            Path(archive).unlink()
        sys.exit('make_github_release: Ion Fury data in the release (archives deleted):\n  ' + '\n  '.join(leaks[:20]))
    print(json.dumps({'version': args.version, 'archives': archives}, indent=1))


if __name__ == '__main__':
    main()
