# Implementation roadmap

## 1. Make one actual trial

Preserve Granularity editor and Blender entry points. Add an opt-in game start and a repeatable Overburden Run scene. Start with a fixed-step player-controlled proxy driving the existing interpolated ball path (`SimParams::ballFrom/ballTo`) or an authored mesh collider pose. Clamp and interpolate commands through the worker boundary rather than moving a collider once per rendered frame. Treat this proxy as kinematic; don't market its scripted handling as two-way traction. Add follow camera, ordered gates, clock, optional pickup, out-of-bounds handling and clean retry. Keep authored course dimensions and material setup separate from scoring code.

**Exit:** fresh native launch, steering actually moves the collider, native grains are displaced differently by different lines, one success and one clean reset. Verify that waiting or camera motion cannot score, running gates out of order does not finish, and reset restores both game and solver state.

## 2. Make the terrain push back

Inspect `src/sim.h`, `src/colliders.cuh`, `src/work.cuh` and the existing impulse reader used by `src/bake.cpp`. The solver exposes mesh-collider impulses; confirm which collider types report them and the accumulation time. Compare fixed step measures for hard support, thin loose cover and deep cohesive fill. Start with a single collision proxy and limited impulse feedback before multiple wheels. Keep static hard geometry support separate from solver surface. If reactions lag or jitter, test bounded filtered feedback and asynchronous reductions; don't synchronize to render every vehicle frame or claim the mouse proxy has measured return forces. Keep camera smoothing render-side, and don't change the solver solely to give subjective handling feel.

**Exit:** matched input on hard and soft material produces explainably different motion plus real displaced terrain; repeated inputs are stable enough to play. If full coupling is not viable, keep the best native kinematic game and describe its limitation clearly.

## 3. Build replayable courses, not isolated physics demos

Introduce a visible second-lap consequence, a clean alternate line, one fracture-derived shortcut, and a distinct wet or snowy course. Make vehicle tuning and terrain stock data-driven. Record input/configuration and seed for restart-based attempts; upstream Timeline playback is not in-place branching or a deterministic game ghost. Before showing ghosts, test replay tolerance on the same build/GPU and label limitations.

## 4. Qualify and package a Windows evaluator

Use GTX 1650 Super at a modest starting physics budget, roughly 50k native particles where justified. Report observed frame/step time and memory; render upres separately from genuine physics fidelity. Look at game camera before and after a meaningful terrain event. Verify untouched editor path at the integration boundary; use targeted contact, gates, reset and game-entry checks. Ship a portable candidate with exact matching source and notices when there is a real playable milestone, not a plan-only bundle.

## Hourly implementation handoff

One focused author owns a game milestone at a time. Start from the latest remote game draft and last verified journal entry in an isolated checkout. Leave stock editor and upstream attribution intact. Prefer progress on the largest useful playable tranche over more planning, repeated route runs, or superficial metrics. Keep one cumulative draft PR with small coherent commits; no force push or merge. Use a native trial, not mock screenshot logic, to qualify new behavior. Preserve any independently useful checkpoint across wakes, and record what was not exercised. Separate genuine runtime blockers from improvements that can proceed while a device is busy.
