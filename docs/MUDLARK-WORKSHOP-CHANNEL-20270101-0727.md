# 2027-01-01 07:27 UTC — Stage E: directional loose-soil channels

Exact starting draft #1: `68db7bd8b3a837841540de8cb63b044123e74a56`.

In the existing paused P Workshop, select a patch, choose its material with F6, and cycle F7 Shape past the four existing banks to CHANNEL E-W or CHANNEL N-S. These author two actual finite loose shoulders and a low central lane, not static support geometry or a hidden collider. Use [/] to select up to ten layers for channels; normal flat/ramp profiles remain capped at five. Cycling back to a normal shape clamps depth to five in the same undoable edit. Paused overhead rings use paired parallel lines for channel orientation rather than the existing rise arrows. All three loose material choices, existing pinned obstacles, vehicle controls, authored headings, route goals, slot and undo semantics remain independent. Version 7 is used only when a channel shape is authored (including an inactive authored patch); old version 5/6 saves are emitted unchanged when they have no channel. Versions 1–6 remain supported and reject a falsely relabelled v7 shape.

Targeted real native-scene host witness: a single deep clay channel contains 27,882 grains vs 26,371 in the matched one-layer clay recipe. Exact fresh regeneration, all 5,116 pinned particles and every untouched column outside the patch margin retain positions and phase. Geometry rotation retains a low axis while rotating the raised transverse shoulders. The mixed independent snow patch also saves/reopens with v7; depth 11, old-format channel, illegal old-ramp depth and unknown version refuse without changing the recipe; orientation undo/redo exact. No score/record changes.

Thirty ordinary forward-control ticks, sampling the actual authored (not dynamically settled) native scene. Each vehicle starts the assay at the channel centre with the stated heading; this is not a gameplay spawn, completion or scoring shortcut.

| Vehicle | Along m/s | Across m/s | Flat across m/s | Initial across/flat/rotated load |
|---|---:|---:|---:|---|
| Survey Ball | 1.200 | 0.358 | 1.200 | 0.447 / 0.000 / 0.447 |
| Ridge Buggy | 1.393 | 0.651 | 0.835 | 0.753 / 0.000 / 0.753 |
| Marsh Crawler | 0.994 | 0.778 | 0.709 | 0.447 / 0.000 / 0.447 |

All axial peak loads were zero; transverse peak loads 1.000 / 0.753 / 0.753. The initial flat control has zero load for each. The buggy and crawler eventually sample surrounding terrain in the flat arm; crawler flat final speed is **slower** than channel-crossing, not evidence of a universal channel benefit or disadvantage. Initial overly strict flat maximum and crawler final speed assertions exposed that fact and were replaced with a documented initial control and honest later observed counterexample. Production handling was not adjusted to satisfy any test.

Cloud GCC C++20 -O2 focused `--channel` and complete existing host rule contract passed, both exit zero. Removing only the four new output lines makes the complete candidate output byte-identical to the previous host receipt. Raw candidate output SHA256 dfb497abef2985ad7a8ce0646c7a3f3ab012cd630c0fddbb03838a73a3dd40e7.

This is actual scene construction and sampled CPU controller evidence, not dynamic CUDA settling, displacement, suspension force, Windows UI build or manual foreground proof. Next: qualify whether these deeper loose shoulders survive settling long enough to provide a meaningful approach using the retained native evaluator with matched ordinary input and actual particle comparison. No heavy build, foreground, remote write, release or merge performed.

```sh
g++ -std=c++20 -O2 -Isrc tests/mudlark-native/rules.cpp -o /tmp/mudlark-rules
/tmp/mudlark-rules --channel
```
