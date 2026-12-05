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
| `/home/user/OGBox` | `claude/quirky-clarke-cb739s` | `171f860` (#32 and this file) on `8134eb1` (FN), unpushed |
| `/home/user/hx-wt/nv-field` | `fp-work` (local) on `tiers9` (`85239fc3d9`, pushed) | `0021f1326d`: four commits, build FP |
| `/home/user/ogbox-wt/nexus` | `ui-nexus` | `48d3e67` Nexus Core theme (build FO), local only |

## Test builds waiting on the owner

| Tag | What | Question |
| --- | --- | --- |
| FN | Frame generation still guard (PSGopher's) | Do still screens stop shimmering with frame generation on? |
| FO | Nexus Core theme | Does the theme look and read right on the TV? |
| FP | The four tasks below (ZIP sha256 starts `c8dd2e1c82123152`) | `4D530004`: faster in the slow scenes? `4D530064`: the log's "dirty page faults in" lines. Any game: anything worse? The FPS counter in the quick menu (TRIANGLE) |

FP's core is `fp-work`: `c3305bd19c` report submits, `1c547ce0cf` constant generation,
`10442e6384` `cpu_used` expiry, `0021f1326d` the fault diagnostic (take it out once read).
The next tag is **FQ**.

## Open tasks (the owner asked for all four)

1. **`4D530004` (#33), occlusion queries.** Under 20 fps the decoder forces 5,300–6,400
   submits a second for visibility reports (`hle_pbd_idle()` kicks whenever `vis_unsent`);
   at 27–31 fps it is ~20/s. About 0.14 ms of CPU per kick on the decoder and render threads.
   FP: the idle submit at most every 4 ms (`HAKUX_HLE_PB_VISKICK_US`, 0 = as before), the
   rest sent before the decoder sleeps; the stats line's `vis N (kicks M, left L)`. To
   confirm the cause on any build: the line `env HAKUX_HLE_PB_NOVIS=1` in
   `/data/homebrew/PPSA99251/boot.txt` turns the queries off (the owner knows boot.txt).
2. **`4D530064` (#34), write-watch faults.** 100k–160k faults a second (Halo 1: 25k–37k);
   hot pages `0205c000`, `02094000`, `020f4000`, `022f8000`, `021d0000`, `01f2c000`;
   `vb in place 0 copied 33905745`. Find what those pages are and why they stay watched
   (`native/hle/dirty.c`, `hw/xbox/hle/mem/barrier.c`). The old log's barrier first writes
   total only 96,864 and the top page gets ~256/s: the faults are spread over thousands of
   pages. FP logs `dirty page faults in N s: stale / views / lost; first writes by <part>`
   (copied, watch, arm, place, open, keep, src, rt, tex): read which part dominates.
3. **#32, FPS counter in the quick menu.** Done in `171f860` (`quickOptLive`): listed under
   TRIANGLE, written to the global setting and applied at once. Awaits FP.
4. **xbased ports.** Constant generation bumped only on a change (xbased 76bce70; OGBox
   bumps on every word, `pbdraw.c` ~6143) and the render target `cpu_used` expiry
   (xbased b52fcf9; OGBox never clears it, `pbdraw.c` ~161, ~1244). Both ported in FP.
   The core's host tests (36 of 36) don't compile `pbdraw.c`/`pbmode.c`: only the PS5
   build checked these, with no new warnings.

## FP's first log (both titles; analysis in the scratchpad `fp1/`)

- **Both titles' faults are one thing.** The fault lines read `stale` only (`4D530064`
  88k–151k/s, `4D530004` 42k–50k/s); first writes are a handful. D3D's report area is page
  `00060000`; the report gate shuts it, the PS5's 16 KiB host page shuts `00061000-00063fff`
  with it, where both titles keep hot data (`4D530064` reads its cache map to `80061000`),
  and each access there faults and is emulated ("its host page kept closed by a neighbour").
  Test without a build: `env HAKUX_HLE_PB_VISGATE=0` in boot.txt (the gate off).
- **`4D530004`:** report submits fell from ~5,900/s to ~150/s (`left` ~3,500/s), 21.7–30 fps
  in this run. A frame's decoding is still 32–36 ms at ~5,000 tests/s, 33 ms of it "the
  methods between" draws, and the render thread 25–31 ms: the cost follows the tests, not
  the submits. Not known yet: how much is the decoder's 200 us wait for the next push
  (counted as run), the pass each test restarts, or the vCPU held by the faults above.
  The owner's next log has `HAKUX_HLE_PB_NOVIS=1`.

## FP's second log, `HAKUX_HLE_PB_NOVIS=1` (scratchpad `fp2/`)

- **`4D530004`: the visibility tests are not the cost.** 0 tests, and a frame's decoding is
  still 29–36 ms (33 ms "the methods between" draws) at 590–810 draws, render 22–30 ms,
  22–30 fps: as with the tests on. The pre-FP log decodes 930–980 draws in 7 ms at 30 fps.
  What differs in the slow scenes is the methods: per 5 s `0b00` (program words) 46,704
  against 5,804, `1880/1884/18a0/18a4/1964` (immediate attributes) ~31,000 each against
  ~1,100, `17fc` 16,800 against 1,872; ~11 us a method, far above a register write. Only 317
  PUT writes in 5 s, so it is not the 200 us wait. Which method is dear is not known: the
  next build needs the decoder's time by method group (no fix before that).
- **`4D530064`:** unchanged with the tests off (stale 87k–151k/s, 13.8–17.5 fps in the slow
  part, vCPU 54–64 ms): the scout still shuts the report page. `HAKUX_HLE_PB_VISGATE=0`
  is still the test for it.
- FP's report-submit change (`c3305bd19c`) showed no proven benefit: the submits were not
  the cost. Take it out unless a later log shows one (rule: no benefit, out again).

## FP's third log, `HAKUX_HLE_PB_VISGATE=0` (scratchpad `fp3/`): the cause, confirmed

- Both titles hold 30.0 fps in every window in play, `stale` 0/s (`4D530064` at most 113/s).
  `4D530004` decodes 570–720 draws in 5.3–6.4 ms (33 ms with the gate) with 5,000–8,000
  tests a second running; `4D530064`'s vCPU is 31.5–33 ms (54–72 ms with the gate).
- So the report gate on a 16 KiB host page was the whole slowdown in both, the decoder's
  33 ms included; the "decoder by method group" diagnostic is not needed.
- Not built yet (the owner said not to). Proposed for FQ: the gate gives a page up when
  the accesses emulated beside it pass a rate (both titles: 40k–150k/s), so titles whose
  report page has no hot neighbour keep the gate; `c3305bd19c` (no benefit shown) and the
  fault diagnostic `0021f1326d` out. Ask the owner whether anything flickered with the
  gate off.
- **Insignia** (the owner asked): the core has xbased's network code (`native/net`: NAT,
  Insignia's DNS, Kai, LAN) and its Setup Assistant fixes; OGBox greyed the choice out in
  0.0.6 (`05f29b3`, "as asked"; `ogbox_settings.cpp` ~442 and `&& false` at ~1133). It was
  never run on the PS5. xbased since: Online mode turns frame-rate patches, mods, cheats
  and fast forward off (Insignia bans for them, xbased #400), "Open the Xbox dashboard"
  for the account pages (the owner's own `xboxdash.xbe` in the hard disk's C:).

## Waiting on others

- Chihiro plan: the owner's approval.
- `4D570029` report: the reporter's full log with "Always written".
- `4541007B` menu blur: a screenshot and a log.
