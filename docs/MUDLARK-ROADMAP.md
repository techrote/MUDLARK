# MUDLARK — Living Terrain and Off-Road Arcade/Trials Epic

**Owner direction adopted 2026-12-30.** [Epic tracking issue #2](https://github.com/techrote/MUDLARK/issues/2); implementation stays on cumulative [draft PR #1](https://github.com/techrote/MUDLARK/pull/1). This is the current roadmap, not a claim the proposed capabilities already exist. Preserve [original design](MUDLARK-DESIGN.md), [build instructions](MUDLARK-BUILD.md), [engineering journal](MUDLARK-JOURNAL.md) and the current playable baseline.

## 1. Product direction

MUDLARK should be a **hybrid of fast arcade off-road racing and difficult heavy-terrain trials**. Fun comes from moving, breaking, climbing and recovering through a physical world that changes under you, not completing another set of guided routes in a largely static level. Explore fundamentally different drive systems and vehicle roles. Compare them in the same terrains, let their advantages and drawbacks become apparent, and later decide with the owner whether to focus on one. The roster is an experiment, not a permanent requirement to maintain every weaker variant.

- High speed, hard braking, consequential jumps, plausible momentum, steep grades, imperfect landings, massive active terrain and debris movement.
- Slower, skillful crawl through deeply deformable banks, climbing real surfaces, managing traction, weight and recovery.
- Real terrain displacement, granular contact and fracture are the spectacle. Amplify scale through actual active particle volumes. Keep inexpensive native rendering and spend the physics budget where it matters. A prettier debug frame, decorative grains or a renderer rewrite cannot substitute for actual active material or a better gameplay loop.
- Preserve a fresh-start trial and a selectable persistent-terrain mode. Persistent terrain is an important opportunity that may become integral to a future campaign, but do not hardwire a career progression before evaluating actual gameplay value.
- Avoid adding restrictions that aren't grounded in actual native correctness or playability. Prefer convincing, satisfying behaviour over expensive simulation perfection, without misrepresenting approximations as real solver outputs.

## 2. Exact starting evidence

Read the live draft head before editing; the owner-approved planning anchor is `7ba46159d8a12f28b6f88e885cd34c56f89da945` in PR #1, with imported Granularity-Hyper `cbdf62260417525539e553c23d2a40378c68aca9`. Preserve the old editor entry and Blender tooling. The existing standalone `mudlark-play.exe` is the practical Windows native target: real CUDA physics with GDI particle visualization. The separate Vulkan `--mudlark 1` mode remains available but is not an equivalent verified gameplay/rendering path.

| Existing proof | Evidence at the planning anchor | Limit |
| --- | --- | --- |
| Overburden Run | 26,683 actual grains; four gates and wet survey; matched stationary displacement witness and exact reset | Kinematic sphere; steering/support responds to sampled terrain |
| Terrace Cut | 26,863 grains; bench 391 ticks vs clay/survey 589 in that particular receipt; 852 wet grains moved >8 cm vs stationary; isolated grade-disabled action trace changed observed motion | Not a cross-platform deterministic replay or force-integrated wheel model |
| Frost Runout | 31,814 grains; faster gravel shoulder vs snow survey; 596 Snow grains displaced >8 cm in the original receipt | Offscreen native proof, not general manual feel or FPS qualification |
| Re-lap | Native positions unchanged at staging; current final affected witness 522/495 ticks, 754 further wet grain shifts >8 cm on second lap; full reset zero mismatches | Persistence is existing solver-state retention, not a disk-resumable career or exact replay guarantee |
| Directional bank resistance | At t41 high/low range speeds 0.6125/0.8737 m/s; 160-tick travel 2.1067/2.2889 m wet, 3.3992 m feedback disabled, 5.6368 m dry; all four arms zero bad grains | Dimensionless terrain-driven kinematic response, not measured torque or suspension forces |

Keep the old three selectable courses and their scoped legacy controls. Do not repeat every historical route witness after every change. Native runs have shown small dynamic variation; use tolerances and meaningful comparisons, not a fabricated bit-for-bit replay promise. Existing source has portable host-rule checks and native SM75 Windows CUDA offscreen witnesses. There is no claim of broad AMD, Vulkan, human-computer-use, multi-wheel dynamics or rendered hardware FPS qualification at this head.

### Source orientation

- `src/mudlark.h`: fixed-step trial, commands, original three course constructors and gates plus the authored Rut Ascent, directional bank and low-range contract. Preserve old behavior while introducing vehicle/course data rather than cloning the whole game for each archetype.
- `src/mudlark_ground.h`: actual particle snapshots sampled for footprint, material fraction, shoulder grade and directional bank rise. Reuse this measured state; extend the sampling geometry to suit different contact layouts only after a useful witness.
- `src/mudlark_play.cpp`: live standalone action handler, native run/scene reset, GDI render and offscreen witnesses. Keep simulation/input and visual-only camera separate. Avoid hiding a physics flaw in the renderer.
- `src/sim.h`, `src/colliders.cuh`, `src/work.cuh`, `src/bake.cpp`, `src/fracture_test.cpp`: inspect actual native motion, impulse readback, contact/fracture and units before introducing a reciprocal feedback path; do not assume a ball collider emits measured wheel torque.
- `tests/mudlark-native/`: targeted host rules, actual native witness and standalone build. `.github/workflows/mudlark-rules.yml` is host-side coverage, not proof of a native GPU event. Use [build guide](MUDLARK-BUILD.md) for the exact tested SM75 target.

## 3. Staged implementation

Work in vertical playable slices. Stages express dependencies and completed outcomes, not fixed wake counts or a reason to stop at a partial deliverable. Stages may overlap where naturally compatible; document what is proven. All proposed features require actual qualification before being described as delivered.

### Stage A — Playful roster and controls

**Goal:** move beyond the rolling sphere as the sole player archetype, retain it as the legacy experiment, and branch into different driving experiences.

- Introduce a data-driven vehicle/drive profile (geometry and actual contact footprint, mass/inertia or bounded proxy parameters, steering response, acceleration/deceleration, braking, low/high range where appropriate, support and clearance, optional recovery attachments). Separate command mapping and trial/score state from vehicle policy. One authoritative simulation/input step rather than renderer-driven motion.
- Initial candidates: light fast buggy with narrow/wide steering, high impact momentum and vulnerable soft-ground traction; heavy low-range crawler with wide or multiple support footprints, climbing and torque-like control tradeoffs; differential-steered tracked carrier/skid-steer experiment with long contact footprint and independent left/right response. Consider oversized suspension vehicle or mud-focused variant later if a genuinely different role appears. These are candidates, not constraints on final roster.
- Observable orientation, speed, chassis attitude, steering and brake cues. Any aesthetic vehicle shape should correspond to actual contact geometry or disclose what is decorative. Avoid fake spinning wheels presented as independently simulated wheels.
- Drive, reverse, brake, steer and recovery should be intuitive. Preserve legacy key semantics and provide a compact selected-profile control guide. Clear transition when switching; never leave stale collider/held action state in a new trial. Keep camera independent and use existing cheap GDI view for actual gameplay readability.

**Acceptance:** three legacy courses remain selectable. At least three distinct new drive behaviors (or an explicit, tested rejection with a better replacement) are playable from an ordinary start. Same underlying terrain/commands reveal differing speed/turn/climb/bog/landing behavior, not merely a different visual model. Show clean and messy recovery lines. Record whether each profile is still kinematic, terrain-sampled, dynamically integrated, or has actual reciprocal contact feedback.

### Stage B — Meaningful contact, traction and recovery

**Goal:** the terrain genuinely changes how the vehicles drive, and players can intentionally recover a poor line.

- Start with the best bounded existing measured-terrain response and a compatible new footprint. Sample separate wheel/track/contact regions or practical proxies; distinguish static hard support from live granular surfaces. Measure drive-direction front/rear resistance, bank/rut depth, support loss and contact/slope confidence. Airborne grains must not be mistaken for usable ground.
- Expand traction curves and contact behavior for firm packed spoil, loose gravel, cohesive wet clay, snow and hard outcrops. Show a useful difference in throttle/braking/steering across each. Loosening the same bed over successive passes should affect the next support/traction state.
- Investigate mesh-collider impulse feedback (actual collider class, reported impulse semantics, accumulation duration, units, snapshot timing). Start with one verified feedback loop; bound jitter and avoid whole-scene GPU waits at render rate. Add physically meaningful linear/angular feedback only where actual contact data supports it; keep the best fun kinematic approximation if reciprocal coupling loses playability or costs too much. Label each outcome honestly; don't manufacture forces.
- Try suspension/compliance, pitch/roll and airborne/landing response, dynamic mass and changing grip. Distinct profiles should have their own efficient controls and not share one disguised response.
- Make recovery more than another gear: low range already exists, so explore wheel/track bite, reverse rocking, a simple game winch/grapple to verified world support, or a physical recovery attachment. Track actual contact and release, don't teleport the rover to safe ground or bulldoze through nontraversable obstacles.
- Surface useful practical feedback: slip, shallow/deep bog, grounded/airborne, oversteep bank, recovery available, without a stat-heavy debug simulator menu.

**Acceptance:** matched changes to actual material/support/contact produce a measurable, visible response; feedback-disabled or blocked-recovery control fails to obtain the same result. Player can anticipate and execute at least two different recovery techniques, including one beyond existing low range. No claims of full rigid-body/wheel dynamics without explicit native force witness. Preserve legacy low-range and fresh reset.

### Stage C — Large active terrain and high-energy events

**Goal:** spectacular physics beyond the current tiny room samples, with many genuinely active grains/objects and large material volumes.

- Build a reusable energetic terrain/event fixture with actual slopes, deformable banks, ledges, brittle crust or supported material. Reuse stock contact/fracture mechanics where applicable. Keep materials in native solver state during events.
- Author increasingly ambitious scenarios: downhill jump into a deep soft stock mound which really changes the landing; collapsing mud/scree bank which buries or exposes a route; broken brittle ridge or crust which creates a usable new shortcut; optional moving avalanching snow bank through which a heavy vehicle can push if it works. Keep these as MUDLARK vehicle terrain encounters, not SCREEFALL's dedicated surf game.
- Combine multiple simultaneously active features where fun: step-up onto a moving loose bank, shunt loose debris off a shelf, fall onto deformable stock, then use a recovery attachment to climb out. Do not make a scripted sequence compulsory.
- Scale **actual solver grains** from the present 25–32k total witnesses toward 50k, 100k, several hundred thousand and beyond where hardware evidence permits. These are exploratory tiers, not acceptance guarantees or caps. Distinguish total simulated, actually changing/active and rendered/up-res counts; count material moved or broken and active volume, not just static scenery. Don't inflate a count with immobile pins or decorative particles.
- Measure solver, readback and presentation separately. Use simple particle presentation and reduce visual burden independently if the GPU solver is starved. Investigate efficient active windows, contact-local readback or sleeping only where measurements justify them and native stock/interaction remains correct; avoid a blanket performance rewrite. Never disable the interaction being showcased to win a benchmark.
- Preserve finite stock, stable particle identities where available, support/retention, no artificial barriers or giant invisible impulses. Handle changed terrain when awarding checkpoints or cargo; no result based on an animation, fake timer or rendered particles.

**Acceptance:** at least three distinct high-energy native events are playable, noticeably larger or more energetic than today's trials and create a meaningful changed terrain decision. Record actual particle/active volume, observed solver/update times, FPS where genuinely measured, memory and hardware plus one contrasting control. Provide useful selectable budgets, including at least one high-volume mode appropriate to stronger hardware, without sacrificing responsive driving on lower budgets.

### Stage D — Coherent arcade and trials experience

**Goal:** build actual environments in which those vehicle/terrain interactions become a game, not a physics demo list.

- Hand-author coherent multi-sector open pit, steep quarry switchbacks, spoil/industrial terrain and snow slope courses. Mix high and low routes, jumps, steep paths, deep slow terrain, recoverable failures and fast bypasses. Build varied terrain shape and dynamic volume, not duplicated tiny tracks with changed color.
- Provide quick arcade runs rewarding speed/control and separate technical trial or expedition objectives rewarding arrival/recovery/optional survey or transport across deformable terrain. Choose objective mechanics because they serve the terrain fantasy; don't require a big inventory or story system.
- Meaningful routes: each major hazard offers an understandable alternative (go high, cut through, push through, recover). Preserve freedom to invent a new line. Gates establish progression, not compulsory micro-waypoints or an NPC path driving the player. Old three legacy courses remain available.
- Readable vehicle orientation, follow/overhead/recovery camera, checkpoint/finish and score, no keyboard archaeology. Tune familiar inputs and optional remap where useful. Show consequences rather than over-explain with HUD.
- Pace: short retries, instant challenge selection with exact fresh world restoration, no accidental score from idle, out-of-order gates or boundary failure. Allow ordinary missed jump, stuck vehicle and recovery without secretly setting a pass condition.

**Acceptance:** deliver a connected authored run with both fast and deliberate recovery approaches, one substantial technical terrain trial with a different profile advantage and one energetic event course with alternate lines. Verify gameplay via normal entry and actual inputs, not selecting a prearranged end state. Preserve the previous working modes and evidence. Expand further when play calls for it; no demand to repeatedly prove the same route.

### Stage E — Persistent terrain and authoring workshop

**Goal:** turn actual deformation into a player's creative/replay opportunity, not an unavoidable campaign burden.

- Fresh reset remains available. Existing L after completion is a native re-lap option; extend it only with purposeful variants: race successive laps on the changed route, deliberately carve a grip channel, preserve a dry shoulder by choosing a slower line, or risk destabilizing a cut for a later pass. Show the previous run/terrain consequences without backfilling erased physical state.
- Define terrain lifetime clearly. A persistent re-lap retains actual current solver positions and velocities; staging the vehicle must not sweep through intervening stock or unexpectedly reset it. Bound out-of-bounds/stuck recovery explicitly; no teleport presented as ordinary physical driving.
- Start editable scenario data for terrain geometry, material regions, layers, slope and native active budget, start positions, profile tuning and objective/gates. Reuse existing Granularity controls/scene tools where suitable. Keep ordinary editor/project/export unchanged. Save/reopen authored starts faithfully; a live persistent solver snapshot is a separate feature requiring verified working support, not simply saving authored geometry or timeline scrub. Add versioned serialization only where the game needs it; no gratuitous engine format change.
- Add a workshop/test-drive entry that allows experiments without requiring a scored route, with quick reset and correct stock. Optional challenge-specific scoring should use actual state; distinguish persistent/replay trials from clean-start records.
- Explore procedural terrain only after hand-authored terrain reveals repeatable useful patterns, not as a substitute for strong authored examples. Evaluate whether long-lived terrain should become a progression or campaign mechanic after real user play.

**Acceptance:** an editable test scenario can be saved, reopened and driven with actual changed terrain and at least two vehicle alternatives. Fresh retry restores authored start and appropriate controller state; persistent re-lap preserves real ground and leads to a consequential different line; honest distinct mode semantics. Document what is and isn't persisted.

### Stage F — Epic completion and owner evaluation

- Integrate the preceding vertical slices into one usable game entry, not scattered experimental executables or stale branch variants. Selectable legacy courses, new roster and authored environments, a large active-physics mode, arcade/trials modes, optional persistent terrain and authoring/test entry. Keep initial defaults coherent; retain alternative experiments that actually help evaluate direction, allow weak candidates to be retired with a note rather than forcing permanent roster bloat.
- Favor fast, readable functional presentation with existing inexpensive renderer. Deferred graphics polish or separate renderer experiments can be follow-ons, not blockers to this mechanics epic.
- Provide one portable standalone Windows evaluator named with its exact source commit and hardware/architecture context, matching source, runnable instructions, a sensible initial playable setup and practical control reference. Include actual gameplay evidence and honest limitations. Keep required licensing and attribution; review [LICENSING](../LICENSING.md) before distributing binaries beyond the existing private evaluation scope.
- Verify ordinary program entry and targeted changed behavior; qualify a deliberate contrasting failure/control, restart and retained baseline modes. Use the native witness as evidence, then actual interactive play when authorized and available. Do not claim unsupported AMD, Vulkan or real manual results. Record observed timings/counts, not guesses or smoke test execution time as FPS.
- Complete the roadmap when all stage outcomes are implemented or a specific experiment failed and has a documented playable replacement accepted in scope. Report an exact frozen candidate and clear remaining owner decisions; do not change PR status, merge or release. No indefinite performance tuning or repeated route playback after the deliverables are ready.

## 4. Hourly shepherd execution guidance

The owner requested a persistent staged effort, not isolated one-off prototypes. The schedule must advance this roadmap until completion.

1. Read issue #2, live PR #1 head, this roadmap and the end of `MUDLARK-JOURNAL.md` each wake. Verify actual remote source, local working state/reservations and any owner updates. The planning anchor is not a mandate to revert subsequent valid work.
2. Use **one actual focused internal subagent per productive wake** by default; a second only for an independent, substantial experiment/test with disjoint source ownership. Never recursively spawn. If a prior worker is still advancing the stage, collect checkpoint or let it finish rather than duplicate work. No visible ChatGPT Work/Codex tasks. Root remains responsive.
3. Assign the largest coherent playable increment that the active stage supports. Read the real implementation before proposing work, and continue unfinished milestones across wakes. Prefer working through reversible blockers, carrying an exact checkpoint and taking useful native/source steps over stopping after a plan, tiny tweak or smoke test. Follow the user's latest decisions; no arbitrary extra gates.
4. Development and native checks on the assigned, isolated environment and checkout. Use SM75 target on Turing; inspect actual GPU, toolkit, compiler and source identity. Share the existing native GPU/render lease only for actual contention; source/CPU tests/authoring can proceed independently. Preserve other jobs, owner focus and running evaluator; do not take over foreground unless specifically invited. Avoid unrelated process polling or new CPU/GPU utilization thresholds. If native capture is contended/unavailable, continue useful source/CPU work, state the limit, and reserve the native proof for a later wake.
5. Keep existing code paths and attribution intact. Separate native authoritative stock, player input and scoring from visual representation. Use normal action handling, not pose injection or a fake success condition, for gameplay claims. Test the change and a meaningful negative/control, not the entire historical route matrix. Use actual native output where relevant, and note whether it was scripted native, offscreen visual, or manual play.
6. Make regular coherent source commits on the **existing draft branch `dot/overburden-run`**. Recheck view of live head and latest source ownership; no overwrite, force push, merge, PR-ready transition, release/deploy, or unrelated source publication. Avoid raw private captures, user profiles, tokens or local paths in published evidence. Use Git for exact source, focused tests, build notes, sanitized receipts and roadmap/checkpoints. Keep private evaluation archives separate as currently authorized.
7. Append dated WIP journal entries: exact prior/new source, stage/subgoal, changed files, what the player can now do, meaningful observed behavior and control/negative result, actual simulation/active/rendered counts/timings/hardware where measured, remaining weakness, and next concrete task. Update the roadmap stage status only when demonstrated. Record rejected experiments honestly and reuse their evidence rather than repeating tests.
8. Report meaningful new milestones, playable deliveries or durable blockers; no empty hourly filler. At the final stage, offer the exact merge-readiness evidence and owner evaluation package, not a claim of approval. Leave the draft intact and mark the epic implementation complete only after the deliverables and evidence are in place. The schedule should then stop productive changes and report completion instead of generating busywork.

**First productive wake:** establish the playable roster framework in the actual standalone entry and deliver at least one distinctly different vehicle/contact prototype (start with the fast buggy or chunky crawler, selecting based on source inspection and testable value). Verify against actual terrain at ordinary input, preserve three legacy courses, and carry the remaining roster/contact work forward as an explicit stage checkpoint. No renderer redesign.

## 5. Foundation notes retained

The original roadmap's valid engineering distinctions remain: preserve Granularity editor/Blender entry; make the terrain push back through verified actual contact rather than ungrounded claims of two-way traction; choose replayable courses and a modest portable starter mode, scale up only where useful; measure native count/step/render/memory separately and avoid whole-scene render synchronization. Original starting plan lives in the history preceding this documentation revision and the original design/build guides. Do not repeat finished small witnesses simply because they appear in those notes.

**Stage B checkpoint (Rut Ascent):** the fourth course now exposes an actual raised wet lip and dry shoulder, with native matched scrub-to-forward/reverse comparison. The preparation changes subsequent bed height, but matched crawler clearance and crossing time do not improve. Keep this as a negative result; next recoverable obstruction or attachment should prove consequential clearance against a blocked/disabled control before claiming stronger traction. Three original courses and all roster profiles are retained.


### 00:27 checkpoint — Stage B/C physical clearance and finite dry collapse

The fifth selectable course, Spill Apron, adds a real finite tall dry-spoil
stock that settles into the direct approach. Live front/rear elevated-stock
sampling changes the speed policy only in this course. All three vehicle
profiles preserve their prior contact geometry and old-course handling.
Native crawler direct/control/bypass and reverse/reset evidence is in the
engineering journal. The measured displacement, actual stock-height fall,
loaded direct approach failing to reach the first gate in the same drive
window, and ordinary steering bypass reaching it without high load are the
new acceptance slice. Stage B remains open for supported suspension/landing
and independent reciprocal force investigation; Stage C now has a finite
collapsing obstructing pile but not a chain cascade, force-integrated chassis,
full high-volume tier or multiple simultaneous events. Next consider a distinct
native support failure or terrain carried into a later route, with a recovery
alternative and exact accounting. Do not repeat this pile merely to increase
its particle count.


### 12:27 checkpoint — opt-in route workshop (Stage E initial source)

P workshop has separately editable four-gate layouts and optional survey, bounded geometric validation, versioned route save/reopen and fresh native scene reconstruction with actual relocated pins. Original finite terrain, six built-in courses and their records remain unchanged; workshop test drives are unscored. CPU host rules verified two completed edited routes and exact authored post/terrain census. DevRig GPU was occupied; standalone Windows UI and actual solver-backed workshop qualification are pending. Stage E remains open for editable terrain/material/depth controls, actual native drive and honest persistence semantics.

### 13:27 checkpoint — Stage E terrain recipe
Workshop now also has three separately movable, optional finite material/depth regions. Select and resize in the existing overhead authoring UI, choose packed spoil or clay, and save/reopen version 2 (version 1 still loads inert terrain). The actual native scene builder changes grain count/material/depth, retains all pins, and restores exact authored stock. CPU contract used production footprint sampling with native scene records for Ball and Crawler; wet/packed stock 28,636/26,476 and all 5,116 pins exact. The separate opt-in CUDA witness is source-ready, not executed. Next: actual CUDA two-profile encounter and Windows UI, then consider persistent altered-route consequence or slope/start profile authoring only if needed. Stage E acceptance is still open.


### 14:27 checkpoint — Stage E directionally graded loose banks

Terrain patches now support Flat plus four rising profiles, selected with F7. Their actual native loose columns vary from one layer at the low edge to the specified maximum at the high edge; this is not a visual or fixed drive surface. The authored recipe persists orientation in version 3 and reads versions 1/2. All original course logic, existing flat patch geometry, and pinned landmarks are retained. CPU production samplers distinguish each rise and its reversed heading, unlike a flat control; no native settling or GUI claims. Next priority is the remaining ordinary Windows authoring and CUDA two-profile actual encounter/reset, including whether a shaped loose bank survives long enough to offer a meaningful line. Do not mark Stage E complete.

### 15:27 checkpoint - Stage E native editor/graded bank

DevRig SM75 passed the targeted graded clay bank encounter and exact reset for Survey Ball and Marsh Crawler. Both actually encounter clay and a sampled front lip after 65 stationary settle ticks, and change finite stock versus matched idle. The actual Windows editor edit/save/reopen methods preserve the authored graded recipe and refuse invalid edits, with offscreen GDI captures. Existing saved layout protection separately passed. Stage E is not fully complete: actual foreground keyboard/mouse authoring and full sustained edited-course traversal with live material remain unqualified. Prioritize a consequential saved scenario/progression workflow or actual interactive authoring when available; don't repeat the same bank census.

### 16:27 checkpoint - Stage E native recipe recovery ergonomics

Workshop now supports Z/X bounded authored undo/redo, dirty-vs-baseline state, and undo of loading a different saved recipe. Invalid/no-op edits preserve redo; deliberate branch edits replace it; built-in trial and vehicle controls stay separate. Native DevRig editor-method witness verified actual particle positions/material/IDs through undo/redo/save/open and selected crawler profile; host tests verify history capacity and invalid/no-op behavior. No live snapshots or scores are included. Stage E remains open for full edited-course native traversal and ordinary foreground authoring when available.


### 2026-12-31 18:27 — Stage D/E goal separation
Selectable Race (default) and technical Survey objectives share the ordinary same controller, native scene and gates; Survey refuses FINISH until the actual marker is visited. Record history distinguishes course, profile, objective and fresh/retained terrain, so disturbed retries and re-laps cannot replace fresh bests. Full positive and missed-marker/recovery host controller test passed; actual Windows/CUDA technical play remains pending. This is a concrete objective mode and correction to record semantics, not another course or replay/simulation claim.


### 2026-12-31 19:27 — Stage A/B Ridge Buggy arcade corner tool
H rear-tread brake adds a distinct optional high-range handling choice: supported rear tires hold phase while forward momentum decreases and bounded steering assists the turn. The production sampler checks proximity to actual rear three-ring tread geometry (or the native floor), and movement remains kinematic. Existing roster, courses, survey and persistent terrain semantics unchanged. Source/host exact road sample and positive/negative grip-pose controls passed, no Win32/CUDA claim. The next native offscreen qualification did compare matched normal/H turns and matched low-range normal/H controls with sorted real tread particle phase/position, all passed. Release/reset passed; unsupported and deep-wet remain host-only controls. No force feedback or manual play claim. Next: meaningful alternate course handling or hybrid recovery, not repeated corner trials.

### 2026-12-31 21:27 — Stage E author the initial vehicle pose

Workshop adds START placement and eight heading choices as a single
undoable native authored recipe edit. Version 4 stores position/facing;
older recipes retain their exact original spawn. Alternate placement is
conservatively limited to genuinely clear dry authored stock, conservative
clearance for all three vehicle envelopes, active-patch and objective
exclusion. Fresh rebuild/reset translates and rotates the actual held
tire/pad grains and grip pose together, not only a visual chassis.
No persistent wheel relocation is enabled. Original courses, terrain
and scores remain untouched. Linux and Windows CPU source/pose,
ordinary signed-control and saved/history/refusal tests passed; the
Windows CUDA-linked standalone and a distinct actual-native start
witness compiled. Execution awaits the established shared GPU lease;
no live solver/GDI or human input qualification is claimed here.
Stage E still needs native authored-start/reset, ordinary interactive
authoring and a consequential persistent-stock variant where appropriate.

### 2026-12-31 23:27 — Stage E authored route goals

Workshop M now authors optional, mandatory-before-FINISH or FIELD
(after BENCH, before CUT) survey semantics. The saved v5 recipe and
history retain this policy; v1–v4 retain their optional survey and exact
prior geometry. Real ordered movement tests with actual authored static
native stock show early inspection not counted for FIELD, actual CUT
refusal and completed backtrack/rejoin, plus separate unsurveyed-FINISH
refusal and recovery. No changes to physical stock, built-in scoring or
vehicle dynamics; ordinary editor M, native CUDA and rendered proof remain
pending.
