# 2027-01-01 06:27 UTC — Stage E: mixed clay, packed and snow workshop stock

Exact starting draft #1: `4213ffc55a49cfda2f1057843f603714527de326`.

In the paused terrain Workshop (P), select a terrain patch (J/K or right-click).
F6 now cycles OFF / PACKED / CLAY / SNOW. Placement, directional ramp, radius,
depth, authored goals, undo/redo and explicit slot saves retain existing semantics.
This permits a separate snow drift and clay ramp in the same test scenario rather
than forcing a choice of the all-snow Frost course or an all-clay workshop.
The real scene assigns Snow material ID 7 only when needed, preserving ID 6 for
actual held tire and crawler-pad grains and the six existing material slots
everywhere else. Snow copies the existing native Frost snow parameters; no new
constitutive kernel or changed built-in material. All three measured support
samplers now recognize snow; the current kinematic soft-stock response is shared
with the original clay/snow proxy (not a measured force or a new friction law).
The workshop HUD accordingly labels the combined soft-stock fraction, and a snow
patch has a distinct cool-colored authoring ring. Existing built-in courses and
record schema remain unchanged. A snow-bearing route writes schema 6; routes
without snow still write the byte-compatible v5 format. Reader accepts v1–v6
and rejects material 3 in older schemas with no layout mutation.

Exact CloudPC GCC 14.2 native C++20 host rules: baseline exit 0; candidate exit 0;
all prior output byte-identical after removing four new lines. New mixed recipe
generated 27,668 actual authored scene grains, including 1,350 snow, 13,226 clay
(including existing terrain) and 5,116 pins. Matched packed variant has equal
positions and grain count; non-snow phases and all pins unchanged, fresh recipe
coordinates and phases exact. All three genuine production footprint samplers
recognized snow as soft stock (1.00 vs 0.00 on matched packed) and equal sample
counts. Forty-tick sampled kinematic speeds (snow / packed): Survey Ball
1.430 / 2.333 m/s; Ridge Buggy 1.307 / 3.200; Marsh Crawler 0.880 / 1.951.
Checks cover distinct material model, unchanged tread slot, v6 exact reopen,
v5 rejection of mislabeled snow, legacy write and undo/redo.

Host receipt SHA256 25fdfaa5e32ab3dfdf626bdbacb05e1cd94326943d8c32a34da12f683ea6d610.
This is scene construction and measured host controller evidence, **not**
executed CUDA physics or human UI qualification. The existing opt-in
`mudlark-workshop-native` target now has `--snow`: two native vehicle arms,
driven snow vs duration-matched idle and packed controls, finite stock,
native identity and exact reset. Its translation unit alone compiled with
GCC; link/run awaiting the retained DevRig CUDA build under the usual GPU
lease. No GPU work, Windows front-end build, foreground, new heavy downloads,
public binary or merge was performed. Next: run this new witness and ordinary
F6/save/open on a matched retained Windows evaluator if available.
