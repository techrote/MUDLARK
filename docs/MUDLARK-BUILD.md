# Build and test

The inherited project is Windows x64 C++20 with a CUDA or Windows HIP backend and Vulkan viewer. The base source build has not been performed for this documentation-only seed. Prefer the inherited [source instructions](SOURCE.txt) and the [Windows guide](WINDOWS.txt) over guessing dependencies.

```powershell
git clone --recurse-submodules https://github.com/techrote/MUDLARK.git
cd MUDLARK
```

The four pinned submodules use absolute public HTTPS URLs. For an existing clone use `git submodule update --init --recursive`. Install Visual Studio 2022 C++ Desktop and Windows SDK, CMake 3.29+, Ninja, Vulkan SDK with `glslc`, an appropriate GPU driver and CUDA Toolkit 13.2 for NVIDIA (per upstream). For AMD, the upstream alternative is HIP SDK/ROCm for Windows 7+ and `scripts\build-amd.bat` with `HIP_PATH`. No AMD proof has been run.

**Do not use the default local SM 89 build as the DevRig benchmark.** DevRig's GTX 1650 Super is Turing (SM 75). From a VS2022 x64 developer command shell with CUDA and Vulkan configured, select a separate architecture-specific build directory:

```powershell
cmake -S . -B build-sm75 -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CUDA_ARCHITECTURES=75
cmake --build build-sm75
ctest --test-dir build-sm75 -N
```

The expected stock entry is `build-sm75\bin\sand-sim.exe`. Verify detected architecture, runtime device and launch before interpreting benchmark timings. Keep low-memory settings and scene particle count recorded. Useful initial witnesses include inherited `sand-check-mud`, `sand-check-rolling` and `sand-check-fracture` where relevant; use the applicable CTest names from `-N`. The stock editor's ball interaction is a baseline sanity check, not a MUDLARK drive test.

For an unattended wake, never take over a live owner window. Use a separate output directory/profile and coordinate genuinely shared GPU capture on DevRig with other jobs without serializing source work. Retain commit, GPU/driver, physics count, rendered count, resolution and before/after evidence when a milestone merits it. Check [source distribution terms](../LICENSING.md) before shipping a binary.

### Overburden Run

Run the same CUDA/Vulkan executable as the stock editor, with `--mudlark 1`.
For the GPU-independent driving/gates check on a C++20 host:

```sh
c++ -std=c++20 -O2 -Isrc tests/mudlark-native/rules.cpp -o rules
./rules
```

The protected GPU witness builds independently of Vulkan. From an x64 Visual
Studio developer shell with CUDA and Ninja on PATH (adjust the architecture
for the GPU and optionally specify CUDAToolkit_ROOT):

```bat
cmake -S tests/mudlark-native -B mudlark-proof -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CUDA_ARCHITECTURES=75
cmake --build mudlark-proof
mudlark-proof\mudlark-native.exe
```

It runs matched no-input and driven simulations, compares native particle IDs
and persistent displacement after the finish, and checks that retry restores
every particle and that pinned landmarks did not move. It does not exercise Vulkan rendering.


### Standalone Windows game (CUDA + GDI)

The same independent CUDA witness CMake project also builds the separate
`mudlark-play.exe` program on Windows. No Vulkan SDK is required for this
front end. It builds against the actual original simulation, not a
simplified substitute; CUDA 12.8.93 with VS2022/MSVC and SM75 was verified.
From the already configured x64 developer shell:

```bat
cmake -S tests/mudlark-native -B mudlark-proof -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CUDA_ARCHITECTURES=75
cmake --build mudlark-proof --target mudlark-play
mudlark-proof\mudlark-play.exe
```

