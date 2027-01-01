# Three-stage Field Circuit

Optional standalone game mode on the exact ef1e8ef7c1c619f513fa33c71020ab4cb8474d3a base. Press N outside Workshop to start from fresh terrain in the original Survey Ball. Stage 1 is Overburden Race, Stage 2 is Terrace Survey (actual blue survey marker required), and Stage 3 is Frost Race. Enter starts each stage; N after an actual finish advances to a fresh next course. All three valid stage times accumulate exactly in the session-only circuit result. Ordinary per-course local records continue to use their existing keys and rules. No new record schema or fabricated award. A failed stage cannot be retried for a clean circuit; N or R starts the entire circuit from scratch. Changing course, entering Workshop or selecting a vehicle exits the circuit. R outside the circuit remains the original fresh reset. Goal toggle and retained re-lap/retry cannot bypass the fixed expedition.

DevRig MSVC native CPU test --circuit actually drove the existing Trial controller using measurements of each original authored scene's static particle stock:
* Overburden: 26,683 stock, 4/4 gates, optional survey not collected, 439 ticks.
* Terrace: 26,863 stock, 4/4 gates and required survey collected, 665 ticks.
* Frost: 31,814 stock, 4/4 gates, optional survey not collected, 207 ticks.
* Total 1,311 ticks (21.850 seconds). Exact cumulative clock and existing per-course record admission, stage order, no repeat credit, retained/workshop/wrong vehicle/wrong course/wrong objective/failed/unfinished/missing trace, required-survey negative, fresh restart and exit passed.

The complete Win32 gameplay/render translation unit compiled in native MSVC; no GPU or desktop was opened. GPU shared owner use was still present (13–14%, >2 GB). This is a production controller and authored snapshot witness, not actual dynamic CUDA terrain, rendered UI or human play. Next exact qualification should execute the N/Enter/finish/N stage sequence with live native grains and inspect the HUD. Do not duplicate prior route-only tests. Physical coupling, course data, gate/traction law, scene builders and stock editor remain untouched.
