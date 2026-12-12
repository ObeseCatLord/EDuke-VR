# SPDX-License-Identifier: GPL-2.0-only
# Run directly to install or repair. An adjacent release ZIP works offline.
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
$asset = 'EDuke-VR-voxels.zip'
$files = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'voxels.sha256')
function Test-VoxelFiles($root) {
    foreach ($line in $files) {
        $digest, $name = $line -split '  ', 2
        $path = Join-Path $root $name
        if (!(Test-Path -LiteralPath $path -PathType Leaf) -or
            (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -ne $digest) { return $false }
    }
    return $true
}
if (Test-VoxelFiles $PSScriptRoot) { return }
$stage = Join-Path $PSScriptRoot ('.voxels.' + [guid]::NewGuid())
New-Item -ItemType Directory -Path $stage | Out-Null
try {
    $archive = Join-Path $PSScriptRoot $asset
    if (!(Test-Path -LiteralPath $archive -PathType Leaf) -or
        (Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash -ne '@SHA256@') {
        $archive = Join-Path $stage $asset
        Write-Host 'EDuke VR: downloading the shared voxel pack...'
        [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
        Invoke-WebRequest -UseBasicParsing -Uri "https://github.com/@REPO@/releases/download/@TAG@/$asset" -OutFile $archive
    }
    if ((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash -ne '@SHA256@') {
        throw "Invalid voxel archive ($archive). Existing files kept."
    }
    $root = Join-Path $stage 'files'
    Expand-Archive -LiteralPath $archive -DestinationPath $root
    if (!(Test-VoxelFiles $root)) { throw 'Voxel file verification failed.' }
    foreach ($line in $files) {
        $digest, $name = $line -split '  ', 2
        $dest = Join-Path $PSScriptRoot $name
        [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($dest)) | Out-Null
        $source = Join-Path $root $name
        if ([IO.File]::Exists($dest)) {
            if ((Get-FileHash -LiteralPath $dest -Algorithm SHA256).Hash -eq $digest) { continue }
            [IO.File]::Replace($source, $dest, "$source.bak")
        }
        else { [IO.File]::Move($source, $dest) }
    }
    Write-Host 'EDuke VR: voxel pack installed.'
} finally {
    Remove-Item -LiteralPath $stage -Recurse -Force -ErrorAction SilentlyContinue
}
