#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""CPU-only checks of the Ion Fury build-at-launch path and the release gate; no engine, no GPU.

python3 tools/vr/test_fury_launch.py [-v]

The launchers (eduke32-vr-play, the release's play-game.sh) run against a stub game binary that only records its
arguments and EDUKE32_VR_FURY_MODELS; build_fury_pack.py runs with EDUKE32_VR_FURY_TEST_STUB (a token set, or a
failure) instead of the minutes-long real build, which tools/vr/scenes/fury-held.json (--fury-build) covers. A
scratch copy of package/vr takes the recipe edits.
"""
import io
import json
import os
import shutil
import struct
import subprocess
import sys
import tarfile
import tempfile
import unittest
import zipfile
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
VR = REPO / 'package/vr'
sys.path.insert(0, str(VR))
import make_personal_bundle as mpb  # noqa: E402
import release_gate  # noqa: E402

STUB = '#!/bin/sh\n{ printf "%s\\n" "$@"; echo "NOTE=${EDUKE32_VR_FURY_MODELS-unset}"; } > "$STUB_OUT"\n'


class Scratch(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp(prefix='fury-launch-'))
        self.addCleanup(shutil.rmtree, self.tmp, True)
        self.vr = self.tmp / 'repo/package/vr'                 # a scratch copy: recipes may be edited
        shutil.copytree(VR, self.vr, ignore=shutil.ignore_patterns('__pycache__', 'aa566', 'mods'))
        self.fury = self.tmp / 'Ion Fury'
        self.fury.mkdir()
        with zipfile.ZipFile(self.fury / 'fury.grp', 'w') as z:
            z.writestr('fury.def', '// test\n')
        self.assets = self.tmp / 'assets'                       # what the builder checks for (never read by the stub)
        (self.assets / 'v6-original/metadata').mkdir(parents=True)
        (self.assets / 'v6-original/metadata/hand_poses_flat.json').write_text('{}')
        (self.assets / 'v7-original/exports/eduke32/hands').mkdir(parents=True)
        self.packs = self.tmp / 'packs'
        self.env = dict(os.environ, EDUKE32_VR_NOTIFY='0', EDUKE32_VR_FURY_TEST_STUB='ok', XDG_DATA_HOME=str(self.tmp / 'xdg'),
                        XDG_CONFIG_HOME=str(self.tmp / 'xdgc'), XDG_CACHE_HOME=str(self.tmp / 'cache'))
        for key in ('EDUKE32_VR_FURY_BUILD', 'EDUKE32_VR_FURY_MODELS', 'EDUKE32_XR'):
            self.env.pop(key, None)

    def builder(self, *extra, **env):
        done = subprocess.run([sys.executable, str(self.vr / 'build_fury_pack.py'), str(self.fury), '--out', str(self.packs),
                               '--assets', str(self.assets), '--if-needed', *extra], env=dict(self.env, **env),
                              capture_output=True, text=True)
        return done.returncode, done.stdout + done.stderr

    def stub_binary(self, path):
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(STUB)
        path.chmod(0o755)
        return path


class Builder(Scratch):
    def test_missing_builds_with_message_then_skips(self):
        code, out = self.builder()
        self.assertEqual(code, 0, out)
        self.assertIn('Building Ion Fury VR weapon models from your copy of Ion Fury (first launch only, about', out)
        self.assertIn('Ion Fury VR weapon models built', out)
        self.assertTrue((self.packs / 'voxel-fury.zip').is_file())
        code, out = self.builder()                            # present and up to date: nothing, silently
        self.assertEqual((code, out), (0, ''))

    def test_recipe_change_rebuilds(self):
        self.assertEqual(self.builder()[0], 0)
        recipe = self.vr / 'voxelpack/recipes/fury/loverboy.py'
        recipe.write_text(recipe.read_text() + '\n# a modeller\'s change\n')
        code, out = self.builder()
        self.assertEqual(code, 0, out)
        self.assertIn('rebuilding them (the builder, its recipes or your fury.grp changed)', out)

    def test_builder_version_bump_rebuilds(self):
        self.assertEqual(self.builder()[0], 0)
        script = self.vr / 'build_fury_pack.py'
        script.write_text(script.read_text().replace('BUILDER_VERSION = 1', 'BUILDER_VERSION = 2'))
        self.assertIn('rebuilding them', self.builder()[1])

    def test_new_fury_grp_rebuilds(self):
        self.assertEqual(self.builder()[0], 0)
        st = (self.fury / 'fury.grp').stat()
        os.utime(self.fury / 'fury.grp', (st.st_atime, st.st_mtime + 100))   # a game update
        self.assertIn('rebuilding them', self.builder()[1])

    def test_failure_message_marker_no_retry_and_retry_after_change(self):
        code, out = self.builder(EDUKE32_VR_FURY_TEST_STUB='fail')
        self.assertEqual(code, 1)
        self.assertIn('building the Ion Fury VR weapon models FAILED', out)
        self.assertIn("playing with Ion Fury's own 2D weapon sprites", out)
        self.assertTrue((self.packs / 'voxel-fury.failed').is_file())
        self.assertFalse((self.packs / 'voxel-fury.zip').exists())
        code, out = self.builder(EDUKE32_VR_FURY_TEST_STUB='fail')   # same builder and fury.grp: not tried again
        self.assertEqual(code, 1)
        self.assertIn('failed last time', out)
        self.assertNotIn('Building Ion Fury', out)
        recipe = self.vr / 'voxelpack/recipes/fury/penetrator.py'   # a new EDuke VR: tried again
        recipe.write_text(recipe.read_text() + '\n# fixed\n')
        code, out = self.builder()
        self.assertEqual(code, 0, out)
        self.assertFalse((self.packs / 'voxel-fury.failed').exists())

    def test_stale_set_is_removed_before_a_failed_rebuild(self):
        self.assertEqual(self.builder()[0], 0)
        st = (self.fury / 'fury.grp').stat()
        os.utime(self.fury / 'fury.grp', (st.st_atime, st.st_mtime + 100))
        self.assertEqual(self.builder(EDUKE32_VR_FURY_TEST_STUB='fail')[0], 1)
        self.assertFalse((self.packs / 'voxel-fury.zip').exists())

    def test_no_fury_grp(self):
        (self.fury / 'fury.grp').unlink()
        code, out = self.builder()
        self.assertEqual(code, 3)
        self.assertIn("fury.grp was not found", out)
        self.assertIn("drawn as its own 2D sprites", out)

    def test_status(self):
        run = lambda: subprocess.run([sys.executable, str(self.vr / 'build_fury_pack.py'), str(self.fury), '--out',
                                      str(self.packs), '--status'], env=self.env, capture_output=True, text=True).stdout.strip()
        self.assertEqual(run(), 'missing')
        self.builder()
        self.assertEqual(run(), 'built')


class DevLauncher(Scratch):
    """package/vr/eduke32-vr-play --game IonFury (the stub binary stands in for eduke32-xr)."""
    def launch(self, *extra, **env):
        binary = self.stub_binary(self.tmp / 'bin/eduke32-xr')
        out = self.tmp / 'args.txt'
        done = subprocess.run([str(self.vr / 'eduke32-vr-play'), '--game', str(self.fury), '--binary', str(binary),
                               '--assets', str(self.assets), '--desktop', *extra],
                              env=dict(self.env, STUB_OUT=str(out), **env), capture_output=True, text=True, timeout=120)
        self.assertEqual(done.returncode, 0, done.stderr)
        return out.read_text().splitlines(), done.stderr

    def vrpack(self, argv):
        return argv[argv.index('-vrpack') + 1]

    def test_first_launch_builds_and_loads_the_set(self):
        argv, err = self.launch()
        self.assertIn('Building Ion Fury VR weapon models from your copy of Ion Fury', err)
        self.assertEqual(self.vrpack(argv), 'voxel-fury')
        self.assertIn('NOTE=unset', argv)
        argv, err = self.launch()                              # second launch: no build
        self.assertNotIn('Building', err)
        self.assertEqual(self.vrpack(argv), 'voxel-fury')

    def test_failed_build_gives_sprites_and_a_note(self):
        argv, err = self.launch(EDUKE32_VR_FURY_TEST_STUB='fail')
        self.assertEqual(self.vrpack(argv), 'none')
        self.assertIn("NOTE=the model build failed; see the launcher's console", argv)
        self.assertIn('no VR weapon models', err)

    def test_no_fury_build_and_a_duke_pack_name(self):
        argv, _ = self.launch('--no-voxel-build', '--pack', 'original-lowres')   # the lab's defaults
        self.assertEqual(self.vrpack(argv), 'none')
        self.assertIn('NOTE=the model build is turned off', argv)
        argv, err = self.launch('--no-voxel-build', '--fury-build')
        self.assertEqual(self.vrpack(argv), 'voxel-fury')

    def test_no_models(self):
        argv, err = self.launch('--no-models')
        self.assertEqual(self.vrpack(argv), 'none')
        self.assertNotIn('Building', err)


class ReleaseScripts(Scratch):
    """The release's play-game.sh (make_personal_bundle.SH_GAME), in a scratch install with a stub engine."""
    def setUp(self):
        super().setUp()
        self.root = self.tmp / 'EDuke-VR'
        self.root.mkdir()
        mpb.write(self.root / 'play-game.sh', mpb.SH_GAME, True)
        self.stub_binary(self.root / 'linux/eduke32-vr')
        (self.root / 'data/games/fury').mkdir(parents=True)
        builder = self.root / 'voxelbuilder/package/vr'
        builder.mkdir(parents=True)
        for name in ('build_fury_pack.py', 'build_vr_pack.py', 'build_vr_def.py'):
            shutil.copy2(self.vr / name, builder / name)
        shutil.copytree(self.vr / 'voxelpack', builder / 'voxelpack')
        shutil.copytree(self.assets, self.root / 'voxelbuilder/duke-vr-assets')

    def play(self, **env):
        out = self.tmp / 'args.txt'
        done = subprocess.run([str(self.root / 'play-game.sh'), str(self.fury), 'desktop'], env=dict(self.env, STUB_OUT=str(out), **env),
                              capture_output=True, text=True, timeout=120)
        self.assertEqual(done.returncode, 0, done.stderr)
        argv = out.read_text().splitlines()
        return argv, done.stderr

    def test_build_then_load(self):
        argv, err = self.play()
        self.assertIn('Building Ion Fury VR weapon models from your copy of Ion Fury (first launch only', err)
        self.assertIn('Ion Fury VR weapon models: Voxel (Ion Fury), built from your fury.grp.', err)
        self.assertEqual(argv[argv.index('-vrpack') + 1], 'voxel-fury')
        self.assertTrue((self.root / 'data/vrpacks/voxel-fury.zip').is_file())
        argv, err = self.play()
        self.assertNotIn('Building', err)

    def test_failure_and_switch_off(self):
        argv, err = self.play(EDUKE32_VR_FURY_TEST_STUB='fail')
        self.assertEqual(argv[argv.index('-vrpack') + 1], 'none')
        self.assertIn('NOTE=the model build failed; see the console', argv)
        self.assertIn("Ion Fury's own 2D weapon sprites are drawn", err)
        (self.root / 'data/vrpacks/voxel-fury.failed').unlink()
        argv, _ = self.play(EDUKE32_VR_FURY_BUILD='0')
        self.assertEqual(argv[argv.index('-vrpack') + 1], 'none')
        self.assertIn('NOTE=the model build is turned off (EDUKE32_VR_FURY_BUILD=0)', argv)

    def test_no_fury_grp(self):
        (self.fury / 'fury.grp').unlink()
        done = subprocess.run([str(self.root / 'play-game.sh'), str(self.fury), 'desktop'], env=dict(self.env, STUB_OUT=str(self.tmp / 'a')),
                              capture_output=True, text=True, timeout=60)
        self.assertEqual(done.returncode, 2)       # without fury.grp the folder is no supported game, as before
        self.assertIn('no supported game', done.stderr)

    def test_windows_script_calls_the_builder(self):
        text = mpb.BAT_GAME
        self.assertIn('call :fury', text)
        self.assertIn('build_fury_pack.py', text)
        self.assertIn('--if-needed', text)
        self.assertIn('if not defined GAMEMODELS if defined GAMEPACK set "PACK=-vrpack !GAMEPACK!"', text)
        for block_line in [l for l in text.splitlines() if l.startswith('    echo')]:
            self.assertNotIn('(', block_line)               # a "(" or ")" inside a ( ) block ends it early
            self.assertNotIn(')', block_line)


def md3(path, surfaces=1):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(b'IDP3' + struct.pack('<i', 15) + b'\0' * 68 + struct.pack('<iiii', 1, 0, surfaces, 0) + b'\0' * 32)


class HandsPerGame(Scratch):
    def test_game_hands_replace_dukes_in_the_overlay(self):
        pack = self.tmp / 'assets2/voxel-fury'
        exp = pack / 'exports/eduke32'
        for side in ('left', 'right'):
            for stem in (exp / f'hands/vr_hand_{side}_shell', exp / f'characters/bombshell/hands/vr_hand_{side}_shell'):
                md3(stem.with_suffix('.md3'))
                stem.with_suffix('.png').write_bytes(b'png')
                stem.with_suffix('.skin').write_text('skin')
        md3(exp / 'games/fury/loverboy.md3')
        (exp / 'games/fury/loverboy.png').write_bytes(b'png')
        (pack / 'metadata/assets').mkdir(parents=True)
        (pack / 'metadata/assets/fury_loverboy.json').write_text(json.dumps(
            {'md3': 'exports/eduke32/games/fury/loverboy.md3', 'hud_tiles': [[6912, 6921, 'rest'], [6918, 6921, 'fire_02']],
             'hold': {'name': 'fury_loverboy'}}))
        info = {'name': 'voxel-fury', 'standalone': True, 'redistributable': False, 'game_hands': {'fury': 'characters/bombshell/hands'}}
        (pack / 'pack.json').write_text(json.dumps(info))
        shutil.copytree(self.assets / 'v6-original', self.tmp / 'assets2/v6-original')
        for game, want in (('fury', 'vr_hand_right_shell_fury.skin'), ('', 'vr_hand_right_shell.skin')):
            data = self.tmp / f'data-{game or "duke"}'
            data.mkdir()
            done = subprocess.run([sys.executable, str(self.vr / 'build_vr_def.py'), str(self.tmp / 'assets2'), str(data),
                                   '--pack=voxel-fury', *([f'--game={game}'] if game else [])], capture_output=True, text=True)
            self.assertEqual(done.returncode, 0, done.stderr)
            rig = (data / 'hand-rig.txt').read_text()
            self.assertIn(f'shell 1 30265 {want}', rig)
            if game:
                self.assertIn('hold 30100 hold_fury_loverboy', rig)
                hud = (data / 'hud-model-map.txt').read_text().splitlines()
                self.assertIn('6912 30100 rest', hud)
                # the recipe's later ranges win, one line per tile (the game keeps a tile's first line)
                self.assertIn('6918 30100 fire_02', hud)
                self.assertNotIn('6918 30100 rest', hud)
                self.assertEqual(hud.count('pickup 210 30100'), 1)
                hud.remove('pickup 210 30100')
                self.assertEqual({int(line.split()[0]) for line in hud}, set(range(6912, 6922)))
                self.assertEqual(len(hud), 10)
        # without the pack's own hands for the game: Duke's
        info.pop('game_hands')
        (pack / 'pack.json').write_text(json.dumps(info))
        data = self.tmp / 'data-fallback'
        data.mkdir()
        subprocess.run([sys.executable, str(self.vr / 'build_vr_def.py'), str(self.tmp / 'assets2'), str(data), '--pack=voxel-fury',
                        '--game=fury'], check=True, capture_output=True)
        self.assertIn('shell 1 30265 vr_hand_right_shell.skin', (data / 'hand-rig.txt').read_text())


class HandChoice(Scratch):
    """build_fury_pack.hand_chars: Duke's hands, plus the character recipes/fury/_hands.py names when build_hands.py has it."""
    def chars(self, **env):
        code = ('import sys; sys.path.insert(0, sys.argv[1]); import build_fury_pack as b; print(",".join(b.hand_chars()))')
        return subprocess.run([sys.executable, '-c', code, str(self.vr)], env=dict(self.env, **env), capture_output=True,
                              text=True, check=True).stdout.strip()

    def test_contract(self):
        hands = self.vr / 'voxelpack/recipes/fury/_hands.py'
        self.assertEqual(self.chars(), 'duke,shelly')                  # the shipped contract: Shelly's hands
        hands.unlink()
        self.assertEqual(self.chars(), 'duke')                         # no _hands.py: Duke's
        hands.write_text("HANDS = 'nobody'\n")
        self.assertEqual(self.chars(), 'duke')                         # named, but build_hands.py has no such character
        hands.write_text("HANDS = 'bombshell'\n")
        self.assertEqual(self.chars(), 'duke,bombshell')
        hands.unlink()
        self.assertEqual(self.chars(EDUKE32_VR_FURY_HANDS='bombshell'), 'duke,bombshell')


class Gate(Scratch):
    def zip_bytes(self, files):
        buf = io.BytesIO()
        with zipfile.ZipFile(buf, 'w') as z:
            for name, data in files.items():
                z.writestr(name, data)
        return buf.getvalue()

    def test_clean_tree_and_allowed_code(self):
        tree = self.tmp / 'tree'
        (tree / 'voxelbuilder/package/vr/voxelpack/recipes/fury').mkdir(parents=True)
        (tree / 'voxelbuilder/package/vr/voxelpack/recipes/fury/loverboy.py').write_text('x')
        (tree / 'voxelbuilder/package/vr/build_fury_pack.py').write_text('x')
        (tree / 'data/games/fury').mkdir(parents=True)
        (tree / 'data/games/fury/vrgame.txt').write_text('weapon 1 I_LOVERBOY')
        (tree / 'data/vrpacks').mkdir(parents=True)
        (tree / 'data/vrpacks/voxel-original.zip').write_bytes(self.zip_bytes({
            'vrpack/pack.txt': 'name=voxel-original\naddon=awol data/awol_names.con\n', 'vrpack/addons/awol.zip':
            self.zip_bytes({'vr_awol_0.md3': 'x'})}))
        self.assertEqual(release_gate.scan(tree), [])

    def test_leaks_at_every_level(self):
        tree = self.tmp / 'tree'
        (tree / 'data/vrpacks').mkdir(parents=True)
        (tree / 'data/vrpacks/voxel-fury.zip').write_bytes(b'x')                                   # the built set
        (tree / 'stuff').mkdir()
        (tree / 'stuff/fury.grp').write_bytes(b'x')                                                # the game
        (tree / 'stuff/210_LOVERBOY.kvx').write_bytes(b'x')                                        # its voxels
        renamed = self.zip_bytes({'vrpack/pack.txt': 'name=mine\naddon=fury fury.def\n'})             # a renamed set
        (tree / 'data/vrpacks/mine.zip').write_bytes(renamed)
        nested = self.zip_bytes({'vrpack/pack.txt': 'name=voxel-original\n', 'vrpack/addons/x.zip':
                                 self.zip_bytes({'vr_fury_0.md3': 'x'})})                          # two levels down
        (tree / 'data/vrpacks/voxel-original.zip').write_bytes(nested)
        (tree / 'a/metadata/assets').mkdir(parents=True)
        (tree / 'a/metadata/assets/x.json').write_text(json.dumps({'source': {'uses_game_voxels': ['voxels/230_SMG.kvx']}}))
        found = release_gate.scan(tree)
        for leak in ('voxel-fury.zip', 'fury.grp', '210_LOVERBOY.kvx', 'mine.zip:vrpack/pack.txt', 'vr_fury_0.md3', 'x.json'):
            self.assertTrue(any(leak in f for f in found), (leak, found))
        archive = self.tmp / 'r.tar.gz'                                                            # inside a release archive
        with tarfile.open(archive, 'w:gz') as tar:
            tar.add(tree, arcname='EDuke-VR')
        self.assertTrue(any('vr_fury_0.md3' in f for f in release_gate.scan(archive)))
        self.assertEqual(subprocess.run([sys.executable, str(VR / 'release_gate.py'), str(archive)], capture_output=True).returncode, 1)

    def test_release_builders_refuse_fury(self):
        done = subprocess.run([sys.executable, str(VR / 'make_release.py'), str(self.tmp / 'rel'), '--fury', str(self.fury)],
                              capture_output=True, text=True)
        self.assertNotEqual(done.returncode, 0)
        self.assertIn('--fury is refused', done.stderr)
        stage = self.tmp / 'stage'
        stage.mkdir()
        (stage / 'pack.json').write_text(json.dumps({'name': 'voxel-fury', 'redistributable': False}))
        done = subprocess.run([sys.executable, str(VR / 'build_vr_pack.py'), str(self.assets), str(stage), str(self.tmp / 'o'),
                               '--release', '--zip'], capture_output=True, text=True)
        self.assertNotEqual(done.returncode, 0)
        self.assertIn('not redistributable', done.stderr + done.stdout)
        done = subprocess.run([sys.executable, str(VR / 'build_original_voxel_pack.py'), '--release', '--fury', str(self.fury)],
                              capture_output=True, text=True)
        self.assertIn('refused', done.stderr)


if __name__ == '__main__':
    unittest.main()
