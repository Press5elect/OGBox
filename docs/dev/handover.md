# Handover

Read this before starting any work, and rewrite it every time a test build is made. It is the
state of the work in flight: what is on which branch, which builds wait on the owner, and what
each open task has found so far. Settled facts go into `open-work.md` or `workflow.md`.

## Rules that bite

- Never push or publish without the owner's word, each time. Local commits are fine.
- Title IDs only in commits, notes and comments; no model identifiers in anything pushed.
- Never write "game's own" or "Game's default" in text the user sees.
- Owner uploads and logs stay outside the repository (the scratchpad).

## Trees

| Tree | Branch | State |
| --- | --- | --- |
| `/home/user/OGBox` | `claude/quirky-clarke-cb739s` | `8134eb1` (frame generation still guard, build FN), unpushed |
| `/home/user/hx-wt/nv-field` | `nv-field` (= `tiers9`, pushed) | `85239fc3d9` |
| `/home/user/ogbox-wt/nexus` | `ui-nexus` | `48d3e67` Nexus Core theme (build FO), local only |

## Test builds waiting on the owner

| Tag | What | Question |
| --- | --- | --- |
| FN | Frame generation still guard (PSGopher's) | Do still screens stop shimmering with frame generation on? |
| FO | Nexus Core theme | Does the theme look and read right on the TV? |

The next tag is **FP**.

## Open tasks (the owner asked for all four)

1. **`4D530004` (#33), occlusion queries.** Under 20 fps the decoder forces 5,300–6,400
   submits a second for visibility reports (`hle_pbd_idle()` kicks whenever `vis_unsent`);
   at 27–31 fps it is ~20/s. About 0.14 ms of CPU per kick on the decoder and render threads.
   Next: confirm with a build, then make the report path cheaper.
2. **`4D530064` (#34), write-watch faults.** 100k–160k faults a second (Halo 1: 25k–37k);
   hot pages `0205c000`, `02094000`, `020f4000`, `022f8000`, `021d0000`, `01f2c000`;
   `vb in place 0 copied 33905745`. Find what those pages are and why they stay watched
   (`native/hle/dirty.c`, `hw/xbox/hle/mem/barrier.c`).
3. **#32, FPS counter in the quick menu.** `quickOptAllowed()` in `ps5/src/ogbox_main.cpp`
   leaves out `Section::Interface`; the live change of `show_fps` is already handled.
4. **xbased ports.** Constant generation bumped only on a change (xbased 76bce70; OGBox
   bumps on every word, `pbdraw.c` ~6143) and the render target `cpu_used` expiry
   (xbased b52fcf9; OGBox never clears it, `pbdraw.c` ~161, ~1244).

## Waiting on others

- Chihiro plan: the owner's approval.
- `4D570029` report: the reporter's full log with "Always written".
- `4541007B` menu blur: a screenshot and a log.
