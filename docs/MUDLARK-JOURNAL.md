# MUDLARK engineering journal

## Foundation

- Source: Granularity-Hyper `cbdf62260417525539e553c23d2a40378c68aca9`, inheriting Granularity 0.3.5. The engine source, original notices and submodule pins are unchanged in the seed.
- Inspected: native material enum includes Standard, Snow and Mud; simulation ball is driven between two positions over a step; mesh collider poses and readback of collider impulses exist. None of these is proof of a playable rover or a successful benchmark.
- Verified at seeding: clean source identity, four absolute public submodule URLs, source changes limited to README/reference and design notes. No native game yet.
- Next: baseline DevRig CUDA SM 75 build and land the first Overburden Run play loop using native material displacement and a real retry. Do not spend the whole first productive increment merely re-documenting the build.

For each material milestone, record: commit/runtime/hardware; intended player-visible behavior; experiment setup and matched control; result including negative evidence; files or course fields changed; one consequential next step. Distinguish GPU simulation, rendered capture and hands-on play. Keep private paths, credentials, raw traces and owner material out of public notes.

## Overburden Run: first native slice

- Opt-in chase camera, overview, corner map, staged checkpoint lights and retry; stock editor startup remains the default.
- Thin tan haul road borders a deeper, darker bed of actual Mud solver grains. Firm track trades distance for speed; wet spoil carries the survey bonus and slows the proxy. Ancient ruts or a two-way rover are not faked in this slice.
- Local C++ rules witness: both lines completed all four gates; road 429 ticks with no survey, cut 552 ticks with survey. Idle/out-of-order finish, edge failure and timeout also pass.
- Actual terrain witness uses identical simulation tick counts for stationary and driven runs and readback by native particle ID. A graphical Vulkan/game-input pass is still a distinct gate.

### DevRig CUDA witness receipt

Candidate source `b69cdefd876fbc46334edc21c6539abe0515e6e7`, GTX 1650 Super
(SM75), CUDA 12.8.93, MSVC 19.44, Release. Both arms took 580 control
ticks; the driven arm reached the survey marker and all gates. Native
readbacks: 26,683 grains; 4,263 wet grains shifted horizontally more than
8 cm; 1,365 changed height more than 3.5 cm; zero moved pins and zero reset
position mismatches. The process exited 0 in 2.38 seconds. Displacements
are measured against the stationary arm, not assumed from collider motion.

This verifies native terrain response and reset, not window startup,
steering feel, camera composition, or in-game Vulkan readability. The
next gate is a full Windows Vulkan build/playtest; the CUDA witness host
does not currently have the Vulkan SDK/shader compiler.


## Overburden Run: standalone native window and measured ground support

- A separate Windows CUDA/GDI front end uses real per-particle snapshots,
  oblique/overhead and player-follow views, native altitude tint, visible
  heading, ordered gate indicators, survey, speed/bed height/clay HUD,
  manual steering and braking, pause on focus loss and instant retry.
  The old editor and opt-in Vulkan authored driver stay unchanged.
- The controller reads a fixed 3x3 footprint of particle top maxima
  and takes their median; it ignores non-ground landmarks and distant
  airborne grains. The actual local clay fraction slows drive and
  yaw; actual bed height changes support height with bounded response.
  The ball physically displaces the bed that supplies its next sample.
  This is kinematic support/traction feedback, not momentum-conserving
  force/torque integration, suspension or a wheel model.
- DevRig GTX 1650 Super, CUDA 12.8.93/SM75/MSVC 19.44 Release.
  Final executable witness: 26,683 real grains; four gates and optional
  survey completed in 487 control ticks (8.12 simulated seconds), ground
  clay 0â€“100%, bed height 5.2â€“25.2 cm. Matched stationary arm 1,149
  wet grains displaced >8 cm and 654 with height difference >3.5 cm,
  zero moved landmarks or reset mismatches, zero reported bad particles.
  The identical recorded keyboard actions with footprint feedback
  disabled still completed the course, but differed by up to 0.151 m
  in support height, 0.323 m in planar position and 0.461 m/s in speed.
  Wrong-line input hit the boundary; stationary input did not score.
  Paused input does not advance. Four actual offscreen GDI captures
  inspected at 1280x820; witness 2.84 seconds wall total, not an FPS
  benchmark. Native simulation variation across two successive
  witnesses was observed (479 and 487 finish ticks), so no bitwise
  replay claim. Host contract preserves original 429/552 tick road/cut
  traces and new dry/wet support .289/.398 m, speed .700/.480 m/s.
- Remaining: actual hands-on window feel/performance and native Vulkan
  integration are independent gates. Next, author a more interesting
  stepped/bermed terrain course with physical slope consequences and
  traction/recovery, rather than changing only the appearance.
