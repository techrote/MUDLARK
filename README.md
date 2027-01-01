# MUDLARK

**A downhill and cross-country trials game where the track remembers every pass.**

Drive a compact quarry rover across wet clay, loose spoil and packed snow. Pick a line before the wheels dig in, carry enough momentum to get out, and decide whether the tempting shortcut will still exist after you hit it. After finishing, press L to start another lap while retaining the actual displaced terrain; choose whether to follow the rut or seek firmer ground.

The first playable target is **Overburden Run**: one short quarry bowl, a safe haul road and a shorter cut through a wet spoil bank, with a real displaced rut you can see on the way back. Clear three ordered checkpoints, optionally recover the survey marker, and then cross the finish. Reset returns the ground as well as the clock.

**Current status:** Overburden Run has a separate native CUDA/Win32 game window; build the `mudlark-play.exe` target as documented below. W/S or Up/Down drive, A/D or Left/Right steer, Space brakes, G toggles low range, Tab toggles overhead, C follows the player up close, Enter starts/pauses, L stages another lap after finishing (preserving the grains), and R restores a fresh trial. The native granular bed is rendered directly, and current bed height and clay content affect the kinematic sphere's support height, acceleration and steering. G gives slower travel but stronger crawl response when the sampled wet bank rises ahead; the live Bank readout shows the computed resistance. This is measured terrain feedback, not a force-integrated rover. The original Vulkan editor's opt-in `--mudlark 1` mode remains available with the previous authored handling; its default launch stays unchanged.

