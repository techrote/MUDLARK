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
  clay 0Ã¢â‚¬â€œ100%, bed height 5.2Ã¢â‚¬â€œ25.2 cm. Matched stationary arm 1,149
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
## 2026-12-30 â€” Terrace Cut native second course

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
  vehicle Y 0.6004 m, bed 0.052â€“0.365 m, measured grade âˆ’0.219 to +0.221.
- Clay route four gates and optional survey: 589 ticks, 288 majority-wet
  ticks, maximum Y 0.5116 m; 852 wet grains moved more than 8 cm versus
  identical-duration stationary scene; no moved pins or bad particles.
- Exact same binary bench commands with only grade influence disabled
  changed speed up to 0.650 m/s and planar position by 0.359 m. Height
  and moisture feedback remain enabled. This is native terrain-driven
  kinematic handling, not a force or torque solution.
- Actual climb, brake and reverse: Y 0.563 m, brake speed zero, X reversed
  from âˆ’0.003 to âˆ’1.448 m; wrong line exited boundary. Exact reset mismatch
  zero, both course selections restored expected particle count/paused state.
- Actual start, climb, clay, finish and reverse screenshots inspected;
  exposed dark steps, cohesive clay rut and actual trajectory are visible.
  No foreground desktop/OS human-input, Vulkan or AMD qualification.
- Portable host rules: original 429/552 road/cut ticks unchanged; positive
  vs negative grade speed 1.863/2.977 m/s. No generic physics engine changes.

Next: a genuinely different snow/gravel downhill or erodible ridge clearance
trial, optionally persistent lap ruts; improve close-up wheel/rover art and
normal manual play after an evaluator host is available.

### Frost Runout â€” third course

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

### Direction-sensitive bank load and low-range recovery

- G selects low range in the standalone Windows player. The real native
  footprint now samples a forward and rear bank (Overburden 3x3 medians;
  Terrace/Frost use the existing fore/aft shoulder samples). A bounded
  positive rise weighted by local wet/snow fraction affects high-range
  speed; low range trades top speed for stronger crawl. Dry high range and
  the default editor path remain unchanged. This is a terrain-sampled
  kinematic response, not measured force, wheel torque or a new native solver.
- Exact final DevRig SM75/CUDA 12.8.93 test: identical local wet starts and
  constant keyboard forward input. At tick 41 high range speed 0.6125 m/s,
  low 0.8737 m/s; travel after 160 ticks 2.1067/2.2889 m. With only the new
  feedback disabled, travel 3.3992 m and speed 1.43 m/s; dry high range
  5.6368 m and 2.42 m/s, load zero. Peak wet bank load 0.953 (high),
  0.721 (low), all four arms zero bad particles. Host rules checked
  directionality, dry tradeoff, and no score regression. Two real offscreen
  GDI views captured; low-range HUD visually inspected.
- Existing affected native witnesses also passed exactly once at this
  final build: Overburden consecutive 522/495 tick laps, retained same
  positions at staging and 754 further wet grain shifts >8 cm; Terrace
  393/598 ticks dry/wet, brake zero, reverse and reset pass; Frost 184/213
  ticks gravel/snow, 607 snow shifts, brake zero, reverse/reset pass.
  Pins, bad particles and reset position mismatches zero. Dynamic native
  runs fluctuate slightly; these numbers refer to this exact final receipt.
- Next: owner manual evaluator/handling feedback before adding more
  controller complexity or courses. No foreground input, Vulkan or AMD
  qualification claimed; no actual dynamic torque coupling.


## 2026-12-30 — Owner direction: living-terrain epic (planning only)