## 2026-12-30 — Terrace Cut native second course

Scope: added selectable native raised shale/basalt bench, lower clay shortcut
with optional survey and return berm. Prior Overburden Run and upstream editor
entry untouched. Native pinned granular elevations with deformable cover
rather than a hidden slope collision mesh; new shoulder grade sampling feeds
the existing kinematic controller alongside height and wetness. First bench
run finished but initially clay aiming stalled; the current rut biased rear
grade samples. Both-side shoulder measurements and bounded uphill/soil
traction corrected this without altering gates or scoring.

DevRig SM75 CUDA 12.8.93 VS2022, actual 26,863 solver particles; 1,280x820
offscreen witness, with genuine finite stock and stable pinned terrain.
Final native --terrace-witness exit 0:
- Firm bench four gates, no survey: 391 ticks, 0 majority-wet ticks, maximum
  vehicle Y 0.6004 m, bed 0.052–0.365 m, measured grade −0.219 to +0.221.
- Clay route four gates and optional survey: 589 ticks, 288 majority-wet
  ticks, maximum Y 0.5116 m; 852 wet grains moved more than 8 cm versus
  identical-duration stationary scene; no moved pins or bad particles.
- Exact same binary bench commands with only grade influence disabled
  changed speed up to 0.650 m/s and planar position by 0.359 m. Height
  and moisture feedback remain enabled. This is native terrain-driven
  kinematic handling, not a force or torque solution.
- Actual climb, brake and reverse: Y 0.563 m, brake speed zero, X reversed
  from −0.003 to −1.448 m; wrong line exited boundary. Exact reset mismatch
  zero, both course selections restored expected particle count/paused state.
- Actual start, climb, clay, finish and reverse screenshots inspected;
  exposed dark steps, cohesive clay rut and actual trajectory are visible.
  No foreground desktop/OS human-input, Vulkan or AMD qualification.
- Portable host rules: original 429/552 road/cut ticks unchanged; positive
  vs negative grade speed 1.863/2.977 m/s. No generic physics engine changes.

Next: a genuinely different snow/gravel downhill or erodible ridge clearance
trial, optionally persistent lap ruts; improve close-up wheel/rover art and
normal manual play after an evaluator host is available.

### Frost Runout — third course

Native finite stock 31,814 grains, pinned descending bed and gravel shoulder,
actual Snow model. Offscreen DevRig SM75/CUDA 12.8.93, final witness exit 0:
- Gravel four gates, no survey, 184 ticks, 24 snow-contact ticks,
  peak 3.483 m/s, vertical drop 0.343 m.
- Snow drift four gates, survey, 209 ticks, 112 snow-contact ticks,
  peak 3.487 m/s, vertical drop 0.306 m.
- 596 Snow grains shifted over 8 cm vs stationary scene; zero pins moved,
  zero bad particles. Brake from 3.351 m/s to zero, reverse from -0.844 to
  -1.624 m, recovery succeeded, edge failure succeeded; zero reset mismatch,
  1/2/3 course switch succeeded.
- Host rules passed: original 429/552 road/cut ticks, Terrace grade
  1.863/2.977 m/s, Frost matched downhill gravel/snow 3.500/2.278 m/s.
- Inspected 1280x820 native start, shoulder descent and drift finish:
  visible slope, snow field, rover and actual carved rut. A repeat returned
  similar but not bit-identical dynamic grains. No human input, Vulkan,
  AMD or wheel-force qualification claimed.
- Next: persistent lap-rut variant if useful, improved wheel/rover art and
  normal manual play qualification; retain independent course reset.

### Persistent ground re-lap and survey rover polish

- L after a completed run stages a new lap without resetting or stepping
  native terrain; no invisible sweep between finish and start. Prior lap
  time, lap number and fresh reset are visible in the HUD. L before finish
  has no effect. Course selection and R still reset the world. The sphere
  retains its actual collision footprint and gains a teal armored shell,
  heading band and amber instrument light, rather than cosmetic fake wheels.
- DevRig SM75/CUDA 12.8.93 final `--relap-witness`: first lap 479 ticks,
  second 486 ticks; both finished four gates plus survey with zero bad
  particles. At stage, zero particle position differences; 4,140 wet
  grains remained shifted over 8 cm from initial terrain (includes normal
  settling, not a fresh matched stationary attribution). Second lap changed
  a further 723 wet positions by over 8 cm. Full reset zero mismatches,
  lap 1 and previous time cleared. Premature re-lap refused. Actual
  1280x820 staged/close views inspected, no foreground input. Existing
  controller remains terrain-sampled kinematic, not wheel-force integrated.
- Next: try the private standalone player and improve actual manual feel;
  continued recovery/terrain mechanics should remain distinct, not more
  redundant course shells. No Vulkan/AMD qualification.