The game opens paused, with its controls displayed. The native grain
snapshot drives both the renderer and the bounded local ground
measurement. The separate `--witness` invocation uses binary keyboard
action state and the same game/render functions without opening a
window. Run from a disposable working directory; on Windows wait
on the GUI-subsystem process. It writes four BMP frames and a receipt
text file. Exit zero requires a genuine ordered finish and survey,
changed native ground vs a stationary run, different handling with
measured terrain disabled under identical commands, failure on a wrong
line, and exact native reset. These are not human-input or Vulkan tests.
### Terrace Cut (standalone second trial)

Press **2** in the Windows player to load Terrace Cut, or **1** to return to
the original Overburden Run. Either selection restores the chosen native
scene and pauses; Enter starts it. The raised dry bench offers a firmer
route over real stepped basalt, while a lower cohesive clay shortcut is slower
but permits the optional bog survey. Return over the north berm. The grade
display is measured from the moving solver snapshot (fore/aft shoulder
samples, not the current carved rut), and heading-relative slope changes
speed. Space brakes, S reverses, C zooms in, Tab surveys from overhead, and R
retries the selected trial. There is no rank service or fixed trajectory.

From the already-built CUDA standalone, in a writable disposable directory,
run the GUI-subsystem executable with --terrace-witness and wait for exit.
Seven actual offscreen BMPs and mudlark-terrace-witness.txt document both
lines, the moved terrain, matched stationary and grade-disabled comparisons,
braking/reverse, edge failure, exact reset, and switching both trials. This
uses the same renderer and keyboard action state without foreground input.
Native proxy remains kinematic, not a wheel/contact-force simulation.

### Frost Runout (third standalone trial)

Press **3** for a faster downhill run with a firm gravel shoulder and a
finite snow drift covering the optional survey. Enter starts, Space brakes
and S reverses; the same controls, camera and reset work in all three
courses. Run `--frost-witness` from a writable disposable directory for
actual native offscreen frames and a receipt. Distinct player-controlled
lines must finish through the same four gates; the snow route must spend
more than 80 ticks in majority-snow contact, the gravel line fewer than
60. The interaction changes actual native Snow grain positions; there
is no authored animation or scripted vehicle path in gameplay. The
vehicle is still a terrain-sampled kinematic proxy.

### Persistent terrain re-lap

After completion, press **L** to stage another lap with the same native solver
stock and its existing displacement/velocity state. The rover is staged back
at the start without stepping or sweeping through the intervening terrain;
the current lap clock, gates and survey reset. Enter starts the new lap.
The prior lap time remains visible. R performs a full fresh reset instead;
1/2/3/4 also load independent fresh courses. L is ignored before completion.
Run `--relap-witness` in a writable directory to test two actual successive
Overburden runs with the normal action state and capture four offscreen frames.

### Directional rut resistance / low range

The standalone player measures local raised stock in the direction of drive
from the actual solver snapshot. In wet clay or loose snow, a broad raised
lip reduces high-range target speed. Press **G** to toggle lower geared crawl:
a cap of 0.95 m/s, stronger acceleration, much less bank-speed penalty.
This means high range is still preferable on firm ground. The HUD shows
active range and Bank percentage (dimensionless computed resistance, not
force or torque). Reverse uses the opposite rim; a fresh reset/staged lap
returns to high range. No native material or collider tuning changed.