- Planning anchor: `7ba46159d8a12f28b6f88e885cd34c56f89da945`, existing draft PR #1. Owner chose a hybrid of arcade off-road speed and heavy terrain trials, exploration of fundamentally distinct drive systems with potential later focus, and optional but important persistent terrain. Increase real active physics volumes and energetic interactions; retain the inexpensive renderer for now.
- Current roadmap: [MUDLARK-ROADMAP.md](MUDLARK-ROADMAP.md), [implementation guide](MUDLARK-EPIC-GUIDE.md), [epic tracking issue #2](https://github.com/techrote/MUDLARK/issues/2). Source-only doc revision; no mechanics implemented or new runtime claim. Preserve legacy Overburden, Terrace, Frost, re-lap and range.
- Next productive wake: build Stage A vehicle/drive profile and one playable new drive/contact prototype on the existing native entry. Verify actual physical response and contrast with existing baseline; keep remaining work as explicit checkpoints. No renderer redesign or route replay for its own sake.


## 2026-12-30 19:27 UTC — Stage A / Ridge Buggy native first roster tranche

- Base: draft planning head `98856979228e64ccf948b26e0e5ad1d3c10d6db7`; native implementation predecessor `7ba46159d8a12f28b6f88e885cd34c56f89da945`. Stage A remains open. Added `src/mudlark_roster.h`, data-driven drive profile, standalone V selection, exact reset semantics, small functional silhouette and actual native wheel contacts. Four held native tire grips with 18 tread grains per ring × 3 rings × 4 = 216 physical grains; no central ball on this profile. Front steering and rotating tread poses use the actual shared native held-particle stepping. Four wheel-local measurements use actual ground stock for pitch/roll, wetness, support, bank and traction; speed and steering are a separately tuned kinematic approximation, not force-integrated suspension or wheel dynamics. Grip ownership and native contacts are real; chassis is visual only. No change to CUDA solver, materials, courses, gates or legacy circle controller.
- Host C++20 MSVC 19.44 rules exited zero: legacy exact road/cut 429/552 ticks; dry/wet support and speed, slope and low-range/direction preserved; Buggy dry 3.75 m/s vs Survey Ball 2.42; abstract wet/raised bank and reduced support gave 0.51 m/s. Distinguish host rules from native game behavior.
- Native GTX1650 SUPER SM75/CUDA 12.8.93 / driver 616.92 / MSVC 19.44 Release, actual standalone `--roster-witness`, exit 0. Overburden stock 26,683 + 216 actual moving treads = 26,899 particles. Matched 60 ordinary forward input ticks: 2.42 vs 3.75 m/s. Steering yaw 0.646288 rad, actual wheel lanes measured peak wet fraction 0.977012, brake from 2.0243 m/s to zero, reverse travel 0.60458 m; maximal native wheel centroid error vs actual requested grip <1e-7 m. Same-duration stationary arm: 947 loose stock particles moved >8 cm including 863 wet, duration 226 ticks, pinned landmarks unchanged, bad particles zero. Fresh reset zero mismatches; all old course/profile switches and reset state verified. Buggy stops using tire grips when returning to Survey Ball. These runs used the same action handler and solver as visible standalone; actual screenshots inspected privately, no human input claim.
- From ordinary authored Frost Runout start, new buggy completed four real ordered gates in 169 ticks (2.82 simulated seconds), without injected position. 32,030 actual total particles; peak reported awake 19,756; native solver reported mean 2.48341 ms for 169 samples, not rendered FPS or wall-clock game throughput; peak 4.04376 m/s, actual wet lane 61 ticks and min measured grade -0.197091, zero bad particles. Real finish/offscreen frame inspected. Completed-trial L explicitly rejected for buggy: native held grips interpolate previous to requested pose, so unrestricted reposition would carve an artificial cross-map path. Legacy L remains untouched; staged no-sweep relocation is a future dependency when extending persistent modes.
- One directly affected legacy range witness passed separately at same binary: t41 high/low speeds 0.56626/0.897092, 160-tick dx 2.18591/2.30555 m, feedback-disabled 3.39917 m, dry 5.63675 m. All bad=0. Native variability is expected; no bitwise replay claim. No foreground computer use, Vulkan/AMD, hardware-controller or manual FPS claim. The source-built standalone private evaluator remains reversible; current owner installation not replaced.
- Next: continue Stage A with a genuinely differentiated crawler or skid-steer tracked contact model, preferably independent side steering and broader load/crawl footprint. Reuse vetted contact code rather than cloning the steering policy or another cosmetic variant. Compare a new meaningful recovery/turn case; no repeated Frost/legacy path sweeps without actual changes.

## 2026-12-30 20:27 UTC — Stage A, Marsh Crawler

- Base `5f8338b2c070d2dc5530097a07d62580503a0eba`. V now cycles three mechanically distinct vehicles. Marsh Crawler independently accelerates each side and circulates four native tread pads per side, with 15 real grains each; the eight grip poses share no central sphere. Wider support sampling, high/low range, countersteering and in-place pivot distinguish it from Ridge Buggy. Discrete oval pads are an approximation, not a continuous rigid belt or force-integrated suspension. No solver/material/course rewrite.
- DevRig GTX 1650 SUPER, CUDA 12.8.93/MSVC19.44, source-built native offscreen `--crawler-witness` exit 0: 26,983 actual particles, zero-throttle pivot 1.1425 rad and zero position drift, opposite side speeds +0.79/-0.79 versus buggy pivot 0; ordinary Terrace drive 3.21357 m at 1.63441 m/s peak measured wet fraction .683307. Compared to duration-matched idle at 260 ticks, 126 stock grains displaced >8 cm, pinned landmarks unchanged, bad particles zero, grip-centroid error 1.23e-7 m, exact fresh reset zero mismatches and legacy ball restored. Host C++20 rules pass including old road/cut, material/grade, buggy controls and opposing crawler contact grips. Native capture files generated offscreen; no human-input or frame-rate claim.
- Next: test and improve crawler recovery, grade/side-load response and footprint continuity under genuinely difficult terrain; compare meaningful rover tradeoffs. Consider a fourth profile only if it introduces a distinct mechanism. Stage B can begin while Stage A roster controls are refined. No full route replay unless the changed mechanics demand it; do not enable L for rotating/pad grips until a no-sweep relocation is proven.

## 2026-12-30 21:27 UTC — Stage B, independent terrain-side load and crawl recovery

- Base `6a0b6d664e8d3e8c2c85d983685caf34512170c1`. Marsh Crawler no longer uses only four virtual wheel-local samples for drive drag. Sample nonoverlapping longitudinal corridors on each side including the centre between former sampling points; five occupied bins per side estimate support. Native wet fraction and occupancy separately change left/right kinematic targets. G low range reduces wet-side speed loss at lower maximum speed. HUD shows side wetness; legacy ball and buggy policies remain unchanged. Per-wheel grade/pitch and bank logic retained; no new course, rigid body or solver rewrite.
- Final DevRig SM75 native offscreen `--side-witness` exit 0 (CUDA 12.8.93/MSVC 19.44). All five matched material arms share 26,803 particles and reported peak awake 21,567. Left wet high yaw -0.457052 rad, side-speed differential .690564 m/s, travelled 1.19119 m. Low yaw -0.149758 rad and differential .125789 m/s (67% less drift; 82% less differential), 1.08687 m traversal. Mirrored wet side yields +0.590917 rad, differential .6926. Only disabling side influence leaves yaw 0 despite wet split +1; all-dry yields yaw 0 and faster 2.05 m/s. Brake/reverse return displacement .746666/.784034/.625058/.824166/.846386 m in arm order. Bad particles 0 all arms. Terrain fixture changes one stock material strip at normal spawn, no pose injection and no fake finish. Real offscreen captures generated. No human-input, rendered FPS or physically force-integrated traction claim.
- Directly affected prior native crawler witness also passes (26,983 particles): stationary pivot 1.1425 rad, drift zero, buggy zero yaw, 2.9235 m drive, 140 stock grains displaced >8 cm against stationary control, bad and moved pins 0, actual pad-centroid error 3.87e-7 m and fresh reset mismatch 0; Survey Ball restored. Host C++20 rules PASS including existing road/cut, buggy and new synthetic full-lane/mirrored wet response. No repeated unaffected route replays.
- Next: Stage B advance stronger terrain deformation/load feedback, comparative deep-rut and slope recovery, and ensure sparse pads retain purposeful contact continuity rather than optimizing decorative visuals. Investigate actual native contact impulses only if affordable/available; distinguish proxies from force integration. Keep three profiles, no unnecessary fourth; Stage C active volume tiers after meaningful recovery. Stage A/B still in progress pending richer steering/playability evaluation and terrain proof.


## 2026-12-30 22:27 UTC — Stage B, live tread contact and deliberate rut scrub

- Base `6edb37bd3711ed2ffd5829455b7623fea5ba835c`. Marsh Crawler now distinguishes corridor occupancy from actual near-pad underside support: evaluate the eight real native pad positions and discrete five-by-three tread geometry against nearby particle centres/radii and floor clearance. Occupied bed below airborne pads and overhead grains are not contact. This remains a bounded proximity observation, not a native contact impulse or force calculation. B+W/S enables a deliberate slow scrub independent of G, clamped to 0.42 m/s before support/wetness losses, with additional real pad circulation only for supported sides; brake cancels it. No artificial chassis boost when no contact. Hull, existing side-load feedback, ordinary motion, legacy ball, buggy and all three prior courses unchanged. HUD retains wet-side readout with pad count and scrub state.
- Host C++20 rules PASS: previous exact legacy road/cut, sampled grade/material, buggy and crawler controls; new matched slow scrub vs disabled extra spin, no motion with absent support, occupied lanes below airborne tracks are not contact, overhead grain rejection and brake priority. Exact source-driven SM75 native offscreen matched `--rut-witness` passed exit 0 on GTX1650 SUPER/CUDA 12.8.93/MSVC 19.44. Both arms used 27,811 actual native particles and 22,575 reported peak awake, equal input durations and identical raised wet fixture at ordinary spawn. Control/extra-spin chassis travel 0.425754/0.425629 m; actual wet grains shifted horizontally >8 cm 258/643, of which 102/294 were originally in the raised lip. Mean near-contact pads 4.94/4.65 of eight; max sampled bed .153339/.147399 m and positive grade .273321/.245161; reverse retreat .836577/.835114 m; reported native mean GPU step 2.43295/2.15944 ms (not wall FPS or performance claim). Invalid grains zero in both. Real GDI screenshots inspected: visible churning at front and between track contacts, compact Clay/Pad and SCRUB readouts. The extra pad circulation caused ~2.49x the wet displacement and ~2.88x the lip displacement at the same chassis displacement; it is meaningful active physical terrain preparation, but no improved retreat speed or universal escape claim. No physical torque, manual input, Vulkan/AMD or render throughput claim.
- Directly affected `--side-witness` passes once at this build: 26,803 particles, peak awake 21,567, wet/high vs low yaw -.460105/-.149772, opposite side +.591257, influence-disabled and dry yaw 0; all five reverse retreats >.62m and bad zero. No repeated prior route sweep. Native executable SHA-256 `F4D045B1736C2F7B7661D5DCFAB6E6B8E70F0215E6915E4F37B7398ACB47A89C`, matched receipt SHA-256 `47E4AA8DC3F5EC4FE80BD47955EB5784D3ECA8F880139E49913CC68E7D027747`. Captures retained privately, no binary distribution claim.
- Next: carry actual pad contact into an authored uneven slope/rut trial with distinct high-speed buggy vs deliberate crawler recovery, show consequential forward clearance after scrub rather than extrapolating from moved-grain counts. Explore stronger observable traction only if supported by solver state; classify no force response honestly. Stage B remains open, then large active native events Stage C.

### 23:27 UTC — Stage B: Rut Ascent recovery course / matched clearance counterexample (qualified after GPU lease released)

- Course **4** turns the previously private raised wet-lip fixture into a normal selectable, resettable trial. Live stock includes the same finite clay mound, a deliberately open dry shoulder, and existing physical landmarks/gates. 1/2/3 keep the previous courses intact, V cycles the roster, R restores exact source stock. Host rules: 27,691 terrain/landmark grains, 315 elevated loose clay grains in the lip, 160 dry shoulder grains in the sampled area, unchanged pinned grains. This is a fourth playable challenge, not a new solver architecture.
- Actual CUDA **`--recovery-witness`** (DevRig GTX 1650 Super; final source build): same Marsh Crawler starts and scrub commands, with/without extra supported pad circulation, 100 preparation ticks, then 150 low-range forward ticks, 30 brake and 55 reverse; independent normal high-range Ridge Buggy approach followed by low-range forward/reverse. No prepositioned start beyond the obstacle. All three completed the witness with zero bad particles.

| Arm | Native grain count | Prep travel (m) | First gate from trial start (ticks) | Subsequent forward (m) | Peak sampled bed during forward (cm) | Reverse retreat (m) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Crawler, spin disabled | 27,811 | 0.425754 | 129 | 2.97784 | 19.07 | 0.941777 |
| Crawler, scrub circulation | 27,811 | 0.425629 | 129 | 2.96028 | 15.38 | 0.941030 |
| Buggy, ordinary drive | 27,907 | 2.19605 | 63 | 3.22114 | 5.20 | 0.902465 |

- Matched prep/forward travel and equal gate timing falsify an automatic traction or faster-clearance claim. Extra scrub instead lowers the peak sampled bed during the next drive by about 3.7 cm, while both crawler arms cross the first gate and retreat. Initial exploratory run had 2.3 cm lower peak and also equal crossing timing (129 total ticks); the actual deformation magnitude varies. Buggy strategy crosses earlier, including before the low-range stage, so its lower subsequent peak is NOT a matched material-efficiency comparison. This is a visible gameplay choice and a useful limit of the kinematic model, not a calculated traction force or torque. The dry shoulder is a physical route option, not a qualified complete human route. Offscreen native GDI authored-scene/aftermath captures inspected; no foreground input or whole legacy route sweep.
- Build/rules: exact native evaluator SHA-256 `A541E2D0A16FD6DC7DB0DAF186B731203A32834B2B5DFF487DCAB26C2D99BA8D`; witness receipt SHA-256 `BD0FE6938BF8EA9F62705BFF22F7461890F7D2264221F4E576286AB48C46EE22`. Host rules and native witness returned 0. Native binary and capture receipts retained locally; source only on draft. No manual play, AMD/HIP or publication claim.
- Next: Stage B remains open. Prioritize a consequential bounded recoverable obstruction (steep pinned step plus finite deformable stock, or native grounded recovery attachment) where clearance/failed-control is meaningfully distinct and not a kinematic teleport. Alternatively progress Stage C simultaneous moving terrain in a substantial new authored course while preserving all four starts. Do not burn another wake trying to make the existing scrub fixture prove a speed benefit it does not show.


### 00:27 UTC — Stage B/C: Spill Apron, real collapsing stock and obstructing approach

- Fifth selectable course (**5**) adds 3,553 finite dry-loose grains on a normal course start and relocates physical gate pins to a new four-gate haul route. All original grain identities and the four prior starts remain available. The central obstruction is not a hidden collision map: the new clearance measurement counts actual elevated particles in six near-side bins independently in each drive direction. Isolated grains have bounded influence; occupied broad regions reduce the desired speed, in high range more strongly than low range, and reversing uses the opposite region. This is deliberately a kinematic sampled driver policy (no chassis force or measured torque). Other courses do not use the new clearance term.
- Exact predecessor `1aed56ed752828f513d5972a1435015e109002a4`; all 89 copied source and native test blobs checked against its tree before edits. MSVC 19.44 host rules returned 0, including finite authored stock, distinct gates, directional mirrored occupancy, bounded reverse/low range behavior and unchanged legacy handling. CUDA 12.8.93/SM75 native `--spill-witness` exit 0. Sources normalized to LF after native compiler input; only line endings changed. Host rules rerun on the normalized bytes.
- All arms use the ordinary Marsh Crawler scene, 65 ticks stationary settle, then a 115-tick forward interval. Bypass alone first uses ordinary skid-turn and drive commands toward the shoulder, brakes, then aligns toward the apron. An exploratory fixed-time steering path reached the boundary; replaced by ordinary bounded heading-feedback witness commands, not a player-visible route script or coordinate write. The comparison that isolates the clearance term is the first two arms, not the longer bypass.

| Native arm | End x,z (m) | High-load ticks (>55%) | Gates | Actual added stock shifted >8cm-equivalent after settling | Reverse distance (m) |
|---|---|---:|---:|---:|---:|
| Direct | -3.692, -1.170 | 101 | 0 | 34 | 0.751 |
| Same direct input, clearance feedback disabled | -0.832, -1.130 | 38 | 1 | 153 | 0.727 |
| Steer around shoulder | -1.629, 0.065 | 0 | 1 | 46 | 0.657 |

- Actual initial tall stock drops from 0.678m to 0.450m on the direct arm during the stationary settle; 2,974 of the 3,553 added grains move more than 8cm-equivalent (horizontal distance plus absolute height change). All arms have 30,356 total particles including the actual 120 crawler pad grains, peak solver-reported awake 25,120; all particle IDs retained, native/nonfinite bad 0, exact full reset mismatches 0. This demonstrates a visible finite dry collapse and a consequential measured obstruction: direct high-range displacement just 0.358m, but the disabled-response control travels 3.218m and reaches a gate. The bypass traverses a different route and has much longer preparation; it is not a speed-efficiency claim. No claim all remaining gates were qualified, of rigid-body force, human play, Vulkan/AMD, or display performance. Native GDI start/settled/direct/alternate images inspected offscreen, no owner window opened.
- Evaluator SHA-256 `9309BB746ABC64454FB731FD3ACC2FDD71DD6C2D8238A0EBBA16C5D3B34721E5`; receipt SHA-256 `4091D0F60D9497FC6857CA66755288EC3E56D67CBA1B977B873105A919C72EA8`. No private binary, raw capture or log published. GPU lease released. Next: a different consequential high-energy route, support failure or persistent moving terrain; retain finite stock/meaningful alternative recovery rather than polishing witness counts. Source-only draft, no merge/release.


### 2026-12-31 :27 — Bench Collapse (sixth course)
- Key 6 selects an elevated sacrificial granular deck and adjacent fixed inspection shoulder. The 2,116 unsupported grains fall naturally; no timer or fake collision floor. First checkpoint requires live sampled elevation (surface >= 0.21 m, >=8 grains, vehicle y >=0.43 m) in addition to the usual gate radius and moving state. The native solver handles the grains; vehicle remains a kinematic controller informed by terrain samples, not a rigid-body force simulation.
- Exact source baseline 27af4b694cadb0b0164fe094e29d71e184ff2357; existing rules and additional elevation/census controls passed MSVC. DevRig isolated native witness used existing exact unchanged native CUDA solver objects, SM75. Shared GPU lease held and released. Three actual arms at 24,122 particles, same direct input where applicable, stationary 65 ticks before traversal:

| Arm | Peak stock height (m) | Stock moved >8 cm vertically | Peak gate surface (m) | First gate | Native bad |
|---|---:|---:|---:|---:|---:|
| Loose deck direct | 0.320 -> 0.190468 | 2116 | 0.152133 | 0 | 0 |
| Identical stock pinned control | 0.320 -> 0.320 | 0 | 0.346 | 1 | 0 |
| Loose deck, raised shoulder | 0.320 -> 0.189485 | 2116 | 0.312 | 1 | 0 |

- Final positions direct/held (-0.641396,-1.17), alternate (-0.643281,0.0606587); loose arms report peak 2,116 awake, held 0. First alternate attempt overshot the gate radius laterally; witness steering correction passed while direct/held retained identical route. This is a real support/elevation loss changing checkpoint eligibility, not a speed or chassis force claim. Only first gate and Survey Ball qualified here, not entire route, other vehicles, visual play quality, or performance. Existing courses and roster unchanged. Offscreen GDI witness images saved locally, no foreground, main PC, release or merge.
- Evaluator SHA-256 `537721EB3FF37B3FC9EE0824B3E7BD17D7F880BF93972F939866EF80E86361EE`; receipt SHA-256 `A56D547CD52BA7A3033C36C17DFC4F74B23AB1DE6B82265DF9F45A4D412D41D9`. Next: improve clearly readable gate support indicator, qualify full traversal with different vehicles, and investigate explicitly triggered successive support releases rather than simply increasing stock.


## 2026-12-31 02:27 — Bench Collapse completion and retained-terrain recovery

- Owner approved direction: stop adding first-gate-only samples; qualify complete native courses, physical recovery, distinct profiles and authoring. Reused the exact existing 24,122-grain Bench Collapse authored geometry and the same kinematic native driver (no new solver, no teleport while driving, no changed gate predicate). Native source commit `a5216ebed86dd11291154ff8f94990de15b64c4e`, `src/mudlark_play.cpp` blob `615537a8384ed0a1e4e0201bd29308862164afe5`.
- Added live support HUD and discoverable recovery. T is a distinct failed-attempt action, refused while Running/Complete and for moving grip vehicles. It stages the ball using the existing matched sweep endpoints, retaining native terrain and resetting gate/attempt timing. Retry count kept separately. R performs the existing exact stock reset. No weakening of the original high-gate proof or old course outcomes.
- DevRig GTX1650 SUPER native CUDA SM75, existing identical cached engine objects, C++20 CPU rules exit 0 (road/cut unchanged 429/552 ticks). Offscreen no foreground GPU witness exit **0**. Native initial deck collapsed; direct attempt missed first checkpoint and stopped at x=-0.454813. Reversed under ordinary drive controls to x=-3.75005; steer around shoulder and reached gate 1 at (-0.63626, 0.0379398), completed all four with ordered split ticks 997,1125,1185,1358. Separate direct arm actually drove out-of-bounds; retry staged at original start, preserving every sampled particle position/identity/material exactly (0 mismatches, 2,116 originally elevated loose grains remained displaced >8 cm). After retry, whole course completed at ticks 497,624,680,851. Both completed arms recorded zero native bad particles; premature retry refused, full fresh reset zero mismatches. Finish witness uses ordinary binary key input for the last three gates, initial recovery uses bounded drive/steering controls; no autonomous gameplay feature, chassis force, manual human or wheeled retry claim. GDI missed-gate and finish frames inspected; HUD readable and success gate count 4/4.
- Evaluator SHA-256 `0DE47C5F0ADECC4D45EEF2A01C992A8C9B449752E57BF104B92A375D2048905B`; receipt SHA-256 `60151AE11ED66F2E69DAA6CB53748A604459E75B206B885E52D47C7C99336CD5`. Actual source + test command only; private builds/captures not uploaded. Next: qualify alternate vehicle whole-course approach or create editable course authoring round-trip, and preserve partial failure/retry semantics. No merge/release.


## 2026-12-31 03:27 — Marsh Crawler whole-course Spill Apron and session records

- Exact baseline `3a9c537bcb811bfbbbc78f90eb61c3ca3d34ee20`. Offered an actual complete alternative-drive course and lightweight replay progression rather than a seventh first-gate-only fixture. The existing four ordered Spill Apron gates, native finite stock, vehicle geometry/steering, recovery policy and simulation kernels are unchanged. `CourseRecords` keeps the best completed ticks per six authored courses and three vehicle profiles in the running standalone session. Only a complete result with four positive strictly ordered splits and exact final tick can create/update a record. Equal/slower finishes, unfinished/failed runs, and repeated results cannot improve it. Records survive R fresh reset and V/course switching; each course/vehicle has its own slot. The HUD shows completed leg split durations and NEW BEST/session best. It is intentionally not disk-persistent, ranked, or ghost replay. Wheeled retained-terrain T/L remains refused; no grip sweep across the map.
- Native SM75 DevRig GTX 1650 Super, existing identical `scene.cpp.obj`, `sim.cu.obj` and `fatal.cpp.obj`; MSVC CPU rules and CUDA offscreen `--crawler-course-witness` exit **0**. CPU rules preserved the exact original 429/552-tick road/cut results and added eight record lifecycle conditions. Actual native Spill Apron Marsh Crawler start: 65 ticks settle; direct high range forward, brake, real obstruction (max front occupancy 100%) and 0/4 gates at x=-3.72459; G low range reverse while checking real position to x=-4.16404 (0.439454m retreat), turn in place, shoulder bypass. First attempt at fixed-time reverse overshot world boundary, explicitly corrected only witness braking based on position, not gameplay boundaries. The final whole-course witness uses actual binary W/S/A/D/Space input and ordinary G range state, no coordinate mutation or kinematic teleport while driving, with subsequent ordinary heading-based gate approach in offscreen test only.
- Real gate split ticks 577/849/1007/1304, 4/4 finish and 1304-tick session record (21.7s); 30,356 total native particles, peak solver-reported awake 25,120, zero native bad. Exact sorted full reset census zero differences, record retained after R and V cycle, Ridge Buggy slot remained zero. Verified 1280x820 actual native GDI finish image shows all four completed gates, separate split durations 9.6/4.5/2.6/5.0 s and NEW BEST 21.7s. The native test is offscreen scripted binary input, not human foreground play or a replay/determinism claim. Existing terrain is physically simulated, but chassis remains kinematic and feedback sampled; no force/torque, Vulkan/AMD or rendered FPS claims.
- Evaluator SHA-256 `97137820EFA5E8B767D052771772C6D983556DCED44807C8CD23E4CAE5E2FC5E`, receipt SHA-256 `DD2ED55074FA34647E73E5A2BAC526B80F6D2024A09FEE393CF26F79D0C4D2C1`. Only source and test/guide changes committed; private binary/captures kept on isolated DevRig. Shared GPU lease released.
- Next: bounded editable course authoring/save/reopen as a genuinely new player-facing milestone; or safe no-sweep native held-grip relocation before wheeled persistent attempts. Do not repeat the completed crawler loop merely to accumulate route tests. No merge/release.


## 2026-12-31 12:27 — Route Workshop: editable objectives, fresh test drive and save/reopen

- Exact base `6b37019a9cfbcab088edc975b5fb3ffc7de294b5`, Stage E first bounded authoring slice. Prior native completion was genuine Marsh Crawler Spill Apron; no new first-gate-only scene or duplicate old native route campaign. P enters a separate unscored Overburden-based workshop. J/K selects an objective, overhead click relocates it, +/- edits radius. Valid changes reset and rebuild native scene with actual pinned landmarks moved, invalid changes preserve state. Enter drives; V changes vehicle; R resets terrain; original courses remain independently selectable. F5/F9 save/reopen a bounded versioned text layout in the launch folder (five x,z,radius rows; not live terrain). Workshop Trial uses its own four ordered gate locations and optional survey. CourseRecords rejects workshop completion.
- Cloud GCC C++20 `-O2 -Wall -Wextra` CPU host rules exit 0. Full edited route via ordinary controller inputs completed four gates and optional survey on Survey Ball **528 ticks** and Marsh Crawler **637 ticks**; no GPU/live particle feedback, kinematic controller host proof only. Initial crawler witness timed out after 2 gates because its generic pilot braked instead of pivoting when facing away; corrected witness to use ordinary supported pivot drive (no production handling change). Original road/cut remain 429/552 ticks. Native authored Scene vector has **26,683 particles**, exact phase/census and all underlying terrain positions unchanged; exactly 48 gate-post and 30 survey-pin positions relocated. Pure checks reject invalid coordinates/radii/start/overlap, malformed/truncated/oversize/unsupported or non-finite persisted layouts, preserve prior valid state, exact float round-trip, wrong-order finish and built-in record isolation.
- Windows UI compilation/manual use and real CUDA solver workshop/live steering are not verified; DevRig shared evaluator/GPU was occupied, no owner focus taken. Scope/source only; no binary, raw logs, merge or release. Next: actual ordinary GUI authored route save/open, native post census and complete two-profile runs against live grain response, then bounded authored terrain/material region/depth controls. This is route editing, not full terrain authoring or persistent native snapshot.

### 2026-12-31 13:27 UTC — Stage E finite editable terrain
Baseline `37c0aa52119dd5b9f90e53b686a659d2f630d56c`.
Changed mudlark.h / mudlark_workshop.h / mudlark_play.cpp, CPU rule and opt-in CUDA witness sources, build guide and roadmap. Three circle patches replace loose native start columns, not a terrain shader or invisible collision map. Material Off/Packed/Clay, 25–105 cm radius, one–five layers; prior route format loads unchanged. Unaffected columns keep original PRNG sequence, pinned stock preserved; invalid bounds/start/overlap/depth are transactional. Fresh reset and course switch preserve authored recipe, not live solver state. Workshop cannot write built-in records.
CPU g++ 20 optimized host rules PASS: standard road/cut 429/552 ticks, previous edited route 528/637; actual generated wet/packed scenario stock 28,636/26,476, 5,116 identical pins, exact fresh reset geometry and phase. Direct production footprint samplers on actual generated start records measured clay fraction 1/0 and bed 0.236/0.052 m. Matched 40-tick kinematic drive with these measured samples yielded Ball 1.430/2.333 m/s and Crawler 0.973/2.050 m/s (wet/packed). These are CPU start-scene/handling contracts, **not** CUDA settling or deformation claims. Legacy v1 file, corrupt input, invalid placement, same seed and unchanged pins checked. Separate `mudlark-workshop-native` opt-in target source passes host syntax only; actual CUDA and Windows UI not run, GPU lease/foreground untouched. Native witness will drive both vehicles into an authored clay patch, check real sampled contact and finite stock plus exact reset. Follow up on DevRig when available before claiming Stage E complete.


### 2026-12-31 14:27 UTC — Stage E graded finite loose banks

- Exact base `dcd6c557b9e453a68299d92d2e32fd1c33012d1a`. Workshop F7 cycles Flat / Rise E / Rise S / Rise W / Rise N. The authored circle's integer column depth varies along its selected rise direction from one to the current maximum; F6 material and depth/position controls remain. Actual loose native stock can settle or be displaced; no decorative slope or pinned collision substitute. Arrow indicates high edge. Version 3 saves the orientation explicitly; v2 restores original flat columns, v1 restores disabled patches. Invalid enum and malformed files are transactional. Existing six courses and profiles retained.
- Cloud GCC C++20 optimized host tests exit 0, with actual authored start records and ordinary production footprint sampler. East/South/West/North total stock 26,832/26,821/26,820/26,831 due to integer lattice placement. All four facing-rise arms measure .046/.000 m front/rear lip, each reversed heading .000/.046 m; flat control has no directional difference. East versus West measured feedback held across identical 40-tick host input gives 1.280 versus 1.430 m/s; that is a matched controller response, not a live drive trajectory or force/torque claim. East exact fresh scene positions and phases, all 5,116 original pins unchanged, v3 roundtrip and v2/v1 reads passed. Prior exact 429/552-tick legacy and 528/637-tick workshop CPU rules remain passed. The opt-in existing native assay source passes host syntax.
- No Windows GDI or CUDA execution this wake. A shaped loose bank can evolve or flatten before contact; next native proof must test actual survival, approach and reset, not extrapolate from start geometry or rerun unrelated historical scenes. Existing prior GPU witness remains pending. No merge/release.

### 2026-12-31 15:27 UTC - Stage E native directional clay bank and editor witness

- Exact base `fefc7ec2d583e2e383a9835f2eacb1ca13fc2f97`, tree `fac89514ec599fd25b16bb4609ffc7bf58c4098c`. No gameplay or scene changes; focused opt-in diagnostic in the ordinary native Windows standalone. DevRig MSVC 19.44/SM75, GTX 1650 SUPER, cached native CUDA solver objects from 7ba4615 with unchanged engine source, isolated folder and GPU lease. CPU rules exit 0, including all four start orientations, v1/v2/v3 persistence, original 429/552-tick and edited 528/637-tick contracts.
- Actual Window editor methods enter/edit, reject an out-of-bounds radius, save the east-rise clay bank, edit west, reopen east and compare every authored native particle to its pre-save start. GDI overhead capture shows the high-edge arrow, five layers and reopened status. This calls the ordinary editor methods offscreen; keyboard/mouse interactive testing remains unclaimed. Diagnostic refuses to overwrite an existing workshop layout (exit 4, exact save hash unchanged). Run only in a new writable folder.
- Matched idle and forward arms use the same authored recipe and ordinary production live terrain feedback, 65 stationary settle ticks then 150 more ticks. Both encounter the graded clay patch. The high/low height numbers are means of the original east/west half-bank grain cohorts after settle, not the current spatial surface fit. Lip is the maximum actual directional footprint sample during approach.

| Native profile | Total grains | Settled bank grains moved >6 cm | High/low cohort height (m) | End x (m) | Peak clay / bed / front lip | Bank grains moved >6 cm vs idle |
|---|---:|---:|---|---:|---|---:|
| Survey Ball | 27556 | 431 | .07904 / .04943 | -.359 | 100% / .181 m / .115 m | 541 |
| Marsh Crawler | 27676 | 123 | .07524 / .04998 | -.870 | 100% / .160 m / .047 m | 221 |

- Both arms contain 1,608 authored clay-bank grains, retain ID/material and finite census, have zero stationary pins moved, zero native bad particles and exact full fresh reset. First exploratory run classified 120 legitimately moving crawler-tread grips as stationary pins and failed; corrected witness classification, not handling/scene, and two subsequent native runs passed. Comparison to independently settled idle stock is a qualitative drive disturbance witness, not deterministic GPU repeatability or a traction advantage over flat/descending profiles; magnitudes varied across repeats. No full-course replay or rendered FPS. Offscreen GDI captures include authored scene and both actual disturbed approaches.
- Final evaluator SHA256 `0F070100B071845ECCFDB83027016CE4A90E7B35556055D8905BC770EC0BC53E`; final receipt SHA256 `505EDE4A45421450A1C594EA6D828559A4D1DDCCE10965D35F1BD72551661FF1`. Source only, GPU lease released; no foreground capture, manual play, merge or release. Next: qualify actual interactive Win32 editing when foreground is available, or a distinct consequential saved scenario/progression workflow rather than more geometry-only banks.

### 2026-12-31 16:27 UTC - bounded Workshop recovery

- Base `df6a0b3cd566f6d4163414dc36377a758e707460`, tree `6477198fea594020bee715da768fd6e821e11fba`. Previous two-profile bank proof remains unchanged. New scope is recipe authoring ergonomics, not another bank assay or physics change: Z/X, 32-step bounded snapshots, baseline dirty cue, undoable F9 open, redo preserved by no-op/invalid edits but discarded by new edit. No live terrain or scoring history. Edits still rebuild actual native finite stock.
- DevRig MSVC 19.44 / SM75; unchanged cached CUDA solver objects, isolated offscreen run under shared GPU lease. CPU rules exit 0, including bounded history, exact saved comparison, invalid/no-op/branch behavior and prior baseline tests. Native history witness exit 0 with 26,683 baseline stock, 27,556 edited clay and relocated objective stock, 27,676 crawler stock. ID, material and position comparison passed baseline/edited/relocated undo/redo and undo-open; invalid edit retained redo and exact stock, new branch cleared redo, vehicle profile preserved, running undo refused. GDI capture written. No foreground/manual input or actual complete traversal claimed.
- Evaluator SHA256 `D024FB93250C3F26196F107413A95379F80899CD09E7C881EF48B9856344316A`, receipt SHA256 `24709E98667931C79A6890DD187830A8E09F6B3EF0EC749B493C77D739E2D42B`. Source-only; no release or merge. Next: an entire edited course with live grains and a consequential contrasting outcome, not more history mechanics.


### 2026-12-31 17:27 UTC - Stage E Bank Survey playable example and full native traversal

- Exact base 0966338bd7080bb5415bbef6d1cf63ca6cc36b00. Verified unchanged local parent source blob hashes against the live draft, copied only to a fresh DevRig workspace, MSVC 19.44 / SM75 with the previously verified cached native CUDA engine objects; no engine code changes. The optional Bank Survey sample is selectable with key 9 while paused in the Workshop (P), not an additional ranked course: relocated survey onto a graded finite native clay bank and relocated CUT, ordinary whole-recipe undo/redo, explicit F5 save only. Refused duplicate sample and running sample selection. F9 reopened the authored recipe after a different marker edit, exact stock/ID/material/position comparison passed. All original playable routes and the default editor are unchanged.
- Windows CPU rules pass: unchanged original 429/552-tick road/cut and prior edited 528/637-tick contracts; Bank Survey source-generated static stock and actual production footprint sampling, 476 ticks, 4 gates and survey, 75 bank ticks, clay 1.00. This is a controller/start-stock check, not moving-particle simulation. New sample validity, stock difference, history no-op/undo/redo and unscored completion checks pass.
- Actual DevRig CUDA native offscreen sample drive exit 0. Ordinary binary W/A/D/Space decisions based on the current authored objectives and pose (not teleportation or human foreground play), moved the actual solver stock. All four actual gates at 42/206/258/420 ticks; relocated survey first recorded tick 83 after BENCH/before CUT, 68 bank-incidence ticks, peak sampled wet fraction 1 and front lip .186206 m, 27,556 finite grains, peak awake 22,440. Compared against same 420-tick stationary arm from exact authored reset, 656 of 1,608 authored clay-bank grains moved >6 cm. Stationary 0 gates/no survey, finite identity/material and count preserved, zero stationary pins moved/bad particles, unscored and exact fresh reset. One actual pass; live solver magnitudes can vary. Three 1280x820 GDI captures inspected (start with selected survey/ramp arrow, real bank encounter with SURVEY FOUND, complete 4/4 at 7.0 s). No graphics backend or human-input qualification claim.
- Candidate evaluator SHA256 40AD88D75C9FB7E843BD729C6145860322AE88F29527418C721FF53070FE2463; native text receipt SHA256 21BE3A7D03B2D1C5CDA03407E28FFD6990581E7770835307C08DA87102A6F177; saved scenario SHA256 3C90F329B028B6129065D5C69E67357F1DBB13B11DC972A73C2355141C72104A. Shared GPU lease released; source-only, no binary release or merge. Next: test ordinary manual Win32 authoring/accessibility when a desktop is available, or new genuinely distinct hybrid terrain/vehicle gameplay rather than repeat this same course.


### 2026-12-31 18:27 UTC — Technical survey goal and fair stock-history bests

- Baseline `e561a939c992efb7610ddef55eb532dc0662a7c4`, tree `293de1fdac23b8022bb1203622fb098996fee535`. Stage D/E: optional M toggles the actual mandatory Survey objective while paused before first tick, otherwise no change. Race retains the previous optional marker. The last gate stays incomplete if the technical marker is missed: normal steering can turn back, visit the marker and finish. The selectable objective is retained across built-in reset/profile/course changes, Workshop remains unscored optional. Header shows Race/Survey and Fresh/Retained; red locked finish and return instruction are source-ready. No handling, geometry, terrain, or original editor mutation.
- Prior CourseRecords used only course/profile, so a distorted native L/T run could replace a fresh best. Session-only records now separate goal and stock history; Run staging tags a repeated or retried ball attempt as retained (both counters reset by R/rebuild). Retained times remain casual comparisons since their actual stock histories can differ. Existing source record criteria remain, plus mandatory marker for Survey. No scores created by selecting a goal, resetting, pausing or recorded partial/boundary/workshop attempts.
- Cloud GCC C++20 optimized host rules exit 0. Identical normal controller action trace drove Race and technical Survey with bit-identical x/z/speed on all 429 ticks. The ordinary Race completed at 429 ticks, no survey; technical run stayed Running at 3/4, unvisited marker, despite being within the actual finish gate. Mid-attempt goal change refused. Continuing ordinary controls, actual returned marker and finished at 484 ticks. Direct survey line still finishes at 552 ticks; workshop 528/637 and original all rules unchanged. Fresh Race 429 / fresh Survey 484 independent; simulated faster retained record 419 does not affect Fresh; missing marker even with forged completed end rejected; retained Survey slot initially empty and Workshop mode toggle refused.
- Scope host controller and record rules only; the actual Win32 M entry and render code are not compiled or manually exercised here, no CUDA run or movement of solver grains asserted. No DevRig access or transfer retry, no foreground, binaries, merge or release. Next: target actual ordinary keyboard test of M, finish refusal, marker recovery and R/L/T score category through source-matched native evaluator once approved writable DevRig environment is available.


### 2026-12-31 19:27 UTC — supported high-range rear-tread corner option

- Exact draft #1 parent 6dc16ee5005beffbada41dd27a120afcb3c70af5. Scoped source: mudlark.h, mudlark_roster.h, mudlark_play.cpp, host rules and existing README/build/roadmap/journal. Exact source blobs copied into isolated sparse cloud workspace after cloud temp reset; imported common solver headers byte-verified. No production solver or terrain edits, no identity/stock/save/legacy scoring changes. H is Ridge Buggy high-range only: supported rear tread holds angular phase while front keeps rolling via real native tire grip poses. Bounded kinematic turn response trades speed, cannot accelerate or spin at rest. Rear proximity uses actual three 18-particle rings and underside tolerance (floor path retains native floor assumption); occupancy distinguishes airborne stock. Space, reverse, low range, unsupported rear contact and deep wet stock retain original behavior. Release restores rear rolling from its held phase without snapping.
- Cloud GCC C++20 existing exact CI-style host suite (optimized -Wall -Wextra) exit 0. Same original authored road grain sample (79 samples, full support, both rear proximity witnesses), same prior acceleration and 12 normal steering/drive steps with/without H: ordinary yaw .263 rad and 3.200 m/s, H yaw .370 rad and 1.720 m/s; actual rear grip orientation differs at same chassis pose, front orientation unchanged, held rear phase and front rolling proven. Empty/airborne/nonselected profile, stationary/ordinary brake/low/reverse and release controls pass. Actual generated native starting stock and production sampler used, not actual solver time-evolution or measured grip force. Existing ordinary 429/552-tick route, 528/637 edited route, slope and native start-stock tests, Race/Survey and retained-history contracts all pass. No Windows/CUDA compiler, offscreen renders, interactive play, actual grain-displacement or performance claim. Next: matched ordinary high-range Ridge Buggy corner native witness and supported/airborne/release contrast, not another objective badge or stock census.


### 2026-12-31 20:27 UTC — exact native rear-tread brake corner qualification

- Exact draft #1 head `7cbafec0f7bada83cd020243f7910d070234e20d`, public archive SHA-256 `c4652aba1fd100d5acdc7ca459a7f53b7678760a9a39d8a0eafcfae316f926ef`. Only new source is a bounded offscreen diagnostic `--rear-brake-witness`; production controller, scene, roster, conditions and UI unchanged. DevRig Windows MSVC 19.44 source build reused retained CUDA object `add45037f828be8a69b591a77a6a0a03afa282effe1d5fc4eb75ad3ec78dfe2b` after byte-matching common solver source/headers to prior qualified build. Current native evaluator SHA-256 `d879f703b38fa6af3a9e8d6da813ec684cff542a3478cede6ffa6d85bfff5a86`, CPU executable `542ed91b880d570be6c072d5e76679fdfbb22dd7b52f6d556c3e741783cf8fe2`. Full ordinary CPU suite exit 0, including original road and technical held controls. Shared GPU lease; no foreground interaction.
- Native four-arm same authored Overburden dry start, Ridge Buggy ordinary Input W for 40 ticks (3.2 m/s all), W/D for 12 ticks with and without H high/low range. All four arms real 12/12 supported rear-sampler ticks. High normal: 0.298085 rad, 3.75 m/s, front/rear phase delta 2.51756 rad. High H: 0.422558 rad (+41.8%), 2.60 m/s, front delta 2.99479, rear exactly zero, active 12/12; actual sorted tread-grain ring/phase readback errors <=3.58e-7 rad and <=1.94e-7 m across all arms. Paired low-range normal/H identical measured yaw 0.257538 rad, speed 2.1248 m/s, front/rear phase delta 2.72667, active zero in both. Subsequent four release ticks resumed rear rolling; reset restored all original indexed particle positions and phases, no bad particles or moved pins in any arm. Native stock moved >3 cm: high normal 59, high H 180, low normal 60 and low H 62; one bounded matched observation only, not deterministic material response or a force measurement. Raw witness SHA-256 `b9df3f80623502ff5ef044dba01a06a9dfb30c262128cf5e597e7e21de0e09b2`; actual native exit 0 qualified=1. Four real GDI renders reviewed show distinct tighter yaw, road disturbance and REAR BRAKE HUD only on active high-range arm. No manual foreground keyboard, airborne/deep wet live arm, actual torque, Vulkan/AMD or frame-rate qualification. Airborne, unsupported, stationary, ordinary brake/reverse, other roster and deep wet negative controls remain CPU-qualified. No binaries/raw captures/private paths committed; next genuinely distinct handling/recovery stage rather than repeating this corner or earlier Bank Survey route.

### 2026-12-31 21:27 UTC — Stage E editable native start pose

- Exact draft #1 parent `62d5c984181b3b4da7432b1484300c122824bd17`,
  tree `29cde7a77d1ec23d714538ab0fc65a4c035050cf`. New START selection
  (J/K) places a clear initial position by ordinary paused overhead
  click; +/- rotate through eight authored headings. The arrow and
  heading note identify the authored start. No edit while running.
  Recipe v4 stores x/z/facing, v1–v3 remain readable at the original
  spawn, undo/redo/save/open retains the complete recipe. Existing
  original-spawn validation and finite stock are unchanged. Alternate
  starts use a conservative padded envelope covering all current rigs,
  the existing native Overburden dry/rubble lattice classification,
  bounds, active terrain patch and objective exclusions. This is
  initial placement validation, not a live collision solver or permission
  to start inside wet stock.
- Fresh world scene generation now rotates/translates both the actual
  held tire/pad grain coordinates and corresponding grip poses with the
  authored heading. Runtime stage uses the same start and both ball
  sweep endpoints are placed together. R restores the authored start.
  No change to drive models, scores, old vehicle data, course geometry,
  native solver or persistent wheeled retry restriction. This does not
  prove safe relocation of held grips on retained disturbed stock.
- Cloud GCC C++20 optimized host rules exit 0; Windows MSVC 19.44
  matched host rules independently exit 0. Exactly 26,683 authored
  ground grains retain positions/material phase/pins when start changes;
  216 Ridge Buggy and 120 Marsh Crawler held grains retain identities and
  match the rigid start transform within 2e-6 m, matching runtime grip
  poses. v4 save/reopen, v3 original pose, invalid boundary/wet/goal/facing
  and active-patch overlap refusal, history dirty/undo/redo all passed.
  On same dry starting native scene records at (-3.55,.85), opposite
  authored headings and identical 40 ordinary forward control ticks:
  Ball z=1.647/.053, Buggy 1.943/-.243, Crawler 1.671/.019, x=-3.55
  for each, zero gates. These are host kinematic traces using generated
  native start records and production sampler, **not CUDA movement**.
  Prior 429/552, edited 528/637, Bank Survey 476 CPU and all other host
  contracts pass. No extra unrelated route runs.
- DevRig Windows source-matched standalone compiled/linked with
  retained CUDA engine object `add45037f828be8a69b591a77a6a0a03afa282effe1d5fc4eb75ad3ec78dfe2b`
  after byte-matching unchanged common solver source and headers.
  Actual exe SHA256
  `f7ccbb021b9d29c5516536c5903dbe01bb2a63ff2dc782b124a2e82992332e9f`;
  host executable `6d656305e63cb9423778f32eb37521ebac46e76cc40b3e0356ad21f852306bf4`;
  compiler/host receipt `3e0c252fc26dfc0ea5ff1b72b15eb002392d73178c96fcc4ad105a84f8157ca0`.
  The scoped `--workshop-start-witness` is compiled, but not launched:
  previous project qualification receipts establish shared GPU lease
  usage without a surviving exact named lease helper in this turn.
  Do not guess a different lock or enter the owner's foreground.
  The witness exercises actual editor methods, save/reopen/history,
  six matched profile/facing ordinary 32-tick drives, held native grain
  and pin identities, bad-particle checks, exact reset and private GDI
  captures. Run it under the established shared lease in an empty
  disposable working folder, then inspect actual results; no native/GDI,
  manual keyboard/mouse, performance or alternate backend claim now.
  Source-only, no merge/release.

### 2026-12-31 23:27 UTC — authored Field Inspection and saved objective rules

- Exact base `5204c220347bf37149625b4f1e63cbf52f787b64`. Stage E advances from editable geometry/start pose to editable objective semantics: Workshop M cycles optional Survey (Race), required before FINISH, or FIELD before CUT and after BENCH. A visit before BENCH deliberately does not qualify. The real moving marker and ordered gate tests share the existing Trial controller, and the next gate alone is locked until the prerequisite is met. Early marker is grey; eligible marker blue; current locked gate red with explicit return cue. Normal controls and stock are unchanged, no built-in score or selected built-in mode changes. The policy edit uses the existing recipe history, dirty baseline, fresh rebuild and F5/F9 paths (v5 final rule integer). v1–v4 decode to optional, including exact v4 poses. Invalid policy/file refuses without modifying prior recipe; objective policy is never applied by M during active drive.
- GCC C++20 -O2 -Wall -Wextra host rules compiled and passed on CloudPC. Actual `workshopScene` finite stock and production static footprint sampling, no CPU stand-in solver. All phase and native particle position vectors exact across three policy variants (no changed terrain). FIELD control visited the marker early via normal steering and reached CUT at tick 381; optional/BeforeFinish accepted CUT, FIELD stayed at 1/4, marker uncounted. Returning under normal controls made the successful survey at tick 758, and rejoining CUT/TURN/FINISH completed all four gates at tick 1440. Separate BeforeFinish road arm completed ordinary race at tick 439 without survey while required arm locked FINISH 3/4; actual return to marker and FINISH completed at tick 974. Matched position/velocity for policy-only arms; no pose injection, no geometry cheat. Authored attempts do not set built-in records. Exact v5 roundtrip, v4 optional compatibility, invalid enum/file and policy history undo/redo controls passed. Existing original 429/552-tick, edited 528/637-tick and Bank Survey 476-tick host contracts passed unchanged.
- Windows editor/HUD methods updated in source, not Windows-compiled here; no GPU execution, live grain displacement, offscreen render or manual gameplay claim. Next: independently qualify the real native editor M/save/reopen, the FIELD lock and normal recovery through actual CUDA stock, or expand genuinely distinct authored trial semantics. Existing native edited-start qualification still pending. No Main/DevRig foreground or new solver build.


### 2027-01-01 00:27 UTC - Native FIELD and dry start qualification

- Exact draft #1 base `54f99e18f471426f4d756c4a57b42c713c92327d`. New opt-in `--workshop-field-witness` only, with no production gameplay, UI, solver, geometry, scoring or save-format changes. Isolated DevRig MSVC Windows x64 build reused the qualified CUDA solver object; all 81 common (non-MUDLARK) src files byte-match the earlier compiled solver source. CPU native rules exit 0, including previous FIELD/FINISH authored policy, legacy and modified start controls. Executable SHA256 `bf55c0ccaa75845f5bf9a9a3d792ad5db8c482171c2765e15d8b0104bddac9ca`, CPU executable `aeafb59030215f82f58453a6d79fc016d435c9bfb3bd1ad513e34bc4935ffa4e`. Shared GPU lease acquired/released for each offscreen run, no foreground.
- Actual native FIELD and OPTIONAL arms both moved the survey marker to (-3.15,0.10), visited it early at tick 81 and approached CUT at tick 352, same x/z 2.13335/-0.998997. The same initial recipe had 26,683 particles, peak solver-reported awake 21,567 to CUT, zero bad; FIELD correctly stayed 1/4 with marker uncounted and the gate locked, OPTIONAL accepted 2/4 with marker counted. FIELD then backtracked with ordinary binary W/A/S/D/brake inputs and live sampled terrain: inspection tick 757, split ticks 210/1223/1278/1443 and actual 4/4 completion in 24.05 s, unscored. 9,860 loose grains moved >6cm from initial positions (includes natural settling, not exclusively drive-caused), zero moved pins, unchanged ID/material census, finite positions, exact fresh reset. Native editor M method, active edit refusal, file save, undo/reopen and exact authored native stock all passed. 23 labelled assertions exit 0, receipt SHA256 `e9a5fb576d7e0cc82ae8d9dbea69ecf5a61e4017d7991e842cbbb4229092047d`. Actual GDI inspected: red CUT LOCKED and return cue at 1/4, matched optional control green CUT and 2/4, final all green 4/4 and Survey FOUND. BeforeFinish remains CPU-validated; actual native witness covers FIELD and optional, not the separate full FINISH refusal.
- Previously staged `--workshop-start-witness` now independently passes actual native offscreen. Saved authored dry start (-3.55,.85), invalid wet/bounds refusal, rotate/reopen/undo and exact native stock; all three vehicles at headings 2 and 6 drove signed Z for 32 ordinary W ticks, Survey Ball +/-.513333 m (26,683 grains), Ridge Buggy +/-.704 m (26,899; 216 held), Marsh Crawler +/-.557333 m (26,803; 120 held). Zero initial pose error, X drift, pins moved or bad particles, exact reset all six; no checkpoint awarded. Receipt SHA256 `34dcb265b0bce36273c5706c16a881ef4995a0799e349e8ce239d029dadf635b`. This is start/profile validation, not full course from a moved start.
- Offscreen scripted production input/editor methods and actual CUDA stock only; no manual foreground Win32 keyboard/mouse, force/torque, matched idle causality or FPS claim. Private logs/captures retained; source-only, no binaries/release/merge. Next meaningful new gameplay or distinct authored terrain/route feature rather than rerunning this FIELD or dry-start witness.

### 2027-01-01 01:27 UTC - Stage E: native four-slot authoring workflow

- Exact prior draft #1 head `3194fde48d94dfba9aa5c7c5d4fd57a84f789a07`. Former workshop saved only one route: testing multiple initial terrain/inspection recipes required manually managing that filename. Implemented F3/F4 cyclic previous/next target, independent files (legacy slot 1 preserved), visibly separate selected-slot status and explicit F5/F9 save/open. No geometry, driving physics, route policy, rank, or save-format changes. Target switch does not mutate active recipe, actual native stock, or undo/redo; opening an available different recipe creates an ordinary recipe history transition. Missing/invalid input refuses without replacing its bytes. Slot status is refreshed on selection, enter, save/open; no file polling during render.
- MSVC x64 native front end compiled/relinked against retained source-matched CUDA solver, scene and fatal objects (actual prior and latest sim/scene/fatal SHA confirmed equal; retained headers and drive controller hashes match remote). Exact final exe SHA256 `d6201a06b81c1378d7baaf1a5efbbaa9e611b11975e9db414fa8c236ed18d4c4`; native shared GPU lease, no foreground. New opt-in `--workshop-slots-witness` final **23/23** assertions exit 0: baseline 26,683 vs clay 27,556 grains, distinct slot1/2 bytes and exact restored ID/material/positions, missing/malformed refusal (invalid file bytes remain unchanged), moves preserve stock/history, wrap both ways, undo and redo across explicit opens, running switch/save/open refusal. Legacy `--workshop-history-witness` also exit 0, original 26683, clay/moved 27556, crawler 27676; exact stock undo/redo/open, invalid/running refusal, profile preserved. Actual two native GDI captures at 1280x820 and 904x580 show readable compact controls and SLOT 2 SAVED; no physical human interaction, full route, FPS, or new solver qualification claim. Existing earlier route and vehicle gameplay remains untouched.
- Next: actual ordinary editor play or distinct player-facing course/progression improvement; do not repeat binary slot coverage absent a change. Slot library is deliberately local and bounded (four editable initial recipes, no save of live altered terrain or session best).

### 2027-01-01 02:27 UTC - Stage E: direct map selection and validated pointer placement

- Exact prior draft #1 head `7f33b21a5a6e8d02850eb76da8d0aa2f64951f43`. Paused overhead workshop now right-clicks to select the closest visible ring centre among gates, survey, active/selected patch and start. Empty click leaves selection, disabled hidden patches remain absent; exact ties favor current selection. Existing J/K and keyboard edit controls retained. A green dashed FIT / CLICK ghost or red REFUSED ghost uses the exact same pure validated recipe proposal as actual left-click, and unchanged has its own label. No mouse movement mutates recipe, saved data, scoring, or solver; a changed accepted click rebuilds the real native stock once and is one recipe history action. No-op and refusal preserve redo. Preview clears on key action, leave, resize and focus loss and only operates in paused overhead workshop; no live-trial pointer edits. No save format, track geometry or gameplay dynamics changes.
- DevRig MSVC 2022 x64 reused the previously source-matched retained CUDA solver, scene and fatal objects. Before editing raw Git blob SHA-1 verified for all touched existing files. Full CPU MSVC rules exit 0, eight added pure pointer checks; prior original 429/552-tick and FIELD 1440-tick proofs unchanged. Native executable SHA256 `5e87a2568535aab30a5e2d72df485f6bba7a5699982f70b291dc17ac53871967`; CPU `85ca78562c38af093e12488da1480ba7d7af8aac70acab048e0db39dfdf0dd6b`. Initial actual CUDA witness passed selection, both preview captures and accepted click, then an invalid assertion expected Survey Ball start relocation to change held particle positions (Survey Ball uses an analytic collider, not held grains). Corrected the witness, no production behavior changed, to actual Marsh Crawler tire-material positions.
- New opt-in hidden native CUDA/GDI --workshop-pointer-witness **21/21** exit 0, shared GPU lease acquired/released. Actual base/moved 26,803 grain census unchanged, precisely 120 held native tread pads moved; every other grain ID, material and position exact. Preview-only and refused placements retain exact stock and history, valid click moves the actual native start, one undo and redo reproduce exact state, unchanged preserves redo, active patch right-pick and hidden OFF rejection, live edit refusal. Receipt SHA256 `f457e934d812ec6a730409df40834ff08fbbe99aef962016cb5eed0489183086`. Actual offscreen GDI fit 1280x820 and refusal 904x580 inspected/readable. Scripted production editor methods, not physical human mouse input; no foreground, FPS, new solver build, manual gameplay or new backend claim.
- Next distinct playable terrain/course or authoring progression, not repeated pointer/slot proofs. Source-only, no merge/release; root sole publisher.

### 2027-01-01 03:27 UTC - Stage E: durable built-in personal bests

- Exact base `45c6dc552587b8da979fbb5c7049836f9f5e356b`. Actual game now atomically writes local personal bests (one instance per launch directory) rather than losing them on exit. Schema 1 preserves independent built-in course, vehicle, Race/Survey and fresh/retained categories. Workshop remains unranked. Invalid/missing/unsupported file handling does not mutate prior records; invalid files are preserved and failure is visible. Fresh/retained, all roster controls, geometry and physics remain unchanged. Single-instance local storage is deliberately not a multiplayer leaderboard.
- MSVC native CPU codec rules pass (roundtrip, goal/profile isolation, true improvement, equal/unranked refusal, malformed/version/trailing/out-of-range and impossible wheel-retained cases). Final Windows native app linked against previously qualified retained solver/scene/fatal objects; no solver rebuild. Executable SHA256 `00907cc7831e2eb2772110df4299e03ab6aa583c46151c884323daf88ed481d5`, CPU `f67ae69909385ed324308a82509f3e1f1bb24f2215eedf1cf585a075b53f2a21`.
- DevRig hidden actual CUDA/SM75 witness under shared named GPU lease: **14/14 PASS** exit 0. Overburden Survey Ball completed all four gates in 516 ticks, 26,683 native stock grains, peak awake 21,567 and zero bad particles. Partial attempt had no file; actual finish saved; reset retained, production startup loader restored exact best after clearing memory, isolated goal/profile/retained keys; equal result and workshop unranked; malformed bytes untouched; native GDI LOCAL BEST and RECORD NOT SAVED / SESSION ONLY captures inspected. Receipt SHA256 `38666f6482939fc8f33869ed862ae40d6db1afbe8ea74a753de86cda87fdae5b`. Earlier run also completed 521 ticks; not a deterministic timing or performance claim. Actual offscreen production input only, no foreground/manual keyboard or mouse; other course outcomes remain existing coverage. No public binary or merge.
- Next distinct progression or vehicle/terrain interaction, not simply rerunning this record witness.


### 2027-01-01 04:27 UTC - Stage E: Silt Switchback full seventh course

- Exact starting head `c72b5f5898d54befdc15c23422451b8612663f9e`. Added an independent built-in course (7) with twin finite-stock alternating banks, real ordered checkpoint positions/physical landmarks, survey support and existing roster. Existing six course constructors, original packed stock, pinned scenery and vehicle control code remain unchanged. No new solver, scripted clock, or pseudo-physical obstacle. Added backward-compatible schema 2 writer and v1 migration preserving all six former record slots; course ordinal append-only.
- Native Windows MSVC C++20 CPU record codec tests PASS including legacy migration and seventh course isolation; existing comprehensive host game rules also PASS. Final executable SHA256 `5d68f30236d32cb0ccc6d07bb08e174c47bdc74fd986255030ccb663d490f405`; record rules `e927feb940be4a3c9263942b5b03bdb989662fe0134627aff54af87cb944708b`. Retained CUDA SM75 scene/sim/fatal objects unchanged.
- Actual hidden DevRig native CUDA witness **14/14 PASS**, exit 0: shortcut physically reached SOUTH BANK at tick 217 but remained at gate zero, then backtracked to ENTRY at 509, SOUTH BANK at 830, NORTH CUT at 1108 and WEIGHBRIDGE at 1224. Native stock 29,979 (3,296 added), 24,863 peak awake, 3,293 bank grains moved >8 cm; zero bad or moving pins; actual best isolated from Overburden. Matched stationary 1,224 tick run stayed at gate zero, and 739 new bank grains differed horizontally >10 cm versus driven run. This is evidence of a different driven outcome, not a deterministic guarantee; observed earlier complete runs were 1,234 and 1,225 ticks. Reset/reselection restored original stock census. Final receipt SHA256 `4bbd39390c8cd1a8dbfa1875971f809c2251698b44f1be5765a25eb8adf9250d`. Native start, out-of-order and finish GDI captures; pre-label-polish finish inspected, then corrected compass naming and requalified final exact build. Survey Ball actual Race qualification only; Ridge Buggy/Marsh Crawler and Survey/retained modes use existing controls and independent record keys but new full-course traversals not tested. No manual foreground interaction. No binary distribution or merge.

### 2027-01-01 09:27 UTC - Native elliptical footprint input and physical stock qualification

- Exact draft #1 starting head `2622829080f2fe7aaab075d8463afe0285e2fd35`. Added only an opt-in --workshop-ellipse-witness, with no production gameplay/authoring/solver/format behavior changes. Native MSVC x64 app linked against retained SM75 CUDA solver/scene/fatal objects from earlier verified DevRig builds; normalized non-MUDLARK common sources match the retained source files. CPU fixture matrix not repeated.
- Actual hidden Win32 window (never shown) dispatches ordinary P/K/F8/F5/F9/Z/X/Enter/R messages to the production editor handler, not a separate imitation. The fixture is set up through the existing editor method. Under the shared GPU lease, 21/21 assertions passed: Round/EW/NS native stocks 27,655/27,315/27,119; exact 5,116 structural pin positions; F8 changes, wrap, undo/redo, F5 save, F9 exact reopen, live F8 refusal, and exact final reset. Four native offscreen GDI captures retained.
- Actual ordinary binary drive on the NS recipe reached (-1.37101,-1.1187), within its authored ellipse centered (-1.42,-1.13), after 240 ticks, traveling 2.67951 m from the initial position. Peak solver-reported awake 22,003; 3,914 loose grains moved >6 cm from initial positions (includes settling; not a matched-idle causal comparison), zero bad particles, zero moved pins, unchanged finite ID/material census. No full route, manual foreground keyboard/mouse, FPS or new solver build claim. Executable SHA256 a8b3aa3d9d0dfa0e3bcbfc08e7990727388330dc2260afbb752989e1a892b106; witness receipt SHA256 4001807f677e546d86727dcaf27bbb66211aabf3b9ae016b7df52ae78f01b21d. Source-only, no binary/release/merge; root sole publisher.

### 2027-01-01 10:27 UTC - Stage B: fixed-basalt Workshop winch prototype

- Exact draft #1 source `76e2066da0396181bab009747c6bbff91add26ad`. New **E-held** recovery for stationary unscored Survey Ball workshop tests. Only exact native-scene stationary pinned basalt IDs with matching sampled material and position can attach, not loose grain, moving grip, stakes or markers. Heading cone, maximum 1.80 m range, useful distance preference, stable ID tie, one acquisition per hold, bounded 0.65 m/s planar sweep, stop at 0.66 m, measured support and frontal lip refusal; release/brake/drive/steer/lost anchor and stage/focus/pause reset. Existing sweep endpoints and terrain support remain authoritative; never teleport, lift, award a gate from pull or affect ranked courses. HUD draws actual selected anchor and bounded recovery speed. This is kinematic recovery, not physical rope force/cable obstruction.
- Linux GCC C++20 focused `--recovery` and full existing host suite both exit 0, using actual production 26,683-grain authored scene, valid north-facing start (-3.80,-0.60), anchor ID 26, distance 1.4601 -> 0.6600 m in 74 moving ticks; 220-tick matched idle 0.0000 m. Exact sweep per tick checked; reverse snapshot order preserves selection; moved/invalid/loss/loose/held/incorrect material negatives, no usable sample/high lip/airborne refusal, rank and wrong-profile refusal, brake release and no silent reattach. Existing 429/552-tick host outcomes and other full suite receipts unchanged.
- Prepared opt-in hidden Win32/CUDA `--workshop-winch-witness`: 220 ticks active and 220 idle, actual pin/ID and stock difference/reset criteria, native GDI captures. Not compiled or run on Windows in this source-only host checkpoint; actual live GPU/foreground usability, solver-backed displacement and ability to extract from deep mud remain unqualified. Next qualify this exact witness using source-matched retained SM75 solver and shared lease before claiming native recovery completion. No recipe schema/stock/course/record format change, no release or merge.

### 2027-01-01 11:27 UTC - Exact native Workshop winch qualification

- Qualified the existing opt-in `--workshop-winch-witness` at exact draft `c6ba98d41345d684cbced5f14309f1e531ddba32`, without changing runtime or tests. Fresh MSVC 17.14.40 x64 viewer linked against retained CUDA SM75 scene/sim/fatal objects; all 81 non-MUDLARK source files are byte-identical to the retained solver checkout. Actual GTX 1650 SUPER, driver 616.92, exclusive shared GPU lease; isolated hidden Win32 window (never shown), production E-held input and actual solver snapshots. Viewer SHA256 `23a9a2ebb5693076d5ef32956f19a415e60e4a0e6f7e66bf6f22d44c0433ef63`; retained sim object SHA256 `add45037f828be8a69b591a77a6a0a03afa282effe1d5fc4eb75ad3ec78dfe2b`. No fresh CUDA solver compilation claimed.
- Actual witness exit 0, 235/235 checks (220 per-tick sweep checks plus 15 other assertions), 26,683 authored grains, pinned basalt anchor 26, planar distance 1.46012 m to 0.66000 m in 75 active ticks, peak awake 21,567. No-hold matched 220-tick run stayed stationary. 372 loose grains differed horizontally by >4 cm versus matched idle; exact finite stock identities/materials, zero moved structural pins, zero bad particles, no gate/survey/new-best credit, released E detaches immediately, both resets exact.
- Actual 1280 x 820 GDI active capture visually inspected: fixed anchor marker and line visibly connect to Survey Ball, 0.65 m/s HUD and unscored Workshop label. Capture SHA256 `c04fde943076af6f953f6caaf6edeb701bf5ab8b012260b99f1a5fe19f85936`; released capture SHA256 `2c826e2229cc8347a89ecff34290e929cb164ea272a07d8cf11e15e575fb2e2b`. Full witness receipt SHA256 `ae1e4103743b502c3508e39c03c6b342d1822865122d11ac94f99d7889338f80`. This proves bounded native kinematic pull with real terrain displacement in the authored dry starting fixture, not deep-mud extraction, rope force simulation, real-world hardware, human foreground play, FPS or hosted CI.

### 2027-01-01 12:27 UTC - Stage B: radial Crown/Bowl authoring

- Exact base c6ba98d41345d684cbced5f14309f1e531ddba32. F7 appends two new radial finite loose-stock profiles: Crown (high centre), Bowl (high rim), each one layer at the low point and up to ten at the high point. The normalized radius follows the independent Round or elongated F8 footprint; older ramp/channel code and built-in routes are unchanged. Production HUD adds two nested contour rings and centre HIGH/LOW labels. The existing edit path/history is unchanged; v9 is required only for new shape values and retains the v8 footprint and other rows. Refuses invalid depth, old version relabel and trailing malformed input without changing the recipe.
- Actual GCC C++20 host targeted --radial, --channel, --footprint passed. Crown/Bowl/flat (same patch centre, radius .78m, clay, 9 max vs 1 layer) author 28,205/29,681/26,371 total grains respectively. Exact regeneration; all 5,116 pins and outside stock/phase retained. Production measured-ground sampler at the same static centre reads surface 0.300/0.144/0.052m (bounded sampler, not height force or solver motion). Round and both ellipse axes showed bounded complementary monotonic depth, mixed Snow Bowl+Clay ellipse Crown real v9 exact reopen, invalid v8 relabelling and trailing refusal, exact history. Existing channel and footprint witnesses passed; final focused switches bypass unrelated prelude witnesses. Host receipt SHA256 6f06e728a089da8c182c7e2a0ea76b2b90731656fc6e333c2dc767633d5fb95b. No native CUDA, GDI, human play, settling, or full-course claims for radial profiles. No release/merge; root sole publisher.

### 2027-01-01 13:27 UTC - Stage B: persistent checkpoint PB pace

- Exact draft #1 base eef91baabfebea976ba47d13e414ebc8d0050260. The ranked HUD compares actual cumulative elapsed time at the most recently crossed gate against the previous personal best trace for this exact course, vehicle, objective and fresh/retained context. It snapshots the prior PB at stage selection and startup, so a faster finish cannot erase the comparison. No estimates before a gate, no invented legacy splits, and no ranked comparison in Workshop. Fresh and retained records remain separate; timing/physics/score and route geometry are unchanged.
- Stable local record filename now writes schema 3 (best time plus four cumulative checkpoint ticks). Reads v1/v2 with legacy total intact and unknown zero traces; only a subsequent genuinely faster valid finish populates the splits. Strict increasing complete traces ending at the stored total; malformed/wrong-version data refusal remains transactional.
- Actual DevRig MSVC 17.14.40 x64 native CPU focused record witness PASS (v1/v2/v3, exact trace, frozen prior PB, faster/slower, key/goal isolation and malformed refusal). Existing full host rules/scene matrix passed, including road/cut 429/552 ticks and survey/retained 484/419 ticks. Production changed Win32 viewer translation unit compiled successfully. DevRig shared GPU occupied: no native CUDA execution, visible HUD, human play, FPS or new route traversal claim. Source-only, no release or merge; root sole publisher.

### 2027-01-01 14:27 UTC - Stage B: paired-contact crawler recovery pivot

- Exact draft #1 base af01eec12ac7f7433c28103b1be5661fcf558a03. Distinct optional B-held, no-throttle A/D pivot: both actual tread contact lanes require at least one contacting pad, the weaker contact and wetter lane bound equal opposed speeds, and the existing real eight treadmill grips receive extra opposite rotation. Slower than normal turn, not a torque solve or new propulsion. No support/one-side contact/no feedback refuses both commands, Space overrides, release B returns ordinary steering. Existing B directional scrub/vehicle controls, default behaviour, terrain stock, records and gates unchanged. HUD indicates PIVOT SCRUB on actual active tick.
- Native CPU MSVC 17.14.40 x64 focused --pivot-scrub exit 0 against exact Overburden 26,683-particle authored seed. Initial lane contacts .25/.25; matched frozen actual seed reading drove 60 ticks of bounded opposed pivot with zero planar centre movement and 0.275 rad logged after one ordinary release tick versus 1.384 rad ordinary steering at 60. Actual pose-resampled seed run ran 60 active ticks, 0.521 rad, centred. Independent reverse turn, spin-disabled control (same chassis decision, distinct tread travel), one-side/no-support/no-feedback/Space refusal, no stationary scoring and actual eight native grip pose setup verified. Static source-seed/controller witness, not CUDA settling, moving-grain displacement or deep-mud extraction. New check also in ordinary host suite; no unrelated routes replayed this wake. Production Win32 viewer TU compiled /c exit 0. Test SHA256 cabc6f22347b3122bcc71ff0d990bcfe080712f6fc478a8218404908e0434bc9; viewer object 286f4e14277503887e8a0ed7e16b64ec8294eb7e973b49ab2214860c3eb0fe29. GPU active 38%/2378 MiB; no actual runtime or GUI claim. Source-only, no release, merge or remote write.
