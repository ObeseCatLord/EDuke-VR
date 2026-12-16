#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Assemble the EDuke32 VR model DEF, hand rig and HUD-tile map.

Usage: build_vr_def.py ASSETS DATA [--aa] [--release] [--glow] [--pack=NAME] [--addon=NAME]
       build_vr_def.py ASSETS --list-packs [--release]

--addon=NAME (e.g. vacation): the DEF and rig for the game with that official add-on loaded. An add-on
reskins weapons by replacing the art of the stock tiles, so its reskin models take the stock weapons'
model tiles: every exports/eduke32/addons/NAME/vr_<weapon>.md3 (and vr_boot.md3) the pack has replaces
the base weapon's model, with its own hold pose hold_NAME_<weapon>, and its vr_duke / vr_duke_body /
vr_duke_ik files (the add-on's own Duke) replace the pack's; the rest is the base set.
build_vr_pack.py writes this as the pack's add-on overlay, which the game loads when it finds the add-on.

ASSETS is the duke-vr-assets checkout, DATA the private output directory (the
game's -j search path). Prints the DEF to stdout and writes DATA/hand-rig.txt
and DATA/hud-model-map.txt; reports the chosen sources on stderr.

Sources in priority order:
  v6-original       original, redistributable models (always preferred)
  private fallbacks older packages that contain or derive from commercial
                    game data (Duke Nukem Forever); local use only, never with
                    --release
Tiles: 21 stock pistol, 30020+weapon held weapons, 30010/30011 single-mesh
hands, 30020 mighty foot boot, 30060 aiming laser, 30061-30064 wheel parts, 30066 first-person body (torso/legs), 30067 full IK body, 30266+side wrist-cut hands, 30270+pchar*2+side character hands, APLAYER (1405+) Duke for both third and first person (torso/legs),
30100+family AA held weapons,
30200+side*32+segment finger-tracking hand segments, 30264+side single-shell hands.
"""
import json
import shutil
import struct
import sys
from pathlib import Path

BASE, LEGACY = 'v7-original', 'v6-original'   # the original set, and the older one it replaces part by part

# Alien Armageddon families that are the stock Duke weapons (AA draws them with Duke 3D's own art).
AA_STOCK = {'duke_pistol': 'pistol', 'duke_defender': 'shotgun', 'duke_ripper': 'chaingun', 'duke_rpg': 'rpg',
            'pipebomb': 'pipebomb', 'tripmine': 'tripbomb', 'shrinker': 'shrinker', 'expander': 'expander',
            'devastator': 'devastator', 'freezer': 'freezer', 'detonator': 'detonator'}
WEAPONS = {1: 'pistol', 2: 'shotgun', 3: 'chaingun', 4: 'rpg', 5: 'pipebomb', 6: 'shrinker', 7: 'devastator',
           8: 'tripbomb', 9: 'freezer', 10: 'detonator', 11: 'expander', 12: 'flamethrower'}
# Games whose player picks one of several characters, each with its own VR hands: the gamevar that names the
# character and each character's number in it. A game overlay's hands for a character are the pack's
# exports/eduke32/games/<game>/hands/<name>/vr_hand_<side>_shell.{md3,png,skin} (the folder games/<game>/hands
# itself holds the game's shared hands). AMC Squad: DATA/STATIC.CON (15 is Micky without his suit, 20 Cassandra).
# charonly: a character without its own hands keeps the game's 2D weapon sprites (AMC's sprites draw each
# character's own arms), never another character's hands.
GAME_CHARACTERS = {
    'amc': dict(var='CHAR', charonly=True, names={
        'james': 0, 'zaxtor': 1, 'merlijn': 2, 'highwire': 3, 'sang': 4, 'rusty': 5, 'geoffrey': 6, 'mikko': 7,
        'cultist': 9, 'bombshell': 10, 'maarten': 11, 'jane': 12, 'micky': 13, 'snowfall': 14, 'micky_nosuit': 15,
        'rosa': 16, 'kagura': 17, 'wheaton': 18, 'cassandra': 20}),
    'dt': dict(var='character', charonly=False, names={'gunslinger': 0, 'knight': 1}),
}
MAX_CHARACTERS = 32   # vr.cpp HandRig::MaxCharacters; hands on tiles 30270 + 2 * character + side
# AMC Squad's engine build moves the VR tile block up (source/duke3d/src/vrtiles.h XR_TILE_OFFSET): its DEF must
# name the moved tiles; the rig and HUD-tile map keep the logical numbers (the game shifts them when it reads them).
TILE_OFFSET = {'amc': 20400}
# Held models of another game: 30100.. plus the free stretches of the VR block (30200-30333 are the hands, 30400-30431
# name tags, 30450 the wrist map, 30500-30540 rings).
GAME_MODEL_TILES = [(30100, 100), (30334, 66), (30451, 29)]
# A character's other looks (games/<game>/hands/<look>, named in games/<game>/hands/looks.txt): two tiles each.
LOOK_TILES = list(range(30432, 30450)) + list(range(30480, 30500))
LOOK_MODES = ('is', 'not', 'below', 'above', 'bits')


def game_model_tile(index, game=None):
    for first, count in GAME_MODEL_TILES:
        if index < count:
            return first + index
        index -= count
    # AMC 5.2.2 uses ART through 44438. Its extended build takes raw tile
    # IDs outside the logical VR range in both the DEF and rig. Never use
    # this space on stock EDuke32. The engine checks this bank before loading the pack.
    if game == 'amc' and 0 <= index < 300:
        return 50100 + index
    sys.exit(f'build_vr_def: more than {sum(c for _, c in GAME_MODEL_TILES)} held models for one game')


JOINTS = ['palm', 'wrist', 'thumb_metacarpal', 'thumb_proximal', 'thumb_distal', 'thumb_tip',
          'index_metacarpal', 'index_proximal', 'index_intermediate', 'index_distal', 'index_tip',
          'middle_metacarpal', 'middle_proximal', 'middle_intermediate', 'middle_distal', 'middle_tip',
          'ring_metacarpal', 'ring_proximal', 'ring_intermediate', 'ring_distal', 'ring_tip',
          'little_metacarpal', 'little_proximal', 'little_intermediate', 'little_distal', 'little_tip']


def list_packs(assets, release):
    """Installed model sets as NAME=TITLE=DIRECTORY lines: every directory with a pack.json and
    exports/eduke32 (private ones left out with --release, and any a listed pack "supersedes");
    the defaults first (the built Voxel Duke, then the low-res and full original sets)."""
    packs = []
    for root in sorted(p for p in assets.iterdir() if not p.name.startswith('.')   # builders' staging folders
                       and (p / 'exports/eduke32').is_dir() and (p / 'pack.json').is_file()):
        info = json.loads((root / 'pack.json').read_text())
        if release and info.get('redistributable') is False:
            continue
        packs.append((info.get('name', root.name), root, info))
    superseded = {name for _, _, info in packs for name in info.get('supersedes', [])}
    rank = {'voxel-original': 0, 'voxel': 1, 'original-lowres': 2, 'original': 3}
    for name, root, info in sorted(packs, key=lambda p: (rank.get(p[0], 4), p[1].name)):
        if name in superseded or root.name in superseded:
            continue
        title = (info.get('title') or root.name).replace(';', ',').replace('=', '-')
        print(f"{name}={title}={root.name}")


def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    aa, release = '--aa' in sys.argv, '--release' in sys.argv
    if '--list-packs' in sys.argv:
        return list_packs(Path(args[0]), release)
    # Glow maps make the headset draw every VR model once per eye instead of once for both
    # (multiview); the parts that must glow (laser, wheel pointer and beam) are drawn fullbright.
    glow_maps = '--glow' in sys.argv
    assets, data = Path(args[0]), Path(args[1])
    # --pack NAME: a model pack beside v6-original (e.g. a private one); any file it lacks comes
    # from v6-original, so a pack may replace only some models.
    pack_name = next((a.split('=', 1)[1] for a in sys.argv if a.startswith('--pack=')), BASE)
    addon = next((a.split('=', 1)[1] for a in sys.argv if a.startswith('--addon=')), '')
    # --game=NAME (awol, dt, amc, fury): the DEF, rig and HUD-tile map for another game built on EDuke32. Its
    # weapons are the pack's exports/eduke32/games/NAME/*.md3 on the HUD-mapped tiles (30100+), each shown for
    # the game's HUD tiles its record lists; none of Duke's weapons, foot or body are in it.
    game = next((a.split('=', 1)[1] for a in sys.argv if a.startswith('--game=')), '')
    pack_root = assets / pack_name
    if pack_name not in (BASE, LEGACY) and not pack_root.is_dir():
        sys.exit(f'build_vr_def: no model pack {pack_root}')
    pack_info = json.loads((pack_root / 'pack.json').read_text()) if (pack_root / 'pack.json').is_file() else {}
    if release and pack_info.get('redistributable') is False:
        sys.exit(f'build_vr_def: pack {pack_name} is not redistributable')

    class PackDir(type(Path())):
        """exports/eduke32 of the chosen pack, falling back file by file to v7-original, then to the
        legacy v6-original for parts not remade yet."""
        def __truediv__(self, rel):
            # A standalone pack (pack.json "standalone": true) never borrows another set's weapons, hands,
            # foot or body: what it lacks is drawn as the game's own sprite. Only the port's own interface
            # parts (aiming laser, weapon wheel) are shared.
            if pack_info.get('standalone') and not str(rel).startswith(('vr_laser', 'vr_wheel')):
                return pack_root / 'exports/eduke32' / rel
            for root in (pack_root, assets / BASE, assets / LEGACY):
                chosen = root / 'exports/eduke32' / rel
                if chosen.exists():
                    return chosen
            return chosen

    v6 = PackDir(pack_root / 'exports/eduke32')
    out, notes = [], []
    if pack_name not in (BASE, LEGACY):
        notes.append(f'model pack: {pack_name}' + (' (PRIVATE, not redistributable)' if pack_info.get('redistributable') is False else ''))
    # Pack-wide texture filter (e.g. "nearest": no filtering at all) for the launcher.
    (data / 'pack-filter.txt').write_text(pack_info.get('texture_filter', '') + '\n')
    # Extra game data the pack wants loaded (e.g. a voxel world mod), only for the games it lists.
    games = pack_info.get('games', ['duke3d', 'aa566'])
    autoload = [str((pack_root / rel).resolve()) for rel in pack_info.get('autoload', [])
                if (pack_root / rel).is_file() and ('aa566' if aa else 'duke3d') in games]
    (data / 'pack-autoload.txt').write_text(''.join(path + '\n' for path in autoload))
    if autoload:
        notes.append('pack autoload: ' + ', '.join(Path(a).name for a in autoload))
    private_used = []

    def link(source, name):
        target = data / name
        if target.is_symlink() or target.exists():
            target.unlink()
        try:
            target.symlink_to(source)
        except OSError:   # Windows without symlink rights: a copy (build_vr_pack.py takes either)
            shutil.copy2(source, target)

    tile_offset = TILE_OFFSET.get(game, 0)

    def model(md3, png, tile, name, frame='rest'):
        if tile_offset and 30000 <= tile <= 30540:
            tile += tile_offset
        link(md3, name + '.md3')
        link(png, name + '.png')
        glow = png.with_name(png.stem + '_glow.png')
        if not glow_maps:
            glow = Path('/nonexistent')
        if glow.is_file():
            link(glow, name + '_glow.png')
        surfaces = struct.unpack_from('<i', md3.read_bytes(), 84)[0]
        out.append(f'model "{name}.md3" {{\n scale 1.0')
        for surface in range(surfaces):
            out.append(f' skin {{ pal 0 surface {surface} file "{name}.png" }}')
            if glow.is_file():
                out.append(f' glow {{ pal 0 surface {surface} file "{name}_glow.png" }}')
        out.append(f' frame {{ name "{frame}" tile {tile} smoothduration 0 }}\n}}')

    def pick(label, candidates):
        """First existing (md3, png, private) candidate."""
        for md3, png, private in candidates:
            if private and (release or pack_info.get('standalone')):
                continue
            if md3.is_file() and png.is_file():
                if private:
                    private_used.append(label)
                notes.append(f'{label}: {md3}')
                return md3, png
        notes.append(f'{label}: none')
        return None

    # Single-mesh hands (controller fallback when no segmented rig).
    for side, tile in (('left', 30010), ('right', 30011)):
        old = assets / 'aa-v3-hands-grip/exports/eduke32/aa_assets'
        chosen = pick(f'hand {side}', [(v6 / f'vr_hand_{side}.md3', v6 / f'vr_hand_{side}.png', False),
                                       (old / f'hand_{side}.md3', old / f'hand_{side}.png', True)])
        if chosen:
            model(*chosen, tile, f'vr_hand_{side}')

    # Aiming laser beam (vr_laser), drawn by the engine from the muzzle to the aim point.
    if (v6 / 'vr_laser.md3').is_file() and (v6 / 'vr_laser.png').is_file():
        model(v6 / 'vr_laser.md3', v6 / 'vr_laser.png', 30060, 'vr_laser')
        notes.append(f'laser: {v6 / "vr_laser.md3"}')

    # Weapon/gadget wheel parts (Q3VR-style selector): slot bubble, hovered bubble, pointer, beam.
    for tile, name in ((30061, 'vr_wheel_bubble'), (30062, 'vr_wheel_bubble_lit'), (30063, 'vr_wheel_pointer'),
                       (30064, 'vr_wheel_beam')):
        if (v6 / f'{name}.md3').is_file() and (v6 / f'{name}.png').is_file():
            model(v6 / f'{name}.md3', v6 / f'{name}.png', tile, name)

    # Mighty Foot boot (vr_boot) on the held-weapon tile of weapon 0 (KNEE_WEAPON), drawn by the
    # engine during kicks.
    reskin = pack_root / 'exports/eduke32/addons' / addon if addon else None
    if game:
        # Another game's own foot (games/<game>/vr_boot, e.g. Demon Throne's gunslinger): its kicks (`melee 0 kick`,
        # quick kicks) show it as Duke's Mighty Foot shows his. A character's own boot: games/<game>/vr_boot_<name>.
        gdir = pack_root / 'exports/eduke32/games' / game
        if (gdir / 'vr_boot.md3').is_file() and (gdir / 'vr_boot.png').is_file():
            model(gdir / 'vr_boot.md3', gdir / 'vr_boot.png', 30020, f'vr_boot_{game}')
            notes.append(f'{game} boot: {gdir / "vr_boot.md3"}')
    elif reskin and (reskin / 'vr_boot.md3').is_file() and (reskin / 'vr_boot.png').is_file():
        model(reskin / 'vr_boot.md3', reskin / 'vr_boot.png', 30020, f'vr_boot_{addon}')
        notes.append(f'boot ({addon}): {reskin / "vr_boot.md3"}')
    elif (v6 / 'vr_boot.md3').is_file() and (v6 / 'vr_boot.png').is_file():
        model(v6 / 'vr_boot.md3', v6 / 'vr_boot.png', 30020, 'vr_boot')
        notes.append(f'boot: {v6 / "vr_boot.md3"}')

    # Third-person Duke for other players: native APLAYER (1405) action tiles,
    # from the stock GAME.CON actions (start, frames, 5 view angles each).
    duke_md3, duke_png = v6 / 'vr_duke.md3', v6 / 'vr_duke.png'
    # An add-on's own Duke (e.g. Life's a Beach: shorts and sandals), all of his files or none.
    duke_dir, duke_tag = v6, ''          # duke_tag: the overlay's files need names of their own
    if reskin and all((reskin / f).is_file() for f in ('vr_duke.md3', 'vr_duke.png', 'vr_duke_body.md3', 'vr_duke_ik.md3',
                                                       'vr_duke_ik.png', 'vr_duke_ik.skel', 'vr_duke_ik.skin')):
        duke_dir, duke_tag = reskin, f'_{addon}'
        duke_md3, duke_png = reskin / 'vr_duke.md3', reskin / 'vr_duke.png'
        notes.append(f'Duke ({addon}): {reskin}')
    # Duke-character players only: other characters (e.g. Alien Armageddon's Bombshell) use their own
    # player tiles and keep their native sprites in multiplayer and mirrors.
    if duke_md3.is_file() and duke_png.is_file() and not game:
        actions = [  # (first tile offset, frame names) — later entries win on shared art
            (0, ['stand']), (40, ['stand', 'stand']), (20, ['walk_01', 'walk_02', 'walk_03', 'walk_04']),
            (45, ['walk_04', 'walk_03', 'walk_02', 'walk_01']), (50, ['jump'] * 4), (15, ['jump']), (65, ['fall']),
            (86, ['crouch', 'crouch_walk_01', 'crouch_walk_02']), (375, ['swim_01', 'swim_02', 'swim_03', 'swim_04']),
            (395, ['swim_01', 'swim_02'])]
        tiles = {}
        for start, names in actions:
            for frame, name in enumerate(names):
                for angle in range(5):
                    tiles[1405 + start + frame * 5 + angle] = name
        for frame, name in enumerate(['die_01', 'die_02', 'die_03', 'die_04', 'die_05']):
            tiles[1405 + 106 + frame] = name
        tiles[1405 + 113] = 'dead'
        link(duke_md3, f'vr_duke{duke_tag}.md3')
        link(duke_png, f'vr_duke{duke_tag}.png')
        frames = set()
        data_md3 = duke_md3.read_bytes()
        count, offset = struct.unpack_from('<i', data_md3, 76)[0], struct.unpack_from('<i', data_md3, 92)[0]
        for index in range(count):
            frames.add(data_md3[offset + index * 56 + 40:offset + index * 56 + 56].split(b'\0')[0].decode())
        surfaces = struct.unpack_from('<i', data_md3, 84)[0]
        # Polymost draws a model unit as 0.16*xrepeat xy and 2.56*yrepeat z
        # Build units times the DEF scale. With Duke's 42x36 repeat and scale
        # 1.0 the 117-unit (64/m) model stands 1.76 m with its eyes ~5 cm
        # above the native eye height (PHEIGHT); xy is ~12% wider, matching
        # the original sprite's aspect.
        out.append(f'model "vr_duke{duke_tag}.md3" {{\n scale 1.0')
        for surface in range(surfaces):
            out.append(f' skin {{ pal 0 surface {surface} file "vr_duke{duke_tag}.png" }}')
        for tile, name in sorted(tiles.items()):
            # Multi-surface players hide parts by collapsing them: no blending between frames.
            out.append(f' frame {{ name "{name if name in frames else "stand"}" tile {tile} smoothduration {0 if surfaces > 1 else 0.1} }}')
        out.append('}')
        notes.append(f'player model: {duke_md3} ({len(tiles)} tiles)')
        # First-person body: Duke's torso and legs as their own single shell (same frames).
        body_md3 = duke_dir / 'vr_duke_body.md3'
        body_png = duke_dir / 'vr_duke_body.png'
        if not body_png.is_file():
            body_png = duke_png
        if body_md3.is_file():
            model(body_md3, body_png, 30066, f'vr_duke_body{duke_tag}', frame='stand')

    holds = []
    gear_rig = []   # worn gear rig lines (last: an older game stops reading its rig at a word it does not know)
    if autoload and not aa:
        # The world data a pack autoloads (e.g. voxels and map hacks) comes with its own duke3d.def.
        out.insert(0, 'include "duke3d.def"')
    if game:
        hud = []
        metas = sorted((pack_root / 'metadata/assets').glob(f'{game}_*.json'))
        for meta in metas:
            record = json.loads(meta.read_text())
            md3 = pack_root / record.get('md3', '')
            if not md3.is_file() or not md3.with_suffix('.png').is_file():
                continue
            index = len(holds)
            tile = game_model_tile(index, game)
            model(md3, md3.with_suffix('.png'), tile, f'vr_{game}_{index}')
            # A record lists its whole HUD range as `rest` first, then the tiles that show a moving part away from
            # rest (fire_NN): later ranges win. The game keeps the FIRST line per HUD tile, so write one line each.
            frames = {}
            for first, last, frame in record.get('hud_tiles', []):
                frames.update((t, frame) for t in range(int(first), int(last) + 1))
            hud += [f'{t} {tile} {frame}' for t, frame in sorted(frames.items())]
            if game == 'fury':
                # The two Disperser modes share HUD frames. Resolve the model by inventory icon.
                pickup = {'electrifryer': 209, 'loverboy': 210, 'disperser': 224, 'penetrator': 230,
                          'chaingun': 221, 'bowlingbomb': 232, 'grenadelauncher': 231,
                          'ionbow': 220, 'clusterpuck': 6957, 'wrecker': 17201}.get(meta.stem.removeprefix('fury_'))
                if pickup is not None:
                    hud.append(f'pickup {pickup} {tile}')
            if game == 'amc' and record.get('pickup_tile') is not None:
                hud.append(f"pickup {int(record['pickup_tile'])} {tile}")
            holds.append((tile, f"hold_{record.get('hold', {}).get('name', meta.stem)}"))
            notes.append(f'{game} {meta.stem}: {md3}')
        (data / 'hud-model-map.txt').write_text('\n'.join(hud) + '\n')
        # Worn gear (build_gear.py): the game's shield (rig `shieldmodel TILE`, shown on the hand the game profile's
        # `shield` line names) and the characters' own kick boots (rig `charboot CHARACTER TILE`).
        next_index = len(holds)
        gdir = pack_root / 'exports/eduke32/games' / game
        if game == 'fury' and (gdir / 'ride' / 'chassis.md3').is_file():
            ride = []
            for part in ('chassis', 'bars', 'dash'):
                tile = game_model_tile(next_index, game)
                next_index += 1
                model(gdir / 'ride' / (part+'.md3'), gdir / 'ride' / (part+'.png'), tile, 'vr_fury_'+part)
                ride.append(str(tile))
            gear_rig.append('bikemodel ' + ' '.join(ride))
        if (gdir / 'vr_shield.md3').is_file() and (gdir / 'vr_shield.png').is_file():
            tile = game_model_tile(next_index, game)
            next_index += 1
            model(gdir / 'vr_shield.md3', gdir / 'vr_shield.png', tile, f'vr_{game}_shield')
            gear_rig.append(f'shieldmodel {tile}')
            notes.append(f'{game} shield: {gdir / "vr_shield.md3"}')
        for name, number in sorted(GAME_CHARACTERS.get(game, {}).get('names', {}).items(), key=lambda item: item[1]):
            boot = gdir / f'vr_boot_{name}.md3'
            if boot.is_file() and boot.with_suffix('.png').is_file():
                tile = game_model_tile(next_index, game)
                next_index += 1
                model(boot, boot.with_suffix('.png'), tile, f'vr_{game}_boot_{name}')
                gear_rig.append(f'charboot {number} {tile}')
                notes.append(f'{game} boot of {name}: {boot}')
    elif aa:
        out.insert(0, 'include "duke3d.def"')
        # Family ids and AA HUD tile numbers; v6 ships its own copy.
        inventory = pack_root / 'metadata/aa_inventory.json'
        if not inventory.is_file():
            inventory = assets / 'v6-original/metadata/aa_inventory.json'
        if not inventory.is_file():
            inventory = assets / 'aa-v1/metadata/arsenal_inventory.json'
        families = json.loads(inventory.read_text())['families'] if inventory.is_file() else []
        hud = []
        for index, family in enumerate(families):
            fid = family['id']
            paths = family.get('paths') or {}
            old_md3, old_png = assets / 'aa-v1' / paths.get('md3', 'missing'), assets / 'aa-v1' / paths.get('png', 'missing')
            chosen = pick(f'aa {fid}', [(v6 / f'aa/{fid}.md3', v6 / f'aa/{fid}.png', False), (old_md3, old_png, True)])
            hold = f'hold_{fid}'
            if not chosen and fid in AA_STOCK:
                # A stock Duke weapon that AA draws with Duke 3D's own art: the pack's own model of that weapon.
                stock = AA_STOCK[fid]
                chosen = pick(f'aa {fid} (stock {stock})', [(v6 / f'vr_{stock}.md3', v6 / f'vr_{stock}.png', False)])
                hold = f'hold_{stock}'
            if not chosen:
                continue
            tile = 30100 + index
            model(*chosen, tile, f'vr_aa_{index}')
            # A recipe's per-HUD-tile frames (record `hud_frames`: (first, last, frame) ranges) first: the game
            # keeps the first line per HUD tile, so the reference tiles below only add what they do not name.
            record = pack_root / f'metadata/assets/aa_{fid}.json'
            if Path(chosen[0]).is_relative_to(pack_root) and record.is_file():   # the pack's own model
                for first, last, frame in json.loads(record.read_text()).get('hud_frames', []):
                    hud += [f'{t} {tile} {frame}' for t in range(int(first), int(last) + 1)]
            hud += [f'{t} {tile}' for t in family.get('reference_tiles', [])]
            holds.append((tile, hold))
        (data / 'hud-model-map.txt').write_text('\n'.join(hud) + '\n')
    else:
        old_pistol = assets / 'pistol-palm-mount/stock/exports/eduke32/duke_assets'
        for index, name in ({} if game else WEAPONS).items():
            v5 = assets / 'v5-vanilla/exports/eduke32'
            candidates = [(v6 / f'vr_{name}.md3', v6 / f'vr_{name}.png', False),
                          (v5 / f'vr_{name}.md3', v5 / f'vr_{name}.png', True)]
            if index == 1:
                candidates.append((old_pistol / 'pistol.md3', old_pistol / 'pistol.png', True))
            tile = 21 if index == 1 else 30020 + index
            if reskin and (reskin / f'vr_{name}.md3').is_file() and (reskin / f'vr_{name}.png').is_file():
                # the add-on's reskin of this weapon, on the stock weapon's model tile, with its own hold
                model(reskin / f'vr_{name}.md3', reskin / f'vr_{name}.png', tile, f'vr_held_{index}_{addon}')
                holds.append((tile, f'hold_{addon}_{name}'))
                notes.append(f'{name} ({addon}): {reskin / f"vr_{name}.md3"}')
                continue
            chosen = pick(name, candidates)
            if not chosen:
                continue
            model(*chosen, tile, 'vr_pistol' if index == 1 else f'vr_held_{index}')
            holds.append((tile, f'hold_{name}'))

    # Finger-tracking hand rig (original assets only).
    rig_lines = []
    flat = next((root / 'metadata/hand_poses_flat.json' for root in (pack_root, assets / BASE, assets / LEGACY)
                 if (root / 'metadata/hand_poses_flat.json').is_file()), assets / LEGACY / 'metadata/hand_poses_flat.json')
    if flat.is_file():
        rig = json.loads(flat.read_text())
        order = [name.lower().replace('xr_hand_joint_', '').replace('_ext', '') for name in rig.get('joint_order', JOINTS)]
        segments = rig.get('segments', {})
        for side_index, side in enumerate(('left', 'right')):
            for segment_index, (segment, info) in enumerate(sorted(segments.items())):
                md3 = v6 / f'hands/vr_hand_{side}_{segment}.md3'
                png = v6 / f'hands/vr_hand_{side}.png'
                joint = info.get('joint', '').lower().replace('xr_hand_joint_', '').replace('_ext', '')
                if not md3.is_file() or not png.is_file() or joint not in order:
                    continue
                tile = 30200 + side_index * 32 + segment_index
                model(md3, png, tile, f'vr_hand_{side}_{segment}')
                rig_lines.append(f'segment {side_index} {tile} {order.index(joint)}')
            for pose, value in rig.get('poses', {}).get(side, {}).items():
                frame = 1 if str(value.get('frame', 'grip')).startswith('weapon') else 0
                joints = value.get('joints', [])
                if len(joints) != 26:
                    continue
                rig_lines.append(f'pose {side_index} {pose} {frame}')
                rig_lines += [' '.join(f'{x:.6f}' for x in joint) for joint in joints]
            # Single-shell hand (one skinned mesh, drawn instead of the segments when present).
            shell = {ext: v6 / f'hands/vr_hand_{side}_shell{ext}' for ext in ('.md3', '.png', '.skin')}
            shell_name = f'vr_hand_{side}_shell'
            # Another game's own character (Ion Fury: Shelly): the pack's hands for that game, when it has them
            # (pack.json "game_hands": {"fury": "characters/shelly/hands"}, or exports/eduke32/games/<game>/hands),
            # else Duke's. Own file names: the game overlay must not shadow the base set's hands with them.
            if game:
                own_dir = pack_info.get('game_hands', {}).get(game) or f'games/{game}/hands'
                own = {ext: pack_root / 'exports/eduke32' / own_dir / f'vr_hand_{side}_shell{ext}' for ext in ('.md3', '.png', '.skin')}
                if all(path.is_file() for path in own.values()):
                    shell, shell_name = own, f'vr_hand_{side}_shell_{game}'
                    notes.append(f'{game} hands ({side}): {own[".md3"]}')
            if all(path.is_file() for path in shell.values()):
                tile = 30264 + side_index
                model(shell['.md3'], shell['.png'], tile, shell_name, frame='bind')
                link(shell['.skin'], f'{shell_name}.skin')
                rig_lines.append(f'shell {side_index} {tile} {shell_name}.skin')
            wrist = {ext: v6 / f'hands/vr_hand_{side}_shell_wrist{ext}' for ext in ('.md3', '.png', '.skin')}
            # A pack whose own shell is cut from its body at the wrist (and has no separate wrist
            # cut) uses that shell for the full body, never another pack's wrist cut.
            own = pack_root / 'exports/eduke32/hands'
            if (own / f'vr_hand_{side}_shell.md3').is_file() and not (own / f'vr_hand_{side}_shell_wrist.md3').is_file():
                wrist = shell
            if all(path.is_file() for path in wrist.values()):
                tile = 30266 + side_index
                model(wrist['.md3'], wrist['.png'], tile, f'vr_hand_{side}_shell_wrist', frame='bind')
                link(wrist['.skin'], f'vr_hand_{side}_shell_wrist.skin')
                rig_lines.append(f'shellwrist {side_index} {tile} vr_hand_{side}_shell_wrist.skin')
        # True full body (IK skeleton + skin + head/hand vertex lists).
        ik = {ext: duke_dir / f'vr_duke_ik{ext}' for ext in ('.md3', '.png', '.skel', '.skin', '.headverts', '.handverts_l', '.handverts_r')}
        # First person hides .fphide (head and neck, closed by inner caps) when the pack has it.
        if (duke_dir / 'vr_duke_ik.fphide').is_file():
            ik['.headverts'] = duke_dir / 'vr_duke_ik.fphide'
        if all(path.is_file() for path in ik.values()):
            model(ik['.md3'], ik['.png'], 30067, f'vr_duke_ik{duke_tag}', frame='bind')
            for ext in ('.skel', '.skin', '.headverts', '.handverts_l', '.handverts_r'):
                link(ik[ext], f'vr_duke_ik{duke_tag}' + ext)
            rig_lines.append('ikbody 30067 ' + ' '.join(f'vr_duke_ik{duke_tag}' + ext
                                                        for ext in ('.skel', '.skin', '.headverts', '.handverts_l', '.handverts_r')))
            notes.append(f'full body: {ik[".md3"]}')
            # A pack whose own body includes the hands (pack.json "ik_hands"): the engine poses its
            # finger bones and draws no separate hand shells with it.
            if pack_info.get('ik_hands') and (pack_root / 'exports/eduke32/vr_duke_ik.md3').is_file():
                rig_lines.append('ikhands')
                notes.append('full body: own hands')
        # Per-character hands (Alien Armageddon's pchar 1..4) from the pack's characters.json.
        chars = pack_root / 'metadata/characters.json'
        if aa and chars.is_file():
            for name, info in json.loads(chars.read_text()).items():
                pchar = int(info.get('pchar', 0))
                if not 0 < pchar < 8:
                    continue
                for side_index, side in enumerate(('left', 'right')):
                    stem = pack_root / 'exports/eduke32/characters' / name / 'hands' / f'vr_hand_{side}_shell'
                    files = {ext: stem.with_name(stem.name + ext) for ext in ('.md3', '.png', '.skin')}
                    if not all(path.is_file() for path in files.values()):
                        continue
                    tile = 30270 + pchar * 2 + side_index
                    label = f'vr_hand_{side}_{name}'
                    model(files['.md3'], files['.png'], tile, label, frame='bind')
                    link(files['.skin'], label + '.skin')
                    rig_lines.append(f'charshell {pchar} {side_index} {tile} {label}.skin')
                notes.append(f'character hands: {name} (pchar {pchar})')
        # Per-character hands of another game (AMC Squad, Demon Throne): games/<game>/hands/<name>.
        char_names = []
        if game in GAME_CHARACTERS:
            spec = GAME_CHARACTERS[game]
            folder = pack_root / 'exports/eduke32/games' / game / 'hands'
            for name, number in sorted(spec['names'].items(), key=lambda item: item[1]):
                if not 0 <= number < MAX_CHARACTERS:
                    continue
                for side_index, side in enumerate(('left', 'right')):
                    stem = folder / name / f'vr_hand_{side}_shell'
                    files = {ext: stem.with_name(stem.name + ext) for ext in ('.md3', '.png', '.skin')}
                    if not all(path.is_file() for path in files.values()):
                        continue
                    tile = 30270 + number * 2 + side_index
                    label = f'vr_hand_{side}_{game}_{name}'
                    model(files['.md3'], files['.png'], tile, label, frame='bind')
                    link(files['.skin'], label + '.skin')
                    rig_lines.append(f'charshell {number} {side_index} {tile} {label}.skin')
                    if (number, name) not in char_names:
                        char_names.append((number, name))
                        notes.append(f'{game} character hands: {name} ({spec["var"]} {number})')
        # A character's other looks (AMC Squad's per-episode outfits): games/<game>/hands/looks.txt lines
        # "FOLDER CHARACTER GAMEVAR MODE VALUE" (MODE is / not / below / above / bits; the first that holds wins,
        # else the character's own folder), e.g. "james_bionic james CHAR_APP is 503".
        look_lines = []
        looks_file = pack_root / 'exports/eduke32/games' / game / 'hands/looks.txt' if game in GAME_CHARACTERS else None
        if looks_file and looks_file.is_file():
            spec = GAME_CHARACTERS[game]
            free = list(LOOK_TILES)
            for number_line, line in enumerate(looks_file.read_text().splitlines(), 1):
                words = line.split('#', 1)[0].split()
                if not words:
                    continue
                if len(words) != 5 or words[1] not in spec['names'] or words[3] not in LOOK_MODES:
                    sys.exit(f'build_vr_def: {looks_file}:{number_line}: want "FOLDER CHARACTER GAMEVAR {"|".join(LOOK_MODES)} VALUE"')
                folder_name, who, var, mode, value = words
                int(value)
                stems = {side: pack_root / 'exports/eduke32/games' / game / 'hands' / folder_name / f'vr_hand_{side}_shell'
                         for side in ('left', 'right')}
                if not all(stem.with_name(stem.name + ext).is_file() for stem in stems.values() for ext in ('.md3', '.png', '.skin')):
                    notes.append(f'{game} look {folder_name}: no hands folder, skipped')
                    continue
                if len(free) < 2:
                    sys.exit(f'build_vr_def: more than {len(LOOK_TILES) // 2} looks')
                for side_index, side in enumerate(('left', 'right')):
                    stem = stems[side]
                    tile = free.pop(0)
                    label = f'vr_hand_{side}_{game}_{folder_name}'
                    model(stem.with_name(stem.name + '.md3'), stem.with_name(stem.name + '.png'), tile, label, frame='bind')
                    link(stem.with_name(stem.name + '.skin'), label + '.skin')
                    look_lines.append(f'charlook {spec["names"][who]} {side_index} {tile} {label}.skin {var} {mode} {value} {folder_name}')
                notes.append(f'{game} look {folder_name}: {who} while {var} {mode} {value}')
        rig_lines += [f'hold {tile} {name}' for tile, name in holds]
        # Two-handed aiming: the off hand's support grip on the same model, when the pack solved one.
        posed = rig.get('poses', {})
        rig_lines += [f'support {tile} support_{name[5:]}' for tile, name in holds
                      if all(f'support_{name[5:]}' in posed.get(side, {}) for side in ('left', 'right'))]
        # Last (an older game stops reading its rig at a word it does not know): the character gamevar and names.
        if game in GAME_CHARACTERS:
            rig_lines.append(f'charvar {GAME_CHARACTERS[game]["var"]}')
            rig_lines += [f'charname {number} {name}' for number, name in char_names]
            if GAME_CHARACTERS[game]['charonly']:
                rig_lines.append('charonly')
            rig_lines += look_lines
        elif aa and chars.is_file():
            rig_lines += [f'charname {int(info.get("pchar", 0))} {name}' for name, info in json.loads(chars.read_text()).items()
                          if 0 < int(info.get('pchar', 0)) < 8]
    rig_lines += gear_rig
    (data / 'hand-rig.txt').write_text('\n'.join(rig_lines) + '\n')

    # Tipping: a wad of bills made from the game's own MONEY art in the user's GRP (--grp=PATH).
    grps = [a.split('=', 1)[1] for a in sys.argv if a.startswith('--grp=')]
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    import money_wad
    if grps and money_wad.build(grps, data):
        out.append('model "vr_money.md3" {\n scale 1.0\n skin { pal 0 surface 0 file "vr_money.png" }\n'
                   ' frame { name "rest" tile 30068 smoothduration 0 }\n}')
        notes.append('money wad: MONEY art from ' + Path(grps[0]).name)

    print('\n'.join(out))
    for note in notes:
        print('eduke32-vr-play:', note, file=sys.stderr)
    if private_used:
        print('eduke32-vr-play: WARNING: using non-redistributable private fallback assets for: '
              + ', '.join(sorted(set(private_used))) + ' (use --release to exclude them).', file=sys.stderr)


if __name__ == '__main__':
    main()
