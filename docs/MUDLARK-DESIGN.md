# MUDLARK game design

> Foundation notes. For current owner-approved hybrid arcade/trials, vehicle experiments, larger active physical terrain, optional persistent mode and workshop direction, follow [the current epic roadmap](MUDLARK-ROADMAP.md) ([issue #2](https://github.com/techrote/MUDLARK/issues/2)). The original player loop and terrain evidence below remain useful, not the complete new scope.


## What makes it a game

**Read the surface, commit to a line, recover when it changes.** The player should anticipate how the darker clay patch, exposed rock, compact track or loose bank will change the next steering decision. Displacement must be real solver state. A skin decal on an unchanged bed is not a rut, and a pre-timed sink is not bogging.

### Overburden Run

Start on a hard bench above the spoil bowl. Survey stakes mark ordered checkpoints, not a prescribed route. The broad packed road is predictable; the inside bank saves time but is loose enough that a fast cut can erode the return line. A short surface crossing makes you turn around and see your actual previous track. An optional marker gives a reason to risk the bowl on a slow run. Finish evaluates crossed checkpoints plus elapsed sim time and whether the optional marker was collected. Going out of bounds or getting stuck offers a quick restart; do not silently teleport over a failed crossing.

Make a dramatically different control pass possible without adding unrelated systems: lose speed in deep material and steer out, or take the hard side deliberately. Start with a controllable rolling sphere if that is the quickest honest slice, then test wheels or a rocker rover after the feedback proves useful. Keep basic throttle/brake/steer and a restrained chase camera. Show available grip through grounded vehicle motion, material spray and pitch; use a HUD only for controls, split, checkpoint and recovery cues. Avoid a stat-heavy simulator menu.

### Terrain vocabulary

| Surface | Decision | Evidence to look for |
| --- | --- | --- |
| Packed dry spoil | Fast and steady, but a steep shoulder sheds under a hard turn. | Distinct tracks and particle travel where the player goes. |
| Deep wet clay | Read the edge, keep rolling, steer back to firm ground. | A visible rut and measurable slowing once contact feedback exists. |
| Loose snow over rock | An earlier track can expose a better line or dig a trap. | Persisted displacement after one traversal, reset restores field. |
| Brittle crust or quarry berm | Break a deliberate shortcut, or preserve a shelf for lap two. | Native bond break; a different opening, not a scripted door. |

Future playable areas: **Frost Switchback**, where two lanes react differently under braking; **Clay Sump**, where crossing speed competes with recovery margin; **Spoil Quarry**, where reshaping the inner bank trades one lap against the next. Each is a hypothesis until the native engine makes it fun. Make landmarks and surface changes readable with mineral color, worked metal, scored haul-road surfaces and grounded daylight. Leave a strong silhouette for the vehicle; avoid a bland grey lab with duplicated ramps.
