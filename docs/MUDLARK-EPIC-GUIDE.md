# Autonomous implementation guide — MUDLARK living-terrain epic

The authoritative product direction and staged acceptance are in [MUDLARK-ROADMAP.md](MUDLARK-ROADMAP.md), tracked in [issue #2](https://github.com/techrote/MUDLARK/issues/2), with [draft PR #1](https://github.com/techrote/MUDLARK/pull/1) as the cumulative implementation venue. Execute the roadmap's hourly shepherd guidance and [MUDLARK-JOURNAL.md](MUDLARK-JOURNAL.md) checkpoints. The scope is mechanics, actual physical interactions and active volumes first; keep rendering cheap. Do not substitute cosmetic variants, static stock inflation, more tiny test maps or route replay for this epic.

Every wake:
- Reconcile live branch and unfinished reservation; allocate one focused internal subagent (a second only for distinct non-overlapping useful work), no visible Work/Codex thread, no recursive delegation.
- Start from the largest useful uncompleted vertical slice. Continue through reversible blockers with ordinary source/native checks, maintain a dated WIP receipt, and carry one concrete next dependency into the next wake if incomplete.
- Preserve owner sessions and unrelated queues, use isolated checkout and actual shared GPU lease for native attempts; do not use additional invented resource gates.
- Commit source/test/receipt/docs to the existing draft; verify exact remote fast-forward. No merge, PR-state promotion, public release, owner-build replacement or unrelated changes.
- Record actual evidence and limitations: changed behavior + matched contrasting control, real active and total solver counts, hardware/step/render timing as measured only, source commit. Separate native offscreen from actual interactive play. No repeated exhaustive route testing.
- Use the stage checkboxes below as a coarse progress index; update the journal for finer details and carry the actual implementation checkpoint. Completion is one coherent playable evaluator meeting the staged product outcomes, not an arbitrary number of hours or commits.

## Current checkpoint

- [ ] A — Differentiated roster and control delivery.
- [ ] B — Measured terrain response and meaningful recovery.
- [ ] C — Large native dynamic terrain events and active-volume tiers.
- [ ] D — Arcade and trials authored playable experiences.
- [ ] E — Optional persistent terrain and editable workshop.
- [ ] F — Integrated, qualified, matching-source owner evaluator.

These are deliberately unmarked because this documentation commit does not implement them. The foundation already delivered Overburden/ Terrace/ Frost, native measured kinematic feedback, low range and persistent re-lap. First implementation: Stage A vehicle profile and genuinely distinct working drive/contact behavior, preserving original three starts and existing legacy controller; choose next vehicle and explicit verification based on actual fun and native results. Keep the owner-approved optional persistence and hybrid game direction, and preserve the possibility of focusing the roster later.

## WIP receipt template

- Date/UTC, stage, base and new source/branch, meaningful changed paths:
- Player-visible result and commands/entry point:
- Actual proof, matched contrasting result, hardware and real particle count/activity:
- Observed performance, if measured (distinguish solver vs draw/readback):
- What is not verified / failed attempts / decisions:
- The single next useful dependency or owner question:
