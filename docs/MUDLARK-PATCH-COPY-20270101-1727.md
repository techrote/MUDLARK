# Workshop patch recipe copy/paste

Base 006781bc967bf3e52f81cfeca7e52d2e2084417d.

Paused Workshop only: select an active terrain patch and Y copies its authored settings; select another patch slot and U pastes at its existing centre, retaining the original patch. Size, material, depth, oriented profile and footprint are copied together. Pasting validates the entire recipe and is one undo operation; invalid overlap or no clipboard does not rebuild/mutate terrain. Clipboard is session-local, not a live stock snapshot or a saved route field. Existing recipe format, route goals, ranked play and driving are unchanged.

DevRig MSVC 2022 native CPU focused rules --patch-copy PASS; actual generated source terrain retained 1,068/1,068 snow grains, destination gained 1,122 snow grains, stock 27,435 to 27,631, all 5,116 pins and every outside-destination particle exact. Actual profile, invalid overlap, non-mutating source, undo/redo, existing format save/reopen and exact fresh regeneration verified. Full standalone Win32 input/render TU compiled to object; no window launch, GPU execution, CUDA displacement, frame or human play claim. Default rules includes new targeted test. GPU qualification awaits separate authorized availability.
