# MUDLARK

**A downhill and cross-country trials game where the track remembers every pass.**

Drive a compact quarry rover across wet clay, loose spoil and packed snow. Pick a line before the wheels dig in, carry enough momentum to get out, and decide whether the tempting shortcut will still exist after you hit it. A second lap can mean following the trench you made or taking the long way around a collapsed shelf.

The first playable target is **Overburden Run**: one short quarry bowl, a safe haul road and a faster cut through a wet spoil bank, with a real displaced rut you can see on the way back. Clear three checkpoints or recover the optional survey marker, then cross the finish. Reset returns the ground as well as the clock.

**Current status:** engine foundation and project plan only. This checkout opens upstream Granularity, not a playable MUDLARK game yet. Granularity already provides GPU sand/snow/mud, animated colliders, bonded fracture and a Vulkan viewer. Drivable handling, traction feedback, race rules and replay are MUDLARK milestones, not inherited features.

- [Game design](docs/MUDLARK-DESIGN.md): vehicle feel, terrain vocabulary and course progression.
- [Implementation roadmap](docs/MUDLARK-ROADMAP.md): native integration, acceptance evidence and handoff.
- [Building and testing](docs/MUDLARK-BUILD.md): Windows, CUDA/HIP and DevRig notes.
- [Engineering journal](docs/MUDLARK-JOURNAL.md): current checkpoint and next concrete task.
- [Original Granularity README](GRANULARITY.md) and [artist guide](docs/START.md): existing editor and tools.

MUDLARK is based on [Granularity](https://github.com/msa206/Granularity), inherited from [Granularity-Hyper](https://github.com/techrote/Granularity-Hyper) at `cbdf62260417525539e553c23d2a40378c68aca9`. Original attribution, source history and [GPL-3.0-only terms](LICENSE) with the stated [linking permission](LICENSING.md) are preserved. See [third-party notices](THIRD_PARTY.txt). Upstream download links are for the simulator, not MUDLARK.
