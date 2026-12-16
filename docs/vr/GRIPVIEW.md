# Inspect and adjust VR grips

Use Python 3 with NumPy and SciPy. The interactive editor and contact sheets also use PyQt6 and PyOpenGL. From the project root, point the editor at your installed pack.

```sh
python3 tools/vr/gripview.py /path/to/voxel-original.zip --select dt/shield/L
```

Type part of a name in the model picker to find a pose. L and R select the hand. Drag to orbit, scroll to zoom, or choose one of the six views. Hide the hand or model to see where surfaces intersect. Choose the whole hand, a finger or an individual joint and adjust translation in millimetres and rotation in degrees. Reset selection clears only that control for the current pose.

Save adjustments writes a JSON file beside the input pack. Use `--edits FILE` to choose another location. Export new pack writes a separate ZIP and refuses to overwrite existing files. Start from the original pack when refining an adjustment to avoid applying it twice.

```sh
python3 tools/vr/gripview.py original.zip --select hold_dt_hammer/R --sheet hammer.png
python3 tools/vr/gripview.py original.zip --audit distances.json
python3 tools/vr/gripview.py original.zip --edits tools/vr/dt-shield.json --smooth-web --out adjusted.zip
```

The report gives nearest sampled surface distances by digit in millimetres. Inspect outliers visually. A small distance alone cannot rule out clipping. The final command applies the shield thumb preset and blends thumb and palm skin weights across the pack. Run it once on an unadjusted build. For Fury, use a separate edits file without the shield preset.

The Serious TC recipes can read the player's Classic game files. Set `EDUKE32_TFE` to the installation directory containing `1_00c.gro` for the original textured parts. Game archives are not included.

For Serious Sam TC, set `EDUKE32_TSE` to the folder containing `SE1_00.gro` for the Second Encounter references. The Warped plasma model also needs `Mods/Warped/Warped3.gro`. The two shotguns share a 980 mm length, with the double barrel hinge at voxel 64. The 390 mm Schofield uses separate left and right poses. Apply its preset once after solving both hands on a fresh Classic-based build, before creating the release checksums.

```sh
python3 tools/vr/gripview.py adjusted.zip --edits tools/vr/sam-schofield.json --out sam-fitted.zip
```

In the Sam wheel, the first pistol position upgrades to DUAL when the second Schofield is acquired. The next position still selects SINGLE. To check switching, select the pump, return to DUAL and wait through the draw animation. Both revolvers should remain visible.