Run the exact executable with \`--range-witness\` in an isolated writable
directory. The test starts at the wet cut edge of actual Overburden terrain
on the native solver; identical constant forward inputs compare high, low,
resistance-disabled and dry controls. It writes two real GDI captures and a
receipt. This is a local physics/controller test, not human gameplay.


### Ridge Buggy roster witness (standalone only)

At the normal standalone native entry, **V** cycles the three vehicle profiles on the selected course; 1/2/3 stage each original course with the selected vehicle. R fresh-resets the vehicle/scene. V returns to the Survey Ball's original collider and control contract. Enter run/pause, WASD/arrows, Space brake, G low range, and Tab/C views unchanged. The buggy drives four actual native held-grain tire grips, samples ground around those contacts, and uses a separate drive/steering policy. It does not solve independent wheel forces, suspension or wheel torque; chassis shell is visual only. The original Vulkan game mode still defaults to Survey Ball.

Run `--roster-witness` from an isolated writable directory with the same SM75 build as above. It exercises normal binary controls and compares the new vehicle's acceleration with the legacy vehicle, turns into actual wet stock, brakes and reverses, contrasts native grain positions against a stationary run, validates each wheel's actual native centroid, checks exact fresh reset and course/profile switching, then completes a fresh Frost Runout through normal binary inputs. Prints actual stock/active count and reported GPU step clock for the latter. Exit zero is native/offscreen evidence, not physical keyboard/human input or FPS. L after completed buggy trial is explicitly refused to protect the existing terrain against interpolated cross-map grip movement. L remains available in the legacy mode.
 
### Marsh Crawler qualification

`--crawler-witness` runs the Terrace start, no-throttle pivot, countersteer, braking and ordinary forward drive with the eight real native pad grips, comparing stock positions against a duration-matched stationary run and pivot against Ridge Buggy. Exact reset and return to the Survey Ball checked. Drive is kinematic, the chassis is visual, pad geometry is a sparse approximation, and terrain response is sampled rather than force-integrated. Not a human playtest or FPS benchmark.

### Crawler side-load witness

Run `--side-witness` from an isolated writable directory. It uses the real Overburden native stock with one material strip changed near the ordinary course start. Five matched arms: left wet/high range, left wet/low, mirrored right wet/high, left wet with only side-specific effects disabled, and dry. Every arm drives with equal controls, then brakes and reverses in low range. All vehicle tread grips remain actual solver contacts; side feedback samples nonoverlapping full tread corridors, with five occupancy bins per side. The measured wet fraction and occupancy affect target side speed, not a computed contact force. Captures/logs are offscreen only; this is a test fixture, not a new shipped course.


### Ridge Buggy rear-tread brake (native offscreen validated)
Hold H with A/D in high range to slow while attempting a tighter turn; release to roll normally. The effect is conditioned on nearby rear-ring geometry or the sampled floor plus broad terrain support and limited wetness, not a second hidden collider. The rear tire rotation phase is independent, held while the front tires still rotate. H cannot accelerate or spin the buggy in place; ordinary Space brake, low range, reverse, airborne/unsupported and deep wet conditions retain the old driving policy. Other profiles ignore H. CPU host tests use the original native scene-builder road stock and production wheel sampler/actual grip poses; they do not integrate moving grains. Run `--rear-brake-witness` in an isolated working directory. Four matched short ordinary W/D/H Input arms use the real native scene and read back sorted tire-grain positions, identities, phase, stock motion, reset and pins; low-range H is the paired negative. All four actual CUDA/Win32 arms passed; offscreen HUD and comparison images were reviewed. This does not qualify foreground keyboard timing or measure tire force.

### Crawler rut scrub witness

Hold **B** while driving W/S on Marsh Crawler to use a deliberately slow, contact-qualified tread scrub independent of G low range; Space stops the scrub, and B is ignored on the other two profiles. Actual sampled pad underside proximity to grain geometry or floor is a distinct diagnostic from longitudinal corridor occupancy, and unsupported sides cannot manufacture scrub drive. `--rut-witness` loads a raised wet-stock fixture at the normal Overburden spawn with the same source stock for both arms. Both drive in scrub mode, but the control disables only the extra independent pad circulation (ordinary tread movement remains). It records travel, wet grain and mound displacement, nearby actual pad counts, reverse retreat, stock, awake counts and native step time, and emits two offscreen GDI captures. This is a test fixture and a bounded kinematic support proxy, not measured forces, frame rate, manual play or an added course.

### Rut Ascent (4) and recovery witness

Press **4** in the standalone player to stage the physical raised clay lip, dry shoulder and familiar ordered gates. **V** retains the selected course but stages a new vehicle/world. **B+W/S** is the crawler's scrub preparation; try G for the next low-range drive, or steer around the wet mound. Use the existing R fresh reset. The previously private `--rut-witness` still uses its identical native fixture; the new selectable course uses that same authored source. `--recovery-witness` compares the actual supported crawler scrub with circulation disabled and an ordinary Buggy strategy, measures post-prep forward travel, first gate from trial start, peak sampled bed and reverse retreat; it emits four offscreen captures and a plain receipt. It asserts matched crawler travel, measurable bed reduction, first-gate crossing and safe reverse with zero bad particles. It does not require increased speed, because real evidence does not support that claim. Run in an isolated working directory using the normal native target and preserve any existing receipts. No complete human lap or force-solver claim.


### Spill Apron (fifth standalone trial)

Press **5** to stage the actual finite dry-spoil pile and the four new gate
locations, then Enter. A/D steer, W/S drive, Space brake, G low range and
R fresh reset. The HUD shows the measured front/rear elevated-stock occupancy
percentage. High-range driving into dense obstruction slows considerably;
reverse and steer away to use the open shoulder or try low-range crawl.
The response is a dimensionless sampled clearance policy; no concealed wall,
rigid-body collision force or automatic route choice is implied.

Run the SM75 standalone with `--spill-witness` in an isolated writable folder
for direct, feedback-disabled and steer-around arms. It records actual finite
stock collapse, reached gates, measured occupancy, post-settle stock shifts,
reverse travel, native bad-particle count and full reset census. Actual GDI
start, settled, direct, control and bypass captures are written locally.
The bypass uses ordinary skid-drive inputs; this witness qualifies the first
gate and recovery, not a complete human playthrough or display FPS.


### Bench Collapse (sixth standalone trial; whole-course recovery)

Press **6**, Enter. The loose lane settles below the elevated first checkpoint. The HUD shows the live support requirement (at least eight samples, bed >= 21 cm, centre >= 43 cm) and indicates whether the requirement is met or a shoulder is needed. Reverse and turn onto the raised supported shoulder, then drive through haul, turn and finish. **T** becomes available on Boundary or Timeout only for the Survey Ball: it stages the original start with the current terrain, clears the attempt's gate/timer state and increments Retry. **R** restores native stock and clears the retry count. **L** retains its completed-lap-only meaning. Grip relocation for the Ridge Buggy/Crawler is deliberately still unsupported.

Run the normal native standalone with `--bench-recovery-witness` from a private writable folder for a real first-gate miss, reverse, supported bypass and full ordered trial, followed by a separate driven boundary and preserved-stock retry. It emits GDI captures and a text receipt. No foreground human or full alternate vehicle qualification is claimed.


### Marsh Crawler full Spill Apron and session results

Select **5** (Spill Apron), cycle **V** to Marsh Crawler and Enter. A direct haul line can stall in actual finite loose material. Brake, use G for a controlled reverse, turn the crawler toward the shoulder, and use the ordinary low-obstruction bypass and remaining visible gates. The four gate-leg split times appear at bottom; the running session's best completed time is keyed independently for each course, vehicle, goal and fresh/retained terrain. R resets terrain and attempt but retains this result; V/course switch does not erase it. No disk progress, online scores, or wheeled retained-terrain retry.

`--crawler-course-witness` in an isolated writable directory qualifies actual native direct obstruction, reversing without crossing the boundary, shoulder path and all four unchanged gates on the crawler, followed by exact fresh reset and session-best retention/profile isolation. It uses ordinary binary drive keys and live heading/position in an offscreen witness only, not human play. No chassis force solver, Vulkan/AMD or rendered FPS proof.


### Terrain Workshop (opt-in authoring/test drive)

- **P** enters an independent, unscored route workshop on the existing native Overburden terrain; overhead view and pause are selected for editing. Nothing in the seven built-in courses is modified. Select with **J/K** (four ordered gates, survey marker, three terrain patches, then START). The selected ring has a white outline.
- While paused and in the overhead non-close view, click an admissible map position to move the selected objective. **+/-** adjusts its radius by 5 cm (numpad or regular keys). Edits must keep the gate boundaries, the start and other objectives clear; invalid edits preserve the previous layout. The valid edit rebuilds the native authored scene with its real pinned gate/survey landmarks relocated; the underlying authored terrain stock is reset deliberately.
- On a terrain patch (selection 6–8), click to position, **+/-** adjusts its radius (25–105 cm), **F6** cycles Off / Packed spoil / Clay, **F7** cycles Flat / Rise E / Rise S / Rise W / Rise N, and **[ / ]** changes maximum depth (1–5 native loose grain layers). In ramp mode the selected maximum is at the high edge, one layer at the low edge, with rounded stepped columns between. The overhead arrow points uphill. This is initial finite loose stock, not a pinned or rigid ramp: after unpause it may settle or be displaced. With material Off the profile is inert. Patches replace the actual loose grid columns; pinned rubble, posts and permanent course boundaries remain intact. Overlapping active patches, the start envelope and invalid depth are refused without changing the previous layout. Edits always return to the fresh authored setup. The off state restores the original columns.
- **F5** explicitly saves the layout to `mudlark-workshop-v1.txt` in the launch directory. **F9** opens that versioned route (or refuses missing, invalid or unsupported contents without changing the current layout). The `MUDLARK_ROUTE_5` format retains five x/z/radius rows for gates 1–4 and survey, followed by three x/z/radius/material/depth/profile rows for patches (material 0=Off, 1=Packed, 2=Clay; profile 0=Flat, 1=Rise E, 2=Rise S, 3=Rise W, 4=Rise N). The three start pose values follow the patches, and a final survey-rule integer (0 optional, 1 before FINISH, 2 after BENCH before CUT). Version 4 retains its authored start but defaults to the optional survey. Version 3 retains its patch rise and original start; version 2 reads its original patch format and defaults to Flat; version 1 disables all patches. The filename remains stable for compatibility; objective and terrain recipe coordinates persist. It is not a live native solver snapshot. Use F5 to intentionally replace the saved layout, or keep a separate named copy outside the game.
- **M** while paused in Workshop cycles its independent authored survey rule: Race (optional), Survey (required before FINISH), FIELD (grey survey until BENCH; red LOCKED CUT until the marker is visited after BENCH). A visit before BENCH does not count for FIELD. Turn back to the blue marker and return to the locked gate under normal driving, then complete the ordered course. The policy edits the recipe, participates in ordinary dirty/save/undo/redo and resets fresh native stock like every other recipe edit. During a live test drive M is refused; no built-in goal or record changes.
- Enter drives the route with ordinary controls and **V** changes profile on the same authored route. R resets all native terrain and staging, keeping the route layout. Survey Ball L/T retain their usual terrain semantics where permitted. Built-in time records are never updated by workshop runs. **1–6** leave workshop and restore the original course; P returns to the unsaved in-memory workshop layout during this session.
- CPU host rules validate authoring/route save-reopen, matching native authored material/phase vectors, physical landmark relocation and controller completion on two profiles. Windows GDI UI, actual CUDA live edits and solver-backed drive qualification remain pending at this checkpoint. The terrain edition adds deterministic material/depth replacement and start-geometry measurement. CPU contracts use real generated scene records and the production footprint samplers, not actual solver steps. The directional edition adds a matched four-orientation native start-stock sampler assay (including the mirrored and flat controls). Build the opt-in `mudlark-workshop-native` target and run it on DevRig for solver-backed two-vehicle encounter/reset evidence, then test shaped stock survival and ordinary F7 authoring. Windows UI and CUDA remain pending.

- Run the Windows standalone with `--workshop-bank-witness` from a **new isolated writable folder** for the actual editor edit/save/reopen path and two live CUDA vehicle encounters (matched stationary settling, drive vs idle, original half-bank retained height distinction, native grain IDs, fixed pins and fresh reset). The witness refuses to overwrite an existing workshop layout or temporary save (exit 4); it writes three GDI captures and a text receipt locally. DevRig SM75 passed both matched stationary/drive comparisons, with real measured clay, bed, and front lip. This is offscreen production editor method + solver proof, not manual Win32 key/mouse testing or a whole-course qualification. The flat opt-in native target remains available for separate experimentation but was not rerun in this slice.

- **Z / X** undo/redo up to 32 authored recipe edits while paused, including an F9 open of a different recipe. History covers objective position/radius, patch position/material/profile/depth, and is session-local. Undo/redo reconstructs fresh native stock; it does not restore displaced grains, trial progress, or records. No-op or refused edit does not discard redo; a different valid edit after undo starts a new branch. The status shows UNSAVED when the recipe differs from the last saved/opened baseline (initial baseline is the default unsaved layout); saving establishes a new baseline without clearing recovery history. Switching course or vehicle preserves the recipe history in memory. Use F5 to explicitly persist.
- Run the standalone with `--workshop-history-witness` in a new isolated writable directory. It exercises actual editor methods and native stock reconstruction for undo/redo, reopening, an invalid edit, branching and profile switching. It writes a receipt and offscreen GDI capture. No live traversal or foreground Win32 keyboard/mouse proof is claimed.


- Cycle **J/K** to START, click to place it, **+/-** rotate 45 degrees. A non-default start must clear the padded footprint for all three vehicles, dry authored ground, active patches and objective locations. The start arrow indicates heading; legacy v1–v3 files retain the original start. Version 5 saves it with the recipe, including undo/redo; version 4 files remain readable. Fresh rebuild/reset places actual tire/pad grains and grip poses together. To test the source-matched isolated native path, run `mudlark-play.exe --workshop-start-witness` in an empty writable folder (offscreen method/normal binary actions, not manual foreground input).
- **9** while Workshop is paused loads **Bank Survey**, an editable sample with an east-rise, five-layer clay bank, the survey ring on that bank and a displaced CUT gate. It is one undoable recipe change; a repeated load is a no-op, and an active test drive refuses the change. The saved file remains untouched until F5. Select P, 9, then Enter to test drive the four gates through actual finite loose terrain; use F5 to store your version, F9 to reopen and Z to undo. Try any of the available vehicles; this sample has a complete native Survey Ball acceptance witness, not a guaranteed completion on all profiles.
- Run the standalone with **--workshop-survey-witness** in a **new isolated working directory** for a sustained offscreen native Survey Ball route. It performs the ordinary sample loading, explicit save, separate edit, reopen and drive methods; all four ordered gates and the displaced survey are reached via normal binary drive controls, with a matched same-duration stationary comparison, actual displaced clay stock, exact reset and no built-in record. Its three GDI captures and text receipt are private test outputs. Native SM75 solver passed; no foreground/manual play or Vulkan/AMD claim.


### Optional technical Survey trial (staged M)
- **M** toggles Race (original four gates, optional marker) and Survey (all four gates plus the actual existing marker) while staged and before the first tick. The setting persists across built-in course/profile changes and fresh reset; it is locked once driving starts, even if paused. The separate unscored Workshop M edit does not change the selected built-in goal.
- Reach the three checkpoints and actual blue marker in any sensible order consistent with ordinary gate scoring; the last gate refuses completion until the marker has been visited while moving. A locked final gate is red and marked LOCKED. Turn back normally if missed; the clock continues. No new geometry, hidden waypoint, new force or automated steering.
- Local bests are keyed by course, vehicle, objective and stock history. R gives a fresh-start category. Permitted L/T stages retain native disturbed stock and use a separate casual retained category, not a matched-condition record. Completed built-in personal bests auto-save to `mudlark-records-v1.txt` in the launch directory (one local game instance per directory); reset, profile changes and reopening the game retain them. No scoring from Workshop/failed/partial attempts. Corrupt or unsupported records are refused, never silently rewritten, and the HUD reports session-only results. To reset the record collection, close the game and rename the text file; it is separate from workshop recipes.


- Run `mudlark-play.exe --workshop-field-witness` in a new isolated writable working directory (no existing workshop save). Actual editor methods relocate the marker, cycle M through FINISH/FIELD, save/undo/reopen, refuse an active edit, and execute ordinary binary controls: early marker and CUT negative, real backtrack to correct inspection, rejoin all ordered gates, exact finite stock/reset plus OPTIONAL matched control. GDI capture and receipt are private. DevRig actual native FIELD 1443-tick completion passed; FINISH prerequisite remains CPU-qualified separately. The previous `--workshop-start-witness` also passed all six vehicle/facing cases on actual DevRig CUDA. Neither exercise uses foreground manual keyboard/mouse.

### Four Workshop recipe slots

While paused in P, F3/F4 cycles the target in both directions. Slot 1 uses the legacy `mudlark-workshop-v1.txt`; slots 2–4 use `mudlark-workshop-slot2.txt` through `mudlark-workshop-slot4.txt`. Each has a distinct sibling temporary path for atomic F5 saves. F9 explicitly opens the selected recipe; missing/malformed data does not change history, vehicle, or native stock. The status at the top right describes the current recipe versus the selected target (refreshed on selection, entering P, save/open); changing target itself does not create an undo step or reset terrain. F5 explicitly replaces that selected file; no automatic saving. Invalid or missing files are never repaired by opening. Version 5 and prior readers are retained; no live terrain snapshot, lap record, or profile is saved.

Run `--workshop-slots-witness` in an **empty/private writable directory**; it refuses if any of the four slot or temp files already exist. It exercises distinct actual authored native stock, independent file bytes, wrapping, selected target state, explicit open, missing/invalid refusal, undo/redo across opens, running-edit refusal, and two GDI captures. Also run `--workshop-history-witness` separately in an empty writable directory for unchanged legacy name/undo/redo and vehicle profile handling. Both use actual MSVC Windows/CUDA offscreen; not interactive desktop, FPS, or full course proof.

- Paused workshop pointer selection/preview: run the native host rules suite and the opt-in Windows CUDA executable with --workshop-pointer-witness in a new isolated working directory; inspect its exact-stock receipt and fit/refused BMPs. Existing GPU lease applies; no interactive desktop required. The witness exercises production editor methods, not physical mouse input.

### Durable personal bests

From a VS x64 developer prompt, run `cl /nologo /EHsc /std:c++20 /O2 /MT /I src tests\mudlark-native\records.cpp /Fe:recordrules.exe` and `recordrules.exe` for host record codec checks. Run `mudlark-play.exe --records-witness` in an empty, private writable directory with the shared native GPU lease. The witness drives a real built-in race, tests the startup load and isolated keys, checks invalid inputs and records two GDI images; it refuses an existing record or temporary file. No manual desktop interaction or FPS claim.


### Silt Switchback (seventh standalone trial)

Press **7** for a new full route on finite native stock: ENTRY, SOUTH BANK, NORTH CUT, WEIGHBRIDGE. The two alternating wet clay and loose spoil banks settle and can be displaced. The direct route crosses the silt, while alternating dry shoulders provide recovery options. Existing vehicles and controls are retained. Race and optional Survey objectives have independent records. The stable local record filename now writes schema 3, retaining the best time and four actual cumulative checkpoint ticks. Versions 1 and 2 remain readable; version 1 migrates its original six courses exactly and leaves the seventh empty. Legacy totals have no checkpoint pace until a faster valid finish. The ranked HUD compares the latest crossed gate with the prior best from the same course, vehicle, objective and fresh/retained context. Older executables cannot read schema 3; back up the original file before reverting.

From a native CUDA build run `mudlark-play.exe --silt-witness` in a private output directory with the shared GPU lease. Ordinary binary controls try SOUTH BANK out of order, backtrack and complete all four checkpoints, then compare the driven stock with an equally long stationary run. Native GDI captures show the actual terrain, missed checkpoint and finish. The retained solver objects are unchanged; this is not a manual foreground playtest or a timing guarantee.

### Workshop Survey Ball recovery prototype

In an unscored Workshop test drive (Survey Ball only), stop, aim at a nearby fixed basalt margin, release drive/steer and hold **E**. An amber line identifies the actual selected basalt particle; the pull moves the existing spherical collider no faster than 0.65 m/s, stops 0.66 m short of the point, and requires a nearby valid fixed anchor and measured ground. Brake, steer/drive, lost anchor, focus loss, pause/reset or release E detach. No automatic jump to another attachment during the same hold. High frontal lips and sufficiently unsupported/airborne poses refuse pull. This is an experimental bounded kinematic recovery control, not an integrated rope force or cable collision model. It does not award checkpoints while pulling and is unavailable in ranked courses, the buggy or crawler.

For a repeatable native follow-up, run `mudlark-play.exe --workshop-winch-witness` under the shared GPU lease from an empty disposable writable directory. It authors a verified dry start facing the north fixed-basalt strip, sends hidden Win32 E/Enter/R messages and performs an actual 220-tick hold and same-duration idle arm, then checks fixed pins, native identities, displacement differences, reset and captures. The exact pre-existing witness was subsequently qualified on DevRig SM75: 235/235 checks, 75 active ticks, 372 loose grains differed against matched idle, all pins and exact fresh reset retained. See journal; no deep-mud extraction claim. CPU qualification uses `./rules --recovery` and the full host suite; the CPU fixture uses production scene generation and support sampler, does not step the native solver.

### Workshop radial terrain profiles (Crown and Bowl)

While paused in Workshop, select a patch and use **F7** to cycle past the two
channel profiles to CROWN or BOWL. Crown tapers from the maximum depth at
the centre to one loose layer at the boundary; Bowl reverses the profile.
Both follow the authored Round/Long E-W/Long N-S footprint and accept 1–10
layers. Ring/centre annotations show HIGH or LOW; F8 changes the footprint
independently of shape. Neither is a pinned ramp, solid wall or excavation
below the solver floor: existing original loose stock is replaced by finite
authored columns that can settle once the player unpauses.
The legacy regular flat/ramp depth cap remains five.

A recipe with either radial profile writes MUDLARK_ROUTE_9 (the same
columns as v8, appended shape values 7=Crown, 8=Bowl). Otherwise the earlier
minimal export version remains unchanged. F5/F9 and undo/redo preserve
shape, footprint, material and depth. Older readers reject v9 rather than
silently loading different geometry. Run the C++20 host rules executable
with --radial for measured real authored lattice stock, guarded v9 loading,
and comparison of the production ground sampler against the flat control.
The Windows GDI UI and actual CUDA settling/drive are not qualified for
these two new shapes yet.

### Marsh Crawler paired-contact recovery pivot

Stop driving and hold **B + A/D** to slowly counter-scrub the actual tread grip commands in opposite directions. The weak side limits both opposed track commands; at least one sampled contacting pad on each lane is required. This deliberately trades yaw rate for bounded extra tread cycling without adding forward velocity. If either lane is unsupported, the held pivot request refuses instead of falling back to ordinary steering. Space overrides the scrub; releasing B returns ordinary controls. B with forward/reverse remains the existing slow directional tread scrub. This is a kinematic recovery experiment; the actual native controller has been compiled and the paired-contact logic verified on real authored seed samples, but a moving granular bed may respond differently and native CUDA use remains to be qualified.
