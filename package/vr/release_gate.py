#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Release gate: no game data, private model set or personal detail in a release.

    release_gate.py PATH...      (folders, .zip, .tar.gz archives; exits 1 and lists what it found)

Ion Fury is a commercial game: its weapon models are built on the player's machine from the player's own fury.grp
(build_fury_pack.py) and must never be in a download. This looks through folders and archives, and through the
zips inside them (model sets and their game overlays), for:
  - Ion Fury's data: fury.grp, any KVX voxel, an extracted game cache;
  - the built set: voxel-fury(.zip), vr_fury_* models, a "fury" game overlay (vrpack/addons/fury[.zip], pack.txt
    "addon=fury" / "only_game=fury"), exports/eduke32/games/fury/;
  - model records made from a game's voxels (metadata JSON with "game": "fury", or "uses_game_voxels" / "game_voxel"
    parts of any game but the free mods in FREE_GAME_VOXELS: Demon Throne).
The code that builds them (voxelpack/recipes/fury/*.py, build_fury_pack.py) and Ion Fury's VR profile
(games/fury/vrgame.txt: tile names, no art) are allowed.
Serious Sam: The Build Engine Encounter is a strictly non-commercial mod with third-party game art: the port uses the
player's installed copy only, so its scripts, DEF, maps and launch files are refused too (ss3ddefs.def, SS3DCONS/,
SERIOUS*.map, PLAY_TC.BAT); its VR profile (games/serioustc/vrgame.txt) is allowed.
Also refused anywhere: game data files (.art, .grp, palette.dat), a model set marked redistributable=0 or made from
Voxel Duke, this machine's home folder path and the committer's e-mail address inside any file, and an archive that is
empty or cannot be read (a gate that saw nothing has not passed anything).
"""
import io
import json
import re
import subprocess
import sys
import tarfile
import zipfile
from pathlib import Path

ALLOWED = (re.compile(r'(^|/)voxelpack/recipes/fury/[^/]+\.py$'), re.compile(r'(^|/)games/fury/[^/]+\.(txt|con|md)$'),
           re.compile(r'(^|/)games/serioustc/[^/]+\.(txt|md)$'),
           re.compile(r'(^|/)build_fury_pack\.py$'))
NAMES = (re.compile(r'(^|/)fury\.grp$'), re.compile(r'\.kvx$'), re.compile(r'(^|/)voxel-fury(\.zip|\.built|\.failed|/|$)'),
         re.compile(r'(^|/)\.?voxel-fury\.build(/|$)'), re.compile(r'(^|/)vr_fury_[^/]*$'), re.compile(r'(^|/)gamecache(/|$)'),
         re.compile(r'(^|/)vrpack/addons/fury(\.zip|/|$)'), re.compile(r'(^|/)exports/eduke32/games/fury(/|$)'),
         re.compile(r'(^|/)vr_hand_(left|right)_shell_fury\.'),
         # Serious Sam TC (lower-cased paths)
         re.compile(r'(^|/)ss3ddefs\.def$'), re.compile(r'(^|/)ss3dcons(/|$)'), re.compile(r'(^|/)serious[0-9][^/]*\.map$'),
         re.compile(r'(^|/)play_tc\.bat$'),
         # any game's data
         re.compile(r'\.(art|grp)$'), re.compile(r'(^|/)palette\.dat$'))


def personal():
    """What identifies whoever builds the release (never written down here): the home folder and git's e-mail."""
    words = [str(Path.home()) + '/'] if len(Path.home().parts) > 2 else []
    mail = subprocess.run(['git', 'config', 'user.email'], capture_output=True, text=True, cwd=Path(__file__).parent).stdout.strip()
    if '@' in mail and not mail.endswith('@users.noreply.github.com'):
        words.append(mail)
    return [w.encode() for w in words]


PERSONAL = personal()

# Free mods whose own voxels may be shipped in models made from them (like Alien Armageddon's, which its records
# mark uses_aa_voxels): Demon Throne (WGR2/michaelvoxels). Every other game's voxels (Ion Fury's) never ship.
FREE_GAME_VOXELS = ('dt',)


def check_member(name, read, where, found):
    """name: a path inside WHERE; read(): its bytes (only called when needed)."""
    path = name.replace('\\', '/').lower()
    label = f'{where}:{name}' if where else name
    if any(rule.search(path) for rule in ALLOWED):
        return
    if any(rule.search(path) for rule in NAMES):
        found.append(label)
        return
    data = read()
    if any(word in data for word in PERSONAL):
        found.append(label + ' (a personal path or address)')
        return
    if path.endswith('vrpack/pack.txt'):
        text = data.decode('utf-8', 'replace')
        if re.search(r'^redistributable=(0|false|no)\b', text, re.M | re.I):
            found.append(label + ' (a private model set)')
        if re.search(r'^(addon=fury\b|only_game=fury\b)', text, re.M | re.I):
            found.append(label + ' (an Ion Fury overlay)')
    elif path.endswith('.json') and '/metadata/' in '/' + path:
        try:
            record = json.loads(data)
        except ValueError:
            found.append(label + ' (unreadable model record)')
            return
        records = [record] + (list(record.values()) if isinstance(record, dict) else [])
        for r in records:
            if not isinstance(r, dict):
                continue
            source = r.get('source') if isinstance(r.get('source'), dict) else {}
            parts = r.get('parts') if isinstance(r.get('parts'), list) else []   # (some records count parts)
            kinds = {p.get('kind') for p in parts if isinstance(p, dict)}
            if source.get('uses_voxel_duke') or any(str(kind).startswith('voxel_duke') for kind in kinds):
                found.append(label + ' (made from Voxel Duke)')
                return
            from_voxels = source.get('uses_game_voxels') or 'game_voxel' in kinds
            if r.get('game') == 'fury' or from_voxels and r.get('game') not in FREE_GAME_VOXELS:
                found.append(label + ' (a model made from a game\'s own voxels)')
                return
    elif path.endswith(('.zip', '.pk3')):
        try:
            with zipfile.ZipFile(io.BytesIO(data)) as inner:
                scan_zip(inner, label, found)
        except zipfile.BadZipFile:
            found.append(label + ' (unreadable archive)')


def scan_zip(archive, where, found):
    if not archive.infolist():
        found.append(where + ' (empty archive)')
    for info in archive.infolist():
        if not info.is_dir():
            check_member(info.filename, lambda info=info: archive.read(info), where, found)


def scan(path, found=None):
    """Every Ion Fury leak in a folder, zip or tar archive (recursing into zips)."""
    found = [] if found is None else found
    path = Path(path)
    seen = 0
    if path.is_dir():
        for entry in sorted(path.rglob('*')):
            if entry.is_file():
                seen += 1
                check_member(entry.relative_to(path).as_posix(), entry.read_bytes, str(path), found)
            elif entry.is_dir() and any(r.search(entry.relative_to(path).as_posix().lower() + '/') for r in NAMES):
                found.append(f'{path}:{entry.relative_to(path).as_posix()}/')
        if not seen:
            found.append(f'{path} (nothing in it)')
        return found
    try:
        if zipfile.is_zipfile(path):
            with zipfile.ZipFile(path) as archive:
                scan_zip(archive, str(path), found)
        elif path.is_file() and tarfile.is_tarfile(path):
            with tarfile.open(path) as archive:
                for member in archive:
                    if member.isfile():
                        seen += 1
                        check_member(member.name, lambda m=member: archive.extractfile(m).read(), str(path), found)
            if not seen:
                found.append(f'{path} (empty archive)')
        elif path.suffix.lower() in ('.zip', '.gz', '.tgz', '.tar', '.xz') or not path.is_file():
            found.append(f'{path} (missing, or not a readable archive)')
        else:
            check_member(path.name, path.read_bytes, str(path.parent), found)      # (checksums, notes)
    except (OSError, EOFError, tarfile.TarError, zipfile.BadZipFile) as error:
        found.append(f'{path} (unreadable: {error})')
    return found


def main():
    if not sys.argv[1:]:
        raise SystemExit(__doc__)
    found = []
    for path in sys.argv[1:]:
        scan(path, found)
    for item in found:
        print('release_gate: must not ship:', item, file=sys.stderr)
    return 1 if found else 0


if __name__ == '__main__':
    sys.exit(main())
