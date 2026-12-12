#!/usr/bin/env python3
"""Offline install, repair and upgrade checks for the public voxel delivery scripts."""
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest

VR = Path(__file__).resolve().parents[2] / 'package/vr'
sys.path.insert(0, str(VR))
import make_github_release as release


class VoxelDownload(unittest.TestCase):
    def test_upgrade(self):
        with tempfile.TemporaryDirectory(prefix='EDuke VR ') as tmp:
            root = Path(tmp)
            packs = root / 'eduke32-vr/vrpacks'
            packs.mkdir(parents=True)
            parts = root / 'eduke32-vr/package/vr/voxelpack/parts'
            parts.mkdir(parents=True)
            (parts / 'part.vox').write_bytes(b'model')
            source = packs / 'voxel-original.zip'
            source.write_bytes(b'first')
            install = root / 'game'
            install.mkdir()
            local = install / 'data/vrpacks/voxel-original.zip'
            asset = root / 'EDuke-VR-voxels.zip'
            script = install / 'install-voxels.sh'
            calls = root / 'calls'
            mock = root / 'curl'
            mock.write_text("""#!/bin/bash
set -eu
echo request >> "$TEST_ROOT/calls"
while [[ $1 != --output ]]; do shift; done
cp "$TEST_ROOT/EDuke-VR-voxels.zip" "$2"
""")
            mock.chmod(0o755)

            def package(tag):
                manifest, digest = release.shared_voxels(root, root)
                (install / 'voxels.sha256').write_text(manifest)
                script.write_text((VR / script.name).read_text().replace('@TAG@', tag).replace('@SHA256@', digest))
                return digest

            def run(ok=True):
                env = dict(os.environ, PATH=str(root) + os.pathsep + os.environ['PATH'], TEST_ROOT=str(root))
                proc = subprocess.run(['bash', script], env=env, capture_output=True)
                self.assertEqual(proc.returncode == 0, ok, proc.stderr)
                return len(calls.read_text().splitlines())

            first = package('v1')
            self.assertEqual(run(), 1)
            os.utime(source, (1, 1))
            self.assertEqual(package('v2'), first)
            self.assertEqual(run(), 1)
            source.write_bytes(b'second')
            self.assertNotEqual(package('v3'), first)
            shutil.copyfile(asset, root / 'saved.zip')
            asset.write_bytes(b'incomplete')
            self.assertEqual(run(False), 2)
            self.assertEqual(local.read_bytes(), b'first')
            shutil.copyfile(root / 'saved.zip', asset)
            self.assertEqual(run(), 3)
            self.assertEqual(local.read_bytes(), b'second')
            local.unlink()
            shutil.copyfile(asset, install / asset.name)
            self.assertEqual(run(), 3)
            self.assertEqual(local.read_bytes(), b'second')


if __name__ == '__main__':
    unittest.main()
