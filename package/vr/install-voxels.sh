#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0-only
# Run directly to install or repair. An adjacent release ZIP works offline.
set -euo pipefail
cd "$(dirname "$(readlink -f "${BASH_SOURCE[0]}")")"
manifest=$PWD/voxels.sha256
check_files() { (cd "$1" && sha256sum --quiet -c "$manifest"); }
check_files . >/dev/null 2>&1 && exit 0

asset=EDuke-VR-voxels.zip
stage=$(mktemp -d .voxels.XXXXXXXX)
trap 'rm -rf -- "$stage"' EXIT
archive=$asset
if [[ ! -f $archive ]] || ! echo "@SHA256@  $archive" | sha256sum --quiet -c - 2>/dev/null; then
    archive=$stage/$asset
    echo 'EDuke VR: downloading the shared voxel pack...'
    curl --fail --location --retry 2 --progress-bar --output "$archive" \
        "https://github.com/@REPO@/releases/download/@TAG@/$asset"
fi
echo "@SHA256@  $archive" | sha256sum --quiet -c - || {
    echo "EDuke VR: invalid voxel archive ($archive). Existing files kept." >&2
    exit 1
}
unzip -oq "$archive" -d "$stage/files"
check_files "$stage/files"
# Replace only managed files, with the playable model set last.
while read -r hash path; do
    if [[ -f $path ]] && echo "$hash  $path" | sha256sum --quiet -c - 2>/dev/null; then continue; fi
    mkdir -p -- "$(dirname "$path")"
    mv -fT -- "$stage/files/$path" "$path"
done < "$manifest"
echo 'EDuke VR: voxel pack installed.'