- [Game design](docs/MUDLARK-DESIGN.md): vehicle feel, terrain vocabulary and course progression.
- [Living-terrain arcade/trials epic roadmap](docs/MUDLARK-ROADMAP.md): differentiated vehicle roster, active volume, dynamic courses, persistent terrain and completion criteria.
- [Epic issue #2](https://github.com/techrote/MUDLARK/issues/2) and [hourly implementation guide](docs/MUDLARK-EPIC-GUIDE.md): staged delivery and schedule checkpoints.
- [Building and testing](docs/MUDLARK-BUILD.md): Windows, CUDA/HIP and DevRig notes.
- [Engineering journal](docs/MUDLARK-JOURNAL.md): current checkpoint and next concrete task.
- [Original Granularity README](GRANULARITY.md) and [artist guide](docs/START.md): existing editor and tools.

MUDLARK is based on [Granularity](https://github.com/msa206/Granularity), inherited from [Granularity-Hyper](https://github.com/techrote/Granularity-Hyper) at `cbdf62260417525539e553c23d2a40378c68aca9`. Original attribution, source history and [GPL-3.0-only terms](LICENSE) with the stated [linking permission](LICENSING.md) are preserved. See [third-party notices](THIRD_PARTY.txt). Upstream download links are for the simulator, not MUDLARK.


**Playable second trial:** in the standalone CUDA/GDI window press **2** for
Terrace Cut (raised native shale shelf, lower cohesive clay survey and return
berm). Press **1** to return to Overburden Run. The slope and moisture readings
come from simulated particles; both lines, reverse recovery and exact retry
have native offscreen evidence in the [journal](docs/MUDLARK-JOURNAL.md).

**Frost Runout (3)** is the third course: downhill gravel shoulder versus loose snow drift. **L** stages a fresh clock and gates on the existing live ground after finishing a trial (Survey Ball only). Prior lap time appears next to the current terrain readout. **R** or changing course restores fresh terrain.


**Ridge Buggy (roster Stage A):** press **V** to cycle the Survey Ball, Ridge Buggy and Marsh Crawler, retaining the selected course but staging a fresh world. The buggy replaces the central collider with four native rotating held-tread contacts (216 actual solver grains), a rate-limited steering rack, distinct speed/traction, and live wheel-local ground measurements influencing chassis pitch/roll and driving. The body silhouette is visualization only; the tires are real solver contacts. This remains **kinematic terrain-sampled driving**, not measured suspension/rigid-body force integration. Enter starts, G selects low range, R resets. The three original courses remain selectable. L persistent re-lap is supported only on the Survey Ball for now; moving grip relocation without a terrain sweep must be proven before enabling it on the buggy.

**Marsh Crawler:** the third roster vehicle uses independently reversing track sides, eight circulating physical tread-pad grips (120 native particles), zero-throttle skid turns, low-range crawl and a wider sampled terrain footprint. Tracks are discrete kinematic pads, not a continuous force-integrated belt. V cycles all three; R resets, and 1/2/3/4 select the course. Persistent L remains Survey Ball only.

**Terrain-side recovery:** Marsh Crawler now measures the entire projected left/right track corridors independently from live native grains. One wet or unsupported side slows relative to the other, producing drift you must countersteer. G low range reduces the difference; braking and reversing can recover from a soft pocket. Its HUD reports each side's measured material fraction separately. No rigid-body force or torque is measured.

**Ridge Buggy rear-tread brake:** hold **H** with steering on a supported high-range dry/mostly dry approach to trade forward speed for a tighter corner. Front treads keep rotating; rear tread phase is held in the actual native grip geometry. Release H to resume rolling. Space, reverse, low range, deep wet stock and unsupported rear contact prevent the special turn; it cannot add speed or spin a stationary buggy. This is an arcade kinematic handling option, not measured torque or a force-integrated drift model. CPU and source-matched Windows/CUDA offscreen corner tests passed: 12 supported rear-brake ticks increased yaw from 0.298 to 0.423 rad while speed fell from 3.75 to 2.60 m/s; actual rear tread phase held, front rolled, and low-range H was ignored. See journal; manual play remains unqualified.

**Marsh Crawler tread scrub:** hold **B** with W/S to deliberately rake a wet bank with the actual circulating native pads, independently of G. Translation is deliberately slow and each side needs nearby underside pad/grain or floor contact. Brake overrides scrub; release B to drive normally. The HUD shows each side's clay percentage and number of near-contact pads. In the matched native proof the scrubbed mound moved substantially more material at virtually the same chassis travel; this is a bounded kinematic recovery aid, not measured wheel torque or a promise of faster escape.

**Rut Ascent (4):** selectable raised wet-clay approach and dry shoulder. Try **B + drive** on Marsh Crawler to prepare the lip, then crawl in low range, or take the quicker ordinary Ridge Buggy approach. Native matched evidence shows scrub changes the bed, not a guaranteed speed boost. See the [recovery witness journal](docs/MUDLARK-JOURNAL.md).


**Spill Apron (5):** a real dry quarry pile collapses across the short approach. The live elevated-stock clearance meter is directional: the direct high-range line slows under the measured obstruction, while reversing, turning around its shoulder or using low range is available. The native crawler proof contrasts the blocked approach with disabled clearance feedback and an ordinary steering bypass, which reaches the first gate without high-load exposure. This is a bounded kinematic terrain response, not solved chassis forces, and the remaining gates are freely driveable (not yet a complete human-run qualification). The four earlier courses remain selectable.


**Bench Collapse (6):** take the raised shoulder if the loose deck drops below the live elevation requirement. The HUD explains the sampled support and marks it cleared when the first gate admits. **T** restarts a failed Survey Ball attempt (after an out-of-bounds or time-out), preserving the actual disturbed grains; **R** restores the original terrain. Wheeled/tread vehicles deliberately require R because no-sweep grip relocation has not been qualified. The complete native witness drives back from a missed high gate, crosses the shoulder and finishes four ordered gates, then proves the separate failure/retry path. See [the journal](docs/MUDLARK-JOURNAL.md).

**Workshop authored start:** while paused in **P**, cycle **J/K** to START, click clear dry stock to place it, and use **+/-** to rotate in 45-degree steps. The arrow shows the heading. Start edits rebuild fresh native stock; they are undoable and saved with the route in v5 (v4 remains readable). All three vehicles share the same start, and the native tires/pads rotate with their grips. Older v1–v3 routes retain the original start. This does not enable persistent wheel relocation.

**Race / Survey trial:** press **M** while staged before driving to choose the ordinary four-gate race (survey optional) or the technical survey requirement. In the technical trial the final gate stays locked until the actual blue survey marker is visited; turn back and return if missed. Session bests remain separate for each course, vehicle, objective and fresh versus retained terrain. R starts on fresh stock; permitted L/T runs on retained stock are separately timed. Workshop stays unscored. Host controller qualification only for this new goal.

**Workshop inspection modes:** while paused in **P**, M cycles Race (optional), Survey (marker before FINISH), and FIELD (BENCH opens survey, CUT remains locked until the marker is visited after BENCH). An early visit does not satisfy FIELD. All use the same finite authored stock and ordinary drive, and require continuing the four ordered gates. This undoable field rule persists with the v5 route; v1–v4 files remain optional. Host source/drive checks passed; new Windows UI/CUDA not yet qualified.

**Workshop route slots:** while paused in P, use **F3/F4** to select one of four independent recipe slots (wraps); the selected target shows EMPTY, DIFFERENT, SAVED or INVALID. **F5** explicitly saves/overwrites that slot; **F9** explicitly opens it. Selecting a slot never silently loads a map or restarts the native simulation. The legacy slot 1 file remains compatible, and slots 2–4 are separate files. Undo/redo continues across actual opened recipes. Missing or malformed files refuse without changing authored stock/history. Routes remain unscored, and saves record initial recipes, never live ruts or race results.

**Workshop pointer placement:** right-click a visible ring to select it (closest centre wins; J/K still works), then move the mouse to preview the chosen gate, survey, patch or start. Green fits; red refuses; left-click commits one validated fresh recipe edit. Invalid, unchanged and hover-only operations preserve native stock and undo/redo. Preview is available only in paused overhead workshop; it never edits a live trial.
