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
