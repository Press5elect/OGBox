# Handover

Read this before starting any work, and rewrite it every time a test build is made. It is the
state of the work in flight: what is on which branch, which builds wait on the owner, and what
each open task has found so far. Settled facts go into `open-work.md` or `workflow.md`.

**Never delete this file or empty it**: rewrite it in place (old rows may be shortened, not
dropped while their work is open). The PC tests fail without it (`tests/run-pc-tests.sh`). Commit
it with every rewrite and push it with the work it describes: work that lived only on a machine
was lost twice when the machine was replaced (GE/GF's commits, then `wg-defrag`, `wg-hotblock`
and `ui-nexus`).

## Rules that bite

- Never push or publish without the owner's word, each time. Local commits are fine. Except: every
  handover rewrite, with its work, is pushed to the work branch at once (the owner's standing word).
- Title IDs only in commits, notes and comments; no model identifiers in anything pushed.
- Never write "game's own" or "Game's default" in text the user sees.
- Owner uploads and logs stay outside the repository (the scratchpad).
- Never ask the owner for boot.txt lines: every switch a test needs is a front-end setting.

## Trees

| Tree | Branch | State |
| --- | --- | --- |
| `/home/user/hakux-native` | `wg-next` (**pushed**, the owner's word) on `ab9a6c2544` | `f1a9b60114`: `4B4E0034`'s stripes and dark rectangle while attacking (section "Build KD"); in the work branch's `ps5.patch` since `7ff34ef` |
| `/home/user/OGBox` | `claude/quirky-clarke-cb739s` (pushed) | Nothing local waits. **`main` is `70a535a3bd94` since 2027-01-02 (the owner's word): `4B4E0034`'s fix (build KD, confirmed on the console); merged into the work branch. Its `ps5.patch` is core `main-perf` `192e7290f7` (local branch: `tiers22` + `f1a9b60114` picked), which is `wg-next` without `c0e4e39fc3` (disc drives); cut `tiers23` from it for 1.1.10. The work branch's `ps5.patch` stays `wg-next`'s: at a merge of `main` keep the work branch's.** Before it, the same day, `e93a78f88c73`: **`4B4E001F.1`'s four mods (`c8e64e525450`, confirmed on the console) and games named where new mods are announced (in KD). Before it, 2027-01-01, `2e357e9db6fb`: `4D530031.5`'s three mods on top of 1.1.9 (`8966815dcaf3`, tag `v1.1.9`). 1.1.9 is build KC's work, core `tiers22` = `65b48afe45` (both pushed); published and read back (section "Release 1.1.9").** New core work still goes on `wg-next` (it has the disc drives). Before it, 2026-12-31, `f7683c4cb795`: build JY's `55530041.2` work. Its `ps5.patch` is core `wg-perf` `4b680f93ba` **without** `c0e4e39fc3` (disc drives; that and `ps5_drive.cpp` are only on the work branch): `c9c6d4fb1a` with `e571f27463`, `7599a69c1c`, `c48cc3f23f`, `4b680f93ba` cherry-picked, local branch `main-perf` `c996cee56f`; `tiers22` for the release is cut from that. The mix builds for the console (0 errors, not run there) and passes main's 16 PC groups. The work branch's `ps5.patch` is core `wg-next` `be89c0348d` (pushed; section "Build KA"; since `cfd262a` it is `ab9a6c2544`, `wg-next`'s newest, pushed: section "Build KC"), two commits on `24cbd5662f` = `main-perf` with `c0e4e39fc3` (`2d90b1d270`) and the stand-ins off on top (pushed): **new core work goes on `wg-next`**, since `hakux-patch.sh` refuses `wg-perf` after main's patch. Before it, 2026-12-30: build JU's work, one commit, "OGBox 1.1.9: shaders without hitches ...", `ps5.patch` from core `wg-shaders` `c9c6d4fb1a`, without `4B4E001F.1`'s mod (on the work branch, waits for the owner's test). Before it: **1.1.8 is on `main` (`82dac73b7e7b`, core `tiers21` = `e40259ca63`, both pushed) and published on 2026-12-28; the download is identical to our build**: `dist/release-v1.1.8/OGBox-v1.1.8.zip`, sha256 `ea1e5c3edd2a6c3f14b9eedf9f098b65f63b8602f5d60c17d74d3d15030835d2`, identity `f019d65fb6d49165`, without `4B4E001F.1`'s mod (local commit, waits for the owner's test). The tag `v1.1.8` is on that commit. Before it: 1.1.7 is published (open tasks). Its files are build JM's (confirmed on the console), and the three `4D4A0009.1` frame rate mods. Fixes to come go under the changelog's 1.1.7 entry. `main` is at `df88583feddd`, the 1.1.7 release commit; the work branch has only the notes and this handover beyond it. In it: `f940679` (build JN: `ps5.patch` from core `wg-iy` `d9deb92d37`, its changelog entry) and build JO: the Mesa patches `0027`-`0029` (`7f3b620`) and `a6acce5` (`ps5.patch` from core `wg-iy` `44dd5558d3`, its changelog entries; section "Build JO"). Below: `0ac37c7` (build JM): `ps5.patch` from core `wg-iy` `1a62fe11c5` ( `4541007D`'s lamps, and build JL's #72, `43430001`'s shadows and `4D570002`'s width). Below: `13aa19e` (build JK: `ps5.patch` from core `wg-iy` `83ae3ce602`, logging only; section "Build JK"). Below: `1daba04` (build JJ, version 1.1.7: `ps5.patch` from core `wg-iy` `956ba6ae19`; section "Build JJ"). Below: `main`'s `b192948618ac` (1.1.6, #68) merged in, the notes' build versions on top. Below: `c1d81fd` (build JI: sticks inverted left and right) on `main`'s `9dccd056b245` (#66). Below: `0af2732` (build JH, version 1.1.6): `ps5.patch` from core `wg-iy` `d4544e4898` (section "Build JH"), above `main`'s `a7cb263ac9a4` (1.1.5) merged in and the notes' build versions. Below: `94ccdf9` (build JG: `ps5.patch` from core `wg-iy` `712907a43c`; section "Build JG"), above `3ab9b32` (build JF: `ps5.patch` from core `wg-iy` `3f67116cab`; section "Build JF"), above `5092340` (build JE: `ps5.patch` as in JD; section "Build JE"), above `48df4c2` (build JD: `ps5.patch` from core `wg-iy` `289ce91431`, RTE `d2eada5023`; section "Build JD"), above `b68230c` (build JC: `ps5.patch` from core `wg-iy` `1f554e4f07`, RTE `d2eada5023`; section "Build JC"), above `cc60f4d` (build JB: `ps5.patch` from core `wg-iy` `16e3fa2657`; section "Build JB"), above builds JA (`b159c59`) and IZ (`6094ffe`), on `8dd8c48` (build IY, version 1.1.5: PAL 60 Hz on, the IPS reader; `ps5.patch` from core `wg-iy` `073d718938`; section "Build IY"), on `b401d51` (build IX: `ps5.patch` from core `wg-chihiro` `5a64834666`, a front buffer no longer carried on into the back buffer after it; section "Build IX"), on `1b3a7a9` (build IW: a Chihiro game's own settings key, no Insignia for it; section "Build IW"), on `1901efa` (a GD-ROM without its key says so), on `77be25f` (build IV: Chihiro light guns, the review's fixes, `ps5.patch` from core `wg-chihiro` `41f788bfde`; section "Build IV"), on `e742482` (build IU: Sega Chihiro games, `ps5.patch` from core `wg-chihiro` `5eac3b916e`; section "Build IU"), on `f2963ae` (the handover after PR #57). Earlier: `29d4055` (build IK, **confirmed**: `ps5.patch` from core `wg-hw` `5e408ba52e`: MSAA leaves swizzled targets at 1x), on `63897c8` (the 1.1.2 notes), on `082f9a1` (settings not rewritten when unchanged), on `654841e` (build IJ: the third review's fixes), on `ae0af2c` (build II: the controller picture in the smaller pad's shape), on `897555c` (build IH: the What's New page from the shipped changelog, the second review's fixes), on `72f9d94` (build IF: the quick menu's fixes), then `e7b79a8` (build IG: Apply worked out from the run's starting values, Restart asks) on `fd13e0e` (build IE: the settings regrouped, the review's fixes and dead code; section "Build IE's review: left open"). **1.1.3 is published** (2026-12-12; read back: tag `v1.1.3` on `de3f3ef`, the ZIP's digest is the notes' `eb4915e7...`, the downloaded ZIP passes the release check (224 files, 321 entries), the body is `docs/releases/v1.1.3.md` (CRLF, one blank line more), no game named). It was prepared so: core `tiers16` = `9c8968da09`; PR #56 squash-merged as `de3f3ef`; release build identity `48a8f501107073df`. **1.1.4 is published** (2026-12-17; read back 2026-12-24: tag `v1.1.4` on `16aaf98`, the downloaded ZIP's sha256 is the notes', it passes the release check (228 files, 332 entries), the body is `docs/releases/v1.1.4.md` with one blank line more). It was prepared so: core `tiers17` = `5a64834666` (pushed); PR #60 squash-merged as `16aaf98` (CI green); release build identity `8fb9f03927e7355b` (clean); the release check passes (228 files, also on the unpacked ZIP); ZIP `dist/release-v1.1.4/OGBox-v1.1.4.zip` sha256 `64b5898766118ad7545221f773efc630e17a2f8f33a5da9b1371e9d3a421dddf` (332 entries, the startup video in); notes `docs/releases/v1.1.4.md`. Before it: main `1ac57a6` (PR #59: `4D530036.1` 60 and 120 fps mods, confirmed), `0d1369d` (PR #58: Sega Chihiro, IX). Earlier: **Main was `9570931`** (PR #57 squash-merged, CI green, the owner's word): 60 fps mods `ps5/mods/4D53002A.4/60fps` (the device's present interval ONE_OR_IMMEDIATE at `0x1ECB9B`; the game measures its frame time) and `ps5/mods/584C8014.70/60fps` (`584C8014` is the disc's start program; the mod patches `[forza.xbe]`, title `4D53006E` version 70: one vblank a frame at `0x554F24`, the race's timing mode 2, a fixed 1/60 s, at `0x22C684`), both **confirmed** on the console, in `game-fixes.txt`. Main's tree is the work branch's (merge `b3fbb46`). `42530007` does not start: **its disc image is damaged** (section "`42530007`: the sound library's effect data written out of RAM"). **1.1.2 is published** (2026-12-11; read back: tag `v1.1.2` on `92203f7`, the ZIP's digest is the notes' `ab9b6e62...`, the body is `docs/releases/v1.1.2.md` unchanged, the downloaded ZIP passes the release check, 222 files). 1.1.2 was prepared so (the owner asked for the release): core `tiers15` = `38d3638cc0` (pushed; the commit IC to IJ ran), version commit `21d465e`, PR #53 squash-merged as `92203f7` (CI green); release build identity `8cbd271f61186705` (clean), release check passes (222 files, also on the unpacked ZIP), ZIP `dist/release-v1.1.2/OGBox-v1.1.2.zip` sha256 `ab9b6e62a96db54d853f4a6eeed716df8083e0cb465802718a6f0c9eada1dfd5` (319 entries, intro video in), notes `docs/releases/v1.1.2.md`. Waiting on the owner to create tag `v1.1.2` on `92203f7` and publish; then read it back. **1.1.1 is published** (2026-12-10; read back: tag `v1.1.1` on `7a8f02d`, the ZIP's digest is the notes' `da3e2292...`; the body is `docs/releases/v1.1.1.md` with two small edits by the owner, no game named). Earlier: **HV merged to main** as `9074a43` (PR #49, CI green, the owner's word; branch `claude/hv-main-1796895259`: main's tree is the work branch's at `e1d42bf`, `game-fixes.txt` current; main's `ps5.patch` is core `wg-hu` `9d5be75d8a`). Before that: At main `d389d49` (**1.0.9 merged**, PR #43: GS, GT's timing lines, GU with the switch on by default, the version) + the 1.0.9 notes, this handover, `bbe911a` (build GV: Auto language follows the PS5's system language), `45c10b1` (the game page's Language row), `3bc7de0` (`ps5.patch` from core `wg-lrimg` `c68e2fc386`; build GW, **confirmed**), `ea49428` (the open dashboard; build GX) and its revert `4a329b8` (the owner decided against bundling the dashboard), `df877d3` (`ps5.patch` from core `wg-lrimg` `90e967d864`; build GY), `84b78d2` (`ps5.patch` from `89950c0abc`; build GZ), `dbbef4f` (`ps5.patch` from core `wg-xba` `8929dfba9f`; build HA), `39e4925` (`ps5.patch` from core `wg-xba` `898d99fb31`; build HB), `dbcf0aa` (`ps5.patch` from core `wg-xba` `aab4971355`; build HC), `f77d01d` (`ps5.patch` from core `wg-xba` `23dbbca670`; build HD), `1cd86f0` (`ps5.patch` from core `wg-xba` `e10d638af7`; build HE), `43033ca` (mods `4D53004B.5`: 60 fps and a sharp picture; build HF, core as HE), `dcd2969` (the MSAA setting, `ps5.patch` from core `wg-xba` `52f72ad12f`; build HG), `457b9b4` (full LTO at -O3 by default, clang 20; build HH); build HI: the same with RTE, now cloned again). `041602d` (the sharp picture mod: no device reset during loading; build HJ). `072e765` (frame pacing on a 120 Hz screen, the frame-to-frame counter; `ps5.patch` from core `wg-xba` `06ea993574`) and `9c87aea` (the sharp picture mod: the linear two-sample filter); build HK. `eacd862` (`ps5.patch` from core `wg-xba` `fffb758d64`: a cache drive's file closed without the sync, after xbased); build HL. `e73dff8` (full LTO: every C and C++ part as bitcode, the five ports built from their sources); build HM. `528b4e9` (`ps5.patch` from core `wg-xba` `9c856c41fa`: a host write's counts stop at its bytes); build HN. `97b6012` (`ps5.patch` from core `wg-xba` `456f39b9f5`: a commit short of RAM takes back the pages over the stacks); build HO. `d6c50ef` (`ps5.patch` from core `wg-xba` `141f1e8e6d`: a thread's stack with RAM short goes without the pages over it); build HP. GW is **merged to main** as `128dbda` (PR #45, CI green; branch `claude/gw-main-1796758600`: GW's three commits on main, `game-fixes.txt` current, the handover and the 1.0.9 notes). Main's `ps5.patch` is core `wg-lrimg` `c68e2fc386` (GW) |
| `/home/user/hakux-native` | `wg-perf` (**pushed**, the owner's word) | `4b680f93ba`: no MSAA with the GPU's own depth (section "Build JY") |
| `/home/user/hakux-native` | `wg-perf` (**pushed**, the owner's word) on `wg-disc` `c0e4e39fc3` | `7599a69c1c` and `e571f27463`: `55530041.2`'s decoder (section "Build JV") |
| `/home/user/hakux-native` | `wg-disc` (**pushed**, the owner's word) on `wg-shaders` `c9c6d4fb1a` | `c0e4e39fc3`: small synchronous reads wait on the reader thread when the disc is in a drive (section "Disc drives") |
| `/home/user/hakux-native` | `wg-shaders` (**pushed**, the owner's word for each of its shader stages) on `wg-rights` `e40259ca63` (= `tiers21`) | `c9c6d4fb1a` and `e84f8600a6` (pushed, build JU): `4D5300D1.1`'s first start, and stand-in kinds for MSAA (section "Build JU"). Below them `860b8642ad` (pushed, build JT): the common stand-in kinds made at every title's start (section "Build JT"). Below it `bc7fd4f6f8` and `f53162a01d` (pushed, build JT): the instructions a page reached by emulation didn't take (cvtsi2ss, multiplies, divides, shifts, SETcc, CMOVcc, REPE CMPS, ...) ended a title; `4D5300D1` without its game fix did so at each start (`tests/x86emu`, 148 kinds against the processor). Below it `62ac76d27a` (build JS): stand-in shaders (section "Build JS"). Below it `d6ba7e1780` (halves), `1d14dcea9c`, `b941f738f3`, `ddcb882f30` and `e8d3aa434b` (`4D5300D1`, `4D53000D`) |
| `/home/user/hakux-native` | `wg-iy` (**pushed**, the owner's word; `tiers19` = its `d4544e4898`, `tiers18` = its `712907a43c`, both pushed) on `wg-chihiro` `5a64834666` (= `tiers17`) | `44dd5558d3` (build JO): targets' images reach each other and vertex arrays on the GPU (section "Build JO"). Below it `d9deb92d37` (build JN, pushed): colour words reach a depth buffer at its first use (section "Build JN"). Below it `1a62fe11c5` (build JM): a D24 shadow buffer's r past 1e7 (`4541007D`'s lamps). Below it `dec3934ddf` (build JL): an SD mode's width from its word (`4D570002`). Below it `45f64fcc75`: blits into a depth buffer (`43430001`). Below it #72's two fixes, `724f4a874a` and `4b8fab61cf`, and the colour watch out again, `8db3f2fbe8` (section "Build JL"). Below it `83ae3ce602` (build JK, logging only): the colour watch. Below it `956ba6ae19` (build JJ): a memory query past the last user address refused (section "Build JJ"). Below it `d4544e4898` (build JH): the display's period at 60 Hz (section "Build JH"). Below it `712907a43c` (build JG): a string copy out of a frame's memory (section "Build JG"). Below it `3f67116cab` (build JF): a draw on its own target that samples it at other places (section "Build JF"). Below it `289ce91431` (build JD): settings changed while a title runs; below it `d64af9dda0`: the screen's edge with MSAA, xBRZ's own size (section "Build JD"). Below it `1f554e4f07` (`bd3999a253` + its missing include): xBRZ tile by tile (section "Build JC"). Below it `16e3fa2657`: the same edges half a pixel inside (section "Build JB"). Below it `987b4bc9c7`: point-sampled edges with MSAA (section "Build JA"). Below it `1c9ecf5f8d` (build IZ): three fixes (section "Build IZ"). Below it `073d718938` (build IY): the console differences in sound, picture, kernel and memory (section "Build IY"). `ps5.patch` on the work branch holds it all |
| `/home/user/hakux-native` | `wg-chihiro` (local, not pushed: no word for it) on `9c8968da09` (`tiers16`'s successor; the local `tiers16` ref is stale at `5e408ba52e`) | `5a64834666` (build IX: a colour target carries on through adjacent blocks only up to a target starting there). Below it `41f788bfde` (build IV: GD-ROM CHDs, 128 MiB in the GPU, `nc_jvs_kind`, the review's fixes). Below it `5eac3b916e` (build IU): upstream xbased 1.3.8's `native/arcade` and its core hooks (section "Build IU") |
| `/home/user/hakux-native` | `wg-hw` (local, not pushed; `tiers16` = its `5e408ba52e`, **pushed**) on `tiers15` | `5e408ba52e` (build IK): MSAA leaves swizzled targets (render-to-texture, never the frame shown) at 1x, counted in the MSAA log line. Below it `38d3638cc0` (= `tiers15`, builds HW-IJ and 1.1.2): the draw log gives a small draw's vertices, the viewport's constants and the stages' filters |
| `/home/user/hakux-native` | `wg-hu` (**pushed**, the owner's word) on `wg-ht` | `9d5be75d8a` (build HV): MSAA resolves a surface once, when something other than a multisampled pass on it next uses it, instead of at each pass's end |
| `/home/user/hakux-native` | `wg-ht` (**pushed**, the owner's word) on `wg-hs` | `82ff9d9fe3` (build HU): at a render scale the swap leaves out the right and bottom scale / 2 image pixels the position shift leaves uncovered (issue #48) |
| `/home/user/hakux-native` | `wg-hs` (**pushed**, the owner's word) on `wg-hr` | `446f202854` (build HS): a scatter-gather page past the guest's GP/EP table is skipped (read gives zeros, write dropped, logged once) |
| `/home/user/hakux-native` | `wg-hr` (**pushed**, the owner's word) on `wg-shark` | `afc075b4fe` (build HR): per-title drive time, `5343000E`'s pending writes, `41560058`'s bytes logged, two small checks |
| `/home/user/hakux-native` | `wg-shark` (**pushed**, the owner's word) on `tiers13` | `fbc2c3f69a` (build HQ): the sharkusk/hakuX ports, seven commits (HQ's row) |
| `/home/user/hakux-native` | `wg-xba` (local, not pushed) on `wg-lrimg` | `141f1e8e6d` (build HP: a thread's stack with the title's RAM short goes without the pages over it, giving back others' if it must) on `456f39b9f5` (build HO: `commit` takes back the pages over the threads' stacks when they make up a shortfall, after xbased #578) on `9c856c41fa` (build HN: `hle_va_store` counts each page's own bytes of a host write; test `tests/coh16k` W1) on `fffb758d64` (build HL: a cache drive's file closed without the sync) on `06ea993574` (build HK: `nc_dev_nv2a_display_hold`, a pickup within k - 1 panel periods of a locked vblank leaves the new frame for the next) on `52f72ad12f` (build HG, see HG's row: MSAA) on `e10d638af7` (build HE, see HE's row) on `23dbbca670` (build HD, see HD's row) on `31418f022e` on `aab4971355` (build HC): hakuX PRs #50 and #51 (see HC's row) on `898d99fb31` (build HB): `wg-xbg2`'s 23 graphics fixes (xbased 1.2.25-1.3.0, see HB's row) on `8929dfba9f` (build HA): 21 commits, fixes after xbased 1.2.15-1.3.0. Core (from `wg-xbk`, worktree scratchpad `wt-xbk`): `7ccb498ff9` disc open under a missing folder, `4dba9f10ab` pool's large blocks, `f54e89958c` cache-drive free space, `52d764cba5` empty extensionless disc entry, `fcaaaa1fa1` closed events/semaphores/mutants/threads freed (every game: watch for use-after-free), `9078ad5620` NtProtectVirtualMemory's range, `bcb3d1463b` launch data at a disc boot, `a3bc6c549e` 4D4A000C boot fixup, `32a7c9a7b7` time zone EEPROM offsets, `45d5150607` names cut to 42, `f09309f38b` SMC reset register, `d7fb233e92` page tables' self-map, `8929dfba9f` `nc_kernel_title_id`. Not taken: `9e9d85d59f` (a per-title widescreen override: the player's setting, and the game could save it). Graphics (from `wg-xbg1`, worktree `wt-xbg1`): `01d75b8e8c`, `eabcec6e93`, `09985eb86c` (vertex arrays over drawn memory: may add waits), `3dbf3bad16`, `1888e332cb`, `56b39c6450` (cube join, depth at the view's scale), `ccfc00e422`, `c3cd296164` (their state cleared per XBE). Linux: xboxrun links (`-DNC_STATE_SIZES_OFF`: this host's `NcFile` is 8 bytes larger than the PS5's), ob and write-behind tests pass, 35 HLE host tests pass, `584C0001`'s XBE boots to the same point as before |
| `/home/user/hakux-native` | `wg-lrimg` (local, not pushed: no word for it; its changes are in the work branch's `ps5.patch`) on `tiers12` | `89950c0abc` (build GZ): an XBE switch in process waits at most 3 s for the title reset's GPU fence (`hle_tl_wait_until`), then relaunches the process. Below it `90e967d864` (build GY): a third XBE entry/thunk key pair (`E682F45B`/`46437DCD`), tried after retail, debug and plain; test `test_alt_keys` (8 of 8 in `test_xbe`). Below it `c68e2fc386` (build GW, confirmed): at a render scale every position moves so a guest pixel's centre is its block's first image pixel's; lookups of scaled surfaces follow; the readback at an exact scale takes each block's first pixel by image copies (a forced 32-bit target: copied, then blitted 1:1). After hakuX-lr `99535239d3`, without its point-sampled branch (the core has no point-sampling flag). Host tests: 33 of 36 pass (`test_vkcompat`, `test_texup`, `test_texbc` need Vulkan headers here), all 76 dumped shaders compile (glslang) |
| `/home/user/hakux-native` | `tiers12` = `wg-inplace` (**pushed**, the owner's word, with `wg-glow`; the repository is now `Press5elect/hakuX-native`, the old address redirects) on `wg-glow` `734d3bbf47` | `d2dcec7e18`: the push-buffer line's counts from 0 for a new decoder. Below it `5067261a20` (build GU): `nc_core_reboot`, the guest's XBE switch in process behind `NC_XBE_INPLACE=1` |
| `/home/user/hakux-native` | `wg-glow` (local, not pushed: this session's GitHub access is OGBox's; main's `ps5.patch` is made from it) on `0da5553` | `734d3bbf47` (build GR): signed target channels filtered in signed space, the glow rule on by default. Below it `b1d79a904c` (build GQ): `NC_HLE_GLOWRULE`, `target made:` / `target read:` logging above 1x |
| `/home/user/OGBox` (second line of work) | `claude/vigilant-dijkstra-wadihm` (pushed, the owner's word) | `7fe056d` (build IQ: xBRZ for pixel art and text, Save textures as one setting; section "Build IQ"), on IP's `d8204e9`. Main 1.1.2 (`7b4ae08`) merged in, + FSRCNN and 6x texture upscaling (build IK: the filter choice, the 6x choice, RTE pinned at `065ef4e65f`; section "Build IK") + `e0cd77e` (build IL: Texture upscaling work, `ps5.patch` from core `351a56fe93`; section "Build IL"). GP (FSRCNN on 1.0.8) **confirmed** on a console |
| `/home/user/hakux-native` | `claude/vigilant-dijkstra-wadihm` (pushed through `9c8968da09`, the owner's word) | `9c8968da09` (build IQ): `NC_HLE_RTE_PIXELART`, xBRZ for point-magnification stages (section "Build IQ"). `123deac756` (build IP): saved textures (section "Build IP"); `79e26c56e9`: esr's cost until learnt 25 ns. `9b637cec3d` (build IO): `up_esr`, Real-ESRGAN spread over frames (section "Build IO"). Earlier: `351a56fe93` (build IL): texture upscaling after the frame, `NC_HLE_TEXUP_SIDE=1` (section "Build IL"). Below it `68982d824d` (build IK): texture upscaling 6x (section "Build IK"). Below it `7ea50b9a8a`: `tiers16` (`5e408ba52e`) merged with `ffa409f` (`fsrcnn` among `NC_HLE_RTE_ALGO`'s names in the log lines). Below it `0da5553`: the Xbox Live Communicator (`native/dev/xblc.c`) and isochronous TDs in the OHCI, USB state v2 (build GO; `ps5.patch` on the work branch is made from it, since `ps5/cmake/hakux.cmake` names `xblc.c`). Below it `f6aba00`: a state's load puts back only the config area's cache drive table, never the console's Xbox Live accounts (`native/state/cache.c`, `tests/statecache`). Below it `ee445cb`: hard disk files parked past 128 open (`native/kernel/io_hostfd.h`, test `tests/native/linux/hostfd.c`; issue 37). Below it `af3951a`: texture upscaling's images made by RTE under `HLE_RTE` (`hw/xbox/hle/vk/draw.c`, `native/cmake/hle.cmake`); DXT slots' LOD shift read from `p->shift` (was an uninitialized local). Not in ps5.patch on main; GJ swaps it in |
| `/home/user/RTE` | `main` and `claude/vigilant-dijkstra-wadihm` (both pushed at `16538855aa`, the owner's word) | `16538855aa` (build IQ): xBRZ 1.8 (`Algo::Xbrz`; section "Build IQ"). `0eb75f7` (build IO): Real-ESRGAN, its weights, shaders and the network in steps (section "Build IO"); `3443498`: the README on the BC test and old lavapipe. Earlier: `cbd1970`: FSRCNN (step 5); `e3bcec4`: 6x; `065ef4e`: the README on Crux2's adapter. OGBox main pins `13fefc06f3`; the work branch (`claude/vigilant-dijkstra-wadihm`) pins `16538855aa`. `fetch-rte.sh` fetches from GitHub (`RTE_MIRROR` for a local clone) |
| `/home/user/hakux-native` | `wg-tu` (pushed) on `wg-sharp` (`80eabc096d`, pushed) | `c3b1425fa1`: a title update's XBE found under its own title ID; `ufind`/`ucount` manifest lines applied to it. `ps5/patches/hakux/ps5.patch` on main is made from it |
| (lost) | `wg-defrag`, `wg-hotblock`, `ui-nexus` | Local only on a replaced machine, gone: `d1dc9ce009` (a defrag blit fix, never tested), `4b34329ba4` (build FX, no benefit shown), `48d3e67` (the Nexus Core theme, build FO, never answered). Rebuild only if asked |
| hakux-native | `fq-work` (pushed, `4dbb4dab98`) | FQ to FT's core, superseded by `wg-sharp` |

`fq-work` = `fp-work` + reverts of `0021f1326d` (diagnostic) and `c3305bd19c` (report submits:
no benefit shown) + `b8eac0e231` (the report-beside fix). So FQ's core carries `1c547ce0cf`
(constant generation only on a change) and `10442e6384` (`cpu_used` expiry), the xbased ports.

## hakuX-lr (portare-ch/hakuX-lr), read 2026-12-08

Master `5ad0326df0` (0.39.1), 189 commits since 2026-11-11; clone in the scratchpad `lr/hakuX-lr`, per-commit overlap with the core in `lrcheck.txt` (lines of each commit already in hakux-native). Nothing imported yet. Candidates:
- **Apply cleanly to `tiers12`**: `33332061b2` (a flip shows the newest waiting swap at the flipped address, not the oldest; their measurement: swap-to-flip 43.7 -> 19.2 ms in one racing game, 31.5 -> 16.2 in another, frame rates unchanged; the core still takes the oldest, `pbdraw.c` `hle_pb_flipped`). `f449adf6c0` (the dirty-page scans skip eight unchanged pages per read; they measured 15% of the decoder on ARM64, about 1% on AMD64, so a small gain on the PS5).
- **Already in OGBox**: `51b3bb1f7b` (the DLS2 low-pass damping clamp: OGBox 0.0.8 `mcpx_dls2_damping`).
- **Porting by hand (the owner asked for the image fixes to be ported by hand)**: `99535239d3` ported (build GW). `2110b4ed08` (nearest readback at an exact scale) was already in the core (OGBox 0.0.2, from xemu). `c0b1df9866` (green edge): the core has its own fix for vertex-program draws (`HLE_PSH_RECT4`, `5553001D`'s glow band); fixed-function draws with several such stages still keep only the first (logged `linear rect: fixed-function draw, stages ... not kept`). `94b30a57da`/`a54b0d4903` (R16B16): the core samples it at 16 bits and its HILO dot mappings use the halves (`c.rg * 2 - 1`), no 8-bit rounding; the colour-sign part is test-suite only. Depth series and `03313a537f`: not ported, large rewrites whose evidence is nxdk_pgraph_tests pictures, not a game (the on-grid vertex part cannot change a game: D3D's positions are never on the grid); port only against a game that shows the fault. Before: `2110b4ed08`/`99535239d3`/`fd68b9733f` (scaled targets read back one host pixel per guest pixel, and sampled at the guest pixel's own sample: many more nxdk_pgraph_tests pictures match at 2x and 4x), `94b30a57da` (R16B16 halves at 16 bits), `c0b1df9866` (a green edge from padding past a linear texture), the depth series (`fec7a011a8`, `9db519fab2`, `b3521fc999`, ...), `03313a537f` (a target inside another's memory shares its pixels).
- **Not applicable**: the KVM work (`153383b30f`, `ce3849cdf7`, `ee82b8daa1`'s CACHE1 mirror for KVM reads), FEX, libretro.
- **Bundled dashboard: withdrawn** (the owner, after GX: not bundled). `ea49428` reverted by `4a329b8`: no `build-dashboard.sh`, no `dashboard/xboxdash.xbe`, the notices and texts as before. OGBox lists "Xbox dashboard" only when C: holds the user's own `xboxdash.xbe`. Do not bring it back unless the owner asks.

## emusyne's Xbox core, read 2026-12-24 (facts only: PolyForm Noncommercial, none of its code)

- Already here: the CPU's clock straps (MSR 2Ah, 133 MHz x 5.5), the SMC scratch register, drive time for the titles that need it, 16:9 output, polling threads made to wait (`KeDelayExecution`/yield path in `native/kernel/ke.c`).
- The EP DSP's AC-3 encoder, which it can skip: low priority. With `NC_APU_DSP=1 NC_APU_MON=gp` ours plays the GP's output and still runs the EP's program whole, once every 8 GP frames, but the APU keeps up: in the owner's logs kept in the scratchpad (3181 log seconds with full DSP and no stopped turns, 37 log files) the output ran short more than 5 times in only one second, 97% of the seconds made at least 98% of the GP's 1500 frames (the other 101 not looked into), and full DSP never gave way to Fast. The EP's cost itself is not measured (`NC_APU_DSP_TIMING=1`), and a game may wait on its FIFO.
- Its power-management block (ports 8000h-80FFh). Ours (`native/dev/ports.c`) answers the timer (8008h) and the video field (80C0h); every other port reads as ones and is logged. The same logs show no other port in that block: only writes of 01h to 80C0h (dropped, harmless so far), and a trainer's B0C0h. So its events, SCI and GPIO latches have no known user here.
- A real difference, not fixed: 8008h counts from the host's clock (`acpi_timer()`), `KeQueryPerformanceCounter` from the title's start (less `g_boot_ns`). On the console they are one counter. A title that mixes the two, or doesn't expect the 32-bit timer to wrap (every 21 minutes) at any moment, could misbehave; none is known. Reads of 8008h are not logged. Fix: take `g_boot_ns` off in `acpi_timer()` too.
- Its bus code gives device reads their time (a timer read about 1 us, other registers 300 ns; its author's estimates), for a title that needs at least 3 ticks (0.89 us) between back-to-back reads of 8008h. Ours needs nothing: each `IN` traps, and a trap costs about 11 us by the core's own notes (`native/kernel/kernel.c`, `native/cpu/codepatch.c`). Keep it in mind if `IN` is ever patched to run without a trap. A search of the XBEs in the scratchpad for a direct load of the port's number found 80C0h in every game, 8008h in none (a port number built another way would be missed).
- USB: it takes up a control or bulk doorbell (HcCommandStatus) at once, ours at the next 1 ms frame, as `native/dev/ohci.c` runs them. No fault known from it.
- Not found here: a check of each compiled block's first run against an interpreter (a debugging aid). Nothing was changed for any of this.

- **Wrong here, small, on the todo list (Open tasks):** a Japanese title gets the Japanese region (2) but the TV standard of North America: `native/kernel/ex.c` writes `0x00400100` (NTSC-M) at EEPROM 58h for everything that isn't PAL, in `eeprom_create` and at each start; a Japanese console holds `0x00400200` (NTSC-J). `AvSendTVEncoderOption` passes it on to the title. No fault known from it. The DVD region at BCh is also 1 for Japan.
- Devices it has and ours hasn't (`native/dev`: the hubs, the gamepad `xid.c`, the communicator `xblc.c`; light guns only on a Chihiro's board): a console light gun, the large mech cockpit controller, memory units, the karaoke microphone. Of these the light gun is the nearest: the right stick's aim and the sight are there from build IV; the gun's own USB identity and reports are missing.
- Its option for small blur targets above 1x (drawn at the Xbox's size too, or shrunk when read) is the ground our "Glow at Xbox resolution" covers (builds GQ, GR, confirmed). Its PAL 60 Hz is on by default, ours off.
- When a title asks for a dashboard page and there is no dashboard, our log gives the launch path but not the reason (launch data +400h reason, +408h parameter). One log line would tell a region or disc error apart from a plain exit.

- **A real fault here, on the todo list (Open tasks): the Xbox Live library's dashboard check.** The same code in all nine XBEs looked at that have it (`4D530036` at `0x206975`; `4D530051`, `4D530064`, `4D53004B`, `4D53002A`, `4D530021`, `55530038`, `5553001D`, `584C0001`): with `d:\dashupdate.xbe` on the disc, it starts that update unless `y:\xboxdash.xbe` **and** `y:\XODash\xonlinedash.xbe` are both there with a certificate version no lower. Ours (`native/kernel/io.c`, the 0.0.3 stand-in) answers only for `xboxdash.xbe`, so without a dashboard the update still starts, and it needs the dashboard's fonts. Fix: the disc's `dashupdate.xbe` answers for `XODash\xonlinedash.xbe` too, before the "folder on the way is missing" answer (there is no `XODash` folder then).
- **Dropped, by the owner's decision (see the correction below): the picture's true shape.** D3D tells the kernel whether the title draws widescreen: `AvSetDisplayMode`'s mode has 0Fh to 12h in bits 16-23 for its widescreen flag and lower values without (the same 184-row mode table in seven XBEs; no code is in both sets). `88110F01` is 480p widescreen, `88070701` 480p 4:3. Today Auto (`ogbox_main.cpp`, `pshx_core_widescreen()`) stretches every 4:3-sized frame to 16:9 when the console is set to widescreen. In the owner's logs, all with widescreen on, 12 titles set only 4:3 modes and 4 set the widescreen one (`45410083`, `4D530051`, `5553001D`, `55530041`). Open: a title may draw 16:9 without the flag (its own menu option), so it needs a look on the console before Auto follows the mode.
- **Correction to the item above: the display mode alone can't decide the shape.** Seven titles that emusyne notes as drawing 16:9 set only a 4:3 mode in the logs, with widescreen on (video flags `004f0000`): `4D530039`, `4D53004B`, `584C8014`, `5443000D` (mode `88080801`), `56550036`, and `4D530035` and `54510018`, both with a widescreen patch applied. Auto following the mode would squash them to 4:3. A widescreen mode does mean 16:9; a 4:3 mode proves nothing. Don't build it as first written. Emusyne goes by a list of titles, which can't be taken (its licence); its list also lacks titles that do set a widescreen mode (`4D530051`, `5553001D`), so it isn't complete.
- Second reading (timers, clock, SMBus, SMC, timing, titles; the titles file was read once before, build HR). Drive time: it now also has `4D570024` and every title of publisher `534E` (ours: `534E0003`, `534E0004`, `534E0006`), and `4D4A000C`, which ours handles with its boot fixup. Its reason for `534E` is the console's boot animation still holding memory, and ours runs no boot animation, so that may not apply; it gives none for `4D570024`. Not added: no log of either here.
- Checked against ours, nothing to do: `4D53005A`'s disc check (ours answers the drive's authentication page and builds a signed security sector); the clock and timer chips' ports (titles use the kernel's; none in the logs); the 59.94 Hz frame; the SMC's tray, AV pack, version and scratch reads. The SMC's temperatures and fan read as 0 here, which only a dashboard would show.
- Known faults in titles' own code that it patches, still open here and without a log: `454D0002` (its archive queue can issue a slot before it is filled), `41560058` (a flip missed by one vblank is never shown; ours logs the handler's bytes, a log is still needed), `4947007F` (its main loop never waits: CPU time only). `4D490004` writes a file name with byte E9h; ours doesn't refuse it, but whether the PS5's storage takes such a name is untested.
- **A real fault here, on the todo list (Open tasks): the gamma ramp misses the video overlay.** On the console the DAC's ramp comes after the overlay is mixed in, so a video goes through it too (emusyne does the same, and so does this core's Android presenter, which ramps the finished picture). In OGBox `hw/xbox/hle/vk/back.c` ramps the frame (`hle_gamma_pass`) and then draws the overlay over it (`overlay_show`), so the video is shown without the ramp. In the logs a video starts under a ramp that isn't the identity in `4E4D000C` (128 -> 159, so the video is darker than on a console), `5553001D` (64 -> 58, barely) and `584C8014` (a fade from black: the video doesn't fade). Only the first 4 ramps of a run are logged, so there may be more. Fix: put the overlay's pixels through the ramp in the overlay pass (`hle_overlay_pass`; the colour key must still compare the frame's raw pixel) and in the blit fallback. Sharpening stays off the video.
- A small difference, no fault known, on the todo list (Open tasks): the beam's line (`NV_PCRTC_RASTER`, `native/dev/nv2a.c`) is 0 at the vblank here; on the console the vblank comes at the first line after the picture (480 of 525, 720 of 750). So a title that polls the line sees the blank up to 1.4 ms before the vblank. Of the XBEs in the scratchpad only `4B4E0004` has code that reads it.
- GPU files: ours decodes PVIDEO's buffer 0 only, and no XBE here has code that writes buffer 1's registers (on the todo list all the same). Nothing to do: the titles' only PCI access is the GPU's AGP command register (4Ch), read as zeros and written once at the start; the decoder already runs on a thread of its own. Not compared: its page tracking and the moment it takes each picture, which belong to its own design.
- **A real fault here, on the todo list (Open tasks): a halted sound front end counts as a trap.** FECTL's method mode is a value, not bits: HALTED is 80h, TRAPPED E0h. `update_irq` (`native/dev/apu/apu.c`) tests it with `FECTL & TRAPPED`, so HALTED (which the driver sets itself) also raises the trap event, FETINTSTS (ISTS bit 4), again on every turn of the frame thread; `frames_stopped` in the same file compares it right. In the logs, halted lines of `55530041`, `4D53004B` and `5553005E` show it: FECTL `00001f8f` with ISTS `00000010`. In all 21 halted lines the driver had the global interrupt off (IEN `d8`), so no false interrupt was raised at that moment; one is when it turns interrupts on (`d9`) without clearing ISTS first. No fault known from it. Fix: compare the masked mode with TRAPPED, there and in the frame loop's own test (the loop's must still pass on a real trap).
- Two smaller differences in the sound registers, no fault known, on the todo list (Open tasks): any write to EPRST restarts the EP's count of eight frames (`ep_frame_div`), where emusyne restarts it only when the EP is let out of reset, so a repeated write of 3 would cut an output block short; and a one- or two-byte read of a register is right only at its first byte (`d->regs[]` is indexed by address), and a narrow write drops the register's other bytes. The low byte of FECTL, which emusyne says the driver reads on its own, is right here.
- Sound, the same as ours: a trap doesn't stop the frames, the EP runs every eighth frame from its release, the sample counter, the frame-start status bit, the mailbox (ours lets the GP answer it in Fast too, emusyne answers it itself with its DSPs off). Not judged: its GP hears each voice frame one frame later, and its DSP memories read 0 while in reset.
- Patch files (its IPS and BPS reader), compared with `ps5/src/core/ogbox_patches.c`. Ours patches the file before the kernel loads it, so patches that grow it or change its section table work, which emusyne refuses; ours also reads JMP, and BPS is checked against the source's and the result's CRC-32 in both.
- **A real fault here, found on the way (emusyne's reader has it too), on the todo list (Open tasks): an IPS record at offset 454F46h ends the patch.** That offset's three bytes spell `EOF`, so `ogbox_apply_ips` stops there, drops that record and all after it, and reports success; bytes after it can also be taken for the cut length, which shortens the file. Shown with a made patch run through our own reader: it said applied, wrote neither record and left a file of 1AAh bytes instead of 460000h. No IPS shipped in `ps5/gamedata/files` (49) has such a record, and all 49 end right at their `EOF`; 8 of the 25 different XBEs in the scratchpad are large enough to be hit, so only a player's own IPS can. Fix: `EOF` ends the file only with 0 or 3 bytes after it, else it is a record's offset if the rest reads to a proper end; a test in `tests/patches/patches_test.c`.
- **A gap here, read in the code and not run, on the todo list (Open tasks): a patch that lifts the XBE's 64 MB limit (init flags, file offset 124h, bit 2) gets no extra memory.** `disc_xbe_init_flags` (`native/core/core.c`) reads the flags from the disc's own file, not the patched one, so with Memory at 128 MB the title still gets 64 unless the patch's notes say it needs 128 (`ogbox_patches_need_128`), and a player's IPS or BPS has no notes. Two entries of `patches.db` write that byte (`4B4E0027`, `4D530004`), neither with such notes; no fault known. Possible fix: with Memory at 128 MB, use the patched flags; leave Auto as it is and only log it (a patch given 128 MB without need hung a title before, build notes in `ogbox_patches.c`).
- Not worth taking: its refusal of a patch that changes bytes inside the INT3 padding between functions, as a sign of another release. Mods put added code in that padding, so it would refuse good ones; ours marks a player's IPS as unchecked instead. It also tells the player when a patch changes nothing; ours counts it as applied.
- **Its whole Xbox folder, read 2026-12-25** (sound voices, the DSPs' DMA and memories, USB devices, disk, network, board). Most of the voice processor is the same as ours: our curves, envelopes, LFOs, filters, I3DL2, HRTF and gains came from the same author's measurements on a console (xemu PR #3105). What differs, all found by reading unless a check is named, all on the todo list (Open tasks: 1 to 6 as fixes, 7 to 9 as logging only), nothing changed yet:
  1. **A 2D voice on handles 0 to 63 loses its sound.** `voice_process` (`native/dev/apu/vp/vp.c`) takes every handle under 64 as a 3D voice: its sends 0 to 3 go to the 3D bins and, with no HRTF entry, are silent, and only its left channel plays. On the console (emusyne) a voice on the 2D list is a 2D voice whatever its handle; it names `4541000A`, stereo menu music on handles 52 and 55. The function already gets the list. The other uses of `MCPX_HW_MAX_3D_VOICES` (bins for the workers, VOICE_ON, the monitor mix) have to follow. In 124 logs here no title puts such a voice on the 2D list, so none here is affected.
  2. **The DLS2 filter's damping is capped too low.** `mcpx_dls2_damping` caps it at 1.0 (0.0.8, against a filter that ran away). The console takes it up to 2.0 and limits it to 3 - 2f, f the frequency coefficient. Calculated: both are stable at every f (largest pole 0.998 and 0.996), but at f 0.07 to 0.5 (cutoffs of 500 to 4000 Hz) ours is 6 dB louder at the cutoff for FC1 FFFFh, which the title of the 0.0.8 fix uses at every cutoff. `test_apu_mcpx.c` expects the cap and has to change with it.
  3. **A stream that ends loses its tail.** `voice_get_samples` turns a stream without the persist flag off at once unless it is being released; the console plays what is queued and turns it off when the lists run dry. DirectSound may clear the flag to let a sound play out; that it does is not shown here.
  4. **A finished stream list can play again.** The console sets a finished list's count to zero; ours keeps it, so if the driver hands over nothing new the old packets play again until it pauses the voice (a few ms, by emusyne). A persisting voice at an empty list also sends a "done" at every refill here, where the console sends none: in the logs of `4D530064` one voice has 1015 notifications for 370 finished lists.
  5. **A stream entry of length 0 stops the stream** until the driver fills it (since 1.1.1); emusyne steps over it, and names `4D530011`, which leaves zeroed entries in a list it counts as 127 long and gives a mono voice a stereo stream's packets (ours keeps the voice's stereo flag but takes the segment's container). No log here fails that check. The two readings disagree on an entry not filled yet: needs care.
  6. **An empty sound plays all of sound memory**: a one-shot buffer whose last sample is FFFFFFh (length 0 less one). emusyne ends it at once; it names `49470028` and says it isn't measured on a console. None in the logs.
  7. **One sample dropped at some loop and packet ends**: `cbo >= ebo` after the copy loop also takes a last sample not played yet (`cbo == ebo`). Simulated: a loop of 2401 samples loses one every pass, 44099 one in 11 passes, multiples of 32 none.
  8. **The DSPs' DMA** (`dsp/dsp_dma.c`): the step field (control bits 14 up) is ignored; a circular buffer's offset outside its ring goes back to 0, where the console runs on from there (emusyne: the standard reverb starts four of its taps that way); the straight scratch buffer (Fh) adds the base word, which emusyne's probe says the console ignores; the bounds check uses the raw count of an interleaved transfer, and refuses one that ends exactly at a memory's end; 24-bit samples in 32 bits are taken from the low three bytes, on the console the top three (format 2 and the voices' S24 have to change together). The DSP programs here hold no ready-made DMA lists, so which of these a title uses is unknown: log them first.
  9. **The GP's data memory**: past its end ours reads FFFFFFh from X, zero from Y; on the console Y repeats every 1000h words, X every 4000h, and the gaps read zero.
  - Devices, should they ever be wanted: the light gun is the gamepad's report with XID subtype 50h, the aim in the left stick's fields, the trigger as A, bit 2000h while on the picture, and it must accept the calibration report (0201h). The memory unit, the cockpit controller and the karaoke microphone are described there too.
  - Not worth taking: its reverb and mix for the DSPs switched off; its own disc-insert dashboard. Its disk, network and board code show no difference that matters here: ours handles the kernel's calls, not the chips.
- **Its ubershaders, read 2026-12-30** (the renderer in `emusyne-main.7z` of 2026-12-24, before its v0.1.13.3; that release's notes). Same idea as our stand-ins (build JS), other choices:
  - One pixel shader with every feature of a draw as data, in a handful of variants (own depth or not, blending in the shader or not), and the vertex programs run by a compute shader that interprets them. No feature is compiled in as a "kind" of a title, so the whole set is known before any title runs: about 60 pipelines, built on all cores while the machine starts, behind a progress bar. v0.1.13.3 builds all of them there; before, some were built in play, with freezes of seconds on older Intel GPUs. Its first start after an update can take about 50 s on those.
  - A draw's own pipeline is compiled behind the game and takes over, as ours. A list for each title of what its pipelines were made from is kept without any driver's data, so they are built again before play after a driver change (ours: the pre-built shaders' keys).
  - When a draw has neither, the other new ones among the draws already recorded are built with it, side by side.
  - It has no pipeline libraries; ours links halves, so blend and depth states cost it pipelines and cost us a link of 0.1 ms.
  - **What ours lacked, built in JT:** our kinds were only known once a title had used them, and 8 were kept. Now the common ones are listed in the code and made at each title's start, and 32 are kept (section "Build JT").
- **Its renderer and tests (`emusyne-main.7z`, everything around the core folder), read 2026-12-25 against `hw/xbox/hle`.** Seven differences on the picture side; nothing changed in the core; all on the todo list ("Open tasks"), 5 and 6 as logging only. The referee was nxdk_pgraph_tests' console captures (`abaire/nxdk_pgraph_tests_golden_results`, and the expected results written in the tests' `@tc` texts), not emusyne's word alone.
  1. **Blending reads an alpha the target doesn't have.** On X8R8G8B8 and X1R5G5B5 targets (surface formats 1, 2, 4, 5) the console's blender takes the destination's alpha as 1: DST_ALPHA is one, ONE_MINUS_DST_ALPHA and SRC_ALPHA_SATURATE are zero (`Surface_alpha`, `1-DstAlphaAsDst_X_*`, `FormatSwitch`, `SatAsSrc_X_*`). Ours blends with the byte in the image (`vk/draw.c` `blend_factor`, `psh.c` `blend_factor` for the dithered blend), which clears leave at 0 in formats 1 and 4. X1A7R8G8B8 (6, 7) blends with its low seven bits doubled. R5G6B5 is right already. Titles here that draw into such targets: `41560049`, `4D530021`, `4D530031`, `4D53004B`, `4D5300D1`, `54540019`, `56550036`, `584C8014`; none of their logged draws blends by the destination's alpha, but the draw logs hold only a few frames of each.
  2. **oFog takes the wrong component.** Whatever the write mask, the console's fog distance is the x of the result (`Fog_coord_vec4`: `mov oFog.yz, c.yzzz` with 0.5 and 0.75 gives 0.5; YW, ZW and YZW the same way). Ours takes the component of the lowest masked letter (`vsh.c` `out_write`, and `comp` in `pbdraw.c` for the carried value), 0.75 there. The same only where the operation gives one value to all components. Of the vertex programs in the seven titles' XBEs here only `4D53006E` writes oFog without x (109 programs, all by DPH: no difference). emusyne names `4553001D` as writing oFog.w.
  3. **The dot mapping HILO_HEMISPHERE (7) reads bytes.** The console reads the texel as two signed 16-bit halves (alpha and red, green and blue), z from the unit sphere; ours (`psh.c` `dmap`) expands red and green as 8-bit values, the wrong channels as well as the precision. HILO_1 (4) is right. 5 and 6 raise an error on the console. Captures to compare with: `Texture_cubemap`, `*_HiLoHemi`.
  4. **Cube reads that aren't of a cube.** A cube read along (0, 0, 0) gives the first texel of the +X face (at its smallest level with mipmaps), ours always opaque black (made for `49470038`, which must stay as it is). A 2D texture read as a cube is read as a 2D one at the face's coordinates (`Texture_2D_as_cubemap`), ours gives white (the stand-in cube).
  5. **2D blits always copy.** `pbmode.c` `blit` doesn't look at the operation (NV09F method 2FCh): BLEND_AND (2) blends by bits 30:23 of the beta object (class 12h; negative is 0), and the X formats write their unused byte as 0 or FFh (`Image_blit`). No log says which operations titles use: log it first. emusyne mentions `41560005` beside this.
  6. **YUV textures are always converted.** The console hands Y, Cb and Cr to the combiners and converts their result to RGB, only with CONTROL0's COLOR_SPACE_CONVERT set, after the fog and before the alpha test and blending (`Color_space_convert`). Ours converts at the upload (`pbres.c` `yuv_define`) and doesn't look at the bit: right for a plain video, wrong for a title that converts in its own shader or changes the colours first. Log a YUV draw with the bit clear first.
  7. **Small ones:** a light's local position also lands in constant 40 + n (z in w too) and its spot direction in 48 + n (emusyne's console probe; `xf_slot` has all the other rows); a program's oPts isn't capped at 63.875 pixels; a fog distance that is infinite or no number gives a fixed result by mode (clear in LINEAR, LINEAR_ABS and EXP, full fog in EXP2, EXP_ABS and EXP2_ABS, `Fog_exceptional_value`), ours is clear for a NaN in every mode.
  - Read and the same: the combiners' maths (ours also rounds as the 9-bit registers do), the final combiner, dot mappings 0 to 4, bump matrices, dependent reads, reflection, DOT_ZW, 16-bit depth compares and their border depth, Y16 depth reads, nearest sampling, cylinder wrap, signed blending, carried fog, two-sided lighting, specular and its alpha, RCC, the point size register. Neither lights the vertices of a program with LIGHTING_ENABLE on.
  - Not judged: its handling of targets that share or overlap memory (ours is built differently; no title here shows a fault from it), cubes stored with borders of their own (ours takes the neighbouring faces instead), and its corrections above 1x.
  - Its sound tests add nothing to the nine findings above; three of them are confirmed by its console measurements (24-bit samples top-aligned, the DLS2 curve, a straight scratch node ignoring its base word).
- Same as ours: Insignia's DNS address, a disc's first region (North America, Japan, Europe), the refurbishment record, disc and disk reads answered late.

## Build KD: `4B4E0034`, stripes and a dark rectangle while attacking (core `wg-next` `f1a9b60114`, OGBox `7ff34ef`, both pushed, the owner's word; the build = local branch `test-KD`; **confirmed on the console; on `main` since 2027-01-02, `70a535a`**)

Identity `e2e30ec0464bc5c7`, ZIP sha256 `581e5e68ed9083712708d7e8caf2bd14b8b031c2bc125ec7875b033f9d1578ed`, in `dist/test-KD/`. Against KC's ZIP: `eboot.bin`, the changelog, `README.md`, two licence files, and what came to `main` since: `4D530031.5`'s and `4B4E001F.1`'s mods, `game-names.txt`. It also has the message that names games with new mods (next section), for the first time on a console; the changelog has the fix under 1.1.10.
The console build has 0 errors, imports as in KC. PC: `tests/hle` 39 of 39 (rebuilt), all 17 groups of `tests/run-pc-tests.sh`.


Reproduced on the PC from the owner's disc and a savestate of the first level, attacking quickly: within a few attacks vertical stripes over the whole ground every second frame, dotted patches on the lawn between them, and once after the load a dark rectangle that fades over about 15 frames.

- **Cause, one for both:** a regression of build IX (`5a64834666`, made for `4D530036`; in every release since 1.1.4). `carry_end` ended a target that goes on through adjacent 1 MiB blocks at any older linear target starting in the next block. During the attack's motion blur two 320 x 240 linear targets change places each frame (`026f0600` and `0273b600`); the title's heap now and then puts 9728 bytes before them, and then one of them (`026f2c00`) lies across `02700000`, with an older 160 x 120 target at `02703200`. It was cut there, at **52 rows of 240**. Texture reads past the last row repeat it: the stripes.
- **The dark rectangle** is the same cut, kept: the target holds the last blurred picture until the next attack. In the savestate's RAM rows 0 to 51 are all zero (the clear of the cut target), rows 52 to 119 the glow's black, 120 to 239 an older picture. So **a state saved by 1.1.4 to 1.1.9 can show it once after loading**, also with the fix; it isn't stored again. In five long runs of the old core without such a state it did not come up by itself.
- **Fix** (`hw/xbox/hle/pb/pbdraw.c`, `rows_in_block`): the cut never goes below the surface clip's last row. That one the title sets; only the rows past it are a guess from the display's height (`linear_size`). `4D530036`'s front buffer has a clip of 480 rows in all 1138 draws of its console log (`59b29ab8`), so it stays 640 x 480.
- **Earlier fixes of this title** (FY's spikes, 1.0.3's white lawn) are sound: nothing of them came back in any run.
- **Tests:** `tests/cohalias` had no blocks of memory (its stand-in said "not known"), so it could not see this. It has them now, with two scenarios: `blocks` (this title; fails before with 320 x 52) and `front` (`4D530036`; fails without the cut with 640 x 960). It also links again (the draw commit's stand-in was missing). **338 runs, 0 failed.**
- **Runs on the PC with the fix:** attacking on the spot, while moving, and with mixed buttons, in rounds with pauses; 1x, 2x and 3x. 1446 pictures checked by a script (stripes, dark and white areas, straight edges) and a part of them by eye: no fault but the savestate's own rectangle, once. The old core in the same kind of run: 10 to 36 % of the pictures striped.
- The owner ran KD and confirmed it as a whole, without a log: this title while attacking, `4D530036` and the message about new mods were the points to check, and no fault was reported.
- For `main`: PC tests, all 16 groups of its list; its patch applied to the pinned hakuX gives `192e7290f7` exactly. No console build was made from `main` itself (its core is KD's without the disc drive commit); 1.1.10's release build is the first.
- In the console logs kept here only these two titles had a target cut this way (the log line gives the first 8 only).

## Games named where OGBox announces new mods (2027-01-01; **on `main`** since 2027-01-02, the owner's word; no build made yet; goes with 1.1.10)

Asked for: when mods land on `main` and consoles fetch them, the emulator names the games.

- **Already in 1.0.2 to 1.1.9:** the popup after a download at start ("Game fixes downloaded") has a line per game with its name, so mods that land now are announced by name there too. Weak points: new and updated looked the same, a game with two versions had its mods named twice, 12 games at most, a report read while another popup was up was lost if a title started then, `55530041` and `584C8014` stood as title IDs (not in `games.db`), and What's New and a newer version's notes show title IDs only.
- **Now:** `fixes::MakeNotice` (pure, tested) makes the popup: title "New mods and patches" (or what it is), New / Updated / Taken out apart when there is more than one kind, one line per game by name, each mod once, up to 100 games (the text scrolls), and where mods are turned on. A mod is new when none of its files was there, a patch when its id wasn't in the old `patches.db`. The report is taken only when no popup is open.
- **Names:** `ogbox::titleName` (`ogbox_library.cpp`): `games.db`, the North American release first, ", The" put in front; else `ps5/gamedata/game-names.txt`, new, in `game-fixes.txt` and so fetched with the mods (older versions fetch it too and don't use it). `game-fixes-index.py` refuses a game of `ps5/mods/` without a name.
- **What's New, the quick "what's new" text and the update offer's notes** have names in place of title IDs (`withGameNames`, `ogbox_news.cpp`). The files keep title IDs: the rule for commits, notes and the changelog is unchanged. IDs without a known name stay (`584C0001`); "as in <ID>", paths and hex numbers are left alone.
- **Checked on the PC:** `main`'s mods and data as the console's folder, this branch as the server: 5 files fetched (four mods and the names), one line for `4B4E001F` by name; an empty mods folder: 23 games, all by name; pictures of both popups and of What's New looked at; all 17 PC groups. **Not run on a console.**
- The popup's text drops empty lines (`paragraph` skips them): a line with a no-break space makes the gap.

## `4D530031.5`: mods for 480p, no blur and 16:9 (2027-01-01; **confirmed on the console, on `main`** as `2e357e9db6fb`, the owner's word)

Asked for: a clear picture (no interlacing, no blur) and 16:9. Three mods in `ps5/mods/4D530031.5/`, each works alone; handed to the owner as a ZIP of the folder (the files' sha256 in `ps5/game-fixes.txt`), no build needed: consoles fetch them from `main` at their next start. In the changelog under 1.1.10.

- **What made the picture soft** (no anti-aliasing in it): the title shows its menus at 640 x 480 in an interlaced mode and turns to 640 x 240 for levels (`0xC6E30`, flag `0x3821BC`), moved by half a line every other picture (`0xC7070`), with a third of the previous picture mixed in (film effect `0x27498`; between fights `0x2CB00`). On top of it a depth of field (`0x2C430`) blurs everything beyond the fighters.
- **`480p`**: the turn to 640 x 240 calls the function for 640 x 480 (`0xC6C30`), and the device is asked for with PROGRESSIVE when `XGetVideoFlags` (`0x1D6D7D`) has 480p. The check is needed: a progressive mode asked for without 480p made the title quit at its start. **`no-blur`**: the title's debug switch for the depth of field counts as set. **`widescreen`**: the ratio at `0x3821C8` is 16:9, and three lenses of objects laid over the picture stay at 4:3; flat display, menus and films are stretched, and the aspect ratio setting has to be 16:9 (the title never says it is widescreen).
- **Speed**: nothing that keeps time reads the flag `0x3821BC` (all 18 reads looked at: drawing and mode setting only; most choose particles drawn as points, at full height, or as quads, at half); the title runs on real time.
- **Checked on the PC**: each mod alone and all together from a cold start; nine sets with all three on (five more with only 16:9 on); pause, leaving a level, the result screen and starting again; 1x and 2x; 480p on, 480p off, standard cable; together with the built-in list's "480i fix" and "Widescreen" in either order (a line both have is skipped as already there). The list's second place for the 480i fix (`0x1AE29D`) is a message of the training mode, not a display mode: left alone.
- **Not checked**: a PAL console (by reading only: it stays interlaced, with all its lines), a level played to its end.
- **Seen once on the slow PC**: one picture without the flat display when an effect's shader is built for the first time in the level, not with `asyncpipe=0`. Cause not proven; the patches don't touch it.

## Release 1.1.9: published 2027-01-01, read back (`8966815dcaf3`, core `tiers22` `65b48afe45`; both pushed, the owner's word)

- **Files** in `dist/release-v1.1.9/`: `OGBox-v1.1.9.zip` (sha256 `abc6be9efc1fc68eb437645c27fc36f6e40b2b9d9657bd58a2a1979e073ef091`) and its `.sha256`;
  the notes: `docs/releases/v1.1.9.md` (this branch). Identity `13322415c58fc683`, built from the commit with a clean tree.
- **Published by the owner, read back:** the tag is on `8966815dcaf3`, two files only, the asset's sha256 is the one above, the release check passes on the unpacked download, no game's name in the body.
- **In it since 1.1.8:** builds JS to KC. **Not in it:** `4B4E001F.1`'s mod (on `main` since 2027-01-02, after 1.1.9) and the disc drives (to be offered later). Both are on
  this branch only, with their tests; this branch's `ps5.patch` stays `wg-next`'s, main's is `tiers22`'s.
- **Checked:** main's 16 PC groups on the release tree, none skipped; build 0 errors; release check on the folder and on the unpacked ZIP. Against KC's ZIP only
  `4B4E001F.1`'s mod is gone, and the eboot, README, changelog, import list and two licence files differ; against 1.1.8's also `param.json`, and `5345000A.1`'s fix is new.
  The startup video is in. This exact eboot has not run on a console: KC's has (the same core without the disc drives' read, which is off there).
- The changelog's line for `4B4E001F.1`'s mod ("Added: A mod for `4B4E001F.1`: 60 fps.") was taken out, as 1.1.9 goes without it: it goes under the version that brings the mod.

## Build KC: slow and late starts; shaders in the background on by default (core `wg-next` `ab9a6c2544`, OGBox `cfd262a`, both pushed, the owner's word; the build = local branch `test-KC`; **confirmed on the console**, log read; **on `main` and in 1.1.9**)

Identity `93c7dedf9c0356a5`, ZIP sha256 `e1e70b9ff1511d9704739d210525322d283b1494a3b34260efdbfcbe562f0010`, in `dist/test-KC/`. Against KB's
ZIP only `eboot.bin`, `CHANGELOG.md`, `README.md` and two licence files (`components.json`, `README.txt`) differ.

KB on the console (its log, many titles): right pictures with "Compile shaders in the background" on, and the owner wants it as the default.
Reported with it: some titles are very slow at the start, or have no picture at first and then run too fast until they have caught up. From the log:

- **No picture, then too fast: at every start with texture upscaling on**, all shaders cached or not, and in older builds too (1.1.8 as well: the code
  is older). The render thread itself compiled the upscaler's pass (0.5 to 1 s, before the first frame) and all of RTE's filters
  (1.5 to 1.95 s, at about +2 to 2.8 s), in no pipeline cache, so again each time. The title and its sound ran on; then some 1.6 s of finished frames were shown
  one every 8 ms. 12 starts in the log; the same after a change of an upscaler setting in the quick menu.
- **Very slow for the first 10 to 15 s of a title's first start:** the finished ("whole") pipelines waited behind the ~57 common stand-in kinds in the
  workers' queue, most asked for by no draw. `55530038`: 83 waiting for 8 s, drawn by stand-ins at 16.5 ms of GPU time a frame; when the queue was empty
  all came at once and it went from 63 to 120 fps. Its third start: 120 from the first second.
- **The same work for each title:** the stand-ins were kept in each title's own cache file: 42 to 65 of them compiled again at each new title, 30 to 40 s of work.
- Steady 30 fps in the first minute of `4D5300D1`, `5655003F` and `55530041` is their movies' rate, the same when all is cached. Not a fault.

**Core `ab9a6c2544`:**
- `up_setup()`: the upscaler's shaders on a thread of their own, begun at the boot; until they are there textures are drawn as they are. A change of the setting meanwhile drops them (`UP_DROPPED`).
- `worker_pick()`: finished pipelines and the stand-ins a draw waits for first (one worker each kind first), the other stand-ins when nothing else is left.
- `common.bin` in `cache/hle/hle_pipeline_cache`: one pipeline cache for every title, for the back end's own pipelines (stand-ins, the upscaler's); 24 MB at
  most, else begun again; written every 10 s while it grows (OGBox saves nothing at its exit). The upscaler's SPIR-V is kept too (`hle_spirv`).

**OGBox:** `async_shaders` on by default, also in the preset Original (it is how OGBox comes), its texts, README, changelog. A setting equal to the default is never stored, so
installations that had it off get it on; a game with its own "off" beside an app-wide "on" keeps it.

**Checked on the PC:**
- The console's driver source on a GPU that does nothing: a second title with the first one's cache folder makes its 45 stand-ins in 2.0 s of work (30.4 before), the upscaler's shaders in 4 ms.
- The worker queue alone with the console's times (57 kinds of 600 ms, 83 wholes of 40 ms): last whole in after 3.9 s (18.8 before), the 6 kinds asked for after 4.2 s (2.4 before: the price).
- Pictures (`4D530039.1`, before and after the change): the same, textures upscaled; filter changed, upscaling switched off and on (6x, pixel art) while its shaders were being made: right.
  Its race start with everything uncached: right from the first picture.
- `tests/hle`: 39 of 39 (`test_texpack` too, with a copy of xxhash's header). PC groups: all 17 pass with this core and OGBox, none left out. The four changed files compile for the console without a warning.
- **Not seen on the PC:** the late picture itself (the software renderer is too slow for it), so KC's log must show it: no `render run for 1900 ms` before the `rte:` lines, `its shaders made beside the game in ...`, and
  at the second title `every title's pipeline cache ...common.bin: N bytes` with N in the MB. Test: `cache/hle` deleted once, then two or three titles, each started twice.
- Until the upscaler's shaders are made (about 2 s, the very first start only) textures are not upscaled yet.

**KC on the console (confirmed, 15 starts of 11 titles in its log, no crash):**
- No stop of the render thread for the upscaler any more (KB: 1.8 to 1.9 s). Its shaders: 3.7 s beside the game at the very first start, 4 to 14 ms at every later one, 261 ms after a change of the settings.
- Stand-ins at a title's first start: 7 to 875 ms of work for most titles, 3 to 12 s for four with kinds of their own, 28 s for one that was first with other settings (KB: 22 to 71 s for each title). `common.bin`: 4.1 MB at the end.
- From a pipeline's first draw with a stand-in to its finished version, the longest of a title's first start: 0.1 to 2.2 s (KB: 11 to 34 s); `55530038` at 6x 6.9 s. (Don't read this from `inflight=`: it counts finished
  ones until the next draw that needs a pipeline takes them in, so it stands still during a movie.) `4541007B`'s first 5 s: 51 fps (KB: 28).
- `55530038`'s first start ran at 75 to 89 fps with nothing left to compile: that start was at 6x (GPU 89 to 94% busy); the next, at 4x, held 120.
- `4D53006E`: two stops of 1.9 s in its first 5 s, `4D530039` two of 4 s: the title waits by itself (vCPU 67 to 90% idle, nothing to draw or compile), not OGBox.
- Not looked into: `45410012`'s first start stood for 6.8 s in a kernel call while it copied its music to the cache drive; later starts not.

`main-perf` (local) has the six commits for `main` on top (`24cbd5662f`, `0bda0d17e0`, `be89c0348d`, `93aa27a19e`, `749d41f206`, `ab9a6c2544`, cherry-picked without a conflict): its only difference to `wg-next` is `c0e4e39fc3` (disc drives).

`tiers22` is cut from it. Next: a stand-in for fixed-function draws (`hle_ffhw_is()`, `ffpl`), which closes most of the short stops left.

## Build KB: `4D530039.1`'s race start, both causes found and fixed (core `wg-next` `749d41f206`, pushed, the owner's word; the build = local branch `test-KB`; **tested: many titles run, nothing missing or wrong reported; slow and late starts left: section above**)

Identity `9856f6e7a144383f`, ZIP sha256 `44c465bed42c5fe19dfcb2b39d8e2c8707153717f9e146fad668010e9b41fc32`, in `dist/test-KB/`. Against KA's
ZIP only `eboot.bin` and two licence files (`components.json`, `README.txt`) differ. The work branch's `ps5.patch` is still KA's (`be89c0348d`): `test-build.sh` makes KB's from the pushed core.

- **Reproduced on the PC** with the title itself (the menu before the race, then the start), the owner's settings (MSAA 4x, 16x, 32-bit)
  and compiling slowed to the console's times and beyond: with KA's code the road is missing for the whole intro and the menu's picture,
  white panel and all, shows through where it should be, the hills are white. Same moment, same delay, with the fix: right from the first picture.
- **Cause 1, KA's and the stand-ins' own** (`halves_build()`): with a stand-in made for the vertices and none yet for the pixels, the
  draw's own halves are linked next, but `g_si_linked[0]` was left set, so `standin_attrs()` gave them their vertices in the stand-in's
  formats. Road, hills and signs missing or torn. Now noted only once a stand-in is linked.
- **Cause 2, older** (also JZ, and 1.1.8 with "Compile shaders in the background" on): a new draw is left out until its pipeline is made,
  opaque ones too. The last picture stays under it and what is blended on top adds up each frame: rain to black bars, fog to white. Shown
  alone by holding back only the opaque draws: whiter each frame, black blocks, a patch of road left, as in the owner's video. Now
  `key_covers()`: such a draw is never left out, it is built at once where it has no stand-in; only draws that add to the picture wait.
- **More kinds made at a title's start** (`standins_common()`): two-sided, volume texture, point sprite, smooth lines, 16-bit depth, no depth test beside a
  D24 buffer, the scene's kinds with one sample. 40 to 48 with MSAA, 20 for `55530041.2` (no MSAA there).
- **Nothing compiled while it runs:** with the stand-ins made (in the owner's logs all are there within about the first 15 s of a title's
  first start, there are some ten more now; later starts read them in about 1.5 ms each) the race start links all of its 57 to 66 pipelines from stand-ins, none left out, setting on and off.
  `55530041.2`: all but 2 of 84 (shaders that read their target have none; 5 draws left out once).
- **On the console's driver source** (navi10 shim): 48 of 48 stand-ins compile, 42 of 42 pipelines of the race start from them.
- First picture with stand-ins only against whole pipelines: identical to the pixel.
- `749d41f206` besides: `vkCmdFillBuffer` had no wrapper for the strip batch (since `44dd5558d3`; no wrong picture known), found by `tests/hle/test_batch_wrap.c`.
- PC: all 17 groups pass with this core, none skipped. `tests/hle`: 38 of 39, `test_texpack` not built here (xxhash's header missing).
- **Not run:** `4D5300D1.1` (its disc is no longer at hand; the same fault by its video), and none of it on a console yet: the first race of
  `4D530039.1`, then `4D5300D1.1`, with `cache/hle` deleted, show it.
- **The price:** a draw that covers and has no stand-in (fixed-function ones) is now a short stop with the setting on, where it was missing for
  some frames before: about 20 ms at the median on the console, up to some 200 to 370 while other shaders are made. A stand-in for fixed-function draws closes that: next.
- The changelog's line on it is reworded (1.1.9).
- Since done: all of it is on `main` and in 1.1.9.

## Build KA: the white start found, a link without a depth test (core `wg-next` `be89c0348d`, pushed, the owner's word; OGBox `37b8179`; the build = local branch `test-KA`; tested: `4D530039.1`'s race start still wrong for about 0.4 s; the rest found: section above)

Identity `ea16a5c93a173252`, ZIP sha256 `5861b5b889392caa77326b2683ed2ba923a6fda9de8ab01c986e27f4d0b5d950`, in `dist/test-KA/`. Against JZ's
ZIP only `eboot.bin`, the changelog and two licence files (`components.json`, `README.txt`) differ. Next, once it is confirmed: a stand-in for fixed-function draws
(`halves_build()` gives them none), the biggest gap left.

`37b8179` was pushed by mistake (a script pushed the newest commit after the handover's own had failed), not on the owner's word; the owner is told.

- **`4D530039.1` on JZ with "Compile shaders in the background" off, cache empty** (the owner's log and two videos): 0 skipped draws in
  every line, 111 links of own halves, no stand-in, and the menu's car still solid white for some 10 to 14 video frames, a wheel showing
  through its bumper; right part by part as the wholes swap in. So the linked halves drew wrong ((b) in "Build JZ").
- **Cause: Mesa, `src/vulkan/runtime/vk_graphics_state.c`, `vk_graphics_pipeline_state_fill()`** (the same in 25.2.8 and in the console's
  27.0-devel): the first library's render pass state has no formats and is to be replaced by the link's, but the second
  condition is negated (`!vk_render_pass_state_has_attachment_info(&rp)`), so the empty one stays. RADV then sets
  `ignore_ds_state` (`radv_pipeline_graphics.c`): **no depth test, no depth written, no colour target known**. The stand-ins are linked
  the same way, so they drew without depth too; the PC's lavapipe doesn't show it.
- **Fix, `0bda0d17e0`:** the output part (formats, blending, samples) is a library of its own, `half_out()`, kept by its content; the driver
  is not changed. `be89c0348d`: stand-ins on again (`HAKUX_HLE_STANDIN=0`: off). The changelog's line on them is back.
- **Proof, on the console's driver source built for the PC** (Mesa's amdgpu noop shim, navi10, the PS5's vertex tags on): a test that
  draws with a whole and a linked pipeline in turn and compares all registers at each draw: `DB_DEPTH_CONTROL` 700736 whole, 700770
  linked before; the same now, DB, CB and MSAA state too (left: the vertex half's more general exports). `55530041.2`'s start on it: 31 of
  31 linked pipelines without depth before, 0 of 31 now, with and without background compiling, all linked with stand-ins then.
- On the PC: all 17 groups pass, none skipped. 45 frames, stand-ins against whole pipelines: small differences (at most 274 pixels by more
  than 16 steps in a frame).
- **KA on the console** (two videos of `4D530039.1`, no log yet): the race's start is still wrong for about 0.4 s: first small black upright
  blocks all over a right-looking scene, moving each frame (they look like the rain drawn opaque), then white but for a patch of road. After that
  right; the cars at the start line and the first seconds of driving are right too. So the link's fault wasn't the only one.
- The old link was worse than noted above: with it first in a command buffer, colour writes and blending are off too (`CB_TARGET_MASK` 0), else
  they are the draw's before. With `half_out()` a linked pipeline first or second, blending on, has the whole's DB, CB, SX and PA_SC registers. What was left:
  the section above.
- Test: `cache/hle` deleted, the setting on, the first race of `4D530039.1`, the first scene of `4D5300D1.1` and
  `55530041.2`; no white, and shorter stops. Stops are not all gone: fixed-function draws have no stand-in (see "Build JY").
- 1.1.8 has no linked pipelines, so not this fault; it skips draws until their pipeline is made, as before.

## Build JZ: the stand-in shaders off (core `wg-next` `24cbd5662f`, OGBox `55c59a2`, both pushed; the build = local branch `test-JZ`; tested: `4D530039.1` still white for about 0.4 s, JY: 2.5)

Identity `016555f01f62c08e`, ZIP sha256 `f03165d70cad5dcf8a8dc738fc32151e4b83306b9de87cf7b80db4d2316fd716`, in `dist/test-JZ/`. Against JY's
ZIP only `eboot.bin`, the changelog and the notices differ. The reason and the log behind it: "Build JY".

- **JZ on the console** (the owner's video, no log yet): `4D530039.1`'s race begins with about 0.4 s (some 12 of the video's
  30 pictures a second) of the same fault: all white but a patch of road before the car and a bit of sky, black upright bars
  in the patch, moving; between them pictures where the trees show through. Then right, 60 fps. The menu's car shows late, as expected.
  **So the stand-ins aren't the cause, or not alone; they made it last longer.** (Settled since: (b), section above.) Left: (a) draws skipped while their halves
  are made, on a target that a later pass reads (JY's log: 331 skipped in that second; `target_redrawn()` counts such
  passes as redrawn), or (b) the linked halves drawing wrong.
- **To tell them apart without a build:** cache deleted, "Compile shaders in the background" off: nothing is skipped then,
  halves are still linked. White still there: (b). Gone: (a), and 1.1.8 may have it too (it skips as well).
- **Tested so:** shader cache deleted (`/data/ogbox/cache/hle`), then the first race of `4D530039.1` and the first scene of
  `4D5300D1.1`; the log. Objects a few frames late are expected, white flashes are not. If it still flashes: the joining
  of own halves is next (`HAKUX_HLE_HALVES=0` turns it off).
- One picture at `4D530039.1`'s start while it fills its cache drive isn't changed.
- On the PC: 16 groups pass. 45 frames of `55530041.2`'s scene, own halves against whole pipelines, asynchronous
  compiling off, two runs each: one halves run is identical to both whole runs in every frame, the other differs from its twin
  too (38 frames, mostly a few pixels), so by timing. The PC never showed the stand-ins' fault, so this proves little.
- Since done: settled in builds KA and KB, on `main` and in 1.1.9.

## Build JY: no MSAA in `55530041.2`; JX's black and white parts are NOT explained by it (core `wg-perf` `4b680f93ba`, pushed; the build = local branch `test-JY`; tested: right picture, 120 held; on `main`)

Identity `c36bd8d495aa68ba`, ZIP sha256 `c40c70a704ec782e00a945ef656be97b86fa18d126461a2f40ac5e919034d0e8`, in `dist/test-JY/`. Against JX's ZIP only
`eboot.bin` and the two licence files with revisions differ. All 17 PC groups pass, none skipped.

- **JY on the console** (log, 4x, 120 fps mod): `55530041.2`'s level at 120 made and shown for over five minutes from
  its first seconds, no refresh skipped, the GPU 40 to 50 % busy; the owner sees nothing wrong. Its shaders were
  recorded by then (18 pipelines linked of stand-ins, none waiting for long). `4D53004B.5` and `4D530039.1` (4x, then
  6x) hold 60 in the same log; 43 stand-in links in the last one, no wrong picture reported.
- **`4D490009.258`, never started before, on JY** (log, 4x then 6x, MSAA 4x): no crash or failed build, 60 held in play, GPU to about 26 %.
  **It doesn't settle the stand-in question**: 8 pipelines were linked with one, each replaced 5 to 33 ms of building
  later. About half of its draws are fixed function, and `halves_build()` gives those no stand-in: no vertex one for
  `hle_ffhw_is()` programs, no pixel one with the lights per pixel (`ffpl`, NC_HLE_FF_PIXEL_LIGHT). New pipelines
  (about 60 queued) were skipped until compiled, as in 1.1.8: up to 139 skipped draws in a second, 69 draws a
  frame. That the refusals are these two is read from the code and the `pixel new` links, the log doesn't name the reason.
  Next, on the owner's word: (1) a diagnostic build that keeps the stand-ins on the screen for some seconds, in
  `55530041.2` and in a title without the GPU's own depth; (2) stand-ins for fixed-function draws (idea: lit per vertex until the exact one is ready).
- **JY with the shader cache moved away** (`cache/hle` renamed; the owner's three videos and the log):
  - `55530041.2`: wrong for about 1.7 s (JX: 7 to 8): a white floor for 0.2 s, then sky and container missing, a
    guard white for a moment; right and 120 fps after that.
  - **`4D530039.1`, no `hle_draw_gpu_depth()` title: for about 2.5 s after the race loads the picture flashes, most of
    it plain white, the rest with black rectangles that move every frame**, between right-looking frames; right after
    that. So the fault is not the GPU's own depth alone. (Settled since, builds KA and KB; 1.1.9 has the fixes.)
  - `4D5300D1.1` (its video too): two white flashes, about 0.15 s together, as its first scene begins (hair missing in one).
  - **The log of these three runs** (one file, all three caches empty): 340 of the 352 pipelines linked had a stand-in
    half, also in the bad seconds; 12 were linked of own halves only. So the stand-ins are the likely cause. Own halves
    alone are hardly tested on the console yet.
  - **Taken: stand-ins off unless `HAKUX_HLE_STANDIN=1`** (core `wg-next` `24cbd5662f`, pushed; build JZ; the halves stay). A draw is
    skipped until its halves are linked, as in 1.1.8 until its pipeline is made. The changelog's line on them is out.
    Why they draw wrong on the PS5 isn't known.
  - **One picture for 7 to 10 s at a game's start, with music:** not JY's and not the stand-ins'. No draw waits then
    (`queued=0`, `skipped_draws=0`). `4D530039.1` stays on frame 31 in 1.0.9's logs as well. Its cache drive partition was just
    given to it and emptied, and it copies its menu and music from the disc to it while its CPU is idle 68 %; with the
    partition kept (1.0.9's next run) there is no such stop. The three partitions go round among the titles, as on the console.
  - Ruled out with GPU-less RADV (navi10): scratch memory. All shaders of `55530041.2`'s start, 14 stand-ins with them, report scratch size 0.
- **JX on the console** (4x, MSAA 4x, 120 fps mod; the owner's video and log): the goal is reached once the shaders
  are made: 119.9 fps, no refresh skipped, the title's work 41 to 50 % of the GPU (JW: 80 to 86 %). But in the
  first 7 to 8 s after the level loads (log 42 to 50 s) large parts are black or plain white at 22 to 50 fps.
- **Those seconds are the stand-in shaders' (build JS):** about 90 pipelines are waiting, all linked of stand-ins (152
  in the log, vertex and pixel both), up to 28 ms of GPU a submission; almost no draw is skipped then. When the
  last real one is made the picture is right and 120 fps hold. JX's new shader keys made this title compile everything again.
- **Stand-ins were hardly ever used on the console before:** JT's log 77 (one second with over 10 waiting), JU
  and JV none, JW 6. They are on `main` (for 1.1.9). **Open: do they draw wrong on the PS5 by themselves, or only
  with the rasterizer's depth?** On the PC they draw right, alone and in forced mixes with own shaders. The position
  math is marked exact in both kinds in the PS5 driver's compiler; not compared number by number.
- **To settle it on the console:** any never-started title without `hle_draw_gpu_depth()`, its first minute, and that log.
- **What JY fixes** is another fault, found on the PC with the owner's settings: a frame starts multisampled, a draw
  that reads its own target moves the surface to 1x for good (`local_read`), and the light passes after it test
  EQUAL against the first sample's depth: two frames black. In JX's log 164 passes had MSAA, some 16 frames, so it
  can't be the 7 s. `msaa_samples()` (`vk/back.c`) now gives none for these titles. 40 frames with these settings
  against the old build without MSAA: 38 identical, the others 2 and 3 pixels off by 1 of 255.
- **JY on the owner's console will look right in that scene whatever the cause:** the shaders are recorded now. A part
  of the level not seen yet can still show it.
- **PC trap:** lavapipe with `MESA_SHADER_CACHE_DISABLE=1` never finishes the first submission of this scene.

## Build JX: hidden pixels no longer shaded in `55530041.2` (core `wg-perf` `c48cc3f23f`, pushed; the build = local branch `test-JX`; tested: 118 to 120 fps with the camera moving, but black and white parts for the first 7 s: "Build JY")

Identity `46e112d500baaa5c`, ZIP sha256 `410d285dc179591fec7af893b2bdbb373d04dd64643446e9990c0b1c0c1359ea`, in
`dist/test-JX/`. Against JW's ZIP only `eboot.bin` and the two licence files with revisions differ.

- **JW on the console** (4x, MSAA 4x set, 120 fps mod): 0 frames never shown; quiet views 120 made and shown.
  Busy ones (1,200 to 1,900 draws): 80 to 110 made, 67 to 100 shown. The title's work fills 80 to 86 % of the
  GPU and the presenter's passes (1.5 ms each) the rest, so the presenter itself misses refreshes (87 to 109
  passes a second, 139 to 309 skipped in 10 s, at "acquire"). The CPU threads only wait for the GPU.
- **Cause found:** on the PS5 every scene draw stores its depth from the pixel stage (exact depth, and the cut
  to a D24 buffer's steps, since the image is a float), so the GPU shades hidden pixels before it tests them.
  Counted on the PC with occlusion queries: 71 % of the draws test EQUAL without writing (light passes); of
  about 6.0 million pixels shaded a frame at 1x, 3.3 million are visible; nearly all the rest is in those passes.
- **Fix:** `gpu_depth()` in `vk/draw.c`: the rasterizer's depth for these two IDs, offsets in 2^-24 steps
  (VK_EXT_depth_bias_control). `HAKUX_HLE_GPU_DEPTH=0`/`1`: no title / every title. The disc runs a second
  program, `sc3.xbe`, for its levels, and that one carries **`55530038`**: a rule by title ID needs both.
- **Checked:** software GPU with a float depth buffer (`HAKUX_HLE_CAPS=-d24s8`; its first run compiles for up
  to a minute): 38 of 41 frames identical to the old build, the others 1 or 2 pixels off by 3 of 255 at most.
  Runs on RADV without a GPU. All 17 PC groups pass, none skipped.
- **Not known until the console says so:** the gain in ms (vertex work and the rest aren't measured), and
  layers drawn at one depth on AMD's rasterizer (menus, HUD, decals, sky: what exact depth and the cut were made
  for). Look at those in the test.
- **MSAA does nothing in this level:** a draw that reads its own target makes the scene's surfaces single-sample
  for good (`local_read`), 160 multisampled passes against 335,833 not. Lowering it gains nothing there.

## Build JW: a busy GPU's frames all shown (OGBox `ea67474`, pushed; core `wg-perf` `7599a69c1c` as in JV; the build = local branch `test-JW`; tested: every finished frame is shown, 120 still not held with the camera moving, the GPU is full)

Identity `6e993c99b0a19cc9`. JV's log (`55530041.2`, 4x, MSAA 4x, 120 fps mod): the title made 103 to 120
frames a second (JU: 68 to 78), but with the camera moving only about 60 were shown.

- **Cause:** the HLE GPU's copy of a frame into the presenter's staging buffer waits behind the work already
  given to that GPU; one copy was allowed at a time, so when it took two refreshes every other frame was
  never copied (1,201 "UI missed" lines; 406 of 1,122 passes in 10 s kept the old picture). Older than JV:
  the title was too slow for it before.
- **Fix:** up to three copies in flight (`ogbox_take.h` `kTakeCopies`, `present_host.h` `PSHX_TAKE_COPIES`),
  picked up in order, one a refresh, at most one done copy waiting; five staging buffers (the last two only
  made when copies queue up: 19 MB each at 4x). A display slot is let go once its copy is submitted; a front
  frame whose write isn't submitted yet is not copied. Through the CPU (no import) still one at a time.
- **Test:** `ps5/tests/present-ogbox`, with a timing model: at JV's load 61 of 113 frames shown before, 106 now.
- **The limit left:** the GPU, 6.5 to 8 ms a frame at 4x with MSAA 4x, of 8.3. Its "12 % busy" in JU's log was
  an average over 11 s, of which the level was under 5: nearly 6 ms a frame there too.
- **That test needs the Vulkan headers** (`libvulkan-dev`) and says NOT RUN, exit 0, without them: so it was
  for JV. Look for "NOT RUN" in the groups' output, not only at their exit codes. All 17 ran for JW.
- **On the console:** the same scene with the camera moving; the 10 s line "the frame's copy ... not waited for"
  should show about as many started as passes. Also frame generation, 60 Hz titles, a screenshot and a
  state's picture, a change of resolution, since all take their frame from this path.

## Build JV: `55530041.2`, 70 fps in one scene with the 120 fps mod (core `wg-perf` `7599a69c1c`, pushed; the build = local branch `test-JV`, `e209c85`; tested: the decoder is fast enough, half the frames weren't shown: JW)

Identity `78d721c2c019101e`. It also has the disc drives' reading (off in the menus), which JU had not.

The owner's savestate (the title update's XBE, a ship's deck at night, about 1,800 draws a frame). The console's log:
GPU 12 % busy (misread: see JW), the push-buffer decoder (`hle-pb`) 14.7 ms a frame: that is the 70 fps. The title
sends 50,000 packets and 2 MB of push buffer a frame, a vertex program loaded again for most draws.

What was changed (all in the decoder, nothing drawn differently):

- `e571f27463`: programs, constants and plain state words taken a packet at a time; what is worked
  out of a program kept by its content; a texture's edge block found open 16 uses in a row
  protected again, its bytes then not hashed at each use.
- `7599a69c1c`: the push buffer looked up in windows; GET reported every 256 bytes by batched
  packets; the render thread's wake with a full fence at every 8th draw, other commands and the
  pass's end; time stamps from one draw in 16; a copied range already noted not noted again.

Measured on the PC (RADV without a GPU, 4x, MSAA 4x, the mod on, its cap lifted to 240): 103 fps
before, 181 after the first commit, about 200 after both; the decoder 9.7, 5.4, 5.0 ms a frame.
The same ratio on the console would be about 7.6 ms, under the 8.3 that 120 fps needs: a guess
until a build runs there.

Checked: old and new paths side by side in that scene, 17 million comparisons, no difference (first
commit); 45 frames in a row identical to the bit in this title, and frames 1 to 3 and 251 in
`4B4E001F`;
`tests/hle` and `tests/coh16k` pass, except two targets that don't build on this machine and
`test_batch_wrap` (`vkCmdFillBuffer`, since `44dd5558d3`; a wrapped barrier always comes just
before it, so harmless). The PC test
groups pass with `ps5.patch` made from `wg-perf` (present not run then: see JW).

To know for the next measurement:

- The 5 s line's "decoder run" and "render run" include their short spins while they wait: at a
  capped 120 fps they show little of a gain, and the render thread's time follows the decoder's.
  Compare uncapped frame rates.
- A state loaded without the mod in the `mods=` manifest has the mod's patches taken back, and the
  title then holds itself to about 65 fps.
- The first frame after this state is loaded lacks the deck and the characters (sky, water and HUD
  only), with the old core as well; from the second on it is whole. Not looked into. Compare later
  frames, and against the state's `.bmp`, the console's picture.
- Tried, no gain, left out: prefetching the push buffer ahead of the decoder.

On the console: load the state, note the frame rate, and look for flicker or wrong geometry in
other titles, since every title's draws go through these paths.

## Disc drives: a game played from its disc, internal or USB (core `wg-disc` `c0e4e39fc3`, OGBox "Games from a disc drive: the reading, not offered in the menus yet"; both pushed, no test build made, never run on a console)

**Switched off in the front end (the owner: offered later).** `kDiscDrives` in `ogbox_main.cpp` is false: no drive is looked at, no disc or card listed, no setting, nothing in the changelog or README. To offer it: true there, a setting on the Game list's page (it was `list_disc`, on by default; `pollDrives` stops the watcher when it is turned off), the README's and changelog's lines. What follows is with it on.

**What it does.** `ps5/src/platform/ps5_drive.{h,cpp}`: the disc in `/dev/cdN` is a path, `/disc/cd1/Name.iso`, opened by `ogbox_image_open` and read through the wrapped `pread`/`fstat` (`ps5_vfs.cpp`). While the game list is up a thread looks at the drives every 2 s; the disc is the first game of the Internal and USB tabs, with a card (open its page, eject, or why it can't be played).

**Which discs.** The lead-in of an original Xbox disc tells an ordinary drive of a short video part only (the game's part starts at sector 198144).
- A disc burned from an image: any drive, through the kernel's node.
- An original disc in a USB drive with Kreon firmware (INQUIRY byte 36): unlocked with `FF 08 01 11 02` (or `01`), then read.
- An original disc in one with OmniDrive firmware (INQUIRY byte 74, "OmniDrive"): plain READ(10) past the size it tells.
- Any other drive is asked for one sector of the game's part, with an ordinary READ(10), and never sent a vendor's command. The console's own drive is expected to refuse it; not proven.

**Not known until a console log shows it:** whether the PS5 gives a pass-through node (`CAMGETPASSTHRU` on `/dev/cdN`, then `/dev/passN`). Kreon and OmniDrive need it; without it only burned discs (and a Kreon drive unlocked elsewhere) work. The log says it all in its `disc:` lines: the drives and pass-through nodes there are, the drive's name and firmware, the size it tells, each step's answer with its sense code.

**Reading.** 64 KiB blocks, 48 MiB kept, 1.5 MiB ahead of a file read in order, the game's own reads first. A disc's unreadable places (its protection's) fail alone, not their neighbours. A disc or drive taken out: the reads fail; put back, the same disc goes on, another one is refused. The core asks `ogbox_drive_kept` whether a synchronous read has to wait for the drive; if so the reader thread does it, whatever its size, and the title's other threads run.

**Checked on the PC:** the whole console build compiles and links; `tests/drive` (drives made by the test: ordinary, Kreon, Kreon with state 1 only, OmniDrive, burned, no pass-through; address, undefined and thread sanitizers); the other groups; two titles run with every disc read taken as slow and 100 ms a seek, as far in the same time as with reads in place.

**To test, once it is offered:** a burned disc in the console's drive and in a USB one; an original disc in each (the message, and the log's `disc:` lines); a Kreon or OmniDrive drive if someone has one; eject from the card; a PS4 or PS5 disc in the drive shows nothing.

## Build JU: `4D5300D1.1`'s first start (core `wg-shaders` `c9c6d4fb1a`, pushed; the build = local branch `test-JU`, `7600ed2`)

**Build JU** (replaces JT): ZIP sha256 `bf9e105536c837a7699085dea64142945c6da95130896fb7d5e240df016d35e1`, identity `aea76da8f30cab2d`, version 1.1.8, in `dist/test-JU/`. **Tested on the console (log of 2026-12-30, 20:01 UTC, and the owner's word that it played correctly):** `4D5300D1.1` with both cache drives emptied and installed again: no failed read, no restart, the save loaded, 60 frames a second for the two and a half minutes after it. A second title ran beside it. All stand-ins compiled, none was missing from the list, but they were hardly put to use: all pipelines but one were known from earlier runs. A title never started before, with MSAA on, still has to show them. The jump to another quest did not come again. **On `main` since 2026-12-30.** It is JT and the two core commits below; like JT it has the three local OGBox commits that wait for a word (`4B4E001F.1`'s mod, the `cacert.pem` message, `5345000A.1`'s game fix, which is on `main` already). All 16 PC tests pass; the same files as JT.

- **What was seen:** the first start of a session failed to load its automatic save and restarted itself; after that a jump to another quest was reported a few seconds into the game. A later start of the same title played correctly.
- **The restart, found and fixed (`e84f8600a6`):** at 36 s a read of the just installed `fonts.big` failed with "Bad address", the only such failure in the log. A read done in the call opened its pages, then waited for the cache drive's writer (the file still had bytes held, only so on a first start); meanwhile the GPU's side can write-protect the pages again, and the system call into the guest's view fails. The title takes that for a broken installation, deletes its marker and starts over. Reads and writes in place now go through the RAM view, never protected, as the reader threads do. The race itself is concluded from the log and the code; `tests/coh16k` W3 makes it happen (the old code refused, the new reads, 4 and 16 KiB host pages).
- **The jump to another quest: not explained.** After the restart no read failed, and both runs load the same save, the same three level files and the same dream scene; the log holds nothing that differs in kind. It did not come again in JU, whose first load is not interrupted; that it came from the restart is likely, not proven.
- **Stand-in kinds (`c9c6d4fb1a`):** the log named 16 kinds the built-in list lacked, 10 of them only for which stages are read smoothly, as at 1x, or kept inside their triangle (MSAA). That is data now, one kind for all, and the list has them. Pictures with stand-ins for every pixel shader are the exact ones' (`4D5300D1.1` at 4x, the first two frames; later ones differ by timing alone). The MSAA ones could only be compiled (RADV), not drawn: the PC's software driver has no barycentrics.
- **Checked:** `tests/coh16k`, `tests/x86emu`, six small discs, `4B4E001F.1` and `4541007D.2` from states, a first start with empty cache drives: as before.
- **Compiled:** every common stand-in kind with RADV, without a failure, at MSAA off (19 kinds), 2x, 4x and 8x (30 each). They are made at each title's start.
- **To test:** `4D5300D1.1` started after three other titles took the cache drives, so that it installs again; a title with MSAA on and point-sampled pictures (2D sprites, menus), looked at in its first seconds.

## Build JT: the first start too (core `wg-shaders` `860b8642ad`, pushed; replaced by JU; the build = local branch `test-JT`, `c7ad48c`)

**Build JT** (replaces JS): ZIP sha256 `9459ad25c8f7f6fda0689ece13d00ddfafd454c8787a514851805e10575f79b5`, identity `2a1b205e1908dc6e`, version 1.1.8, in `dist/test-JT/`. **Tested on the console (log of 2026-12-30): some nine titles without a complaint, the frame rate of `4D5300D1.1` very good; its first start went wrong (section "Build JU").** It is JS (section below, its test list holds) and:

1. `860b8642ad`: **the common stand-in kinds are known before a title's first start.** In JS a kind was made only after a title had used it, so right after an install the first draws of each kind waited. Now `standins_common()` (`vk/draw.c`) lists 6 vertex and up to 11 pixel kinds, from the pipelines recorded in five titles, and makes them at each start for the settings in effect (exact depth, MSAA, shadow filter, dithering, the console's float depth buffer), after those kept in `standins.bin` (32 now, 8 before; an older file is still read). A kind a draw waits for goes before the others (`hle_pipe_task_next`). A title's own shaders still go first.
2. `f53162a01d`, `bc7fd4f6f8` (pushed): instructions on memory reached by emulation (Trees; `tests/x86emu`). First build with them.

Checked on the PC, from an empty folder with the PS5's kind of depth buffer: scenes of `4D5300D1.1`, `4541007D` and three of `4B4E001F` (one with MSAA 4x and the soft shadow filter) need no kind that isn't on the list (16 made, 25 with MSAA and the filter); the second start makes no new one. Six small test discs: the same pictures as before. `tests/x86emu`, `tests/coh16k` and the 16 PC tests pass.

On the PC's software GPU the first seconds of `4D5300D1.1` are slower than with JS: what was left out before is now drawn, by the long stand-in shader. What that costs the console's GPU is still the open question (section "Build JS"); the first seconds after a start from an empty folder are the place to look.

The log: `stand-ins: N kinds known, M more from the common ones` at each start; `... stand-in: a kind not known at the start (...)` for one missing on the list: add it to `standins_common()`.

To test: first start of a title after deleting its shaders or installing, and places not seen yet; Shaders in the background on and off; the log.

## Build JS: shaders without hitches or blinking (core `wg-shaders` `62ac76d27a`, pushed; OGBox `ea629fd` pushed, the build = local branch `test-JS`, `a0ab67e`)

**Build JS** (replaced by JT; replaced JR): ZIP sha256 `6002c581876468ef6aacc3def2b2ab16aadac421606e2869789b5e20efe8bacf`, identity `6851fd0b00d1f907`, version 1.1.8, in `dist/test-JS/`. Not tested on the console by itself. Besides what is below it has the three local commits that wait for a word: `4B4E001F.1`'s mod (sixth version), the clearer message for a damaged `cacert.pem`, `5345000A.1`'s game fix (on `main` already).

Asked for: no stutter and no parts of a scene missing for a moment when a title shows something the first time. Four stages, each tested on the PC and pushed:

1. `b941f738f3`: the shader caches' files are written behind the game by one thread, through the write helper (`write-broker.elf`) where it runs. The console makes a title that has written much wait about a second a write.
2. `1d14dcea9c`: a pipeline's vertex and pixel halves are compiled at the same time.
3. `d6ba7e1780`: the halves are kept (`VK_EXT_graphics_pipeline_library`) and linked; the whole, optimised pipeline is compiled behind the game and takes over. `HAKUX_HLE_HALVES=0`: as before.
4. `62ac76d27a`: a half not compiled yet is drawn by a stand-in, a shader that runs any vertex program or combiner setup from data, until the whole is there. `HAKUX_HLE_STANDIN=0`: none. The kinds used last are in `hle_pipelines/standins.bin` and compiled at each title's start. Not for shaders that read the target, colour keys, a replaced depth (`DOT_ZW`) or fixed-function vertices.

Measured on the PC with the PS5's driver compiling (no GPU), 89 pipelines recorded in `4D5300D1.1`, one after another: 15.7 ms each on average and 44.5 at most (the whole), 8.0 to 9.2 (halves), 0.1 (stand-ins made). A stand-in takes 40-95 ms (vertex) or 430-450 ms (pixel) to make, once, on a worker. Pictures: six small test discs and the first frames of seven scenes of `4541007D`, `4D5300D1` and `4B4E001F` drawn with stand-ins alone: no pixel differs from the exact shaders'; the same with the owner's picture settings for the vertex stand-ins and for `4541007D`.

**Not known: what a stand-in costs the console's GPU.** It is a long shader (about 10,000 instructions for the pixel one, most of them branches not taken). Expected small, as it draws for a fraction of a second. If a new area drops frames for a moment where it hitched before, the pixel stand-in is the first suspect.

The log, for each new pipeline: `pipeline ... linked in ... ms (vertex stand-in|kept|new ..., spirv ...; pixel ...; link ...)`, then `pipeline ... ok in ... ms (spirv ...)` when the whole is made; `vertex|pixel stand-in made in ... ms`; `cache files written behind: ...` for the disk.

To test: `4D5300D1.1` (or any title) in places not seen yet since the build is installed, once with Shaders in the background on and once off; whether anything blinks or hitches; the log. What shows no benefit is taken out again.

**Two more fixes in it, both not on `main`** (`4D5300D1.1`'s frame drops with the glow, `4D53000D`'s halo): `ddcb882f30`: glow targets that lie over one another's memory reach each other on the GPU (waits for the GPU in a 20 s scene 390 -> 1 and 600 -> 2; `HAKUX_HLE_PB_OVERTAKE=0` off); `e8d3aa434b`: a target drawn through its linear view fits a linear texture of that pitch (the halo around a highlighted character read an old picture or black).

## Build JP: firmware 14.00 and later, games don't start (core `wg-aslr` `f16a902a1a`, not pushed; OGBox `ee2261d` = local branch `test-JP`, not pushed)

**On `main` since 2026-12-28** as one commit, without `4B4E001F.1`'s mod; hakux-native `wg-aslr` itself is not pushed (`ps5.patch` holds its change).

**Build JR** (replaced by JS; replaced JQ; OGBox `1d19740` = local branch `test-JR`; its fixes are `69aa807`, pushed; core `wg-rights` `e40259ca63`, pushed): ZIP sha256
`a6fa736535b28db3f7c5da8367d646c6d57e444d7b06100dfafce49e6a14cfb9`, identity `4f0715f1fbb6ce8c`, version 1.1.8, in `dist/test-JR/`. **Confirmed on firmware 14.10** (log of 2026-12-28): the title started again once for its addresses, both helpers work, three files of `5345000A`'s save folder (owner 1:0, 0775/0664, OGBox 0:1) refused, opened and written; the game ran 60 s, 59.9 fps but for two readings of about 50 at loads, and was left by the user. Not seen in that log: the wait for a save. New against JQ:
- the hard disk's folders and files open to all, a refused one opened and tried again (below);
- leaving a game in the middle of its save lets it go on, without the controller, until the save is whole, 10 s at most (`leaveAfterWrites`,
  `pshx_core_saving`, core `nc_io_saving`: a file on E: written and open, quiet for less than 2 s, or any write there in the last 0.5 s);
  before, a pause between two of a save's writes counted as done. The rule is tested on the PC, the exit itself only on a console;
- a log kept in memory is written when a game leaves by itself in its first 60 s;
- the two payloads' startup code (`crt-firmware-14.patch`, `crt/rtld.c`): closing the libraries read the list's next entry from the one just
  freed (a use after free, reproduced on the PC with the old code, gone with the new);
- `4B4E001F.1`'s mod in its sixth version (JQ: the fourth).
Console build 0 errors, 16 PC groups exit 0, `cpu_native_test` passes, 351 entries with the startup video, no new import.
To check on a console: `5345000A` on the 14.10 console starts (else the log's `refused:` lines); a game left right after it began to save; both helpers still answer
(`elevation ok`, fast writes `in use`); the mod.

**Build JQ** (replaces JP; OGBox `8db9c56` = local branch `test-JQ`, not pushed): JP + the two payloads' fix below. ZIP sha256 `682f4d1b4e1ddb1aa602d0e3311cdbb8a882879a0e5b66c60b6e323f588fe203`, identity `8a4b161da9efcae7`, version 1.1.8, in `dist/test-JQ/`. Against JP only `eboot.bin`, the two payloads, the changelog and the two component lists differ. Console build 0 errors, 16 PC groups exit 0. Not run on any console yet.

JP: ZIP sha256 `50afac2e1512d07169bb00ad74b559ef3a302b3e33db6ebd557f4c318e1e0fda`, identity `6d9505ed3ca51c06`, version 1.1.8, in `dist/test-JP/`. New against JO: the fix below and `4B4E001F.1`'s 60 fps mod (fourth version). 351 entries, the startup video in, console build 0 errors, 16 PC groups exit 0. Not run on any console yet.

**The log's `firmware:` number is not the console's:** the owner's console is on 12.40 and its log says
13.090. The numbers below (12.59, 13.09, 14.09) are the logs' own; the reporter's console
is on 14.10 (told 2026-12-28): both fixes cover it. **A 1.1.8 test build works on
14.23, by a tester's word (2026-12-28), and their log below:** one game started and played so far, with kstuff-ng v1.06 and with
v1.05 of eymenhuda's fork. A log of 2026-12-29 (build JQ, `4D570023.2`; this tester's, on 14.23; the log's firmware number is the same as on 14.10): one restart for the addresses, then `libc.prx` at `0x99bb0000` with the guest's memory around it, both helpers fine, 208 frames; the file ends at 5.9 s with regular `alive:` lines, no crash or freeze line (copied while running, or ended from outside: not known). In the title folder `cacert.pem` and `gamedata/covers-mobcat.txt` could not be used (curl: "Problem with the SSL CA cert"; 0 covers), while `games.db` read in full: missing, or changed as text by the copy. OGBox then says only that GitHub could not be reached; naming the file is done for 1.1.9 (local commit "A missing or damaged cacert.pem is named", not pushed, in no build; the download code tested on the PC with the file missing, empty, cut, without line ends and unreadable; every PC test passes). 14.10: see the log below.
Not seen in a log: where libc.prx was, `elevation ok`, fast writes `in use`.

A user's log that says firmware 14.09 (OGBox 1.1.6, `5345000A.1`): `libc.prx` at `0xa4708000`, eboot at
`0x3056964000`. All 76 logs from 12.59 and 13.09 have them at `0x80000000` and `0x3000400000`. The
source of kstuff-ng for 14.xx says why: its debug-register trap that turns address randomisation off
is not used on 14.xx, so the title is placed at random at each start. The takeover (libc.prx at
0x80000000) was then not done, and the reservation of the guest's upper 2 GiB failed on the module.

- **Fallback layout is no way out:** with the window's hole kept (kernel's area at 0x80120000) a title
  built with the XDK dies at once on the PC (it reads the kernel's header at 0x80010000).
- **Core:** `nc_vmhost_set_host_gap(lo, hi)`: no hole, nothing taken over, a third reserved range; the
  gap must be in 0x88000000-0xC0000000 and off the Chihiro's boards (`nc_vmhost_gap_fits`).
  `guest_pc` doesn't take the gap for guest code. Linux test switch: `NC_HOST_GAP=lo-hi`.
- **OGBox:** `ps5_takeover.cpp` `Placement()` lists the title's mappings below 4 GiB (log lines
  `placement:`). None, or all where the Xbox needs nothing: the guest's memory goes around them.
  Else `pshakux_place_again()` starts the title again (`--placed N`, at most 12 in a row).
  libc.prx at 0x80000000: as before.
- **Checked on the PC:** with a mapping at the log's address, `4B4E001F.1` fails to set up without the
  gap and runs with it (2834 flips); a gap over the Chihiro's boards is refused; `cpu_native_test`
  passes; the changed files compile with the console build's commands; front end type-checks.
- **JQ on the owner's console (12.40, log `bcffecba`):** libc.prx at 0x80000000, takeover done, as before; the
  rebuilt helper answers (`elevation ok`), the rebuilt broker is in use; two runs of `4B4E001F.1` with the
  60 fps mod, no crash. 60 fps but for one scene of about 20 s in the second run: at 6x with 4x MSAA the GPU was up to
  92% busy and the picture shown changed every 50 ms while the counter said 57 to 60; then a film (30 a second).
- **JQ on a console with 14.10 (log `b2db4484`, 2026-12-28; the log says 14.090):** the module's segments are listed; each start gets new
  addresses (libc.prx at `0xce8a0000`, `0xe159c000`, then `0x19e51c000`: nothing below 4 GiB after two more starts, 2 s in
  all); `elevation ok` three times; GPU, display, sound, network and the startup video run. No game was started. The log stops
  after `alive: t=2432 ms`, during the video: the next such line was due 2 s later. No crash report and no `ends: status`, which
  OGBox writes when it closes itself. The tester said later the same day (elfldr from the same fork as the 14.23 tester's, ShadowMountPlus
  beta 13b, their kstuff build not seen): a game does start and ends at once with OGBox's "The game left" message, and the log was empty.
  Both fit the code: that message (`hakux_core.c`) means the game itself asked for the dashboard, a reboot or a shutdown, so its code ran; and a log
  kept in memory isn't written for that, unless an access violation came less than 10 s before. The tester then set the log to always
  written.
- **Two more logs from that console (`398b0281`, `3994adee`, 2026-12-28): the game runs, the hard disk refuses it.** `5345000A` boots (97 kernel
  calls), then creating `Partition1/UDATA/5345000a/TitleMeta.xbx` in `/data/ogbox/hdd` fails with EACCES and the title asks for the dashboard
  (reason 1), the same in both runs. The folders on the way open; the emulator's own journal in the same hard disk folder is written. Placement,
  helper and GPU are fine: this is not a firmware 14 fault as far as the logs show. The tester copied nothing: OGBox made the folders. The core
  made them 0775 and files 0664, less the umask (the cache folders are 0777 since 0.0.9, these never were), so only the user that made them
  writes there. OGBox is one user of the console with its helper and another without, and this tester's first log (1.1.6) is of a start
  without it. So most likely a start without the helper made them; not proven, owner and rights aren't in the logs.
  **Core branch `wg-rights`** (`35f91f3b0a`, `ae4b8a83dd` on `wg-aslr` `f16a902a1a`, in build JR): what the core makes on the hard
  disk is 0777 and 0666, past the umask (the EEPROM's file too); after EACCES the rights of the folder and the file are opened and the open is
  tried once more, with owner, rights and the process's user logged (`host_mkdir`, `host_allow`; test `tests/native/linux/hostfd.c`, run as an
  ordinary user; a game's start with umask 077). Folders already refused are helped only where the console lets OGBox change them.
  To try without a build: chmod 777 on `/data/ogbox/hdd` with all in it, or rename it over FTP: OGBox makes a new one.
- **Before that log, only a 14.xx console could show:** whether sceKernelVirtualQuery lists the module's segments there,
  whether the relaunch gets new addresses (kstuff's behaviour, not measured), and that games run.
- **Not explained:** a photo from another start shows a SIGSEGV at `0xfd000140` (an NV2A register) from
  guest code, so that start got its memory; that run's log is missing.
- **The elevation helper and the write broker, found after JP (in build JQ):** the
  log's helper was sent and never answered. Both payloads carry the payload SDK v0.42's startup code, which
  ends a payload before `main()` on firmware past 13.60 (seen in the shipped ELFs' comparisons); the same
  helper answers on 12.59 and 13.09. `ps5/patches/payload-sdk/crt-firmware-14.patch` adds upstream's
  addresses for 14.00 to 14.42, built in by `ps5/tools/build-payload-sdk.sh`; the title's SDK stays as
  pinned. Upstream's later startup code also searches for the IOMMU and quits when it isn't found: left out.
  Sizes, functions and libraries compared; `broker` tests pass; not run on a console.
- **kstuff-ng (EchoStretch), read 2026-12-28:** `f4d9463` (2026-12-27, on main, after v1.06, in no release yet)
  turns address randomisation off on 14.00 to 14.42 by another way; v1.06 and earlier leave it on. Its pull request names no
  console it was tested on. With it libc.prx should be at 0x80000000 again and OGBox takes the takeover's
  path, never run on 14.xx. Its build script gives the same reason as ours for payloads ending before
  `main()` on a firmware the SDK doesn't know. Its open issue 142 (14.23, v1.06): the console powers off when homebrew
  starts, this title and another one named; no log, no answer, so nothing points at OGBox alone.
- **ShadowMountPlus, read the same day:** firmware 14.00 to 14.42 from 1.7beta13a; nothing on addresses.
- SwanStationPS5 was read for this: it asks for no fixed addresses, so it has nothing for this case; its
  elevation goes the same way as ours.

## `4B4E001F.1`: mods for 16:9, no film grain, no depth of field (2027-01-01 and 02; **confirmed on the console, on `main`** as `c8e64e525450`, the owner's word)

Asked for: a 16:9 picture with right proportions (films and menus at 4:3 or extended, not stretched) and a clear picture as for `4D530031.5`. Three mods beside `60fps` in `ps5/mods/4B4E001F.1/`, each works alone; no build needed: consoles fetch them from `main` at their next start. In the changelog under 1.1.10.

- **Why it looked too wide**: the title draws for a TV's 10:11 pixels (presentation flag `0x100`; height / width 0.844 at camera `0xF2A170` `+0x48`), so on square pixels even its 4:3 picture is about 12 % too wide. The built-in Widescreen patch keeps that, stretches everything flat, and squeezes the films' height.
- **`widescreen`**: height / width is 9/16 and the lens is widened to match, where the projection is made (`0x235F0`) and where it is decided what is in view (`0x23730`, which the built-in patch left too narrow). Flat drawing goes through `0x1600A0` (batches) and `0x1615F0` (objects): calls from the interface's code (by return address) are drawn at 3/4 of the width in the middle; fades, lights, rain and other full-screen effects stay full. Beside a full-width background the two sides are drawn in black (see "The hole in the wall" below). Films: `0x1F24B`, 480 x 480 in the middle. Bars above and below cutscenes off (`0xF7460`).
- **Not interlaced, no anti-aliasing**: 640 x 480 drawn in full in every scene looked at; it asks for 480i, which changes nothing here, so there is no 480p mod. The full-screen copy each picture (`0x1577B0`) is the brightness setting; measured at 1x and 4x, it does not soften.
- **`no-film-grain`**: the constant grain's strength in the tables `0x2A3E48` and `0x2A3EE8`. The title's option "Noise Effect" does the same and also turns off scripted noise. **`no-depth-of-field`**: `0x162F20`, used by scenes (mode set at `0xF5692`).
- **Checked on the PC** from a fresh start, each and all four together: films, title, options, load screen, a new game's opening; from savestates: several rooms, the apartment in first person, pause, item box, map, scrapbook, notes, options, two cutscenes, next to the original at 4:3.
- **The peephole** (corrected 2027-01-01): the black bars left and right of the round mask ended where the 4:3 picture ends, so the room showed beside them. They reach the edges now (`0xFC084`, `0xFC105`, and the limit for "as wide as the screen" in the code at `0x10D80`: 510 instead of 512). Entering, looking and leaving work at 30 and 60. The window's text is the same in both.
- **The dark layer behind an item's text** (corrected 2027-01-01, from the owner's photo): it covered only the 4:3 middle, the scene stayed bright beside it. Full-width backgrounds were drawn once in black and then at 3/4 of the width; this layer (`0x110660`, 512 x 448, called at `0x110E21`) takes light away (the object's mode 62h: destination minus a fixed strength), so the black one changed nothing. An object with that mode is drawn once now, as wide as the screen (two instructions in the code at `0x10D80`). It is the only object of the program with a mode other than 44h. Checked next to the original in two worlds: middle the same, sides as dark as the original's. Pause, map, scrapbook, options and the item row looked at again: right.
  - **In the test rig the first frozen picture after a savestate is loaded is always black**, without mods too; the second is right. Open the pause or an item's text twice before judging.
  - **The generator for these three mods is `mkws.py`**; making only the 60 fps list again leaves the old file in the folder.
- **The hole in the wall** (corrected 2027-01-02, from the owner's photo): the room behind it showed in a strip left and right of the 4:3 middle. Its mask (texture `0xF000F00D`, object `0xC91C48`, drawn at `0xFC28D`) is as wide as the screen and has a clear hole. The mod drew every full-width object once in black over the whole width, hole included, so that hole was 4/3 wider than the picture's. Now only the two sides are drawn in black (code at `0x10D80`), each with the picture column of the object's own edge (texture coordinates), so a mask is whole there and the middle is not darkened twice.
  - **All other full-width pictures looked at** next to the original, by starting their event records or from the menus: the list of saves, telephone, a door's keypad (both halves), the keypad in the dark, the prison's peephole, door peephole, pause, options, map (two worlds), scrapbook, a note, item row, item text, title, a new game's first text. The maps, scrapbook and note are the same to the pixel as before. The hole by its own way (walking up, A, looking, leaving) at 30 and 60 with all four mods.
  - **Save states made without the mod** kept the camera's 0.844 and showed the 3D picture a third too wide: the lens code (`0x23629`) now puts 9/16 there. A save state also holds the program's code, so one made with an older version of a mod, or with the built-in Widescreen patch on, keeps that version: test mods from a fresh start.
  - **A trap in the tests**: the test rig's apartment states (`apg`, `ap1b`, `hole`) were made with the built-in Widescreen patch on. Their camera (0.633, zoom 0.75) and the patched bytes at `0x23F74` and `0x158B10` come back with the state, so "without mods" is not the original there. Put back first: `0x23F74` `DB 40 54 DA 70 50 D8 48 58`, `0x158B10` `FF 68 00 00 80 3F 68 70`, camera `+0x44` 1.0 and `+0x48` 0.844375.
  - **To start an event by itself**: `0xD3FF0(record, 0, 10)`; records and their rooms are in the object lists (`0x2E5B28` first half, `0x2E5B5C` second half, one pointer a world; words `tag | length << 16`, tag 0 the room, 0x18 the record).
- **Not checked**: a real scene with depth of field (only forced on in two places; both scenes the owner saved had used it before). With the built-in Widescreen patch on as well nothing crashes, but films stay stretched: leave it off.
- **The first ZIP's `widescreen` could not be turned on** ("Incompatible"): it had extra lines for the bytes of the built-in patch. **Every line of a mod must find its old bytes on the disc**, or the front end (`mod_fit` in `ps5/src/core/ogbox_mods.c`) refuses the whole mod; the core alone only skips the line, so tests with a hand-made list don't show it. Lines taken out, second ZIP handed over. Before handing over a mod, compile `ogbox_mods.c` and `ogbox_patches.c` with the core's disc readers on the PC, and call `ogbox_mods_check_disc`, `ogbox_mods_catalog` and `ogbox_mods_prepare` on the disc; then start the title with the list that the last one writes. Done for all four.

## `4B4E001F.1`: 60 fps mod (thirteenth version: **confirmed on the console, on `main`** as `c8e64e525450` since 2027-01-02, the owner's word)

Asked for: the title at 60 fps with everything at its normal speed. The mod is `ps5/mods/4B4E001F.1/60fps/mod.txt`. **The thirteenth version is the current one** (2027-01-01; sha256 of the file in `ps5/game-fixes.txt`), and the one the owner confirmed. In the twelfth one scene stayed black. The eighth, ninth and eleventh were never handed over by themselves. Test builds JR to KC carry the sixth; a console gets the thirteenth from `main` at its next start.

- **Thirteenth version** (820 patch lines): scenes that fade in over several seconds.
  - **What happened**: a scene of world 2 (cutscene played by `0xD05B0(task, seconds in, seconds out)`) stayed black until it was skipped. The screen's fade (`0x161A40(target, step)`, one step a picture in `0x161A60`, steps of whole numbers out of 128) gets 128 / (seconds * rate), cut to a whole number: over 2.1 s at 60 that is 0, so the fade never moved. The twelfth version had halved whole steps, which doesn't help a 0.
  - **Fixed**: the five places that make a step from seconds (`0xD060E`, `0xD0663`, `0xD3CEB`, `0xD3E6A`, `0xF0EBA`) hand over twice the step with the sign turned round, and `0x161A7C` takes a negative number as "half steps": it spends the odd half on every second picture. So each fade lasts as long as at 30.
  - **Who was hit**: only two events ask for more than 2.1 s: the one of world 2 (4 s) and event `43h` of world 1 (out: 3 s).
  - **Checked**: the scene of world 2 and event `43h` (fade in, the whole scene, fade out: the fade's value rises by 8 every 8/30 s in both) at 30 and 60 next to each other. 33 further events that start a cutscene, in worlds 1 to 8 and both halves, at 60: every one appears; three don't start that way at 30 either (`25h`, `2Ah`, `2Dh`). Every other place that makes a whole number from the rate (107) was read: none of them comes to 0. The final list with all four mods through every room of both halves again: 337 of 337 loaded, no hang, one crash (`0x28644`, world 6 from room 20 to 21), which happens at 30 without mods too; the three rooms after it loaded in a run of their own. A fresh start through the films and the title to a new game's opening: right. PC tests pass, the front end takes all four mods.
  - **Walking and running in that room, and in all rooms of world 1, measured again**: 60 with the mod as fast as 30 without (walk 71 to 78 against 75 units a second, run 307 to 337 against 322), with the stick half pushed, diagonally, with other buttons held, after the scene and after skipping it. Nothing to correct.
- **Twelfth version** (804 patch lines). Asked for after the hang: go through the apartment, the peephole, the other companion's fights, bosses and special enemies on the PC instead of sending the owner from log to log.
  - **How rooms and creatures are reached**: as below (world `0xF9BEE0`, room `0xF9BEE4`); the second half of the game is event bit 2 of `0xF9C12D`. The owner's savestates hold an endless-health cheat at `0x12CB67` (original bytes `f30f1186e84fcb00`): put it back before measuring damage. Health: `0xCB4FE8` (most: `0xCB500C`), the companion's `+0x400`.
  - **The companion fighting**: run with four weapons, 30 against 60. How long she remembers a touch (`0x46217`, 90 pictures, now 180) was the one thing wrong; the shots' distance (0.133 s), blows, swinging parts agree.
  - **Bosses and special enemies**, all four mods, 30 against 60: the wall monster hits at 0.63 / 3.83 / 6.73 s against 0.67 / 3.93 / 6.95; the boss with the arm, the water creatures, the nurses, slugs, the twins' and the remaining kinds' stages agree; the wheelchair (forced, its room has only a decorative one) hits at 3.9 s in both; the ghost's and the pursuer's states last equally long. No crash. Attacks that are drawn by chance were compared by their chance, not by the clock.
  - **Chances once a picture** that the second version's search had missed: six in kinds 11 and 12's code (`0xB48BC` to `0xB4A3B`, `0xCE0FE`, `0xCE147`), one written the other way round (`0xB488B`, 0.99). Halved.
  - **Time played and the hauntings** (new, 70 lines): the play time in the save file is counted in pictures (`0xF9BFFC`), so the clock ran twice as fast, and with it every haunting of the apartment: when one starts (1 minute), how long it lasts (5 minutes), how fast it takes health and is driven out by a candle. The clock goes on every second picture now (`0xF27F8`) and the places that divide it by the rate divide by 30. So saves made with an earlier version of the mod show too long a time. Each haunting's own movement follows: clock hands, rattling and rising things, the window, the shoes, sounds drawn by chance. The records are at `0xCB8398 + n * 0x34` (15).
  - **Smaller things**: dust and sparks, the pulse after a run, which idle movement comes next, the view at the start of a fall, a fade of the last world's start, things that rise and fall past the player (table `0x2B99B4`), the companion's head turning.
  - **Second complete search** of `0x33000` to `0x15C000`. The first had skipped every function that asks for the rate, steps that are themselves variables, and whole numbers. Gone through now: every `M = M op x` in floats, every product with the rate, every whole-number step, every inc and dec of a word in memory, every vector scaled onto itself. Found and fixed: the player's muzzle flash (`0x142987`), flames and flicker, insects (`0x14B8EF`), two waits of 10 pictures (`0xDC7D7`, `0xDD141`), the title screen's fade (`0x12A3EA`), a menu fade with the rate in it twice (`0x11A4D0`: twice as slow), a fall by the rate times a number every picture (`0xE48D3`, `0xE84A2`: four times too fast), crawling (`0x139DA0`), a push to the side (`0x13A7CD`), an object of the apartment that falls again and again (`0x2AC324` to `0x2AC330`), an object turned with the stick (`0x109F70`, `0x10A180`: twice as fast at full stick), a swinging part's damping (`0xBD7A7`), a walk of pictures (`0xF1072`), a fade (`0xEABDD`), the companion's 16-bit tallies (`0x5018F`, `0x501BE`: they would have overflowed after 18 minutes instead of 36).
  - **Third search**, by comparing memory and by every load, change and store of 8, 16 and 32 bits: the static noise of the screen in the last parts (new strips, their length and wandering, `0x163840` to `0x163994`; its second form `0x163FDD`, `0x1643C6`; the levels it goes to, `0x3A610`), the companion's wait after a hit (`0x4725B`) and the ageing of her marks (`0x49F81`, `0x49F92`), a pressed key's light on three keypads (`0xD949B`, `0xDFBA5`, `0xEC745`), the way back to the title by holding two buttons (`0x340A4`), a random wait of 5 to 10 seconds (`0xE31F1`), the first wait of a repeating key in the saves' menu (`0x16B902`; the other direction was done), the shake of the chosen line in the notes (`0x121B86`). Strips at 30 and 60: 2.1 against 1.9 new ones a second, 1.47 against 1.50 s long.
  - **A fault of the list itself, found and closed**: new numbers are put into unused numbers of the program where one fits; two of those were themselves changed by another line (`0x10A261`, `0x49F53`). The list is now made again without any number that another line changes.
  - **The core's limit of 512 patches** (`MAX_HOST_PATCHES` in `native/core/mods.c`) is for title updates only; a mod for the disc's program may have more lines.
  - **The widescreen mod's peephole** was too wide as well: corrected in the same round (`widescreen/mod.txt`).
  - **Checked**: The final list through every room of both halves of the game, all four mods on: 337 asked for, 336 loaded, no hang; the one left (world 5, room 15, second half: a read of 0 at `0x31BE4`) and, when several rooms follow each other, room 21 of world 6 (`0x28644`) fail the same way at 30 without mods: that is the jump into them, not the mod. About 550 objects and items tried in 250 visits; 73 unclear ones repeated at 30 without mods: 68 the same, 5 different for reasons of the test. The memory of 193 rooms compared at 30 and 60; of what moved twice as fast, only the static noise was a fault. Item, peephole, text, fresh start to the first film and a new game to its opening repeated with the final list. Play time and the hauntings' counters after 10 s: equal at 30 and 60.
  - **How to look for what is left, better than before**: the same room at 30 and at 60, the memory copied twice, 4/30 s apart, ten times over; list the words that move twice as far. And at 30 alone: which words of the running tasks (300 of `0x430` bytes from `0xDC9140`; function at `+0x404`, state at `+0x410`) go up by one each picture; then look up what reads them.
  - **A trap in the tests**: the list of patches for the test rig freezes the random numbers unless told not to. With them frozen a hospital room waits for a number that never comes: that was not the mod.
  - **Not run**: stabbing the last boss's big body to the end, a wheelchair that attacks by itself, the pursuer in a room where he stands behind a door, the burning ghost of one forest room in the second half, a real scene with depth of field. Fixed from the code and not seen in motion: the muzzle flash, the title's fade, the insects, crawling, the waits of 10 pictures, the later companion's head, and of the third search everything but the static noise.
- **Eleventh version** (one line more, `0x12E550: 75 07 -> 90 90`): picking up what lies low.
  - **What happened**: for an item on the ground (`0xD5490`) the player bends down (action `0x4F`), and `0xD53E0` waits until `0x12FDF0` answers 2: the animation's picture number (`0x1FA90`, thirtieths whatever the rate) has reached `0x12E540(28)`, which is 28 * rate / 30. At 60 that is 56, and the animation ends before. The player stood up and could not be moved again; the game itself ran on, drawing the same picture. In every version of the mod since the first. Putting things down (`0xE4A50`) waits the same way.
  - **How the log showed it**: no error, and every second exactly the same number of draws and vertices: the title waits for something, it has not crashed.
  - **Found on the PC** with the item the owner had stopped at: a savestate in the forest, the "taken" bits cleared (`0xC8E2A0` + (world * 50 + room) * 8), the room loaded again (`0xF9BEE4`), the player put beside the item, A pressed. Items on tables and the texts of scripts don't bend the player down, so tests with those showed nothing.
  - **Checked**: three items in three rooms, 30 against all four mods together: question, yes, taken, walking on; bending down takes 1.0 s in both. All places that compare an animation's picture number with something made from the rate were gone through (25, and those behind six helpers): this was the only one left.
- **Tenth version** (585 patch lines with constants):
  - **Stairs jumping in a cutscene**: at 60 the cutscene player (`0x15BF40`) makes an in-between picture of two key pictures; where something jumps back by a step, as an escalator does, or the camera cuts, that gave a wrong one. Such places keep the first of the two now (code at `0x10A00`).
  - **The companion**: turning and gathering speed while she follows, pushed back before a blow, kept out of the player. From the owner's savestates: positions within a few units of 30 fps, at most 38 in 629 when she walks alone.
  - **The later companion fighting**: swinging parts, whip crack, muzzle flash and getting up again were changed by reading the code. Run on the PC for the twelfth version.
  - Dogs: the same as the seventh version within a unit in three fights.
- **Lesson, twice in one day: a function without visible callers is not free.** The eighth and ninth versions' code lay at `0x15B040` (runs once at the start: a fresh start crashed), then for an hour at `0xD3960` (a callback whose address is built in code: the opening scene of a new game crashed). Tests from savestates show neither. Long code belongs in the free part of the header page (`0x109FC` to `0x11000`, with `0x10108: FC 09 00 00 -> 00 10 00 00`; all four bytes, `mods.c` looks for them): `60fps` has `0x10A00`-`0x10C00`, `widescreen` `0x10C00`-`0x10E00`. **Every version gets a fresh start up to a new game's opening scene, not only savestates.**
- **How the title keeps time**: one fixed step a picture, no skipping. `0x157C30` returns the rate (int at `0x269778`), `0x157C40` its inverse; about 625 places ask, so most of the game follows the rate by itself. The present interval is `0xFB92F0`; the animation clock (`0xB134E8`, set at `0x33F03`) and the monsters' step (`0x2A6B04`-`0C`) are separate.
- **What didn't follow**: timers counted in pictures (doubled), fixed steps a picture (halved), damping (square root), blends (1 - sqrt(1 - t)), a rate's own steps (a quarter), every Nth picture (every 2Nth). The monsters' wobble and spring `0x27A70` (38 callers) is rewritten in place and still returns the new position. The companion's speed (`+0x158`) is halved where it is used.
- **Room for code**: the `int3` padding between functions and the free part of the header page. Functions that seem to have no callers are not free: `0x1822F0` is reached through a table and crashed the start.
- **Films**: the loop shows a picture only when the film has a new one. 136 and 135 pictures in 5 s, without and with the mod.
- **Checked on the PC, 30 against 60 over equal game time**: forest and apartment (standing, walking, stopping: positions within a few units, nothing in memory left at double speed but counters that are compared with the rate), title and difficulty menus, new game's texts and camera moves up to the bedroom.
- **The owner's first test**: in the apartment (first person) the walk looked twice as fast. Found: the distance walked was right, but the walking sway and with it the footstep sound (`0x101BCD`), turning (`0x12D1C6`, `0x12D5DC`, `0x133338`, `0x13340A`) and looking up and down (`0x12D560`-`0x12D6E0`) moved by a fixed step a picture. Fixed, with the feet settling on the ground (`0x130A47`-`0x130A89`), two more blends (`0x1408AE`, `0xB1514`) and the save screen's pulse (`0x128A68`). 
- **The owner's second test**: monsters that had been knocked down got up at once. Found on the PC: chances drawn once a picture were drawn twice as often. The clearest is kind 7 (`0x9CDA4`): on the ground it stirs with a chance of 1 % a picture and then mostly gets up. Measured with five of them (world 5, room 5): it stirs once in 2.8 s at 30, once in 1.4 s at 60 with the mod's second version, once in 2.8 s with the fix. 49 such chances are 1 - sqrt(1 - p) now (`0x6DD4D` to `0xCF028`: stirring, noticing, attacking, cries; the dogs' `rand % n` at `0x91049`, `0x910A4`, `0x910D3`, `0x92FAE` doubled). Chances drawn once an event (after a timer, at an animation's end) are left alone. The owner did not report it again in the third test.
- **Monsters, 30 against 60 with real hits**: dogs (kind 10), the ghost (13) and kind 3 take the same damage, recover the same and lie equally long: their timers count seconds. The ghost gets up at once without the mod too, unless its strength is 0 and a draw against its health succeeds, or its health is 0 (60-120 s).
- **The owner's third test**, with two savestates made without the mod: animations of the head-up display too fast, and the street outside the window about twice as fast. Both were there on the PC and are fixed in the mod's fourth version:
  - **The street**: `0x14DEA0` moves the walkers and cars (record: direction `+0xF0`, position `+0x100`, waypoints `+0x110`, speed a picture `+0x180`). The speed is halved where it is used (`0x14E045`, `0x14E21A`), not where it is stored, because the walk animation's rate is taken from it; the look-ahead is 30 pictures instead of 15. Spawn times (`0x14BFF0`, `0x14C02E`, `0x14E5C0`) and the object in the sky (`0x14D7AE`, `0x14D826`, `0x14D941`) follow. Measured over 1.5 s: 402 values at double speed before, none after, 461 the same.
  - **Head-up display and menus**: almost everything there counts pictures. A counter now goes on only every second picture (`test`/`and` with the picture counter `0xFA0224`), so all the values it is compared with stay as they are: health meter (pulse and shake `0x10FA3C`, `0x10FCDF`; slide `0x14F5C1`), selection brackets (`0x10EC36`), item text box, item list and its arrows, and others from `0x110B75` to `0x127742`. The eye icon's pulse (`0xF79D3`) has half its step instead. Fade-outs whose fade-ins were already right: `0x119E75`, `0x12323D`, `0x123AAD`, `0x1200B0`. Map scrolling `0x11DB3C`-`0x11DCF2`.
  - Compared picture by picture at 30 and 60: eye icon, item bar, brackets, item text, health meter, pause, options, notes. Only read: map scrolling, the results screen's particles (`0x129723`), the item list opened from the notes. The counters in the results screen (`0xCA7FE0`), the map and the item icons (`0xCA3624`) are compared with the rate and are right without a change.
  - A fan or other animation that already runs in a savestate made without the mod keeps its old step until the room is entered again.
- **Seventh version** (520 patch lines). The owner's test of the sixth found the player gliding in the standing pose while moving with a
  raised weapon. Reproduced on the PC from a savestate, 30 against 60. Two limits still belonged to 30 pictures a second:
  - `0x13AF97`: the walk with a raised weapon (motion 32, number at `0xCB5378`, direction at `0xCB537C`) is chosen only when the stick's value
    reaches 0.9; the value is halved at 60, so `0x13AF60` always answered "no direction" and motion 30 (standing) stayed. Halved. All 64 places that
    fetch the stick's block (`0x12F780`) were gone through: every other fixed limit is zero or was patched already.
  - `0x132B03` (in `0x132660`, the check of the player's step against walls): a slide longer than 1 to 1.4 times the step is refused. At half the step
    the player stopped dead in corners, 5 to 10 pictures long, in 3 of 8 dodges past two trees; never more than 2 without the mod. The limit is doubled: none in the same
    8, and no step longer than the original's. This was the catch on a corner noted for the sixth version.
  - Checked: 49 runs (walking with the raised weapon in all directions, half-pushed stick, strikes, charge, dodges, pistol, walking along walls, second strikes,
    another level, the apartment in first person), comparing motion, direction, action and distance. Left over: a raise ends about 0.07 s sooner at 60, as each
    change of action costs a picture. A cold start reaches the opening film.
  - **A lesson:** the fifth and sixth versions' check of this walk compared only the distance. Compare the motion number and pictures too.
- **Sixth version** (516 patch lines). The 30 fps original is the reference: both rates start from one savestate, with all patches in
  before the first picture, the random numbers frozen, and timers and running clips converted; then every picture is compared. Found and fixed:
  the camera's pull into its zone (`0x103715`, 30 % a picture) and its climbing speed (`0x100A86`, distance / picture time, used squared): it swung
  about twice as far while Henry walked, and his path bent with it (view angle after 2 s 0.307 at 30, 0.272 before, 0.305 now);
  the dogs' stride and turn per clip section (`0x9026C`, `0x904DC`, twice as fast), how far they can turn in a picture (`0x907E0`), their footstep
  sound (twice a step); a random push of another creature (`0x884A0`). Henry's walk, run, turns, aiming, pistol and charge and the camera
  are within about 5 % of 30 fps (a half-pushed stick: 12 %), the dogs' actions start within a picture. A dodge along a wall can catch on a corner at 60 (1 of 6 tries; in the
  open it is right within 2 %). Not compared: Henry bitten or knocked down, blows landing on a dog. Disc started from cold up to the new game's text.
- **Fifth version** (498 patch lines), after comparing with the PC port's frame rate unlocker by pezie (no licence: only read for which parts of the game need care, none of its code used). Henry's state was recorded every picture at 30 and 60 with the same buttons:
  - **Blows with a weapon** were wrong in the fourth version: the moment a swing can hit opened 0.42 s after its start instead of 0.24 s and lasted 0.03 to 0.3 s instead of 0.16 s. The action's time is read in 22 places as a clip position at 30 a second (`0x136BDD` to `0x1434CE`), and `0x13AEA6` takes the rate. Now 0.22 s and 0.16 s.
  - **Walking with a raised weapon** hardly moved him: the stick's value is scaled by 30 over the rate (`0x12F6D4`), so limits compared with it are halved (`0x130E4A`, `0x1365F6`, `0x13B6CA`, `0x1333E7`), and the step made from it is doubled again (`0x133BD8`). Now 273 units a second in both.
  - **Screen fades** with a fixed step (18 calls of `0x161A40`; `0x161A7C` for the slowest), turning towards a thing before it opens (`0x101D4A`) and the waits after it, aiming and turning weights (`0x790E2` to `0x7943B`), the peephole (`0x10A20E`). The save book opens after 0.8 s in both, 0.4 s before.
  - Measured the same at 30 and 60, within 0.1 s: equipping, raising and firing the pistol, turning, walking. A dog that walks into Henry pushes him at its own speed in both. A fresh start reaches the new game's texts.
  - A jump into the middle of replaced bytes would crash: the generator now refuses such a patch.
  - Not found or not looked at: the giant gate, the slug chain, the haunting effects, the title's ash.
- **Reaching monsters on the PC**: write the world to `0xF9BEE0` and the room to `0xF9BEE4`. A monster's state is the two words at `+0x410`, its body's state `+0x3C`, its health record's address `+0x34`, its private data's `+0x24`; the first is at `0xDCA630`.
- **How to look for what is left**: comparing positions misses this. Record the memory of every picture at 30 and at 60 over the same game time and list the values whose path is twice as long. Set the running rate values too (`0x269778`, `0x26977C`, `0xFB92F0`, `0xB134E8`-`F0`) when the state was made without the mod. After the fix the apartment lists nothing (walking, turning, looking, buttons), also from a fresh start with the mod on.
- **Not run on the PC, only read and calculated**: sway in look-out scenes, most in-game cutscenes.
- **Left alone, unsure**: `0x680C0`, `0x683D7`, `0x69292` (a factor from 1 to 2 that seems to change on hits).
- A savestate made without the mod keeps the old code: test from a fresh start or a memory card save.

## Build JO: performance: `4541007D.2` waiting for the GPU, and what Cemu-PS5 has for OGBox (core `wg-iy` `44dd5558d3`, pushed; Mesa patches `0027`-`0029`; OGBox `a6acce5`)

ZIP sha256 `eb95db6e39d4095eb0b3aeb9b5c8dd88dafe1a5f1d1be81976cdd5d009f35ef3`, identity `cc78013fa57e0c8c`, version 1.1.7, in `dist/test-JO/`. Against JN's ZIP `eboot.bin`, the changelog, the import list and the two licence files with the component revisions differ; new are the three `4541007D.2` mods already on `main` (348 entries, the startup video in). Console build clean (0 errors); 16 PC groups exit 0.

The console's log (1.1.7, 4x, MSAA off): 60 fps down to about 32. The GPU is busy a third to under half of the time; the core's decoder waits for it 12 to 14 ms a frame, twice a frame. Reproduced on the PC from the savestate. Fixed in the core:

- **The first wait:** the title samples a 640 x 240 part of its 1280 x 480 target `0305b000`. The core's own copy of that part counted as a newer image over the target (`coh_overdrawn`), so both landed in memory at the next draw. An exact copy, neither drawn into since, no longer does (`part_src`).
- **The second wait:** 63 strips take their vertices from that target's pixels (`vb_land`). The image is copied on the GPU into a vertex buffer now, once for all of them (`vb_from_image`, `g_hvcopy`).
- **Found on the way:** with nothing landing, the pages' written bits stay set and the part was copied again for each of the 63 strips, each time ending the render pass (`target_part`). It made the PC a third slower until fixed. A lesson: compare "passes ended by why" (`HAKUX_HLE_PROF=1`) before calling a removed wait a gain.
- **Readback of a scaled target in one pass** (`hle_down_pass`): it was a copy region for each column and row, 1760 for this target, and RADV runs each as a draw of its own. For every title that reads a scaled target back.
- **An older fault, seen above 1x only:** a smeared band at the right and bottom of the picture. A linear texture that is part of a larger scaled target is kept half a guest texel inside its edges now, not half an image pixel (`psh.c`, `HLE_NVRECT_GLSL`). For every title that samples part of a scaled target.
- Measured on the PC: landings and waits 1 in a whole run, 363 before. The frame rate there is the same in both ways, as the software renderer is always the limit: **the gain on the console is not known**. `HAKUX_HLE_PB_GPUCOH=0` and `HAKUX_HLE_DOWN_PASS=0` are the old ways.
- Checks: 24 picture tests, old core against new (six programs, 1x and 2x, MSAA off and 4x), the same but for the dashboard's clock; the title at 1x, 2x and 4x; the validation layer with synchronization checks finds nothing new; `cpu_native_test` and `test_psh` pass.

**Taken from Cemu-PS5** (`Press5elect/Cemu-PS5` `3e81004`) into `ps5/patches/mesa-27`: `0027` (its 0039, a race that could end all waiting for good; OGBox submits on one thread and looks on another), `0028` (its 0005, waits that end sooner), `0029` (its 0031, the submit call on its own thread: it held OGBox's render thread 1 to 18 % of the time in that log). `suspend_ms` in the log is a thread of its own already and costs the render thread nothing. The driver is built with them (`radv-crux2`, Mesa `f330fc55405`). On the PC, against a simulated GPU: a wait of 3 ms ends 0.1 ms late on average, one of 16 ms 0.5 ms; the race shows at once with the old order and never with the new.

**Not taken, and why:** 0036's first half and 0002/0038 (OGBox uses dynamic rendering, `vkQueueSubmit2` and a render thread of its own); 0021, 0022, 0037 (geometry shaders: the core has none); 0027, 0029 (Mesa's disk cache: the core keeps its own pipeline cache); klog on a thread of its own (OGBox has it since 1.0.4, `pshakux_log_later`; no refresh is skipped in the log). **Left to try, one at a time:** `RADV_PS5_DRAW_ON` (0036), 2 MiB blocks for large pages (SDK 0003: the guest's memory), stray reads answered with zeroes (0033, 0034: against GPU faults, not for speed).

**Confirmed on the console** (log of 2026-12-27): `4541007D.2` at 4x holds 59.9 fps, 3 of 90 readings under 45, no landing after the first; everything looks correct to the owner. `54510018.1` (MSAA 4x), `43430001.1`, `54540019.3` (6x) and `5454000F.2` ran too; no driver error. In the last one `agc_ms` was up to 1.4 s of 10 s, now off the render thread.

What was asked to be checked: `4541007D.2` at 4x: frame rate, the picture's right and bottom edges, glow and focus effects. Any title: no freeze, stutter or fault that was not there before (the driver's three patches are in every title's path). In the log: `targets' images landed`, the decoder's GPU wait, `agc_ms`.

## `4541007D.2`: mods for a steady 30 and 60 fps, and 16:9 (OGBox `0c3fd89`)

**Confirmed on the console**, with the sharp picture mod; all four on `main` as `b9975e9`.

- **Uneven pacing without mods** (30/31 fps on the console; the last log has about 90 pictures held three vblanks): the frame's end sleeps in whole ms, reckoned from 59.94 Hz (`0x2751B0`, called at `0x27567D`), and shows the picture at the next vblank, so on a 60 Hz panel one comes a vblank early or late now and then. The core is not at fault.
- **`30fps`**: the sleep is out; the swap (`0x1F3CA0`) gives D3D's present interval (`0x4C417C`) the vblanks a frame lasts (`[0x5CBC98]+0x90`, 2), and the title's own vblank interrupt keeps to it. **`60fps`**: the same with that number 1 (`0x1D773`). While a film plays (`[0x5CBCA0]+0x9E`) the interval is always 2.
- Measured on the PC at the display's flips, vblank at exactly 60 Hz, films for 20 s: without mods 27 pictures off two vblanks, with `30fps` 3, with `60fps` 2; the 3D start screens before them: every picture 2 (30) or 1 (60). Films stay at 29.9 a second. Title clock = real time in both modes. In the level after a fresh start `60fps` ran at 49-50 fps with a software renderer, title clock right. Time the flips, not the swaps in the push buffer: those come unevenly in films and prove nothing.
- **`widescreen`**: Esppiral's PAL patch only widens the lens; here the camera's tangent is times 4/3 across and unchanged down (`0x280695`, `0x2787A4`). People keep their proportions with the display's aspect at 16:9; menus, text and the on-screen display are stretched.
- `60fps` needs a fresh start (the number is stored when the title starts); a savestate made without it stays at 30. 16 PC groups exit 0.

**To check on the console:** each of 30 and 60 (one at a time): the frame rate counter steady, films at their rate, fights, driving and the physics at normal speed at 60; widescreen with the aspect ratio at 16:9.

## Build JN: `4541007D.2`, soft picture and slow at 4x (core `wg-iy` `d9deb92d37`, pushed; OGBox `f940679`)

ZIP sha256 `0f195bbfed6ac75719b5500031c9a55b705c368aebc5bb845af8904f6f2e13da`, identity `49eaf4e8397fd9e2`, version 1.1.7, in `dist/test-JN/`. Against JM's ZIP `eboot.bin`, the changelog, the two licence files with the component revisions and the `4D4A0009.1` 60 fps mod's description differ; new are the `4541007D.2` sharp picture mod and `4D4A0009.1`'s 30 and 120 fps mods (342 entries, the startup video in). Console build clean (0 errors).

- **Slow at 4x**: fixed in the core, `wg-iy` `d9deb92d37`. The title binds one memory (`0305b000`, 1280 x 480) as both colour and depth for about two dozen full-size copies a frame, depth and stencil tests off in every one (67 of 67 logged). Each bind could write the colour words into the whole depth image (`HLE_OP_ZWRITE`). Now that waits for the first draw that tests depth or stencil, or the first clear of them (`zwrite_use`, `pb/pbdraw.c`). From the owner's savestate at 3x on the PC, a software renderer: 81 frames where there were 19 in the same time; the scene looks the same. How much the console gains is not known: its logs of this title are all at 1x. Any title whose depth buffer lies over a colour target goes through this.
- **Soft picture**: the title makes its device with 2-sample quincunx (`0x1121`), which blends every pixel with its neighbours at any resolution. Mod `ps5/mods/4541007D.2/no-aa-blur` (Sharp picture): the type is `0x1021` (linear), as in `4D53004B.5`'s mod. From a fresh start on the PC the title takes the linear filter (its down-filter draw's texture filter and coordinates change) and its logo's edges are sharper. The device is made at the start, so a savestate made without the mod keeps the soft filter. **Not on a console yet.**
- Checks: the picture tests as before (the dashboard but for its clock), the depth blit test in its four modes the same, `cpu_native_test` passes, 16 PC groups exit 0. The start hang below showed twice: once with this core, once in 40 runs of the older one, before anything is drawn.

**To check on the console:** `4541007D.2` at 4x: faster, and lamps, shadows and blending as in JM; with the mod from a fresh start: sharper. `43430001`'s shadows, and a title that draws its sky against a copied depth buffer, as before.

## Build JM: `4541007D.2`, lights through the walls (core `wg-iy` `1a62fe11c5`, pushed; OGBox `0ac37c7`)

ZIP sha256 `45f52bd7fc097078962f466574950129813d14d759eadc06e4697e4d84d3470d`, identity `33dabb0589ceae47`, version 1.1.7, in `dist/test-JM/`. Against JL's ZIP only `eboot.bin`, the changelog and the two licence files with the component revisions differ (335 entries, the startup video in). Console build clean (0 errors).

Reported after build JL with a savestate; reproduced from it on the PC, fixed, **confirmed on the console**.

- **Cause.** For each lamp the title draws 16 points that compare the scene's depth buffer (a D24 shadow buffer) with the lamp's depth, adds them up in one pixel of a 1280 x 480 target, then draws the glow as bright as that pixel. The compare's r went through `nvproj`, which bounds coordinates at 1e7; D24 reaches 16777215. A lamp's 16749300 became 10000000, nearer than the wall's 16489077, so every lamp counted as seen.
- **Fix** (`shader/psh.c` `shadow_sample`): r is its own r / q for D24 and for an uploaded F24 texture, as it already was for an F24 target (`49470004`). D16 and F16 end below the bound and generate the same GLSL. The same cut held for every title with a D24 shadow map whose receivers lie past 0.6 of its range: look at shadows in such titles on the next build.
- **Checked:** the savestate's scene, one frame's 14 lamp tests read back: before, all 255 (seen); now 0 for the 12 behind walls and 255 for the 2 in view. Same picture at 2x with MSAA 4x. `test_psh` has the case; mesh, self, fade and depth copy pictures identical, the dashboard's but for its clock; the 16 PC test groups pass (`present` does not run on the PC).
- **Left as it is:** in the first frames after a load, while the points' shaders still compile in the background, a lamp can show through for a moment.
- **A console savestate on the PC:** run with `NC_HOST_PAGE=16384`; the gate's far calls in it hold the console's code selector (43h, Linux 33h), rewritten in a throwaway binary only.

## Build JL: `4D570002.1`'s width, `43430001.1`'s shadows, issue #72 (core `wg-iy` `dec3934ddf`, pushed; OGBox `e22af30`)

ZIP sha256 `694c5aa93ab9db311aaab854d84c241107545a5382b64f89461143bb4d0fb007`, identity `10ac21dfeede2620`, version 1.1.7, in `dist/test-JL/`. Console build clean (0 errors), the first console compile of all three; the startup video is in. PC tests pass (`present` does not run on the PC). The three parts are in this section and the two after it.

### `4D570002.1`: the picture at the left, a black bar at the right

Cause found in the owner's log and photo and fixed; shown with a test program, **not with the title itself** (no disc image here) and not on a console.

- **Cause.** The title shows a 640 x 480 16-bit frame in rows of 1536 bytes (`av: display mode 88070701 format 11 pitch 1536`). Its D3D (3925) pads 640 pixels to 1536, as pbkit's pitch table does. `mode_size` took the width from the pitch alone, which also fits 720 pixels, so the display was 720 wide and its last 80 columns, never drawn, were the bar.
- **Fix** (`pb/pbdraw.c`). The mode word goes along to the decoder (`hle_pb_display_mode_word`) and `sd_word_width` gives an SD mode's width from its bits 23:16. The D3D mode tables in the programs we have all agree on it. Only one case changes: a pitch that reads as 720 with a word that says 640. `linear_size` sizes the targets in such rows as wide as the display. In our logs no other title does this.
- **Checked:** a test program with the title's mode, format and pitches logs the same `display 720x480` and shows the same bar before; now 640 x 480, edge to edge, at 1x, and at 2x with MSAA 4x and 32-bit colour. `cpu_native_test` passes; the mesh, self, fade and depth copy pictures are identical, the dashboard's but for its clock; the 16 PC test groups pass (`present` does not run on the PC).
- **Rumble:** strong in this title, and no fault. It adds up to five effects a motor, to full strength; `take_rumble` passes its values on unchanged.
- **To try on a console:** the picture fills the screen's width, in the intro, the menus and a race.

### Build JL: `43430001.1`, no shadow under the characters (core `wg-iy` `45f64fcc75`, pushed)

Cause found in the owner's log (its draw log) and fixed; shown with a test program, **not with the title itself** (no disc image here) and not on a console.

- **Cause.** The title draws each room as a finished picture, then each frame blits the room's ready-made depth (`03820000`, 640 x 480, 32 bits) over its depth buffer (`0394c000`, D24S8, surface 3), before its characters. `object_at` and `rows_at` skip depth targets, so the copy was made in memory only and the depth image stayed cleared to 1.0. The characters' shadow volumes (z-pass, stencil up on one side, down on the other, then a full-screen quad where the stencil is 1 or more) passed on both sides everywhere and cancelled out. For the same reason nothing in the picture could stand before a character.
- **Fix.** `zblit` (`pb/pbdraw.c`, from `hle_pbd_blit`): the blit's rectangle goes into a helper image and from there into the depth image as depth and stencil (`HLE_OP_ZWRITE`, now with a rectangle; `vk/zread.c hle_zwrite_pass`), into the multisampled image when that is in use, so the frame stays multisampled.
- **Left as before:** a source that is a render target's memory (`4D5300D1`, `55530041`, `5553001D`, `55530038` and `4D530051` park frames in a depth buffer's memory in our logs), a source a depth buffer was blitted into (its words never were the image's depth), 16-bit and floating-point depth, another pitch, swizzled depth, and depth written by the CPU without a blit. The first two log one line, `blit over depth buffer ... in memory only` (8 at most).
- **Checked:** the test program blits a depth and stencil picture over its depth buffer, then a 60 x 60 piece, and draws a mesh through both tests. Before: the whole mesh. Now: only where the two pictures let it, at 1x and 2x, with and without MSAA 4x (238 of 238 passes multisampled). The Vulkan validation layer reports nothing new. Core without warnings, `cpu_native_test` passes, the mesh, self and fade pictures identical, the dashboard's but for its clock; the 16 PC test groups pass (`present` does not run on the PC).
- **To try on a console:** the shadow follows the character, and pillars and gates in the picture hide a character behind them. The log then has `blit 640x480 into depth buffer`.

### Build JL: issue #72, the flipping debris and the blue flash (core `wg-iy` `4b8fab61cf`, pushed)

Reproduced, fixed and checked on the PC with `4541007D.2` itself, from savestates; on the console with JL the title works but for its lights (section above).

- **Debris flipping between dark and pale** (`724f4a874a`). The debris (4-vertex quads, vertex program `0346131727de85a1`) has fog on and writes no fog distance, so it takes the one the last program left: the characters', drawn before it. We ran that program on `g_pd.cur`, not on the draw's last vertex. With vertex arrays that is leftovers, and through a skinned mesh's bones it gave -1561 to 4496 where the scene's distances are 3 to 17. Past the fog's end the planks are all fog colour (pale). `fc_vertex` now reads the last vertex from the arrays, as xemu does.
  - 420 frames from the same state, old against new: the planks pale in many old frames, in none of the new; every other pixel of the scene the same.
  - Any title whose programs leave the fog distance out can change with this, for the better by the same reasoning. Until a title first draws so, nothing is copied (before, 256 bytes a draw).
- **The street gone for a frame, the blue clear colour in its place** (`4b8fab61cf`). The fixed-function shader's key held state an unlit draw ignores (normalization, lights, colour sources), left by the draws before. When it changed, the same shader was compiled again as a new pipeline, and "Compile shaders in the background" leaves draws out until theirs is ready. `hle_ffhw_canon` clears what the shader doesn't read. Replayed: 2 blue frames before, none now; 49 pipelines before, 44 now.
  - A pipeline that is really new still leaves its draws out while it compiles, with that setting on. That is the setting's price, not this fault.
- JK's colour watch is out again (`8db3f2fbe8`). It could not have shown this: it skipped draws of fewer than 8 vertices and didn't look at fog.
- **Checked:** core builds without warnings; `cpu_native_test` passes; host tests 36 of 39 pass, the other three don't compile on this machine (`test_vkcompat`: no Vulkan headers, `test_texpack`: no glib, `test_apu_dsp_dma`: two unused variables under `-Werror`, a file not touched here); new `test_canon` (20000 keys, the same shader text before and after); the pictures of the mesh, self and fade programs identical, the dashboard's but for its clock.
- **To try on a console:** the burning street with "Compile shaders in the background" on: the planks keep their colour, and no blue flash as the fight goes on.

## Build JK: a draw's colour logged as it jumps (issue #72) (core `wg-iy` `83ae3ce602`, pushed; OGBox `13aa19e`)

ZIP sha256 `adad718e8e57c9a29ac2e7436d47dda47a827bbdca2706d77bba7edacf31cfad`, identity `a023806fde01c5cb`, version 1.1.7, in `dist/test-JK/`. Against JJ's ZIP only `eboot.bin` and the two licence files with the component revisions differ, and the `4D4A0009.1` 60 fps mod is new (335 entries, the startup video in). Console build clean (0 errors); PC tests pass (`present` does not run on the PC: no Vulkan headers).

**Logging only, for `4541007D.2`'s debris** (open tasks, #72): nothing drawn changes, so no changelog entry. The quick menu's "Log What the GPU Draws" also starts a colour watch (`pbdraw.c` `colour_watch`), for a minute at most: a line, `colour watch: ...`, when a fixed-function draw, or a program's with normals, comes out in a colour more than 40 of 255 away from its last frame's, with N.L of lights 0 to 3, the colour's array and the registers that changed. It works the colour out on the CPU (`cw_lights`, no skinning, the colours from the material; `cw_program`, the vertex program itself). At most 40 lines a draw, 1500 in all.

- **Checked on the PC:** four test programs with the watch forced on in a throwaway binary: lines come, the pictures are the same with it on and off (the dashboard's clock digit apart, which differs between any two runs), and no lines without the request. A lit fixed-function draw was not among them: the lights' sum is checked only by reading and by running it on unlit draws.
- **To read the log:** a jump in "result" with it: the cause is in the lights or registers the line names. No jump though the planks flip: the fault is after the vertex stage (textures, combiners, the back end).
- The watch is out again (section above).

## Build JJ: issue #69, a freeze when Start skips a cutscene (core `wg-iy` `956ba6ae19`, pushed; OGBox `1daba04`)

ZIP sha256 `7b54105d101cd9b5d8cbd74dda6f6f5e2b38cfa8c18c572da271b2e9d6246d4d`, identity `36138a7510080141`, version 1.1.7, in `dist/test-JJ/`. Against JI's ZIP only `eboot.bin`, `param.json`, the changelog and the two licence files with the component revisions differ; 332 entries in both, the startup video in. Console build clean (0 errors).

`4D4A0009` freezes for good when Start is pressed in a cutscene. Reported as #69 with an image about 1.4 GB short of a full one; the owner's full image does the same (log `21f41b0f`), so the image isn't the cause.

- **The cause:** the title's allocator (`0x19A2F`) looks for a free, 64 KiB aligned region by `NtQueryVirtualMemory`, one region after the other (`0x19B34`), and stops when it finds one or when the call fails. Ours never failed: from `0x7FFE0000` up it answered each page as free, with success, so the search went to 4 GiB and round again (1.2 million calls a second in the log) while it held the critical section `004CE7F0` that two other threads wait for. On the console the refusal sends the allocator to its other way, a reservation from the top (`0x19D36`), which works here (seen in the logs).
- **The fix** (`native/kernel/mm.c`): such an address is refused with `STATUS_INVALID_PARAMETER`. Upstream xbased has the same since 1.0.94.
- **Checked on the PC:** `tests/native/mm/query_test.c` (new): the title's search never ends with the old code and ends with the new; answers below the limit are as before. The core builds, its processor and refresh tests pass, a test program draws; PC tests: pass (`present` does not run on the PC: no Vulkan headers).

**Confirmed on the console by the owner** (log `0f07c2de`): the freeze is gone.

**Its frame rate mods** (not in the build; 60 in the repository since; sent to the owner as files, scratchpad `advmods/`): the title's main loop holds each frame to 1/32 s (`0xC56B1` returns 32) with the present interval ONE_OR_IMMEDIATE, so 32 frames fall unevenly on 60 vblanks. Three mods for `4D4A0009.1`: a steady 30 (interval two), 60 (the limit 64) and 120 (128, vblank at 120 Hz). The owner ran 60 and 120 (log `0f07c2de`): they work, but movement jumps though the frame rate is level. The log shows the frames coming evenly (a pickup each 8.34 ms, 60 and 120 frames a second); the title's step is the time from one frame's start to the next (`0x1A7EF`), and the CPU starts frames unevenly between vblanks (deduced from the code and where its main thread waits; the steps themselves aren't in the log). **Second version**, sent to the owner: `0x1A7C7`-`0x1A86D` rewritten so the step is that time in whole vblanks, what is left over carried on (in `0x4F5294`). Its code run on the PC with uneven starts (+-3 ms): steps of 11.5 ms difference before, none after, the title's time equal to real time in every case. **60 is confirmed by the owner** (log `7be833e6`); 30 and 120 of this version are **confirmed by the owner** since. All three are on `main` (`6f447fc`, `58f93a6`).

## Build JI: a stick inverted left and right (#67) (OGBox `c1d81fd`; the core and RTE as in JH)

ZIP sha256 `c62db38f59fa123796af309ef4fc10b963ef5b86b0ee04184dbfa0adf229dfa4`, identity `a758981ea26fa759`, version 1.1.6, in `dist/test-JI/`. Against JH's ZIP only `eboot.bin`, the imports table (addresses only: the same functions in the same order), the changelog, the README and the two licence files with the component revisions differ; 332 entries in both, the startup video in. Console build clean (0 errors), PC tests pass (`present` does not run on the PC: no Vulkan headers).

- Asked for by the reporter of #65, for `4E4D0005`; the owner said to add it. "Invert left stick" and "Invert right stick" are now Off, Up and down, Left and right, Both: still one row a stick, keys `pad_invert_ly`/`pad_invert_ry` with values 0 to 3 (1 is up and down as before, so settings carry over). For every game or one, at once in a running game.
- The pad test covers each choice on each stick, with and without a deadzone. The log sent with the request (JH, 60 Hz) shows no fault: its picture came by itself.

**Confirmed on the console by the owner.** What was to be checked: Settings > Controller, or the quick menu's settings in a game: the right stick on Left and right turns the camera the other way at once; Both turns both; Off as before.

## Build JH: issue #65, the loading screen stays at 60 Hz (core `wg-iy` `d4544e4898`, pushed; OGBox `0af2732`)

ZIP sha256 `51341483cd593a8c701af1130ae2e58553831eb2655bdfeeff58ba5cfa05b1d3`, identity `fb1d6063561b7653`, version 1.1.6, in `dist/test-JH/`. Against JG's ZIP only `eboot.bin`, `param.json`, the changelog, the README and the two licence files with the component revisions differ; 332 entries in both, the startup video in. Console build clean (0 errors), PC tests pass (`present` does not run on the PC: no Vulkan headers). The fix itself is OGBox `6830b61`.

Most titles stay at "Starting the game" in 1.1.5; opening and closing the quick menu brings the picture. Reported with `4343000F` and a CHD image, default settings.

- **The cause** (the reporter's log): the title runs (849 frames made, 0 shown, until the quick menu opens at 18.8 s). The display is in its 59.94 Hz mode, **the default**, but the core has its period as 5.58 ms, a third of the real 16.68. The first gap between two passes seeds the estimate; the check by the median of 32 gaps let it stand, as "calls late by whole periods". The guest's vblank then locks at three such periods, and `nc_dev_nv2a_display_hold` (since 1.1.0) refuses a new frame until two of them after a vblank. When the presenter's only pickup of a refresh falls in that part, every one is refused. Whether it does depends on the vblank's phase at the start: so most starts, not all. The quick menu stops the vblanks, which lets one frame through and starts the phase anew. An estimate of a half (8.34 ms) has the same fault. The disc image's format has no part in it.
- **Not seen here before:** the owner's console runs at 120 Hz, where the period is right after 32 passes.
- **The fix** (`native/dev/nv2a.c`): a median of more than one period only stands while a tenth of the gaps are one period; and no pickup is held for longer than two vblanks, whatever the estimate. In the front end the log's "refresh skipped" lines assumed 120 Hz for the first 10 s: now the mode asked for.
- **Checked on the PC:** `tests/refresh/run.sh` (new; the real `nv2a.c` on a simulated clock, 27768 starts): before, 1131 bad starts at 59.94 Hz, 611 of them without one frame; now none. At 119.88 Hz the number of frames shown is the same as before (3971749). The core builds and draws; the PC tests pass (`present` doesn't run here). **Confirmed on the console** at 60 Hz by the owner, and by the reporter; the release build of 1.1.6 ran at 120 Hz (log `8500855a`, `4541005B` with its 120 fps mod, five minutes): the period 8.34 ms, 119.9 frames a second most of the time, 34008 frames made and 33770 shown. 231 of those lost came in the first seconds: the render thread stood 2 s at the second frame and caught up (1.1.5 has the same pause in log `e689ae03`: not from this change; cause not looked for). With that mod the vblank is at 120 Hz too, so no pickup is held: a 60 fps title at 120 Hz is checked by `tests/refresh` only.
- **Until then, for users:** 120 Hz on a TV that takes it, or frame generation on (it doesn't use the hold).

**To check on the console:** Settings > Graphics > Display refresh rate at 60 Hz, OGBox started again, several titles started several times each: the picture comes every time without the quick menu. The log then says "the presenter picks frames up ... (period 16.68 ms)", or "the panel's period taken as 16.68 ms" soon after a wrong one. Then 120 Hz once: as before.

## Build JG: `55530041`'s fade before its movie (core `wg-iy` `712907a43c`, pushed; OGBox `94ccdf9`)

ZIP sha256 `14b44e2619f4fdb8cb5c75d79424e7d998e20d2771b159ca2d2a3a7b3f3779a6`, identity `680bf096bdcc4c27`, version 1.1.5, in `dist/test-JG/`. Against JF's ZIP only `eboot.bin`, the changelog and the two licence files with the component revisions differ; 332 files in both, the startup video in. Console build clean (0 errors), PC tests pass (`present` does not run on the PC: no Vulkan headers). **Confirmed on the console by the owner**: the menu's fade is right.

Seen in every build so far: as the main menu fades out before the movie, the top quarter of the screen showed four small upside-down pictures.

- **The cause** (the owner's video, log `e689ae03`, the program `55530038`): the fade copies the back buffer with the CPU, by D3DX's `rep movsd`. A frame's memory is closed to the guest once shown, so that a read has the GPU's image put into it first; a store only gives the access back when the frame is no longer on screen. `nc_ram_access_span` (`native/core/mmio.c`) doesn't know string instructions, and an unknown one counted as a store. The copy read what the memory held before: the raw 8-bit rows of `Menu_loading.tga`, which the program had read into the back buffer as scratch. The log has no "front buffer: 1 surfaces written back" line at the fade.
- **The fix** (`nc_x86_string_read`, `native/cpu/x86emu.c`): the fault address tells whether a MOVS or LODS faulted on its read; it then counts as one. Everything else is as before.
- **Checked on the PC:** an nxdk scene that copies its drawn back buffer with `rep movsd` showed old memory before and the frame after, at 1x and with MSAA 4, the same to the byte as with plain loads. Three other scenes: the same byte for byte. `tests/coh16k` has F1 to F3 for it (F1 and F3 fail without the fix); six live-check cases: 0 failed; host tests pass but for `test_vkcompat` and `test_texpack` (no headers there). `tests/cohalias` had not linked since JD (`live.c` missing from its sources): it does again, all 306 runs ok.
- **Cost:** a title that copies such a frame with string instructions now waits for its image, as with plain loads.

**To check on the console:** `55530041`: leave the main menu alone until the movie starts: the menu fades out as a whole. The log then has "front buffer: 1 surfaces written back" just before `teaser.bik` opens.

## Build JF: a draw that samples its own target at other places (core `wg-iy` `3f67116cab`, pushed; OGBox `3ab9b32`)

ZIP sha256 `6db28a887e2b042f038bb3efe0b01962284d1641df7c8c93a90de7a5afdd2f20`, identity `fdbcc72c5fc932fc`, version 1.1.5, in `dist/test-JF/`. Against JE's ZIP `eboot.bin`, the README and the changelog (the 1.1.5 drafts), the imports list (addresses; the same names) and the two licence files with the component revisions differ; 332 files in both, the startup video in. Console build clean (0 errors), PC tests pass (`present` does not run on the PC: no Vulkan headers). **Confirmed on the console by the owner**: everything works, focus mode too (log `e689ae03`). Settings and menus are JE's.

- **The fault** (`4D53006D`, in 1.1.4 too): focus mode shrinks the frame inside one 640 x 480 texture for its blur: to half its size in the top-right corner, from there to a quarter in the top-left one, which it draws over the far part of the screen. The second pass samples the target it draws into. The core took that as reading each fragment's own pixel (fbfetch), so it changed nothing, and the frame's top-left quarter covered the background at 4 times its size. `part_of_target` (`vk/draw.c`) knew such passes only by a texture declared smaller than the target.
- **The fix** (`HleCmdDraw.tex_away`; `pbdraw.c` `self_away`): for a program draw of up to 8 vertices with a stage on its own colour target, the program runs on the CPU for each vertex; coordinates more than a texel from the position: the stage takes the copy made before the draw. At most 32 draws a frame; not on antialiased targets, not with attributes other than floats (such draws are as before).
- **Checked on the PC** (lavapipe, an nxdk scene with the same passes): the fault before, the whole frame after, at 1x and at 4x with MSAA 4. Two scenes without such a draw: the same byte for byte. Six live-check cases: 0 failed. Host tests pass; `test_vkcompat` and `test_texpack` can't build there (no Vulkan and glib headers).
- **Known limit:** above 1x the shrunk copy keeps more detail than the console's, so the blur may look weaker.

**To check on the console:** `4D53006D` in focus mode: the background blurred and in its place, the character and HUD as before; the log says "samples it at other places". Titles with glow, night vision or screen effects as in JE. Then the lists of "Build JE" and "Build JD".

## Build JE: Anti-aliasing in one row, a hint off the screen, Beautiful (OGBox `5092340`; the core and RTE as in JD)

ZIP sha256 `39a88424209f936f7cdd7bcff912c49521d4d295e320f5405e7a72af07ac84c3`, identity `1407f6f515ad4d5b`, version 1.1.5, in `dist/test-JE/`. Against JD's ZIP only `eboot.bin`, the README, the imports list (addresses; the same 441 names) and the two licence files with the component revisions differ; the startup video is in. Console build clean (0 errors), PC tests pass. **Not run on a console yet.**

Four remarks of the owner's on JD's menus. In `ps5/src`, no core change.

**1. Anti-aliasing is one row**; MSAA was a row of its own under it. Off, FXAA, SMAA, MSAA 2x, MSAA 4x, each of these two + SMAA, SSAA, SSAA + SMAA, Quincunx (key `fxaa`, values `msaa2`, `msaa4`, `msaa2_smaa`, `msaa4_smaa` new; the key `msaa` is gone). `aaSamples()` is the core's part (`NC_HLE_MSAA`, taken by a running game), `aaFilter()` OGBox's.
   - **Settings of before carry over** (`Settings::load`, `aaMerge`): the app's and each game's own; with the app's MSAA on, every file in `games/` is rewritten once, while what it followed is known. FXAA over MSAA becomes SMAA over MSAA; SSAA or Quincunx with MSAA stay without it (they average the whole picture). `opt:msaa` in the quick menu's layout becomes `opt:fxaa`. A build before this one reads the new values as Off.
   - Found on the way: `tex_dump` (Dump textures) was to become Save textures' Originals since IQ, but the file's reader dropped the key first. Fixed.
   - `tests/settings` now reads real files (its own folder): 784 pairs of the app's and a game's two settings, each read twice.
**2. A hint ran off the screen** on a game's page: the words under a button at the right (Xbox Live) had the whole row's width from the button's left on. They now move left until they end within the page (`ogbox_ui_home.cpp`). `tests/ui/render.cpp` has that page with the real words and fails when words of any screen reach the right or bottom edge (it fails on JD's code, and passes on 120 screens now).
**3. Beautiful keeps Scaled dithering**: Force 32-bit was tried in the preset and taken back before a build (a few games look wrong with it). Anisotropic filtering is 16x in it, as in JD.
**4. Beautiful leaves pixel art and text as drawn** (`tex_pixelart` = `0`, was 4x): the owner finds xBRZ's look a matter of taste; the setting stays in Textures and effects for who wants it. Real-ESRGAN's texture upscaling at 4x stays in the preset.
**To check on the console:** the row Anti-aliasing shows MSAA 4x where MSAA was 4x, in Settings and in a game with settings of its own; each choice in a running game; the hint under Xbox Live; Beautiful chosen again (16-bit dithering: Scaled dithering; Upscale pixel art and text: Off; whoever chose it in JD sees Custom until then).

## Build JD: most settings change a running game; settings regrouped, with presets (core `wg-iy` `289ce91431`, pushed; OGBox `48df4c2`)

ZIP sha256 `a8c0ffea903b296d7063d6db1718bd28d62c837e5a9408cd74d0ca5387829868`, identity `d61ca72f9eaa9e6e`, version 1.1.5, in `dist/test-JD/`. RTE as in JC (`d2eada5023`). Against JC's ZIP only `eboot.bin`, the README, the imports list (addresses; the same 441 names) and the two licence files with the component revisions differ; the startup video is in. Console build clean (0 errors), PC tests pass. **Not run on a console yet.**

**JC's console run: confirmed** for `534E0005` (a photo: no lines around tiles, the setting on). Two requests came with it, then a third.
**1. A faint dotted vertical line left of the picture (4:3).** It is the frame's first column, 16 pixels left of the title's picture, which the title covers with a black border. D3D adds 0.53125 to every position (the constant is in the program), so a quad from 0 starts half a pixel in at every scale: with MSAA half the first column's and row's samples keep what was drawn before (scenery). MSAA was on in the log `d642b06b`; not known for the photo's run. Fix: with MSAA the display pass shows the second column and row there (`vk/back.c` `edge`, `vk/gamma.c` `at()`, `p.w`); the surface, and what the title reads back, is unchanged; `NC_HLE_EDGETRIM=0` turns it off too. `tests/msaaedge`, with the display pass's own shaders: uncovered pixels at 1x/2x/4x/6x with 4 samples 191/381/763/1145 as before, 0 now; without MSAA 0 both ways. 2 samples not tested (the PC's driver has none).
**2. A size for Upscale pixel art and text** (`tex_pixelart`): Off, 2x, 4x, 6x, Same as textures (the old On, value 1, kept). `NC_HLE_RTE_PIXELART=2|4|6` needs no `NC_HLE_TEXUP`: then only point-sampled textures are upscaled (`tex/texup.h` `hle_texup_pixel_factor`, `vk/draw.c` `g_up.pf`). Tested: the parsing, the words each setting sends, all files compile with and without RTE, and (point 5's test) a program draws with it alone at 4x.
**3. The settings regrouped, with presets** (OGBox only): Picture > **Quick setup**: Original (the defaults), Performance, Beautiful (`ogbox_settings.cpp` `presets()`; the same keys in each; "Custom" is worked out, never stored; chosen in a popup; for a game also Default). A new page **Textures and effects**. The detailed settings (`detail()`) fold behind "Show N more settings" (the old Show advanced settings, now Show all settings) unless changed. `applies()` is the old rule of which setting shows, moved there so the tests use it. Picture as OGBox comes: 15 settings and Quick setup, Textures and effects 8 (one page of about 28 before). `tests/ui` draws the real pages now. Beautiful is close to what the owner's console runs; how heavy titles run with it is not measured.
**4. The way back looks different from the choices that do something** (the owner's request): last in a popup, under a line, with an arrow, quieter (`ogbox_ui_screens.cpp` `wayBack()`: Go back, Not now, Keep this version; a new label of that kind goes in there), and the same in the data folder's lists (`ListRow::back`). Cancel and Back in those menus now read Go back. Popups with one button, and the pickers left with CIRCLE only (servers, places), are as they were.
**5. Most settings change a running game now** (the owner asked which options really need a restart). Core: `hw/xbox/hle/live.h/.c` keeps the words (`NC_HLE_MSAA`, ...) for the decoder and for the render thread apart; `nc_option_live("NAME=value")` (`native/core/options.h`; `NAME=`: not set) is taken at the next frame shown, the render thread at `HLE_OP_LIVE` right after that swap. What is made for a value goes with the GPU idle and is made again: multisampled images (resolved first), samplers, upscaling's images and passes (a hitch, and the textures come back after their 60 frames). Read once still: `NC_HLE_EDGETRIM`, the resolve switch. OGBox: `ogbox_settings.cpp` `restartNeeded()` decides, `coreWordChanges()` gives the words that differ, sent as the quick menu closes (`sendCoreChanges`); a core without `nc_option_live` keeps the old ways.
   - **Taken while the game runs:** MSAA, sharpening, anisotropic filtering, texture sharpness and its colour-only switch, shadow softness, foliage coverage, small effects, exact depth, dithering (but Force 32-bit), ambient occlusion and its values, texture upscaling (size, filter, sharpening, format, work, FSRCNN loading), pixel art, shaders in the background, frame pacing, uncapped, the disc drive's speed, HRTF, the resampler (each voice from its next sound).
   - **A restart, and why:** internal resolution, and SSAA or Quincunx, which raise it (every target is made at that size); Force 32-bit and Glow at Xbox resolution (the targets' format and size); per-pixel lighting (the layout of every pipeline); FSRCNN's precision (a feature of the GPU device; `NC_HLE_RTE_FP16` is now sent whatever the filter, so choosing FSRCNN in a game has it); HD textures and Save textures, and upscaling's settings while Improved saves (its folder is the start's filter and size: the core refuses them too); sound mixing (the DSP programs' mode); GPU cores; everything the Xbox reads at its start (language, video, clock, memory, hard disk size, network); the display's refresh rate and VRR; the log and the Diagnostics switches.
   - **No restart offered any more for nothing:** HDR and its levels (always read each frame), save sync, Build cached shaders at start, a setting that does nothing with the others as they are, Internal resolutions above 6x without one chosen.
   - **Tested here:** `xboxrun` built with `NC_CPU=native` draws on lavapipe (a program made with nxdk: a mesh, a mipmapped swizzled texture), so the renderer can be tested on the PC now. `tests/live/live-check.py`: each setting changed mid-run against a start with it, and put back against before: 0 bytes differ, for all of them, RTE's filters, pixel art and chains of changes; Khronos' validation layer says nothing it doesn't say without a change. That program has no sound, no shadows, no 16-bit target and no alpha test: shadow softness, dithering, small effects, foliage and the sound settings were only switched there, not seen or heard. `tests/hle/test_live.c`; `tests/settings` goes through every option and pair of values against the words the core gets. PC tests pass.
**To check on the console:** `534E0005` with MSAA on: no line at the left; pixel art at 2x, 4x, 6x, and with Texture upscaling off; Quick setup, each preset, for every game and for one; Custom after a change; Show more settings and back; Go back in the popups and in the data folder's lists; a changed detailed setting stays in sight. **In a running game** (point 5): MSAA off, 2x, 4x and back; upscaling on, another filter, 6x, off; pixel art's sizes; anisotropic filtering, sharpening, shadow softness in a title with shadows, dithering in a 16-bit title, ambient occlusion; HRTF and the resampler while music plays; a preset chosen in a game (Beautiful also asks for a restart: resolution, lighting); Apply Change Now afterwards; the log says `settings changed while the title runs`.

## Build JC: lines around tiles from the pixel art upscaler (core `wg-iy` `1f554e4f07`, RTE branch `tiles` `d2eada5023`, both pushed; OGBox `b68230c`)

ZIP sha256 `094168f70eb37c49a1fedd4b74c3f9eb63481c504b05f45438d4e8cfc3e8937c`, identity `40ff677a91a761ae`, version 1.1.5, in `dist/test-JC/`. Against JB's ZIP only `eboot.bin`, the imports list (one import's address) and the two licence files with the component revisions differ; the startup video is in.

**Cause:** `534E0005` draws its scenery from 16 x 16 tiles of 256 x 128 sheets (from its program, functions 12170h and 123F0h): exact coordinates, mirrored tiles from n + 15 to n. "Upscale pixel art and text" (`NC_HLE_RTE_PIXELART`) made a sheet as one picture, so xBRZ took colours of the tile beside it in the sheet into each tile's edge. Not the sampling, not MSAA; the setting was on in all three runs of the log `d642b06b` (scales 4, 6, 1).
**Fix:** the decoder reads the rectangle each point-sampled quad takes (`pb/pbdraw.c` `draw_tiles`), the render thread joins them to the sheet's tile (`tex/texup.h`, "a sheet's tiles"; 8 in 9 draws must fit, else one picture as before), RTE keeps xBRZ inside each tile (`RteJob.wrap` bits 8..15). An image made before a smaller tile was seen is made again. The setting off: nothing changes.
**Checked on the PC:** RTE's `test_gpu`, each tile against xBRZ on it alone: 0 of 573440 texels differ (as one picture 40391); `test_backend` has the same 24 block-encoder failures on this PC with and without the change; the rule's host tests; all files using the changed headers compile. The whole way, from the decoder to the image, has not been run.
**A lesson:** `bd3999a253` did not build: `cpu_native_test` does not compile `pb/pbdraw.c`. Compile the changed files themselves (nbuild's compdb) before a push. And keep `test-build.sh`'s exit code when wrapping it (a trailing `tail` hid the failure).
**RTE:** its main is six commits ahead of the pin and has no tile support yet; the commit goes there too when the pin moves next.
**To check on the console:** `534E0005` with the setting on, at 1x and higher: no lines; the log says "a 256x128 sheet of 16x16 tiles". `43430007` and `43430010` with it on: still right (their tiles are now upscaled one by one). Fonts and menus as before.

## Build JB: the same lines at mirrored tiles (core `wg-iy` `16e3fa2657`, pushed; OGBox `cc60f4d`)

ZIP sha256 `bd0cd7eb37867081e776c60ffc9bf27957e5445e5034530ae052ee2124e5dceb`, identity `5c1309eb5b767b29`, version 1.1.5, in `dist/test-JB/`. Against JA's ZIP only `eboot.bin` and the two licence files with the component revisions differ; the startup video is in.

**JA's console run** (log `89256fb8`, MSAA 4x): `43430010` no longer reported; `43430007` still shows lines on its fighters, with MSAA only. No crash found in the log's titles (`53410002`, `54540019`, `43430010`, `4541009E`, `4541007B`, `43430007`), and the per-vertex inputs work on the console's driver. `4D5300D1` and `4D53004B` not reported on yet.
**Cause:** `43430007` draws its fighters point-sampled from 16 x 16 tiles in 128 x 128 textures (from its program: filter state 62h is set to point around the fighters' pass), and takes 0.0001, 0.0128 of a texel, off a tile's coordinates when it is mirrored on the screen. So the box of the triangle's coordinates begins in the tile beside, and JA's 2/256 of a texel inside it is still there. Without MSAA no pixel's centre lies that near the edge.
**Fix:** a coordinate past the edge goes half a pixel inside, by the screen derivatives (2/256 of a texel at least, the box's middle at most). When it counts as past the edge is unchanged. Only shaders with `HLE_EDGEIN_GLSL` have a new text and compile once more; without MSAA nothing changes.
**Checked on the PC:** `tests/msaaedge` with such tiles added: at 4 samples 7655 wrong pixels with JA's rule, none now; plain tiles none; 1:1 pictures as without MSAA. Host tests 36 of 38 (the usual two don't compile here); the edge shaders they make compile. 2 samples not tested (the PC's driver has none).
**JB's console run: confirmed.** The other titles tried are right now, those of IZ's and JA's lists included as far as the owner reports (no log). New: `534E0005`, see "Open tasks". MSAA 2x not named apart.
**Was to check:** `43430007` at MSAA 2x and 4x, both facings: no lines; `43430010` still right with MSAA. "Upscale pixel art and text" was on in `43430007`'s runs: it blends across tiles of its own accord, so if faint marks are left, compare with it off. What is left of sections "Build IZ" and "Build JA".

## Build JA: lines at tile edges with MSAA (core `wg-iy` `987b4bc9c7`, pushed; OGBox `b159c59`)

ZIP sha256 `b3c3afaacaaa61a940df9685b069ce62c5ca0503b4c95f5f370ae2533c4a1cb3`, identity `263a8badde4da237`, version 1.1.5, in `dist/test-JA/`. Against IZ's ZIP only `eboot.bin` and the two licence files with the component revisions differ; the startup video is in.

**IZ's console run, so far:** `43430010` is right with MSAA off: no flicker, no lines on the fighters. With MSAA on thin lines remain at the tiles' edges, on the fighters and the background (the owner's photo). `4D5300D1`, `4D53004B` and `54540019` not reported on yet.
**Cause:** at 1x the tiles' edges run through pixel centres, so with MSAA both neighbours cover half of such a pixel. Each colours its half from the pixel's centre, which lies outside one of them, and the coordinates run on into the atlas's next tile (for a whole texture: its other side).
**Fix:** in a pass with MSAA a point-sampled 2D stage's coordinates are kept in the box of the triangle's three vertices' (`HLE_EDGEIN_GLSL`, `key_edges` in `vk/draw.c`; per-vertex inputs, as the cylindrical wrap's; the console's driver reports `bary=1`, but no title has used it there yet). Not done with the covered part's place (centroid): that moves the texels on every quad's diagonal. Left as they are: linear filtering, scaled surfaces, coordinates a shader works out.
**Checked on the PC:** `tests/msaaedge` (new; the core's shaders on lavapipe, the per-vertex inputs through plain varyings since it has no barycentrics): at 4 samples 17716 pixels showed the texture around the tile before, none now; a 1:1 picture is the same with MSAA as without, its diagonal too. 2 samples not tested (that driver has none). All 72 shaders the host tests make keep their text without MSAA, so nothing compiles again there.
**To check on the console:** `43430010` at MSAA 2x and 4x, at 1x and above: no lines; the log says once `msaa: point-sampled stages' coordinates kept inside their triangles`. Speed with MSAA in other titles as before.

## Build IZ: three fixes after IY (core `wg-iy` `1c9ecf5f8d`, pushed; OGBox `6094ffe`)

ZIP sha256 `c584de3da62da2874c2a38ca20486b58bf0cf2dbb7056a28793e5620a5467684`, identity `ad520551883dd394`, version 1.1.5, in `dist/test-IZ/`. Against IY's ZIP only `eboot.bin` and the two licence files with the component revisions differ; the startup video is in.

**IY's console run** (log `dec2af30` and its previous one): no harm reported from its 25 items. The owner found the contrast clearly better than in 1.1.4 in `4D530051`, `4D53004B` and `55530041`, and the glow like the console's. **Which change did it is not known:** the logs show programs writing fog in the first two (so oFog's x may count there) and none in `55530041`, and all three set a gamma ramp, which only a video would show differently since IY. Of the new log lines only the DSPs' DMA format 2 appeared.
1. **`43430010` flickers at 1x** (`807a2de835`). In the log 15 of 120 frames copy the off-screen picture (`01f22000`) from old memory instead of its image, beside over 2000 lines `its memory changed while its landing waited`. The decoder hashed the target's memory while the timeline's thread was writing the target's previous image there, took that write for the guest's and gave the image up. Now landings are held off while it hashes (`hle_tl_land_hold`, `coh_hold`) and finished ones are taken in first. `54540019`'s log has the same lines.
2. **File reads and writes fail with "Bad address"** (`86e884283c`): a guest buffer sharing a 16 KiB host page with a target or report page kept without access. `4D5300D1` got a data error for its fonts, took its installation for broken, deleted its marker and started over, twice; `4D53004B`'s ambient sounds failed 2567 to 5537 times a run. Not new in IY. Now `nc_vm_sys_ptr` gives such pages through the RAM view (`io_guest`, `NtWriteFile`).
3. **`43430010`'s thin vertical lines on the fighters** (`1c9ecf5f8d`; older than IY). They are built from 16 x 16 tiles of an atlas, those facing the other way mirrored. The 256th of a texel added for point sampling went right always; in a mirrored tile that reads the atlas's next tile: one wrong column at each join. It now goes towards the inside of the quad. **The cause is from the logged vertices and a drawing of them, not yet seen gone on the console.** Every pixel shader with a texture has a new text: each compiles once more at its first use.
   - Upscale pixel art and text (xBRZ) was on in two of the title's five logged runs; it blends across the atlas's tiles and could draw lines of its own. Test with it off first.

**Checked on the PC:** the Linux core builds, `cpu_native_test` passes; host tests 36 of 38 (the usual two don't compile here). `tests/cohalias`: 330 runs, 0 failed, with the new scenario `relands` and `gpu=thread` (the old code failed 11 of 12 there). `tests/coh16k`: the new W2 is refused through the guest's view and right through `nc_vm_sys_ptr`; R2 has a 30 ms limit and failed once beside a build, 10 of 10 alone (as the old code). Mirrored tiles drawn with the shader's rule in WebGL at 1x, 2x and 6x: 1216 to 7296 wrong pixels before, none now, plain tiles unchanged. All 66 generated pixel shaders compile.
**To check on the console:** `43430010` at 1x and above (menus steady, no lines, both facings); `4D5300D1` starting more than once in a session; `4D53004B`'s ambient sounds; menus and fonts of other 2D titles unchanged; `54540019`.

## Build IY: the console differences, version 1.1.5 (core `wg-iy` `073d718938`, OGBox `8dd8c48`)

All 25 items of the todo list (the 2026-12-24 and 2026-12-25 readings, section "emusyne's Xbox core"), written from the console's captures and our own sources, none of emusyne's code. Most have no title known to need them; each is small enough to take out alone.

**Sound** (`native/dev/apu`): a voice on the 2D list is 2D whatever its handle (`voice_is_3d`); DLS2 damping up to 2.0, for each sample at most 3 - 2f; a stream without persist plays its lists out; a finished list's count is 0 before its notice; an empty list sends no notice; the last sample of a loop or packet plays (`cbo > ebo`); a one-shot buffer ending at FFFFFFh ends at once; HALTED is no trap; EPRST restarts the EP's frame count only at a release; one- and two-byte register accesses (`narrow.h`, ISTS written without the other bytes).
**Picture** (`hw/xbox/hle`): the overlay through the gamma ramp (in the gamma pass's path; the fallback blit leaves the ramp off); PVIDEO's buffer 1; the beam line starts at the first blank line; destination alpha 1 on formats 1, 2, 4, 5 (**6 and 7 not done**: they are A8R8G8B8 here, and there is no fixed blend factor for seven bits); oFog takes x; HILO_HEMISPHERE; cube reads along (0, 0, 0), 2D textures read as cubes; light rows in constants 40-55; oPts at most 63.875; a fog distance that isn't finite.
**Kernel, memory:** port 8008h from the title's start; NTSC-J (the DVD region at BCh left alone: no source for it); `XODash\xonlinedash.xbe`; `nc_mods_init_flags`: a patch or mod lifting 124h bit 2 counts with Memory at 128 MB. The gap was run first with a made-up disc image: 64 MB before, 128 MB now; Auto unchanged, it only logs.
**OGBox:** `pal60` on by default (a saved choice stays); `ogbox_apply_ips` reads a record at 454F46h (the 49 shipped files give the same bytes as with the old reader).
**Logged only, once each:** stream packets with no address, length 0 or another format; the DSPs' DMA oddities; DSP accesses past their memories; 2D blits that aren't plain copies; YUV textures without conversion; the dashboard's reason. Known and left: past its memories the DSP JIT reads 0, the interpreter FFFFFFh from X; Y's end is told only by the interpreter.
**Checked on the PC:** Linux core builds, `cpu_native_test` passes; host tests 36 of 38 (`test_vkcompat` and `test_texpack` don't compile here for missing headers, as before the change), with new ones for the narrow accesses, both PVIDEO buffers, fog, points, cubes and HILO; the shaders they make compile. Pixel shaders that read no cube and have no fog, and vertex programs that write neither a partly masked oFog nor oPts, keep their text; the others compile again at their first use. PC tests pass (the `present` one does not run here: no Vulkan headers). Not tested on a PC: the stream and voice-list changes (no harness with guest memory for them).
**To check on the console**, in this order of risk: streams (`4D530064`, `4D53004B`, `55530041`: sound goes on, no hang, no missing music); `49470038`'s characters (skin tone over clothes: then the (0, 0, 0) half is taken out again); `4541000A`'s menu music in stereo; `49470028`; `4D53006E`'s fog; blending in `4D53004B`, `54540019`, `584C8014`; a video in `4E4D000C` and `584C8014`; `4E4D0003` in 720p; a European title at 60 Hz. Wanted: a log of `4D530011`.

## Build IX: `4D530036` shown in half the screen (core `wg-chihiro` `5a64834666`, OGBox `b401d51`)

**IW's console run** (log `59b29ab8`, identity `bafca131e925bf28`): IW works for `67640004`: its settings key is `67640004.0`, the run is not Online, the quick menu opens, and Press Test relaunched into `\TestMode.xbe` and back. The same log holds a run of `4D530036` (with the owner's 60fps mod from `/data/ogbox/mods`), which the owner reported drawn in half the screen height (photos: the intro and rating screens in the top half, the title screen in the bottom half, the rest dark).
**Cause, from the log:** the game supersamples: a 640 x 960 back buffer at `039b0000` (block to `03c08000`), D3D's Present filtering it (one 3-vertex draw a frame, the back buffer as a texture) into a 640 x 480 front buffer at `03884000`, whose block ends at `039b0000`, where the back buffer starts. The device was made from the first target bound (640 x 960); the front buffer was bound before the video mode set the display to 640 x 480, so `linear_size` made it as tall as that display, and `rows_in_block` let it carry on through the adjacent block (the rule for 1 MiB frame-buffer blocks) into the back buffer: a 640 x 960 object, shown squashed (`target 03884000: 960 rows ... carried on to 03c08000`; `texture 039b0000 640x960: rows 480.. of target 3`).
**Fix:** `rows_in_block` (`hw/xbox/hle/pb/pbdraw.c`, `carry_end`) carries a target on through the blocks after its own only up to a linear target that starts there (logged once per case, first 8: `carried on to ..., not into the target there`). The front buffer is 640 x 480 again, as the earlier fix for a front buffer in its own block meant. Not checked here: no copy of the game; the `tests/cohalias` link fails on this tree for an unrelated reason (`g_hle` undefined from `kelvin.c`), and its stub has no blocks, so it would not reach this path. Linux `xboxrun`/`cpu_native_test` build and pass; the console build is clean (0 errors).
**To check on the console:** `4D530036` full screen at its intro, rating and title screens; other games whose frame buffers span 1 MiB blocks unchanged (the bottom of the frame drawn).

## Build IW: a Chihiro game's settings key; no Insignia for it (OGBox `1b3a7a9`, core unchanged)

**IV's console run** (log `dcba9bb8`, identity `4402fd47aee3e6db`): the first real Chihiro game, `67640004` (boot.id `SGBZ`, Type-3 board), a Redump `.cue` on an SMB share with the MAME zip beside it: the key found in the zip, the FATX volume mounted (7 entries at its root), 128 MiB, its XBE booted and ran **211 s at 59.9 fps** with no crash, left with OPTIONS held. Only 3 of its disc opens were missing files (probes). An earlier log (`66c7dbc6`) had no zip beside the image: the core said "not an Xbox disc", now a clear message (`1901efa`: a `.cue`/`.gdi` with no volume registered fails with "its key wasn't found").
**The owner reported the game settings would not open and Insignia was forced on.** Cause: a Chihiro program's certificate has title ID 0 (`stage S0 xbe loaded: title 00000000`), so `ogbox_game_info` failed and the run had no key; `Settings::online()` with no key is the dashboard's `dash_insignia` (on for the owner), so the run went Online (no quick menu, no settings). Fixes: `ogbox_game_info` makes a Chihiro game's key as upstream xbased's `xbox_data.c` does (`NC_ARC_TITLE_ID(number)` from `nc_arc_game_boot(game_id)`, version `nc_arc_boot_version`; an unknown game ID `6764 8000 + hash`): `67640004.0` here. `Settings::online()`: a run with no key that isn't the dashboard is never Online (`markDiscWithoutKey`), and a `6764` key never is.

## Build IV: Chihiro light guns; the review's fixes (core `wg-chihiro` `41f788bfde`, OGBox `77be25f`)

The owner asked for light-gun aim with the right stick and a sight overlay, then a bug hunt.
- **Aim** (`hakux_core.c` `gun_pad`, after xbased's `win_main.c`): only when `nc_chihiro_on()` and `nc_jvs_kind() == NC_ARC_GUN`, players 1 and 2. The right stick moves a sight held in -1..1 across and down the frame (speed 4·m², m the stick's push past 0.1: slow near the middle, across in about half a second); R2 is the trigger (sent as A, `analog[0]`, which `jvs.c` reads); L2 is the reload (the gun off the screen at once, the trigger 30 ms after, 150 ms in all); B, X, Y, black (R1) and white (L1) pass through; on screen sets `NC_PAD_GUN_ONSCREEN` with the aim in the left stick (`ly = -sy`, as `jvs.c`'s `(1 - ly)/2`).
- **Sight** (`ogbox_main.cpp` `drawGame`): a ring with a cross in the player's colour (red, blue) over the game's frame box (`gameVp*`, kept where the picture is drawn, the overscan crop's larger box included), fainter while pointed off the screen; hidden under the quick menu and when the stick has not been read for 0.5 s (`pshx_core_gun_sight`).
- **Bug hunt** (a separate read of the diffs against upstream, then checked here): (1) **a GD-ROM CHD never booted**: `nc_disc_open` tried the CHD reader first and gave up on a CD-type CHD before the registered volume; now a registered folder skips it (`nc_pack_has_folder`). Tested with `chdman createcd` from the synthetic `.gdi`: key found, 128 MiB, boots; an Xbox CHD (`createdvd`) unchanged. (2) the GPU's PFB_CSTATUS said 64 MiB on a Chihiro: 128 MiB now (`nv2a.c`). (3) the key search listed only the first 512 names of a folder: now only `.zip`/`.pic`/`.data`, up to 65536; a bare file name searches the current folder. (4) `gdfolder.c`: a read could use a volume being closed: reads hold it busy, unregistering waits. (5) a second Test or Service press within 330 ms was released early by the first press's timer: a press counter. Left: the core's `close(disc_fd)` on a failed boot leaves the volume registered (harmless: a failed boot ends the run); a library read of a Chihiro image does the key search and mounts the volume (slower on a share).
- **Tested**: Linux: `.bin`, `.cue`, `.gdi`, GD-ROM `.chd`, an Xbox `.iso` and `.chd` with the in-process switch; `cpu_native_test` passes. The gun path and the overlay are not run anywhere yet (no console run).

## Build IU: Sega Chihiro games (core `wg-chihiro` `5eac3b916e`, OGBox `e742482`)

The owner asked for Chihiro support as upstream xbased does it. Upstream: crazyriddler/xbased (GPL-3.0-or-later) 1.3.8 (`4a66f52`; Chihiro since 1.3.0, `3fe6f76`), clone in the scratchpad `xb/xbased`. PROVENANCE names it.
- **What the player supplies**: the GD-ROM dump (a .gdi, a .cue with its track files, or MAME's .chd) and the game's MAME zip in the same folder (the security chip's dump: the DES key and the loader's name; xbased reads the 80-byte `.data` entry, stored or deflated). Or a decrypted FATX `.bin` image (the core reads it; the library does not list `.bin`). No key, BIOS or firmware ships with OGBox; the board is high-level, none is needed.
- **Core** (`wg-chihiro`): `native/arcade/` copied from 1.3.8 (gdrom, des, pic, dimm, fatx, profiles, chihiro, baseboard, card, jvs, arcstate) and adapted: files are opened through the folder reader's file access (`arcio.c`: `nc_arc_open`/`slurp`/`list` over `nc_pack_folder_io()`), so the console's share files work. `gdfolder.c` (Press5elect) hands a game's FATX volume to the folder reader as a folder of its own (`"<n>"`, up to 8 at once, so a library read while a game runs keeps both), read through `NcFolderIo`'s new fourth member `read`. `chd.c` maps a GD-ROM CHD's sectors (`nc_chd_open_gdrom`; an Xbox CHD stays quiet). Hooks as upstream: LPC 0x4000-0x40FF (`ports.c`), the media board's `\Device\MediaBoard\Partition1`/`System` and the `mbfs:`/`mbcom:`/`mbsys:` links (`io.c`), edge-triggered IRQ lines (`irq.c`, `intr.c`; in the state's IRQ words' high halves), a thread's wait IRQL (`ps.c`; state THRD v5), VGA 60 Hz modes (`ex.c`), the test-program relaunch (`HalReturnToFirmware`), 128 MiB, the base board on the OHCI ports (`ohci.c`), state section ARC v1 (hash `0x3ef34252`, as upstream). All gated on a disc with `boot.id` (`nc_chihiro_on()`), except the IRQ state's high halves (zero for Xbox games; old states load).
- **OGBox**: the library lists `.gdi` and `.cue` (and `.chd`); `ogbox_image_open` registers a GD-ROM's volume, `ogbox_image_close` drops it; `ogbox_game_info` takes the name from `boot.id` and the title ID and version from its program (a Chihiro disc has no `default.xbe`). While one runs, the quick menu shows Press Test and Press Service after Resume (not in the layout): the menu closes, the cabinet's button is held 330 ms (`pshx_core_cabinet_press`, as xbased's in-game menu). Controls are the JVS board's, through OGBox's usual mapping (the Create button is never used): Coin is Back (the touch pad's left half), Start (its right half) adds a coin unless free play, the face buttons and shoulders are push buttons 1-6; driving cabinets: left stick the wheel, R2 accelerator, L2 brake.
- **Tested on Linux** (`xboxrun`, synthetic images from the scratchpad's `tools/mkchihiro.py` and `tools/mkgdrom.py`): a FATX `.bin`, an encrypted GD-ROM by `.cue` and by `.gdi` (key found in a deflated zip, DES checked against the FIPS vector): Chihiro detected, 128 MiB, the links made, the program booted, the test-program relaunch chain runs. An Xbox ISO with the in-process XBE switch: unchanged (64 MiB, no Chihiro lines).
- **Not done**: no real arcade game run; no wheel force feedback (stubs). The core branch is not pushed (no word for it). (The GD-ROM CHD and the light guns: build IV.)

## 584C0001 doesn't start (the owner couldn't run it), read 2026-12-08

- The owner's log (`8a257c65`, GW) has no run of it: the front end never got as far as a start.
- The two XBEs sent (copies in scratchpad `rv/`, never in the repository): `584C0001` (XDK 4831;
  XONLINE, XNET, XON_RD sections; a 2002 network-test build) and `584C0008`, the disc's
  `default.xbe`, a demo launcher that starts the other.
- Neither decodes with the retail or the debug key: the Linux core stops with
  `xbe: parse failed (-4)` (`HLE_XBE_ERR_ENTRY`), shown as "the game's program can't be loaded".
- Evidence for the third pair: the kernel import table (144 ordinals `0x800000xx`) sits at `.text`'s start, `0x11000` in
  `584C0001` and `0x12000` in `584C0008`; with thunk key `46437DCD` both thunks land there. One entry key out of
  all of `.text` puts both entries on identical startup code (`mov ecx,[10118]; mov eax,[10108]; sub eax,ecx`):
  `E682F45B`. Core `90e967d864` tries this pair after retail, debug and plain.
- With it, `584C0001` boots on Linux (xboxrun with the XBE as a folder's `default.xbe`): the kernel, 4 threads,
  D3D at 640x480, clears and frames. It then stops on an access violation after
  `D:\levels\stunts\stunts.fob` and other data files are not found, which is expected: only the XBE was sent.
  Its network sections may still need Xbox Live behaviour on the console; untested.
- GY's log (`b1add5f1`, identity `3f82ceb80c817861`): the launcher and the game run (above, GY's row). The
  online-dashboard jump hung in the in-process switch's GPU wait, which had no limit; GZ gives up after 3 s and
  relaunches. Why the fence wasn't reached is not known (the Vulkan back end can't run here: no loader); the
  render thread was alive (the exit's GPU wait returned at once). `D:\levels\COMMON\COMMON.inf`,
  `levels\Intro\*` are not on this disc and the game goes on without them.


## Test builds waiting on the owner

**A new startup video is on the work branch (picked from `claude/awesome-maxwell-pf1l6z` as `380a3fa`), first built in HT, not run on a console yet** (the owner asked for it and approved the mock-up: the picture, then the fourth version of the sound). The cracked-glass video is replaced: a green orb gathers inside a dark reactor, flares, and the logo comes out of the light, the same eight seconds along four camera paths (`assets/intro_a.ivf` to `intro_d.ivf`, one `intro.wav`); `introFrame` in `ogbox_main.cpp` draws one by the clock at each start and logs `intro: camera path <letter>`, and a path whose file is missing gives way to the next. Staged after the look of the 2001 console's start-up, with nothing of it used: every model is built from primitives in `ps5/art/intro/src/main.js`, the sound is synthesized in `audio.py` (no recordings), the logo is `ps5/art/ogbox-logo.png`. The player (`ogbox_intro.cpp`) is unchanged, and the four files are encoded with the old video's settings (VP9, 1080p60, crf 22, two tile columns), so the decoder's load should be the old one's: not measured. Checked on the PC: the interface tests, the front end's type-check, and each file read back (VP9, 1920 x 1080, 480 frames; about 2.1 MB each, 8.7 MB together where the old video was 8.2 MB). Not done: a test build (this machine has no toolchain set up: `bootstrap.sh --check` lists 12 steps), so nothing is known yet about how it plays on a PS5. For the release that carries it: the changelog entry, the README's "What's new", and `docs/releases` (Changed: the startup video). Not pushed: the owner's word is needed.

**1.1.0 is ready to publish.** PR #47 squash-merged into `main` as `c5cb4a5` (CI green; squash so the branch's commit messages stay off `main`). hakux-native `tiers13` (`f80d7c1695`) is pushed. Release build from `c5cb4a5`, clean: identity `57df1f1531f45e2a`; `OGBox-v1.1.0.zip` SHA-256 `67793d4060673e97e12aa322332a80843a01c22122cf30a394c7f637e92b8e1c` (in `dist/release-v1.1.0/`, 306 entries, the startup video in, no dashboard; the release check passes on the unpacked copy). Notes: `docs/releases/v1.1.0.md`. The owner: create tag `v1.1.0` on `c5cb4a5` and the release with the ZIP and its `.sha256`; then read back. The work branch is not restarted from `main` (that needs a force push): it carries the same tree plus the notes and this file.

**1.0.9 is published** (the owner, 2026-12-08). Read back: tag `v1.0.9` on `d389d49`; the downloaded ZIP's SHA-256 is the notes' (`71a9bbc8...`), it unpacks and the release check passes on it; the body is `docs/releases/v1.0.9.md` as committed (CRLF line endings); no game named. Before publishing (the owner confirmed GU and asked for the merge and the release; then for the switch on by default): PR #43 merged as `d389d49` (CI green); Switch programs without restarting on by default. Release build from `d389d49`, clean: identity `d9ab01978cb18f87`; `OGBox-v1.0.9.zip` SHA-256 `71a9bbc89d3d257bae74ef4653d94348ea0b183c7271716babc2e665b8956f6a` (in `dist/release-v1.0.9/`, 300 entries, the startup video in it; the release check passes on the unpacked copy). Notes: `docs/releases/v1.0.9.md`. hakux-native `tiers12` (`d2dcec7e18`) is pushed. The owner: create tag `v1.0.9` on `d389d49` and the release with the ZIP and its `.sha256`; then read back. PC tests pass with clang 20 (`CXX=clang++-20`: this container's clang 18 has no sanitizer runtime, which was the `update` test's "failure" here, not the code). Commits no longer carry `Claude-Session` lines (`workflow.md`; 337 on main had them).

**1.0.8 is published** (the owner): tag `v1.0.8` on `34c4a38`, the ZIP and its `.sha256` only; read back: the downloaded ZIP's SHA-256 is the notes' (`7584546b...`), the body is `docs/releases/v1.0.8.md` as committed, no game named. Missed: the README's top (shipped in the ZIP) still says "What's new in 1.0.7", "Latest release: v1.0.7", "the sixteenth"; fixed on the work branch (`a023eb0`) for main's next merge (it reaches players with the next release). Lesson for releasing.md: the README's top lines are part of the version commit. **GO works** (confirmed by the owner). Log `0e60ae9c` (identity `793268b2b04f1b08`, `4D530064` in Online mode through Insignia): `microphone: player 1 (user ...), type 0, 16 kHz: open` (the first type tried), the game enumerated the Communicator (address 3, configuration 1) and kept 16 kHz; every 10 s 160,000 samples heard and 159,840-160,000 given to the game, the same back from it for the speaker; voice peaks to 32,149 at 100 %; no crash. 1.0.8 can go ahead: the Communicator stays off by default (a real Xbox has none plugged in). **GN works** (the owner). GN's log `07a3c68a`: identity `efabfcac68da3dd6`; seven games from CHD and ISO; no `Too many open files` and no failed reopens; the APU reaches the console with sound and no failed `sceAudioOut` calls; NAT started (libslirp still reports "4.7.0": the string comes from `libslirp-version.h`, which upstream has not bumped). 1.0.8 is held for microphone support, the Xbox Communicator (the owner's word): hakuX has no Communicator, and its OHCI skips isochronous EDs (`ED_F`). GM answered: **the owner: GM works.** `ps5/patches/hakux/ps5.patch` on the work branch is now made from core `f6aba00` (RTE `af3951a`, `ee445cb`, `f6aba00` added), the patch GM was built with. Release 1.0.8 waits on the owner's word. GL: (GK answered: names and the hard disk screen work; Import Saves fixed in GL). GJ answered: RTE works and looks better. RTE is on GitHub now (github.com/Press5elect/RTE, main `dca40c4`) and the build fetches it from there; GJ itself was built from the local clone at the same pin. Release 1.0.8 (main as it is) still waits on the owner's word too.

| Tag | What | Question |
| --- | --- | --- |
| JQ (version 1.1.8; ZIP sha256 starts `682f4d1b4e1ddb1a`, identity `8a4b161da9efcae7`; replaces JP) | JP + the elevation helper and the write broker on firmware 14.00 to 14.42 (section "Build JP"). OGBox `8db9c56`, core `wg-aslr` `f16a902a1a`. | On 14.xx: do games start over several starts of OGBox; does the log say `elevation ok` and fast writes `in use`; on older firmware: everything as before |
| JP (version 1.1.8; ZIP sha256 starts `50afac2e1512d071`, identity `6d9505ed3ca51c06`; replaces JO) | JO + games on firmware 14.xx, where the title's addresses are random, and `4B4E001F.1`'s 60 fps mod (section "Build JP"). OGBox `ee2261d`, core `wg-aslr` `f16a902a1a`. | On 14.xx: do games start, also over several starts of OGBox; on older firmware: everything as before |
| JO (version 1.1.7; ZIP sha256 starts `eb95db6e39d4095e`, identity `cc78013fa57e0c8c`; branch `claude/quirky-clarke-cb739s`; replaces JN) | JN + `4541007D.2`'s two waits for the GPU a frame gone, scaled readback in one pass, the smeared edge above 1x, and three driver fixes from Cemu-PS5 (section "Build JO"). OGBox `a6acce5`, core `wg-iy` `44dd5558d3`, RTE `d2eada5023`, Mesa `f330fc55405`. Console build clean. | `4541007D.2` at 4x: frame rate, right and bottom edges, glow; other titles: no new freeze, stutter or fault |
| JN (version 1.1.7; ZIP sha256 starts `0f195bbfed6ac757`, identity `49eaf4e8397fd9e2`; branch `claude/quirky-clarke-cb739s`; replaces JM) | JM + `4541007D.2` faster at high resolutions, its sharp picture mod, and `4D4A0009.1`'s 30 and 120 fps mods (section "Build JN"). OGBox `f940679`, core `wg-iy` `d9deb92d37`, RTE `d2eada5023`. Console build clean. | `4541007D.2` at 4x, with and without the mod; the shadows of `43430001` |
| JM (version 1.1.7; ZIP sha256 starts `45f52bd7fc097078`, identity `33dabb0589ceae47`; branch `claude/quirky-clarke-cb739s`; replaces JL) | JL + `4541007D.2`'s lights hidden by walls: a D24 shadow buffer's reference depth past 1e7 (section "Build JM"). OGBox `0ac37c7`, core `wg-iy` `1a62fe11c5`, RTE `d2eada5023`. Console build clean. | **Answered: the lights are fixed**; on `main`. Not answered: other titles' D24 shadows |
| JL (version 1.1.7; ZIP sha256 starts `694c5aa93ab9db31`, identity `10ac21dfeede2620`; branch `claude/quirky-clarke-cb739s`; replaces JK) | JK without its colour watch + #72's two fixes, `43430001.1`'s shadows, `4D570002.1`'s picture width (section "Build JL"). OGBox `e22af30`, core `wg-iy` `dec3934ddf`, RTE `d2eada5023`. Console build clean. | **Answered**: `43430001.1` and `4D570002.1` work; `4541007D.2` works but for lights seen through walls (section "Build JM") |
| JK (version 1.1.7; ZIP sha256 starts `adad718e8e57c9a2`, identity `a023806fde01c5cb`; branch `claude/quirky-clarke-cb739s`; replaces JJ) | JJ + the `4D4A0009.1` 60 fps mod (on `main`) + logging for #72: a line when a draw's colour jumps (section "Build JK"). OGBox `13aa19e`, core `wg-iy` `83ae3ce602`, RTE `d2eada5023`. Console build clean. | Nothing: the log is no longer needed, #72 was reproduced and fixed on the PC (section "Build JL") |
| JJ (version 1.1.7; ZIP sha256 starts `7b54105d101cd9b5`, identity `36138a7510080141`; branch `claude/quirky-clarke-cb739s`; replaces JI) | 1.1.6 + issue #69: `4D4A0009` no longer freezes when Start skips a cutscene (section "Build JJ"). OGBox `1daba04`, core `wg-iy` `956ba6ae19`, RTE `d2eada5023`. Console build clean. | **Answered: works**; the frame rate mods' second version is out |
| JI (version 1.1.6; ZIP sha256 starts `c62db38f59fa1237`, identity `a758981ea26fa759`; branch `claude/quirky-clarke-cb739s`; replaces JH) | JH + a stick inverted left and right, or both ways (section "Build JI"). OGBox `c1d81fd`, core `wg-iy` `d4544e4898`, RTE `d2eada5023`. Console build clean. | **Answered: works** |
| JH (version 1.1.6; ZIP sha256 starts `51341483cd593a8c`, identity `fb1d6063561b7653`; branch `claude/quirky-clarke-cb739s`; replaces JG) | 1.1.5 + issue #65: the picture comes at 60 Hz without the quick menu (section "Build JH"). OGBox `0af2732`, core `wg-iy` `d4544e4898`, RTE `d2eada5023`. Console build clean. | **Answered: works** (60 Hz) |
| JG (version 1.1.5; ZIP sha256 starts `14b44e2619f4fdb8`, identity `680bf096bdcc4c27`; branch `claude/quirky-clarke-cb739s`; replaces JF) | JF + `55530041`'s menu fade before its movie (section "Build JG"). OGBox `94ccdf9`, core `wg-iy` `712907a43c`, RTE `d2eada5023`. Console build clean. | **Answered: works** |
| JF (version 1.1.5; ZIP sha256 starts `6db28a887e2b042f`, identity `fdbcc72c5fc932fc`; branch `claude/quirky-clarke-cb739s`; replaces JE) | JE + `4D53006D`'s focus mode (section "Build JF"). OGBox `3ab9b32`, core `wg-iy` `3f67116cab`, RTE `d2eada5023`. Console build clean. | **Answered: works**, focus mode too; the lists of JE and JD count with it. One older fault reported: section "Build JG" |
| JE (version 1.1.5; ZIP sha256 starts `39a88424209f936f`, identity `1407f6f515ad4d5b`; branch `claude/quirky-clarke-cb739s`; replaces JD) | JD + MSAA among Anti-aliasing's choices (settings of before carried over), a button's hint kept on the screen, Beautiful without pixel art upscaling (section "Build JE"). OGBox `5092340`, core `wg-iy` `289ce91431`, RTE `d2eada5023`. Console build clean. Confirmed with JF | The lists at the end of sections "Build JE" and "Build JD" |
| JD (version 1.1.5; ZIP sha256 starts `a8c0ffea903b296d`, identity `d61ca72f9eaa9e6e`; branch `claude/quirky-clarke-cb739s`; replaces JC) | JC + most settings change a running game (a restart only where one is needed); Quick setup presets, the page Textures and effects, the way back drawn apart; pixel art at 2x, 4x, 6x; the screen's first column and row with MSAA (section "Build JD"). OGBox `48df4c2`, core `wg-iy` `289ce91431`, RTE `d2eada5023`. Console build clean. Confirmed with JF | The list at the end of section "Build JD" |
| JC (version 1.1.5; ZIP sha256 starts `094168f70eb37c49`, identity `40ff677a91a761ae`; branch `claude/quirky-clarke-cb739s`; replaces JB) | JB + "Upscale pixel art and text" makes a sheet of tiles tile by tile (section "Build JC"). OGBox `b68230c`, core `wg-iy` `1f554e4f07`, RTE `d2eada5023`. Console build clean. **Confirmed by the owner** for `534E0005` | Section "Build JD" |
| JB (version 1.1.5; ZIP sha256 starts `bd0cd7eb37867081`, identity `5c1309eb5b767b29`; branch `claude/quirky-clarke-cb739s`; replaces JA) | JA + the edges of mirrored tiles with MSAA (section "Build JB"). OGBox `cc60f4d`, core `wg-iy` `16e3fa2657`. Console build clean. **Confirmed by the owner** | Nothing left for it; `534E0005` is under "Open tasks" |
| JA (version 1.1.5; ZIP sha256 starts `b3c3afaacaaa61a9`, identity `263a8badde4da237`; branch `claude/quirky-clarke-cb739s`; replaces IZ) | IZ + point-sampled quads kept to their own texels at their edges with MSAA (section "Build JA"). OGBox `b159c59`, core `wg-iy` `987b4bc9c7`. Console build clean. **Run by the owner**: with MSAA only `43430007`'s lines remain | Fixed after it, section "Build JB" |
| IZ (version 1.1.5; ZIP sha256 starts `c584de3da62da287`, identity `ad520551883dd394`; branch `claude/quirky-clarke-cb739s`; replaces IY) | IY + `43430010`'s flicker and lines, and the failed file reads (section "Build IZ"). OGBox `6094ffe`, core `wg-iy` `1c9ecf5f8d`. Console build clean. **`43430010` confirmed with MSAA off**; with MSAA lines remain | Fixed after it, section "Build JA"; the rest of section "Build IZ", "To check on the console" |
| IY (version 1.1.5; ZIP sha256 starts `f7f679e957c0faae`, identity `0402e1a628ac665d`; branch `claude/quirky-clarke-cb739s`) | 1.1.4 + the 25 console differences (section "Build IY"). OGBox `8dd8c48`, core `wg-iy` `073d718938`. Console build clean. **Run by the owner**: contrast better, no harm reported; three older faults found in its log | Fixed after it, section "Build IZ"; the rest of section "Build IY", "To check on the console" |
| IX (ZIP sha256 starts `108574ba8707ab2a`, identity `911f9d7995103b47`; branch `claude/quirky-clarke-cb739s`; replaces IW) | IW + a front buffer no longer carried on into the supersampled back buffer after it (section "Build IX"). OGBox `b401d51`, core `wg-chihiro` `5a64834666`. Console build clean. **Confirmed** by the owner: `4D530036` full screen | Answered. **Merged to main** as `0d1369d` (PR #58, CI green, the owner's word, with IU-IW); core `wg-chihiro` pushed. Its mods (scratchpad `mods60/4D530036.1`, not in the repository): the owner's log `56c318e0` has a run of each: exactly 2.0 vblanks a frame (30 at 60 Hz, 60 at 120 Hz), the guest busy the whole frame (spinning in the limiter). Raising max fps did not show a change; the limiter's no-limit path always (`0x5CE32`) was tried and was **wrong** (log `77a52784`: the videos ran at 60 / 120, the game still 2.0 vblanks a frame). The cause: the swap's trap word in gameplay is `71080141`, interval TWO_OR_IMMEDIATE (`71080121`, ONE, only around the intro); the game sets D3D's interval global `0x3171F4` itself (`0xC716F`, `0xC72E8`). The mods now make D3D's swap read ONE_OR_IMMEDIATE always (`0x3091C0`: `mov ecx,[0x3171F4]` -> `mov ecx,0x80000001`), the limiter as the game has it (120 fps: max fps 250, `0x5CDAF`, `0x5CDF8`). Checked against the XBE with its own section table (scratchpad `modchk.py`; `tools/applymod.py` has another game's sections built in). **60 fps confirmed** by the owner: `ps5/mods/4D530036.1/60fps` on the work branch and main (the owner's word), in `game-fixes.txt`. **120 fps confirmed** too: `ps5/mods/4D530036.1/120fps`, the same way |
| IW (ZIP sha256 starts `032944d71454c3c8`, identity `bafca131e925bf28`; branch `claude/quirky-clarke-cb739s`; replaces IV) | IV + a Chihiro game's settings key and Insignia fix, and the missing-key message (section "Build IW"). OGBox `1b3a7a9`, core `wg-chihiro` `41f788bfde` (unchanged). Console build clean. **Run** (log `59b29ab8`): `67640004`'s settings open, not Online, Press Test works | Answered (section "Build IX") |
| IV (ZIP sha256 starts `15c9b1c6ee61af93`, identity `4402fd47aee3e6db`; branch `claude/quirky-clarke-cb739s`; replaces IU) | IU + light-gun aim with the right stick and a sight over the game, and the review's fixes (section "Build IV"). OGBox `77be25f`, core `wg-chihiro` `41f788bfde`. Console build clean; Linux tests pass (synthetic images; a GD-ROM CHD now too). Not run on a console | IU's questions, and in a light-gun game: does the right stick move the sight, does R2 hit where the sight is, and does L2 reload? Does the sight line up with the shots (if not, which way it is off)? |
| IU (ZIP sha256 starts `3429b5d94ae929fa`, identity `c05ace34bf1a8bf3`; branch `claude/quirky-clarke-cb739s`) | 1.1.3's tree (main `9570931`) + Sega Chihiro support from upstream xbased 1.3.8 (section "Build IU"). OGBox `e742482`, core `wg-chihiro` `5eac3b916e`. Console build clean. Linux tests pass (synthetic images only; no real arcade game was run). Not run on a console | 1. Do Xbox games start and run as in 1.1.3 (a few, with a state save and load and a game switch)? 2. With the owner's own GD-ROM dump (.gdi, .cue or .chd) and its MAME zip in the same folder: does it show in the library with its name, start, and reach its attract mode? Do Coin (the touch pad's left half), Start (its right half) and the buttons work, and do the quick menu's Press Test and Press Service open the setup menu? The boot log's `chihiro:` and `disc:` lines either way |
| IT (**answered, then taken out**: log `280baad8`, the effect count read as 0; the cause a damaged disc image; **diagnostic, not for release**: ZIP sha256 starts `e5320ff6fe727094`, identity `0085d86718b72393` from `1d0ad16`; sent) | 1.1.3 + for `42530007` only, the core's own debug switches (`ogbox_main.cpp`, beside the texture pack's): `HAKUX_HLE_PROBE` on the sound library's table allocation (`1cbe7e`, `1cca0a`), the DSP image's copy (`1ccc86`), the effect map's relocation (`1cc9dd`), the table's copy (`1ccb03`) and SetEffectData's lookup (`1ccce8`), with `HAKUX_HLE_PROBE_STACK` and `HAKUX_HLE_PROBE_WORD=8369e2b4`; `NC_WATCHPA=0369e200:100`; `NC_TRACE_KCALL_AT=cocdspcombined`, `NC_TRACE_KCALL=400` (section "`42530007`: ..."). Nothing else changes; the commit is reverted once the cause is known | `42530007` started once as before (any settings): the boot log. Its `hakuX-hle-probe`, `hakuX-native-watch` and `hakuX-ktrace` lines tell which block the effect table got, what the map in the image's copy held, and what wrote over the entry |
| IS (**confirmed**: the owner reports it works as expected; log `3eace623` (identity `eaddcff417d758cd`): `controller speaker: player 1 ..., mono: refused 0x8026000f` (stereo the same) at 3.9 s, then `mono: open` on the retry at 6.9 s and the voice on the controller; the owner then chose **TV as the default**. ZIP sha256 starts `3a4cdf849c90302c`, identity `eaddcff417d758cd` from `37bd55d`) | IR + the owner's two asks: Texture upscaling work **After the frame** by default (IL's run); Settings > Controller > Voice > **Headset sound** (Controller speaker, the default, or TV): with the Xbox Communicator on, each player's headset voice on their own controller speaker (`platform.c` `padspk_set`: sceAudioOut type 4 on the player's user, 48 kHz mono, else stereo), the TV mix leaving it out while the port is open (`out_ps5.c` `ogbox_xblc_on_pad`, `hakux_core.c` `pshx_core_headset_take`); a refused or closed port puts it back on the TV. `54540019` talks to the player through the headset. PC tests pass. Whether the PS5 opens the pad speaker port for this title is not known yet. | `54540019` with Xbox Communicator on and the game's headset option on: the voice from the controller? The log's `controller speaker:` lines either way. |
| IR (**confirmed**: the owner reports everything works, `54540019`'s shadows included; log `b3275203` (identity `80644e5536a8d936`): `54540019` at MSAA 4x, texture upscaling 6x with Real-ESRGAN and After the frame, the MSAA line counting 42981 swizzled passes at 1x, 59.9 fps, no crash. ZIP sha256 starts `6a1f0b07a19c5a38`, identity `80644e5536a8d936`; branch `claude/quirky-clarke-cb739s`) | The two lines of work together, for 1.1.3 (the owner's word): `cd1c9c9` merges `claude/vigilant-dijkstra-wadihm` (IK-IQ there: 6x, FSRCNN, Real-ESRGAN the default filter, xBRZ off, Save textures) into this branch (IK here: MSAA leaves swizzled targets at 1x; the 1.1.2 notes; the 1.1.3 version commit `d93e275`). Applied as that branch's diff from `7b4ae08` (it had merged main there), so its tree is that branch's plus this one's 1.1.2/1.1.3 documents; `ps5.patch` is that branch's exactly (core `9c8968da09`, which holds `tiers16`'s `5e408ba52e`); RTE `16538855aa`. Console build clean, PC tests pass, 321 files. Not run on a console. PR #56 (1.1.3 with the MSAA fix only, CI green) stays open, not merged. For the release: core `9c8968da09` needs a `tiers17` (the owner's word), and the 1.1.3 changelog, README and PROVENANCE need the RTE work. | Texture upscaling on with Real-ESRGAN (the default filter), and `54540019` with MSAA 4x: both as in their own builds? |
| IQ (**answered**: pixel art kept off, log `e240e057`; ZIP sha256 starts `72fa161e6308aa3d`, identity `0fb51dd0f6ba16b4`; branch `claude/vigilant-dijkstra-wadihm`) | IP + Graphics > Textures > **Upscale pixel art and text** (xBRZ, off by default; RTE `16538855aa`, core `9c8968da09`) + **Save textures** (Off / Originals / Improved: Dump textures and Keep improved textures as one) and **Textures saved on** (this console or a USB drive, from a list) (section "Build IQ") | 1. Texture upscaling 4x, Upscale pixel art and text On, a game with a pixel font or a menu drawn with hard pixels: are the letters and icons sharper, with smooth lines and hard edges, nothing missing, misplaced or with a wrong colour? The log: `RTE: pixel art: ...` at the start and `N images by RTE (M of them by xBRZ)` every 10 s. 2. Are Dump textures / Keep improved textures, if you had them on, now Save textures Originals / Improved? 3. Textures saved on: pick the USB drive, Save textures Improved (Real-ESRGAN): the files in `OGBox/saved-textures/...` on the drive; then Originals: `OGBox/textures/<title ID>/dump` on the drive. With the drive unplugged: the log's `nothing saved this run` |
| IP (ZIP sha256 starts `d68f93b3e68fc00a`, identity `1e48d7ecdd3bbb13`; branch `claude/vigilant-dijkstra-wadihm`) | IO + Real-ESRGAN **the default filter** + Graphics > Textures > **Keep improved textures** (off by default; core `123deac756`; section "Build IP") | With a USB drive plugged in, Texture upscaling 4x, Real-ESRGAN, Keep improved textures On: play a minute, then quit and start the game again. The first run's log: `saved textures: <folder>: 0 there ...`, `esr images copied to be saved` and `saved textures: N written`. The second run's: `saved textures: <folder>: N there, N of them used`, `replacement <key>: ...saved-textures...`, and fewer `esr networks begun`; textures sharp from the start, nothing wrong or missing? Is the folder on the USB drive (`OGBox/saved-textures/<title ID>/esr-4x`)? |
| IO (ZIP sha256 starts `8f64068f42383289`, identity `4bf2c8f78f02cec4`; branch `claude/vigilant-dijkstra-wadihm`) | IN + Edge-keeping first the default + Texture upscaling filter **Real-ESRGAN** (RTE `0eb75f7`, core `9b637cec3d`; section "Build IO") | Texture upscaling 4x (then 6x) with Real-ESRGAN, After the frame: does the game stay smooth while an area loads, and do textures turn into Real-ESRGAN's one at a time afterwards, with no flicker, wrong texture or Vulkan error? Sharper or cleaner than FSRCNN in the same spot? The log: `RTE: esr spread: ...`, the 10 s lines `N esr networks begun, M let go, X M layer texels; one in flight` and `N images made again by esr`, and `esr a layer and source texel X ns` (the first measured cost on the console: how long a texture takes) |
| IN (ZIP sha256 starts `abb1bb33bab381d8`, identity `e1783a14542cdf63`; branch `claude/vigilant-dijkstra-wadihm`) | IM + FSRCNN precision **Half by default** + Graphics > Textures > **FSRCNN loading**: All at once (default) or Edge-keeping first (RTE `f7ccdb7`, core `65d64bc432`; section "Build IN") | 6x with FSRCNN (Half), a fresh start into an area that loads: Edge-keeping first against All at once. Fewer frames over 33 ms while loading? Do textures turn sharper a few at a time afterwards, with no flicker or wrong texture? The log: `RTE: fsrcnn spread: ...`, the 10 s lines `N images made again by fsrcnn ..., K waiting` (K should fall to 0) and `a Mpx: edge-lanczos2 X ms, fsrcnn Y ms` (the first measured costs on the console) |
| IM (ZIP sha256 starts `7baa4fb4e99db90e`, identity `68fc90479f59c0cb`; branch `claude/vigilant-dijkstra-wadihm`) | IL + Graphics > Textures > **FSRCNN precision**: Full (default) or Half (RTE `3b70ded`'s `fsrcnn16`; section "Build IM") | Texture upscaling 4x or 6x with FSRCNN, Half against Full in the same spot: the 10 s `RTE:` GPU lines while an area loads (lower with Half?) and the textures (any difference visible?). The log: `rte: FSRCNN yes, in half precision`. Also IL's open question: After the frame against With the frame |
| IL (ZIP sha256 starts `ea7d99f9bae9d79d`, identity `a79ebd7bb2e0aa1a`; branch `claude/vigilant-dijkstra-wadihm`) | IK + Graphics > Textures > **Texture upscaling work**: With the frame (default, as before) or After the frame (core `351a56fe93`, section "Build IL") | Texture upscaling 4x or 6x, a game that loads new areas: With the frame against After the frame. Fewer frame-rate dips while an area loads, and the upscaled textures still appear? The log: `texture upscaling: its work in a submission of its own, after the frame's`, the presenter's 10 s lines (longest gap between two frames), the 10 s `RTE:` GPU lines. Any Vulkan error or hang: the log |
| IK (ZIP sha256 starts `3d8eccda95963918`, identity `414bd9611d798354`; branch `claude/vigilant-dijkstra-wadihm`) | OGBox 1.1.2 + RTE `065ef4e`: **FSRCNN** as a choice of Texture upscaling filter (GP's, confirmed) and **6x** as a choice of Texture upscaling, as Crux2 has it; core `tiers16` + `ffa409f` + `68982d824d` (section "Build IK") | Texture upscaling **6x** against 4x in the same spot, with Edge-keeping and with FSRCNN: sharper, and no shimmer on distant textures? The frame rate, above all while a new area loads. The log: `texture upscaling: 6x, ..., 2048 MiB of images at most; DXT textures' images RGBA8 (6x: ...)`, the 10 s lines (`texture upscaling 6x: N images, X of 2048 MiB`; `RTE: ... images by RTE, ... by OGBox's own pass`). Built-in with 6x should log `6x needs RTE ...: 4x`. Everything else: as 1.1.2 |
| IG (ZIP sha256 starts `c8731a6836c4b913`, identity `6159c935416f01ad`) | IF + OGBox `e7b79a8`, core unchanged. The owner asked for the quick menu made consistent and its Apply row friendlier, with mock-ups (drawn by the UI code from a copy of `tests/ui/render.cpp` in the scratchpad; on the report page, not in the repository). `runStart` keeps each setting's value as the run started (after `prefs.load`); `waitsForRestart` compares with it (`needsRestart`: the core's sections less `liveKey` and `speed_limit`; `fxaa` only when SSAA or Quincunx comes or goes); `refreshApply` sets `qm.applyPending` from it at each change, at the opening and each frame the menu is open, moving the cursor with the row; `markApply` is gone. The Apply row: its count and the names (two, then a count) on a second line, right words that say the game continues from where it is; a waiting setting's row has a warn-colour dot; the head says how many wait; closing the menu after changing some says once (a toast) that they take the next start. So IF's open point (Apply staying after a value is put back) is closed. Restart: a popup opening on Go back, as Quit (`restartArmed` removed). Greyed rows pressed say why (empty slot, no title ID: `kNoTitleId`). Labels stay in title case, as the game page's actions are. PC tests pass; console build clean. Not run on a console. | Change a setting that needs a restart in the quick menu: is the Apply row clear, does it go when the value is put back, does Apply continue from the same place? Is Restart's question better than pressing twice? |
| IH (ZIP sha256 starts `4968522773f634a0`, identity `0edce0f95fb9239d`) | IG + OGBox `897555c`, core unchanged. The owner reported that What's New shows nothing and asked for the page as Crux2 and PSSwanStation have it, then another bug pass. **Cause:** `whatsNew()` read version notes from `README.md`, which no longer has them (they are in `docs/releases/`, not shipped). **Now:** `link-title.sh` copies `docs/releases/CHANGELOG.md` into the title folder; `ogbox_news.cpp` (`readNews`, `versionParts`, `newsSummary`; PC test `tests/news`) reads `## x.y.z` headings, `Added`/`Changed`/`Fixed` lines and `- ` points; `ui::drawNews` draws the page (`Screen::News`): UP/DOWN and both sticks scroll, L1/R1 a page, L2/R2 the ends. Settings > Updates > What's New? opens every version (a popup of this version's points while a game runs). `newsAfterUpdate` opens it once at the game list when `/data/ogbox/news-seen.txt` holds an older version, with the versions since; no file and no `settings.txt` at start (`newsPage.hadBefore`) is a first start and shows nothing; no file but settings there shows this version's. **Second review** (an independent reader of the diff since ID, each point checked in the code): `pshakux_log_drain_crash` waits up to 3 s for another thread's `pshakux_log_keep` (IE made it skip the memory log then; the report could land in among it); `apply.state` deleted when the relaunch is refused; a save's toast is shown after `quickClose` (the waiting-settings toast replaced it); `plain()` passes a bracket that is not a link; the page's heading and label heights follow the text size; the 0.0.1 entry no longer points at a section the file does not have. Found, left: an export stopped midway leaves `.<save>.old`/`.new` in the backup folder until that save's next export (the list passes them over). PC tests pass (news: 22 checks); console build clean; `CHANGELOG.md` is in the ZIP (319 files). Not run on a console. | Settings > Updates > What's New?: does the page show the versions and scroll well? Updating over IG should open it once at the game list with 1.1.1's changes (same version number, so only a missing `news-seen.txt` triggers it: once). |
| II (ZIP sha256 starts `ca21d6ac9d0eba2c`, identity `8d27a5b7e325258a`) | IH + OGBox `ae0af2c`, core unchanged. The owner sent a picture of the smaller Xbox pad and asked for the controller settings' picture in that shape, the logo left out. `drawPadPicture` (`ogbox_ui_settings.cpp`) draws it by code on a 1040 x 770 grid: an outline smoothed through points (Catmull-Rom), filled by `fillOutline` (ear clipping: imgui 1.65 fills only convex shapes); a plain round middle; the left stick high, Back and Start at the left, the D-pad dish and the right stick low, the Y/X/B/A buttons in their colours in a well, Black and White below, the triggers behind the top. Start's callout moved to the left column. No image from the owner is in the repository. PC tests pass; console build clean. Not run on a console. | Settings > Controller: does the picture look right, and does each row light the right control? |
| IJ (ZIP sha256 starts `3108d72097e1b405`, identity `dab5c582f301217f`) | II + OGBox `654841e`, core unchanged. The owner asked for another bug hunt. Three independent readers (the diff since IG; library, storage and saves; the updater and re-signing), each point checked in the code. **Fixed:** a data folder move writes a journal (`storage.txt.moving`: from, to, `rename <part>` and `aside <part> <path>` before each step); `finishStorageMove()` at the first `storageRoot()` puts renamed parts back while the note still names the old folder, and the new folder's own copy put aside goes back (also on a stopped move now); storage test 87 checks. Covers and descriptions with none (`.none`) leave `asked`, so they are asked again once the mark is old (they stayed Queued, holding up `pump`). `RunRollBack` keeps `.previous` when `g_stop` cut its check short. `writeSig` fsyncs. `newsAfterUpdate` waits while `startPath` is set. Controller callouts ordered by height; `s_keeping` atomic. **Found, left (design, or for the owner):** on a drive without links the swap of `eboot.bin` has a short window where a power cut leaves none (the header accepts it); `FreeFor` removes `.previous` before the download when space is short (README says so); version suffixes (`-rc1`) are not ranked; a release with no checksum installs on TLS alone; the game-fixes fetcher and an update share `mods/` and `gamedata/` with no lock; `Install()` runs on the UI thread; Clear caches leaves hidden entries; a relative redirect for a cover is not followed. PC tests pass; console build clean. Not run on a console. | Move the data folder (Settings > Storage) and back: still right? Covers fill in as before? |
| IK (the MSAA one: ZIP sha256 starts `a73d35946aa3429d`, identity `b16c291f1aa432d9`; branch `claude/quirky-clarke-cb739s`; the other line of work's IK, FSRCNN, is a different build) | IJ + OGBox `082f9a1`, `63897c8`, `29d4055`; core `wg-hw` `5e408ba52e`. The owner sent a video of `54540019` with hard-edged dark wedges spreading from the boards and bins over the floor and walls, then reported that MSAA off fixes it, and sent two boot logs and the XBE (copies in the scratchpad, `manhunt/in`; never in the repository). **Evidence:** settings MSAA 4x, scale 6; Shadow filtering 3, 4, 5 and 0 changed nothing, MSAA 2 then 0 did. The game draws its shadows into a swizzled 512 x 512 colour target (with a swizzled 512 x 512 depth buffer, cleared `0xf3` each frame), reads it into a 512 x 32 strip and back (`target read` lines: shrinks, grows), then samples it onto the 640 x 480 scene: a projected texture, clamped, so wrong texels spread into wedges. The log's MSAA line: those passes multisampled (rt and depth the same size, 0 sizes differ, 0 ineligible). Reading `open_pass`, `ms_pass`, `hle_back_ms_resolve`, `hle_surf_transition`, the clears and every image write found the bookkeeping consistent; the exact faulty step is **not identified**. **Change:** `ms_pass` leaves a swizzled target (`!rt->d.pitch`: a texture the game renders, never the frame shown) at 1x, as with MSAA off; the MSAA log line counts them (`swizzled targets`). The displayed frame keeps MSAA. Console build clean. **Confirmed on the console:** the owner reports the shadows right with MSAA on. The owner's word to push: core `tiers16` = `5e408ba52e` **pushed**; branch `claude/ik-main-1796980238` (main + `ps5.patch` from `tiers16`, `game-fixes.txt` regenerated, unchanged) PR #54 squash-merged into main as `7b4ae08` (CI green, the owner's word); main's `ps5.patch` is core `tiers16`. Then PR #55 (the 1.1.2 notes and this handover, the owner's word) squash-merged as `8110e79`: main's tree was the work branch's at `d8a2994`. | Done. |
| IF (ZIP sha256 starts `4eb29eff99dfc7c3`, identity `886afb2334a89a15`) | IE + OGBox `72f9d94`, core unchanged. The owner asked for the quick menu reviewed too (`gameMenuControls`, `quick*`, `drawQuickMenu`, `ui::drawQuickMenu`; read whole). Fixed: opening the menu, or leaving its editing, while a change waits put the cursor on Apply Changes Now (`qm.sel = 0` with the row inserted at 0), so the press meant for Resume restarted the game: `quickFirstRow`; the menu read `menuPad.pressed` only (no left stick, no held repeat) where every other menu uses `navPressed`: it uses it now, and `quickHoldOff` at the opening keeps a direction held in the game from moving the cursor until let go; a setting's row with `runKey` empty changed nothing (`setOverride` keeps none) yet marked Apply: a toast, nothing marked; the dashboard's patches screen was titled `none`; a refused state load un-paused an idle core (the restart's check added). Left open: Apply Changes Now stays after a value is put back to what the run started with (`applyPending` is never cleared: needs the run's starting values); Restart stays armed 4 s after the cursor leaves its row (the row says so); `drawQuickMenu` stats the slot's state file every frame; OPTIONS held while entering Game Settings closes the menu on the way back (`optionsDown` kept). PC tests pass; console build clean. Not run on a console. | In a game: does the menu open on Resume with a change waiting, do the stick and a held direction move the cursor, and is anything in the menu worse than in ID? |
| IE (ZIP sha256 starts `aa8e5c7e7e7fed42`, identity `265042aa09170bc7`) | ID + OGBox `fd13e0e`, core unchanged (`wg-hw` `38d3638cc0`). The owner asked for a review of the code (bugs, inconsistencies, dead code) and for the settings screen regrouped so related settings sit together. The settings pages are now drawn from one table, `ogbox::layout()` in `ogbox_settings.cpp` (page, group heading, keys); `setGroups` in `ogbox_main.cpp` reads it, Advanced gets an "Other" group for any option the table doesn't place; `Section` stays and only decides behaviour (which changes wait for the game's next start, which options the quick menu offers). The option table is in screen order; keys and values of kept options are unchanged; removed as unread: `list_layout`, `list_details`, `audio_dsp`, `list_names`; the dead Data and Hard disk pages removed. New PC test `tests/settings`: each option placed once, no duplicates, defaults among their choices. Fixes from the review (each checked in the code; save tests added for the export and leftover `.part` files): settings.txt lines over 1023 bytes were cut; eight delete/replace/empty confirmations open on Go back; Square's Reset section did nothing on Performance and Controller; the loading screen's separator was mojibake; the game page's Language row read the settings files every frame; `apply.state` was never deleted (now at the next run's first picture unless that run applies); save export stages beside the backup and keeps the old one until the new is in place, copies fsync, an unopenable folder fails; save sync passes over `.part` leftovers and names with slashes; resign doesn't record a failed write as done; fixes fetch removes a withdrawn mod file only if unchanged; the updater frees space only after its checks; takeover values past its table stop it unless forced; the boot log's crash drain skips writing while another thread writes; unreadable patch records give a reason, the disc folder search steps over padding as the core does; an intro decoder that stops partway lets the start go on; the cover worker reads its rest time under the lock. PC tests all pass; console build clean (warnings only in imgui and tinygltf). Not run on a console. | Does the settings screen read well page by page, and do settings still apply as before (picture, performance, network, game list)? Anything that worked in ID and doesn't now? |
| ID (ZIP sha256 starts `0607ff83e8fc3628`, identity `c4fe011838355c51`) | IC + OGBox `69d0b20`. IC's log (`ad80f206`, `55530041`, render scale applied twice): the state save 0.8 s (was 8 s); from `loading the state` to `relaunch:` still 2.2 s, of it the three `syncLog`s 0.6-0.8 s each: `pshakux_diag_drain` = `LogFlush` (20 ms at a quiet exit) + `Forward(0.5)`, the copy of the log's backlog to klog; fsync 1 ms. Fix: `pshakux_log_flush` (`ps5_bootlog.cpp`: `LogFlush` only); `syncLog` uses it; `pshakux_relaunch` still drains once (klog's copy) before `sceSystemServiceLoadExec`, and the watcher goes on copying. Expected about 1.3 s less per exit (every exit: applying a setting, a state load, back to the list, a restart, a guest relaunch). Applying a setting in all, expected: about 7 s (save 0.8, exit about 0.9, the new process 5.6 of which the 120 Hz configure 2.2), was 16. PC tests pass. | Apply a setting: the time from `loading the state` to `relaunch:` and the `log synced` lines. |
| IC (ZIP sha256 starts `b31e8c246b73dffc`, identity `c56d99ec261e148c`) | IB + OGBox `0077a43`, `a911a68` (`ps5.patch` from core `wg-hw` `38d3638cc0`). The owner asked to make applying a setting faster (the quick menu's Applying Settings: a state saved, OGBox started again, the state loaded). IB's log (`c050fd79`, `55530041` at 4x, `ao` changed): 64.9-72.9 s the state saved, 8016 ms (`apply.state.part` 25.9 MiB; RAM 128 MiB, 23 MiB stored; **the cache drive Y: 34 files, 361.2 MiB, 2.4 MiB new to the store, 6868 ms**); 72.95 s `loading the state`; 73.70 paused for the exit; 73.86 the emulated GPU done; 74.48 the presenter's GPU done; 75.25 `relaunch:`; new process: 1.38 s the device shared, `wsi/videoout: 119.88 Hz configured in 2199 ms`, 3.79 s the first picture and the core started, 4.75 the prebuild (47 ms, 574 pipelines), the state loaded in 384 ms, 5.46 s the loading screen done. About 16 s in all. (1) The cache snapshot (`cache.c`) gzipped every file whose size or times had moved, and only then found the content stored: the game rewrites its cache files with the same bytes. Fix `38d3638cc0`: `hash_file` hashes such a file first (XXH3-128, as `pz_file`), and compresses it only when the content is new; the `cache:` line adds `MiB changed in time only, hashed`. `statecache` gains a case (same bytes rewritten: no new blob, the state loads) and passes. Expected: about 6.9 s to well under 1 s here (a read and a hash of 361 MiB). (2) The 120 Hz configure (2.2 s) stays: GT found the console drops 120 Hz when the process ends. Not done: starting the core while the display is configured (1.7 s of the loading screen after the first picture), a bigger change. (3) The exit: about 0.7 s unlogged after each of the last two log syncs in `quiesceForExit` (`syncLog`: the writer's drain and an fsync of the log). `0077a43` times the settings write and each sync (logged at 20 ms or more); the next log says whether the fsyncs are the 1.5 s and can be dropped for all but the one before `sceSystemServiceLoadExec`. Host build clean, `cpu_native_test` passes, PC tests pass. | Answered (log `ad80f206`, IC): the cache snapshot 116 ms (111.8 MiB only hashed; was 6868 ms), the save 796 ms (was 8016). The exit's syncs: fsync 1 ms, the drain 0.5-0.8 s each (three per exit). |
| IB (ZIP sha256 starts `04c5f7fc3ce8baba`, identity `feb07119406a1440`) | IA + OGBox `87a6dbb` (`ps5.patch` from core `wg-hw` `593ae61846`). The owner: after loading a state in `55530041` (its `55530038` program), the game's next XBE comes after a black screen although Switch programs without restarting is on; a long-standing fault. IA's log (`6dc6b92b`): state `slot1.state` loaded (3838 ms), then `HalReturnToFirmware` to `sc3.xbe`: `switching in process` logged, then the run ended and OGBox relaunched (the last frame saved and shown only once the new process was up, 3.8 s in). Cause: `nc_core_reboot` returned 0 without a word for any run from a savestate (`g_loaded || g_loadstate[0]`, in GU's first version). Fix `593ae61846` (`core.c`): such a run switches too: before the boot the state's path, `g_loaded` and its kernel pool place (`nc_kernel_pool_for(0)`) are dropped and a line says so, so the next XBE boots as any relaunch (the kernel is made again, `nc_kernel_init`, with the default pool). Nothing else a state load sets outlives the run (`nc_mods_after_load`'s list is used only at a load). Host build clean, `cpu_native_test` passes, PC tests pass. | Answered (log `c050fd79`): it works now (the owner). |
| IA (ZIP sha256 starts `7b79c019151a0276`, identity `1d532390ccc9373e`) | HZ + OGBox `37934d5` (`ps5.patch` from core `wg-hw` `5e03d983ec`). The owner: no savestate can be made in `4553000F`, a long-standing fault. HZ's log (`63ec530a`): every attempt (62) refused with `TDATA\4553000f\autosave.dat is being written` / the game is writing its save. The game opens `autosave.dat` and `settings.dat` at the start (read once, 98816 and 1024 bytes) and keeps the handles; `nc_io_state_drain` refused while any partition-1 file had been written through a handle still open (`wrote`, cleared only at close), so after its first autosave no state until the game closed. Fix `5e03d983ec` (`io.c`): each handle's last write is timed (`g_wrote_ns`, set wherever `wrote` was set, carried to a sharer at close); a state waits only within 2 s of a write (`NC_SAVE_QUIET_NS`), the log line gives how long ago. States don't copy E:, so the rule only keeps a state out of the middle of a save. Host build clean, `cpu_native_test` passes, PC tests pass. | Answered (log `6dc6b92b`): states work in `4553000F` now (the owner). |
| HZ (ZIP sha256 starts `ca8c2fff5a4f0af9`, identity `59e0dcdd9085afad`) | HY + OGBox `5b7a209` (`ps5.patch` from core `wg-hw` `6602595dc0`). HY's log of `4B4E0004` (`c9890f20`, 4x, MSAA 4x) gives the pause screen's copy quad (draw 40228): positions (0,0)-(640,480), texture coordinates (0,0)-(641,481) (texel coordinates of the 640 x 480 frame buffer: a stretch of 641/640), viewport offset 320.53125 / 240.53125 (D3D's half pixel plus a 32nd), stage 0's filter `01052000` (point: magnify 1, minify 5); the letters' stages are linear. So each pixel's centre lies a 32nd of a pixel before a texel's left edge, plus the stretch: at 1x the copy is the identity past column 21 (the 17 columns before repeat one column). The scaled lookup (`HLE_SCALED_SAMPLE_GLSL`) moved every sample by 0.5 x scale - 0.5 image pixels, right for a coordinate on a texel's centre: here it read 1.6 image pixels back at 4x on the left and up to 2.4 on at the right. A simulation of the feedback copy with these numbers (scratchpad `sh2sim.py`): after 60 frames at 4x the left had crept 117 image pixels and the right smeared 79, as the owner's video; at 1x it holds. Fix `6602595dc0` (`ff.h` `HLE_SCALED_POINT_GLSL`, used by `psh.c` `samp`): for a point-sampled stage (`HLE_TEX_NEAREST`) reading a scaled surface, the coordinates go back to the block's guest sample by `dFdx`/`dFdy` (the first pixel with the position shift, the block's centre without), the console's texel is taken there (a 256th on), then the pixel of that texel's block that lies where this one lies in its own. Other lookups are unchanged (the same two moves as before). In the simulation the copy holds at 2x and 4x as at 1x. All 50 shaders `test_psh` dumps compile (glslang); the host tests pass (35 of 36; `test_vkcompat` can't build here, no Vulkan headers); `cpu_native_test` passes; PC tests pass. Every pixel shader's source changes, so each game compiles its shaders once again. | Answered (log `63ec530a`): the owner confirmed `4B4E0004`'s pause screen fixed. Other games at 2x and up: no report yet. |
| HY (ZIP sha256 starts `a44456b0df7c40fc`, identity `205e664dbe61a7d8`) | HX + OGBox `fa4ef34` (`ps5.patch` from core `wg-hw` `aeaed4275c`). HX's log of `4B4E0004` at 4x (`c21549fc`, MSAA 4x, the draw log asked for from the quick menu: 5000 draws from draw 50727, the pause screen's second stage, 216 copy quads, the same as HW's description: stride 24, vertex program `67da97480b3cb914`, `t0` the other frame buffer `03dd4000`/`03ca8000` sampled as a target) has no vertex lines and no viewport lines: HW's `drawlog_verts` returned at once for indexed draws, and immediate and inline vertices are drawn through indices made for them (`sequential`), so the copy quad was skipped. My mistake in HW. Fix `aeaed4275c`: `arena_idx` keeps the last indices made (`g_dlog_ib`) and the vertex lines read each vertex through its index; nothing but the draw log changes. Host build clean, `cpu_native_test` passes, PC tests pass. | The same: a draw log of the pause screen's second stage at 2x or up (draw log from the quick menu). |
| HX (ZIP sha256 starts `a23d478fe681ea4d`, identity `dde3c9614920a2ed`) | HW + OGBox `805d8be` (the core stays `wg-hw`, so HW's draw log is in it too). Issue #48, the reporter's answer on 1.1.1 (2026-12-10): the right and bottom edges at 4x are fixed in 1.1.1. Still there at 1x and 4x and in older versions: a thin bright line at the top and bottom when the picture is darkened for a menu. The owner uploaded the three captures (2000 x 1125) and the log (`a69357be`, 1.1.1, `4D530064` at 4x from a USB drive). The captures are OGBox's quick menu over the game (its panel, "Applying Settings"), not the game's menu. Measured: the outer 1 pixel on every side is left out of the dimming and the panels (row 0 and the last row brighter than row 1 across the picture, 78 against 45 and 119 against 74; under the panel 113 against 15; in the black border round the picture row 0 and the last column 12-13 against 24). Cause: ImGui clips a window's drawing its border size in from each edge (`InnerClipRect`), and the theme sets `WindowBorderSize` 1; the quick menu and every other UI screen is a full-screen window from `beginUiScreen`. Fix `805d8be`: `beginUiScreen` pushes `WindowBorderSize` 0 (popped in `endUiScreen`); `launcher.cpp` has its own window, not changed. The slowness, from the log: the relaunch for the resolution change took 5.3 s to the picture, of which 2.2 s building 4096 of 4866 recorded pipelines (the setting Build cached shaders at start is on) and 0.3 s loading `apply.state`; the save before the relaunch was in the earlier process, whose log was not kept. The USB drive writes slowly: the 2.3 MB pipeline cache took 0.29-2.0 s to write, the write-behind cache 768 MiB in 53 s (about 14 MiB/s). Nothing changed for that yet. | The quick menu at 1x and 4x: is the line at the top and bottom gone? HW's question about `4B4E0004` stands (HX answers it the same way). |
| HW (ZIP sha256 starts `6c7dad5515f1663f`, identity `2b82ecebc84e0a3f`) | 1.1.1 + OGBox `22902eb` (`ps5.patch` from core `wg-hw` `5232672c9e` on `tiers14`). Diagnostic only. `4B4E0004`'s pause screen at 2x and up (a long-standing fault, not from MSAA or 1.1.x: the owner's video at 6x, logs `cc5a05c7`, `e7e1cfd6` (1x, the pause's first stage), `34cbc7a0` (1x) and `3fb61869` (4x)): the picture creeps up and left, smears at the right and bottom and breaks into blocks; at 1x it holds. The draw logs show the pause's second stage: 25 draws a frame, the first a quad of 6 vertices (vertex program `67da97480b3cb914`, stride 24) drawing the other frame buffer (`03ca8000`/`03dd4000`, A8R8G8B8 linear, 640 x 480, addressing 3) onto the target, then 24 letter quads; the buffers swap each frame, so each frame copies the last. Both buffers are sampled as targets at the scale (`rt-tex` 3 and 1). By the code the copy is exact if the quad maps pixel centres to texel centres (positions shifted by 0.5 - 0.5 / scale, `psh.c` takes 0.5 x scale - 0.5 texels back), so the quad's corners, texture coordinates or filter differ from that; HW's draw log prints them (`draw N attr A:` and `viewport ... filters` lines for draws of up to 6 vertices). | A draw log of the pause's second stage at 2x or up. |
| HV (ZIP sha256 starts `b106a73e85c22154`, identity `e9cb7e04b0406f4b`) | HU + OGBox `6406779` (`ps5.patch` from core `wg-hu` `9d5be75d8a` on `wg-ht`). `4D530035` at MSAA 4x and 4x scale slowed down (HT's log: GPU work 76-95% of each second against 9-19% without MSAA; about 26 multisampled passes a frame on one target, each resolving the whole 4x surface at its end; with MSAA off the owner's log `ee2baf0a` stays at 13% or less). A multisampled pass now leaves its samples in the multisampled images (`ms_pending`), and `hle_surf_transition` resolves them into the surface's image before any other use (sampled, copied, read back, shown, a pass without MSAA): an empty pass over the whole surface, colour averaged, depth and stencil from the first sample, as a pass's end did. If a pass is open when that happens it is ended first (counted in the MSAA log line). `NC_HLE_MSAA_DEFER=0` goes back to resolving at each pass's end. Audit: every reader of a surface image found goes through `hle_surf_transition`. HU's screenshots from the owner (`4D530064` title screen and pause menu at 4x): measured from the owner's 2000x1125 captures (picture at x 250-1749): title screen, last column 35 and last row 37 against 43-44 inside (a darker blend into the black border, not bright; the issue's shot had 107 against 35), top row 41 = inside. Pause menu (picture darkened): bottom row 17-21 against 17, no bright column; the top row is about 8 levels brighter than the next over the picture, but the menu panel's top row also differs (darker, 10 against 24), so it may come from the capture rather than the game's image; not settled. PC tests passed; nothing on the console yet. | **Answered (log `dbbcad75`, identity `e9cb7e04b0406f4b`):** `4D530035` at MSAA 4x and 4x scale: the game's GPU work 9-21% of each second (HT: 76-95%), submissions 0.9-3.6 ms on average; 47 five-second windows average 53.9 fps against 55.9 in the MSAA-off run `ee2baf0a`, both with the same short dips to 30-48 (the game's, present without MSAA). Resolves 167119 for 257065 multisampled passes, none had to end an open pass. The owner's pause-menu capture of it: the first and last rows differ over the whole width, the menu panel included (149 against 38 at x 1500), so the odd top row seen in `4D530064`'s pause capture comes from the capture, not the game's image. Log `a9091006` (HV, MSAA 4x, 4x scale): `55530041.2` held 114-120 fps over five minutes (the game's GPU work 59-84% of each second; earlier runs of it without MSAA at 1.0.8-1.0.9: 40-60%, peaks to 80-90), every pass resolved with none ending an open pass; `4D53004B.5` held 59-60 fps (GPU work 28-37%). No crash; each run ended by a relaunch or a clean exit. HV is merged to main (PR #49). |
| HU (ZIP sha256 starts `51af2086607af177`, identity `1c9eda7f9e3cd39b`) | HT + OGBox `9f4cfae` (`ps5.patch` from core `wg-ht` `82ff9d9fe3` on `wg-hs`). Issue #48 (1.1.0: a bright line at the right and bottom edges at 2x-4x, `4D530064`, `4D530004`; the issue's attachments can't be fetched from here, the owner's copy of its log is a 1.1.0 run at 1x): GW's `c68e2fc386` moves every position up and left by (scale - 1) / 2 image pixels, so a full-screen quad stops short and the last scale / 2 columns and rows keep older contents. The swap now shows the image without them (`cmd_swap_present`, both the blit and the gamma/sharpen pass and the overlay take the trimmed `sw`/`sh`); rendering and readback unchanged; `NC_HLE_EDGETRIM=0` shows them. Not addressed: the issue's older note that the in-game menu's darkening misses the top or bottom edge in earlier versions too (no log of it here). PC tests passed; nothing on the console yet. | Are the edges right in `4D530064`'s menu at 2x-4x? |
| HT (ZIP sha256 starts `cc362d4175caa269`, identity `4b82bed4ee26669c`) | HS + OGBox `380a3fa` (the new startup video, `699e372` from `claude/awesome-maxwell-pf1l6z` picked onto the work branch: four camera paths `intro_a.ivf`-`intro_d.ivf`, one `intro.wav`; first build with it) + `5294332` (`4D530051.2`'s 120fps mod replaced by OGBox's). HS's log (`2c91f5be`, identity `300a55f2fc98db8a`): `4D530051` with hakuX's 120fps mod on stopped at 121 s with SIGFPE, `idiv esi` at `0x2DA316` by the word at `0x7FDD28`, 0. That word is 100 x `0x7FA24C` x a character's factor (`0x2D37F4`); `0x7FA24C`, the frame's length in thirtieths, is the count of sixtieths x 0.5 (`0x2A7E89`), and the mod's count is 0 and 1 in turn at 120 fps, so it was 0 every other frame. OGBox's file keeps the mod's count for the timers and makes `0x7FA24C` the vblanks x 0.25 (worked out in the first hook, code at `0x10EA0`, value at `0x10E4C`); applied to the uploaded XBE and disassembled, every patch line's old bytes match. The branches at `0x2A7DC3` with `0x7FA204` not 0 are the game's as before. PC tests passed; nothing on the console yet. | **Answered** (logs `31896ad7`, `d0cab9f6`): `4D530051` with the 120fps mod at 113-120 fps, 12,821 frames in its longest run, no crash; the startup video played (480 of 480 frames, path c). `4D530035` slowed from about 130 s into a match (21-45 fps): the game's GPU work went from 9-19% to 76-95% a second with the same draws. MSAA 4x resolves the whole target at every multisampled pass's end; the log's counts (about 26 multisampled passes a frame before and after, 27 plain ones before, 6 after) fit the screen's passes turning multisampled when the game began clearing it. With MSAA off (log `ee2baf0a`) its GPU work stayed at 13% a second or less. Proposed: keep a surface multisampled across its passes and resolve once when something reads it (not done, waiting on the owner) |
| HS (ZIP sha256 starts `8dc232be65827501`, identity `300a55f2fc98db8a`) | HR + OGBox `3f1ee74` (`ps5.patch` from core `wg-hs` `446f202854` on `wg-hr`). From the owner's third look at forks (Prodigy488/xemu-modern-gui, Team-Resurgent/ResEmu-X, izzy2lost/xemu; all xemu derivatives, GPL-2.0-or-later). Ported: the GP/EP scatter-gather guard after modern-gui `2937155871` (`gp_ep.c`: the assert was a no-op under NDEBUG, so a page entry past `max_sge` read the table's neighbours as addresses). Checked and already in ours: multipass voice order (xemu #3105), the APU bad-input checks, oFog carry-over, render-to-vertex-buffer readback (`vb_land`), and three fixes upstream xemu has. Not affected by design: the late NOP-trap interrupt (xemu #3174; our decoder stops at the trap and GET isn't published past it until the ISR clears), nvnet's stuck receive queue (ours polls every 1 ms while frames wait), PGRAPH IRQs through a bottom half, the shader generator's dimensionality-0 abort and the white border fallback. Not taken: a cube looked up along (0,0,0) giving +X texel (0,0) at the coarsest LOD (xemu #3168, hardware-tested): ours gives opaque black, chosen for `49470038`; change only with a title that's wrong today. The last vertex's colours carried over after a draw (xemu #3117/#3118; ours carries fog only, no title known to need it). `vp.c`'s segment assert left as is (its log line would say dropped). PC tests passed; nothing on the console yet. | As HR; any sound change? |
| HR (ZIP sha256 starts `083d98bfa2ded07d`, identity `ebddac07dd5e91c8`) | HQ + OGBox `b3e62a6` (`ps5.patch` from core `wg-hr` `afc075b4fe` on `wg-shark`). From the owner's second look at forks (JDewitz/HakuX-Advanced, jreinach-alt/hakuX, raddad772/emusyne). emusyne is PolyForm Noncommercial: no code of it may come in, only facts written in our own code. Changes: console timing at the drives' full time (4x the setting's quarter) for `4541000B`, `4D57000D`, `45530009`, `534E0006`, `534E0003`, `534E0004`, `4C410014`, `46530005`, `41560026`, `41560036`, `4B4E0038` whatever the setting (emusyne's list of titles that stop at a load or boot with fast reads; `4D4A000C` left to its own boot fixup); `5343000E` v1: after its overlapped disc read of `Bank_en.xwb`, its overlapped writes of up to 128 KiB to that file on partitions 3-5 return pending, completed in the call as before (HakuX-Advanced `620cafd66a`/`bc01305cfa`, confirmed on a device there); `41560058`: its vblank handler's bytes at `00214A40` logged (emusyne: the compare at `0x214A62` shows a flip only on the exact vblank, a missed vblank hangs it), the fix to be made against those bytes; a failed contiguous allocation says why; an SSL entry of length 0 skipped. Checked and already in ours: Advanced's XDVDFS chain walk; CE's four VP fixes; `4156000B`'s water (our vertex landing isn't title-gated). Not taken: Advanced's framebuffer-fetch switch for one title, 60 fps present cap for `4C410013`, high pool placement (no PS5 evidence); CE's QEMU/TCG and xemu-renderer work. PC tests passed; nothing on the console yet. To check: one of the eleven titles loading, `5343000E`'s sound, a log of `41560058`, `4D490004`'s Floating Isles (a file name with byte E9h), `454D0002`, `4947007F`. | Do these titles load, and is `5343000E`'s sound there? |
| HQ (ZIP sha256 starts `c6c3e8db624978fd`, identity `92a6c7fd05a6f222`) | 1.1.0 (`562c5b4`) + OGBox `1cd8a35` (`ps5.patch` from core `wg-shark` `fbc2c3f69a` on `tiers13`; three 60 fps mods). The owner asked for every fix worth taking from sharkusk/hakuX (a fork from our pin `a7cdb5a975`). Ported: the bump-env matrix in the NV2A's order 00 01 11 10 (`27aca81f76`; every bump-mapped title changes: check bump water); an empty GP/EP FIFO (a divide by zero) and a DMA chain over 4096 nodes no longer stop the console; the speaker bins holding the front pair three times played as that pair, not 7.7 dB louder (`2b75400366`); the game's own mix (NC_APU_MON=gp) takes the GP only once the GP is out of reset, gives way after 30 frames in a row the GP's program didn't finish (or 1500 silent, as before) without changing the settings, and starts over at an APU reset or a loaded state (`848f87803f`, log lines "the game's own mix: ..."); the PTIMER alarm due from its register after a per-title reset, not at 0 (`bc429829e0`); patch lines up to 512 bytes (`a9a95df886`); NC_MM_WATCH="lo-hi" (`319f31dcd9`, debug); a disc reader and a hard disk reader (the 30-s dump has a line for each), a write's bytes copied when it is asked, the closer's queue grows past 64 (`cbd8330257`, `f59e451390`; the biggest change). Mods `4541005E.2`, `5553005E.2`, `54540079.5` (60 fps); `4156002A.1`/`.3` were in already. Not taken: `f9a84fe7f1` (PR #53's writeback drop), the security-sector data (`232bddde74`, `5344a43105`), `17618e7885`, FEX, Android-only. Host build, CPU test and the PC tests passed; nothing on the console yet. To check: bump water, sound with the game's own mix in a few titles, long loads that write the cache drive, a save state made and loaded. | Better, the same, or worse? |
| HP (ZIP sha256 starts `ff11c10c53f3cad0`, identity `bab4c777262acbb2`) | HO + OGBox `d6c50ef` (`ps5.patch` from core `wg-xba` `141f1e8e6d`). HO's log (`fc672f4a`, `4D530021`): this time the game relaunched itself in process 13 s in, at its intro (not after a mission). On the second boot HO's give-back worked once (16 KiB over the stacks given back, that commit went through), then "the title's 64 MiB are used up (65524 KiB held, 32 KiB asked)" and the same stop (`seh: t8 access violation at 00246bc4`). The 32 KiB is the movie player's thread (start `00246990` on the first boot, a 16 KiB stack): `thread_create` asked for the stack and the 16 KiB over it together, with no give-back, and the creation failed silently. Fixed: when that allocation fails, the stack alone; if RAM is short of that too and the pages over the other threads' stacks make it up, they go back first; a stack made without its pages over is logged ("a %u KiB stack without the pages over it", first 8). With RAM to spare nothing changes. Host test (real `vm.c`, 16 KiB host pages): the console's refusal reproduced line for line, the stack then made; with room, the pages over it as before and no other thread's pages taken. If the game is still short after this, the next spender to look at is the 16 KiB over each of its 34 threads that remain (`log_holders` lists the rest) | 1. `4D530021`: past the intro/relaunch and into a mission? Past the mission's review? 2. Any new `seh:` stop? 3. Send the log |
| HO (ZIP sha256 starts `5da4dba9bdbf3f29`, identity `6063db4850d70fdb`) | HN + OGBox `97b6012` (`ps5.patch` from core `wg-xba` `456f39b9f5`). The owner on HN: `4D53004B`'s road flicker **fixed**; `4D530021` did not run. HN's log (`42d23c9a`): the first boot played to a mission, then the game relaunched itself in process (`HalReturnToFirmware`, `default.xbe` again, 1204 KiB of display memory kept and restored as it should be); the second boot's commits `003ff000+7000`, `01353000+7000`, `01490000+8000` were refused with 24 KiB free ("the title's 64 MiB are used up (65512 KiB held, 28 KiB asked)"), then `seh: t8 access violation at 00246bc4, reading 00000000` and the stop. xbased #578 is this same failure ("commits 20 KiB after a mission's review with 12 free"). Fixed as xbased does: when a commit wants more than is free and the pages mapped over the threads' stack tops (16 KiB each, `thread_create`, pages the console doesn't spend) make up the difference, they go back first, the running thread's last (`nc_ps_over_give_back`, `native/kernel/ps.c`; `commit`, `native/kernel/mm.c`); otherwise nothing changes. Not ported: xbased's pool and alignment-slack give-backs (our free count already counts the slack free; our pool has no spare chunks list). Host test against the real `vm.c` at 16 KiB host pages: the same refusal reproduced, 16 KiB given back, the 28 KiB commit then goes through, the running thread's and every stack page kept. The owner's `cdx.xbe` and `default.xbe` (`4d530021`): read locally for their headers only, never committed | 1. `4D530021`: past the mission's review into the next part? 2. Any crash after it (a read past a stack's top would show as a `seh:` access violation near `d0...`)? 3. Send the log |
| HN (ZIP sha256 starts `56a2211eaaf70be4`, identity `383f2572190b7cda`) | HM + OGBox `528b4e9` (`ps5.patch` from core `wg-xba` `9c856c41fa`). The owner's video (`4D53004B`, Florence at the start line, 228 frames) and HM's log (`ff183aef`, 4 runs, MSAA, Shadow softness, Per-pixel lighting and Alpha AA each turned off: the flicker stayed): the road's lighting changes for 1-3 frames a few times a second (road brightness 160-184, dips of 15-20), the rest of the picture steady. Cause, from the log and the code: the scene samples a 256 x 256 8-bit target (surface 94, `03f26000`, stage 3); the game streams its ambient sound (`Florence_day.wav`, 18 KiB reads) into `83f18000`/`83f1c800`/`83f21000`, the last ending at `03f25800`, 2 KiB before the target. `hle_va_store` (`native/hle/dirty.c`) counted each page of a host write with the whole write's length from that page, so each read raised the target's first pages' write counts; `coh_mem_newer` then found its memory newer and `coh_first_write` uploaded the stale memory over the image (`rt upload 94 ... rows 0-256`), for a frame. Fixed: each page counts its own bytes. `tests/coh16k` W1 fails before (+3 at 16 KiB pages, +10 at 4 KiB) and passes after; the rest of the suite unchanged. HM's LTO otherwise: started and raced in four runs, no crash. **Still open, not fixed**: the same reads into `83f21000` often fail with `Bad address` (3073 in HM's log, 5657 in HK's: older than this work), retried by the game; the block they share with the target is closed for it at those moments | 1. `4D53004B` at the same spot: is the road's flicker gone? Elsewhere in the race too. 2. Is the ambient sound (the city's background) there, or does it cut out? 3. Send the log |
| HM (ZIP sha256 starts `79c4efa2477e868c`, identity `d31bd78805ef4ebf`) | HL + OGBox `e73dff8`, the owner asked for full LTO of every part: HH made only the title's own code bitcode; now the libraries are too, so the link optimises all of it as one program. RADV: Meson `b_lto` at -O3 (`-Dallow-broken-lto=true`: Mesa refuses LTO by default as unsupported), 704 of 708 objects bitcode (the four BLAKE3 assembly files are not); same Mesa tree as HL (`ddbb4a2`; the revision differs only by the patch commit's date). glslang, libnfs, libzip, libchdr: bitcode. curl 8.18.0, OpenSSL 3.5.2, libpsl 0.21.5, libsmb2 6.2, libvpx 1.14.1: built from their upstream sources with pacbrew-repo v0.40.2's options (sha256 and commit checked), bitcode, in place of the prebuilt archives (OpenSSL keeps its 39 hand-written assembly files: AES-NI, SHA). The notices name those sources. zlib: from RADV's archive (bitcode). The DSP JIT (Rust): Cargo fat LTO in one code unit; it cannot join the title's link (Rust's LLVM 22 bitcode, the SDK's lld is LLVM 20). Left as machine code: the SDK's platform layer and stubs, `cpu_native_asm.S`. Link: no TLS segment, `.init_array` 200 bytes as HH, 37 emulated thread-locals, no libc name the old libraries did not use (36 bound by the title, 39 in HL: the dropped references are code LTO removed). eboot.bin 44,638,608 bytes (HL 46,004,624: -3 %). Release check passes on the ZIP. **Not run on the console**: any crash, hang or difference from HL is this build's | 1. Starts and runs as HL did: menus, a few games, the updater's check (curl/OpenSSL), an SMB share if you use one, the startup video (libvpx), a state save and load. 2. Frame rate in a CPU-heavy and a GPU-heavy scene against HL, same settings. If it shows no benefit it comes out again |
| HL (ZIP sha256 starts `7c6fa3fe957426e6`, identity `b111f4e044472913`) | HK + OGBox `eacd862` (`ps5.patch` from core `wg-xba` `fffb758d64`). HK's log (`9d140a7e`, scratchpad `hk-log/`): the sharp picture mod works (the owner). The owner sees lighting/shadow flicker in places, without mods too; not found in the log (no Vulkan errors, visibility tests as HJ, 38 draws skipped by asynchronous pipelines in the whole run). The owner asked for xbased's mentions of `4D53004B` (`crazyriddler/xbased` 1.3.1, `726d76e`, cloned in the scratchpad): every graphics note there is already in the core, including the three flicker fixes (#483 the depth-equal pass steps, #596 the fixed function's composite rounded as programs, #597 a constant depth as the draw's range). Of its file/loading notes, the asynchronous writes (OGBox 0.0.9) and the format moved aside were in; the one missing, ported now: a cache drive's file (partitions 3 to 5) closed without the sync (`close_later`; `NtFlushBuffersFile` still syncs). Not ported: xbased's last-resort contiguous allocation with known pages moved (#239: 4D530003's New York race, not this title). Host tests: `run-wback.sh` all pass, `hostfd` passes | 1. `4D53004B`: the start (its cars copied to the cache drive) as quick as HK or quicker; the game's settings and saves still kept. 2. HK's questions (pacing, the counter) and the flicker: which setting off stops it (MSAA, Shadow softness, Per-pixel lighting, Foliage coverage), where, what |
| HK (ZIP sha256 starts `04f5e4b31efdc1b7`, identity `97de00586ae09803`) | HJ + OGBox `072e765` (frame pacing; `ps5.patch` from core `wg-xba` `06ea993574`) and `9c87aea` (the sharp picture mod again). HJ's log (`e0ea7b5c`, scratchpad `hj-log/`). **Sharp picture**: HJ's mod (no Reset at all) ran at 60 fps with sound but a white screen; the device stayed single-sample and flipping. An agent from the XBE: CreateDevice and Reset build the same buffers (0x1c9480, 0x1ca174, SetRenderTarget, Clear); the game assumes the 1280 x 480 two-sample buffer (0x138780 writes two dwords a pixel through LockRect; the AA Present 0x1c55d0 -> 0x1c5290 keeps the game's target and states, the flip path 0x1c5480 reprograms the colour target). The mod is now one byte: 0x177BFC `11 -> 10`, mode 2's MultiSampleType 0x1121 (quincunx) -> 0x1021 (linear two-sample); 0x178613 and AAMode back as shipped: the one Reset at start-up, before the loading thread, the same buffer, Present and mode byte, only the down-filter differs. **Frame pacing**: the 5 s averages were 59.9-60.0; the half-second counter counted whole frames over the half second (29 or 31 read 58 or 62); it now times from frame to frame. A real hitch about once a second (122 `stutter` lines in ~112 s of `4D53004B`): on the 119.88 Hz screen the guest's vblank sits 4.2 ms before a pickup; `guest flipped 8-16 ms after its vblank` (the vblank interrupt, line 3, delivered 8-10 ms late, refused while the USB ISR, line 1, ran) and the frame waited a refresh: 25 ms, then 8. Now, while the vblank is locked to every k-th vsync (k >= 2), a pickup less than k - 1 periods after it takes no new frame (`nc_dev_nv2a_display_hold`; the presenter holds the take, a copy in flight still picked up; not with frame generation, free running or uncapped vblanks; logged once as `presenter: the game's vblank spans refreshes`). Flips up to ~12.5 ms late now keep their place (96 of the 122), at 8.3 ms more latency. Not run here (no console) | 1. `4D53004B` with both mods: menus and a race, picture sharper than stock, no white screen? 2. Any 60 fps game on the 120 Hz output: does the counter read a steady 60, and is the motion smoother than HJ (fewer `hitch: stutter` lines in the log)? Input lag noticeable? 3. Then HI's questions (frame rate against HG, RTE filters, MSAA) |
| HJ (ZIP sha256 starts `b2343cb6f22926eb`, identity `0cde7e7767e3a2f0`) | HI + OGBox `041602d`: the `4D53004B.5` sharp picture mod fixed. HI's log (`9fdb5bd1`, scratchpad `hi-log/`): the game stopped 19.1 s in, `seh: t28 access violation at 001c2c69, reading 0000000d` as the cars loaded. Two agents, from the log and the XBE: 0x1c2c50 is D3D Clear, called by the loading-screen thread (t28, 0x1588c0 -> 0x157770 -> 0x157840) with the device's render target and depth buffer null. The game makes the device with no multisampling (mode 1, 0x1783A0), switches it to mode 2 at once (0x178613 `push ecx`=2, setter 0x177BB0 at 0x178652), and after loading calls the setter with AAMode (0x1797F5). With the mod's AAMode=1 that second call reset the device (0x1C38D0: frees target and depth, null, then rebuilds; no lock) while t28 drew. HE's run (no mods) never made that call's Reset (3 AvGetSavedDataAddress calls in 98 s; HI's 4th came from the Reset). The mod now also patches 0x178613 `51 -> 53` (`push ebx`, 0 on that path): the setter ignores mode 0, the device stays as made, AAMode 1 matches it, no Reset ever. The visibility-count divisor (0x115335) and the AA render states (0x189a55) read mode 1, which matches the single-sample buffer. Not MSAA, LTO or RTE (no host error; the guest surfaces as HE's). 60 fps mod not involved | 1. `4D53004B` with both mods on, as in HI: past the car loading into the menus and a race? Picture sharp? 2. Then the rest of HI's questions (frame rate against HG, RTE filters) |
| HI (ZIP sha256 starts `1aa25cee53697976`, identity `c12376d569e50e01`) | HH with RTE back in: the owner added `Press5elect/RTE` to the session, `fetch-rte.sh` now clones it at its pin `13fefc06f3` (`vendor/rte`, not committed); the configure log says `OGBox: RTE (...vendor/rte)`, `rte_vk_create`/`rte_vk_entry` are linked, no imports beyond HH's, no TLS segment. Full LTO at -O3 as HH, RTE's objects included; the tree clean (identity not dirty). Test builds GQ to HH had no RTE: Texture upscaling's RTE filters (Lanczos-3, FSR 1, FSR 1 + sharpening) fell back to the built-in pass there. Use HI instead of HH | As HH (it runs as HG; frame rate against HG), and Texture upscaling with an RTE filter (2x or 4x, FSR 1 + sharpening): textures sharper than with Built-in, as in 1.0.9 |
| HH (ZIP sha256 starts `962000a2cee00189`, identity `7ea637c47b3894a0`) | HG + OGBox `457b9b4`, the owner asked for full LTO: the title's own code (OGBox, hakuX core and HLE, RTE when present) at -O3 as LLVM bitcode, optimised as one program at the link (`--lto-O3`, full LTO, not thin). The prebuilt archives (RADV, curl, OpenSSL, libvpx, glslang, the DSP JIT) are linked as before. `PSHAKUX_LTO=0 ps5/tools/build.sh` builds -O2 objects as before. Code generation settings the bitcode lacks are passed to the link (`-mllvm -emulated-tls -use-ctors -emit-jump-table-sizes-section`): tried on a test file first, without them the LTO link made native TLS (a `TLS` segment) and `.init_array`; `link-title.sh` now refuses a TLS segment. Compared with the same tree linked without LTO: no new imports (4 fewer: `acosf`, `atan2f`, `isprint` folded away, `sigprocmask` only in libslirp's dead `fork_exec`), the same names bound to the platform layer, 46 emulated thread-locals both, `.init_array` 200 bytes both, `.text` +0.2 %, `.rodata` -3 %. **Also: HG was compiled with clang 18** (this host's `clang` changed when the container was replaced; every earlier build used 20, build.sh warned): build.sh now takes LLVM 20's clang when installed, HH used it. **Not measured on the console**: no speed number yet; the rule stands (no benefit shown: it comes out again, `PSHAKUX_LTO` defaults to 0). **Every test build since GQ is without RTE** (`fetch-rte.sh`: this session's GitHub access cannot clone `Press5elect/RTE`); HH too | 1. Does it start and run as HG did (menus, a few games, a state save and load, a game switch)? Any crash or difference is LTO's (or -O3's). 2. Frame rate in a CPU-heavy scene (the fps overlay) against HG, same settings |
| HG (ZIP sha256 starts `f5ba0d689e80ac58`, identity `34b24541789cb9db`) | HF + MSAA, the owner asked for MSAA as a setting for every game. OGBox `dcd2969`: Settings > Picture, "MSAA" Off/2x/4x after Anti-aliasing (per game too), passes `NC_HLE_MSAA`. Core `wg-xba` `52f72ad12f` (`vk/back.c`, `surf.c`, `draw.c`, `back_int.h`): a pass with a colour target renders to multisampled images of its target and depth buffer (`hle_surf_ms_ensure`, made on first use) and resolves into the surfaces at its end (colour averaged, depth and stencil sample 0); everything else reads the surfaces as before. The multisampled images carry over only while nothing else wrote the surfaces (`hle_surf_transition` clears `ms_ok` on any writable layout); a pass on surfaces written another way and not cleared renders single-sampled, as do depth-only passes, target/depth size mismatches, GENERAL (mip/cube) and input-attachment (fbfetch, EQUAL depth reads) surfaces. Draw and masked-clear pipelines carry the pass's sample count (`PipeKey.blend_en` bits 20-22); visibility counts are shifted back to pixels. Off: no path changes (sample count 1, `ms_ok` unused). Needs dynamic rendering (the PS5 has it). Log: `msaa: 4x` once, then at swaps 120, 1200 and every 3600 `msaa 4x: N passes multisampled, M not (... written another way and not cleared, ... sizes differ, ... surfaces without one)`. **Untested on a GPU**: compiled for the PS5 only; no Vulkan validation here. Expected cost: memory (4x at 6x internal resolution: a few hundred MiB per target and depth pair) and fill rate; pipelines compile again for multisampled passes (stutter at first). The build container needed `libclang-rt-18-dev` again (the link's builtins) | 1. MSAA 4x in two or three games at 1x and at your usual internal resolution: are 3D edges smoother? Anything broken (black or garbled picture, missing effects, flicker, a crash)? 2. Frame rate with it against Off. 3. The log's `msaa` lines: how many passes were multisampled and why the rest were not (it decides whether games that do not clear their target each frame need more work) |
| HF (ZIP sha256 starts `9f34d498d5c25eeb`, identity `46190f0d506a05a0`) | HE + OGBox `43033ca`: two mods for `4D53004B` version 5 (`ps5/mods/4D53004B.5`). `60fps`: hakuX's mod for version 2 (`PresentInterval` 0x291A04 2 -> 1), the same code at every address it names in v5. `no-aa-blur`: `AAMode` (0x291A00) 2 -> 1, D3DMULTISAMPLE_NONE instead of 2-sample quincunx (0x1121): the owner found it very blurry even at 6x (HE's log `c7e5d7b7`: frames 1280x480@6 filtered to 640x480@6). Found from the XBE (scratchpad `pgr/`, scripts `pgrre/`): D3D's present interval global 0x1D093C, its setter 0x177C70, the game's settings table 0x14B060 (UTF-16 names: `PresentInterval`, `AAMode`, `DemoVersion` 0x291969...), the multisample setter 0x177BB0. HE's log otherwise: `4D53004B` ran 98 s, no file errors, menus 60 fps, races 30 (its cache already copied by HD: HE's no-wait path not exercised). `game-fixes.txt` made again; fixes tests pass (`update` fails without this change too) | 1. `4D53004B`: turn on `Sharp picture`, then `60 fps`; a race at the usual scale (holds 60? speed normal?). 2. Delete its cache drive data to see HE's copy again (intro plays). 3. Send the log |
| HE (ZIP sha256 starts `0249c9003eb776a9`, identity `96dc109ec1978711`) | HD + core `wg-xba` `e10d638af7`: the write-back never waits. HD's log (`8927da87`): `4D53004B` no longer ran out of files (390 copied, no `Too many open files`), but HD's wait for a held file (`31418f022e`) stopped the whole guest while it copied during its intro movie: 132 frames in 75 s (HC: 585 by 19 s), the movie never went on (guest 73% halted at 00211750, XMV, voice 44 paused). Now past 64 a held file keeps no descriptor; the helper opens it by path as before, OGBox's own writes and time sets open the path, inode checked. Test `t_many_files`: 64 open at most, 256 still held when the copy is done, a file renamed while held written at its new path, all whole; the helper's tests pass. HD's log otherwise: the glow change ran in `4541007B` and `4D530051` at 6x (the owner: better, some glow left; `4541007B`'s chain 640x480@6 into 320x240@1 and 80x60@1 and back; the 1280x480@6 into 640x480@6 read is at one scale). `4D530051` starts choppy (12.9 fps the first 5 s, two GPU-bound windows later; HC's run: 24.5 fps the first 5 s); HD built 12 pipelines, HC 234: not shaders | 1. `4D53004B` from a fresh start: intro movie plays, no dirty-disc screen, reaches the menu. 2. `4541007B` at 1x and above, the same spot: what glow is left. 3. `4D530051`'s start. 4. Send the log |
| HD (ZIP sha256 starts `6ecc7b36b021e60b`, identity `e84080c0c6ae3fb9`) | HC + core `wg-xba` `31418f022e` and `23dbbca670`. `31418f022e`: the cache drives' write-back holds at most 64 files at once (`NC_WB_FILES`). HC's log (`6798eaf2`): `4D53004B`'s first start copies some 330 sound files to its cache drive faster than the console writes them; about 250 were held (38.9 MiB), each a duplicate descriptor, then `Too many open files` (a title holds about 249) at its next opens, and the dirty-disc screen, both runs at the same point. The disc's security sector verified. New write-back test `t_many_files`: 248 open before, 64 now, every file whole. `23dbbca670`: a draw into a 1x target reading a scaled surface (a glow's shrink pass) reads it as at 1x (`sampd`: the guest's texel grid, each tap a guest pixel's first image pixel, mixed bilinearly), marked by `HLE_PSH_DOWN` (dot_map bits 20-23) and `HLE_FF_DOWN` (tex_dim bit 6), under the B-spline's conditions; `NC_HLE_DOWNREAD=0` turns it off. For the halos around lights above 1x only (`4D530051`, `4541007B`, the owner: many titles, never at 1x). Here: write-back tests and all HLE host tests pass (bar `test_vkcompat`, no Vulkan headers), the new shaders compile (glslang), xboxrun links. HC's log otherwise: all 18 sessions ended normally, no crashes, Vulkan errors or audio-out failures | 1. `4D53004B` from a fresh start (it formats and copies its cache again): no dirty-disc screen. 2. `4D530051` and `4541007B` above 1x: the halos around lights, against HC. 3. Regression of a few titles, as HC. 4. Send the log |
| HC (ZIP sha256 starts `60929ea5a8793024`, identity `25bfcb73973d3ff7`) | HB + core `wg-xba` `aab4971355` (branch `wg-hkpr`, fast-forwarded into `wg-xba`): two open hakuX PRs. `280b855fe4` (PR #50): a page about to be pinned for good (MmGetPhysicalAddress, the first lock of MmLockUnlockBufferPages) moves up first (`nc_vm_settle`), so `53450030`'s boot-time heap gets all free memory. `aab4971355` (PR #51's core part, ported by hand onto our `nc_xdvdfs_walk`): a pass over a folder table as laid out finds entries the links miss (images that showed the disc error), listings grow past 2048 and hold only what the mask matches (`4C41000D`'s level loads), EINTR retried; test `test_unlinked_entries` (fails without, passes with). Not taken: PR #24 (FEX's REP progress: the PS5 runs the guest natively), PR #53 (would drop the small-target writeback `4D53006E` needs). Here: 35 HLE host tests pass, xboxrun links | 1. Regression first, as HB. 2. `53450030` (a match loads), an ISO that showed the disc error, `4C41000D` (level loads), any game with a folder of thousands of files. 3. Send the log |
| HB (ZIP sha256 starts `1cbe3f39d3292aec`, identity `613d1e4e6c984510`) | HA + core `wg-xba` `898d99fb31`: 23 graphics fixes after xbased 1.2.25-1.3.0 (branch `wg-xbg2`, worktree scratchpad `wt-xbg2`, fast-forwarded into `wg-xba`). Left out with reasons: debug-only and presentation changes, hybrid/ubershader and Series/Dozen work, fixes needing flat2d/snap2d/taps machinery we lack, the 2D seams and the menu text fixes (fight GW's `c68e2fc386`), `tex_zcol` (pipeline key has no spare bits). Medium risk: the coherence changes (`c3cc65ada8`, `28e455a82c`, `e51007a70f`, `20160b932b`, `1a81d0b3c7`, `5262c05b71`, `75f29801cb`), zconst (`e1c1748333`, `8a972ff7e2`), nvdot rounding in every vertex program (`9138c0ce93`), the 1/256 texel nudge for point sampling in every title (`1f7ff1800b`). Here: 35 HLE host tests pass, 76 dumped shaders validate, cohalias passes (one regression found in `6be4f8f065`, fixed by `898d99fb31`) | 1. Regression first, as HA (frame time, z-fighting, 1-texel UI art, freezes). 2. `4D53006E`/`584C0014` (water, depth effects, no hitches when textures retire), `4D530032`/`56550036` (scenes at one depth sort right), `5553001D` (shadows), `545100EF` (point sprites with antialiasing), `5345002B` (fonts), `4D53002A`, `53450087` (stencil shadows), `45530011` (fog), `5451000B`, `43430005`, `4E4C0002`. 3. Send the log |
| HA (ZIP sha256 starts `256a00cf3373c968`, identity `190dc47218563b81`) | GZ + core `wg-xba`: fixes after xbased 1.2.15-1.3.0 (Trees, `wg-xba`). Still to come: xbased 1.2.25-1.3.0's graphics fixes; left out with reasons: the 2D text change above 1x and the feedback-loop speed-up (broad, untestable here), `4D5300D1`'s line (fights GW's offset), memory give-backs for `45410082` and `4D530021` (need a design for our allocator), memory past 64 MiB | 1. Regression first: games you play often, at 1x and at 2x or more: anything worse (frame time, a freeze, a crash; closed objects now freed affect every game)? 2. Where you have them: `4D530039` (back to the menu after races: no dirty disc screen), `5454009C` (race loading), `4D57002D` (from the disc: past Loading), `4D4A000C` (Now loading), `4D53005A` (tracks play), `54540079`; graphics: `5451000F` (start movie), `4D53005F`/`545100EF` (glass and reflections), `4947001B` (water), `4D570005` (HUD), `45410047`/`4D530003`/`45410076` (car reflections, at 2x+), `5553001D` (distant shadows; decals not showing through), `5454000C` (480p widescreen intro). 3. Send the log |
|  | **Log read** (`d4044c6e`, scratchpad `ha1/`): `5553001D` faulted at its first start (`003335e7`, its heap's free during sound set-up: a free block's neighbour with zero links), then started and played with no change. Only the failing start formatted its cache drive (Partition4, last used by `55530041`); the format made the game create its 2 MiB XMem heap early (`00890000`), so everything after moved (sound buffers `00a90000`, not `00890000`). No cache-drive access between the format and the fault, so `f54e89958c`'s free-space change wasn't used. Cause not found; earlier builds' logs of this title aren't here. To tell whether HA's `4dba9f10ab` (pool's large blocks) is involved: three other cache-using titles, then `5553001D`, on HA and on GZ |
| GZ (ZIP sha256 starts `995c3c47057b394d`, identity `71915ae559f8f172`): **to main** (the owner chose GZ for main; HA and HB stay off main, too many core changes for now), PR #46 (CI green, waiting to be merged), branch `claude/gz-main-1796768763`: main + GZ's `ps5.patch` (core `wg-lrimg` `89950c0abc`), the same tree as GZ outside docs. **Partly answered** (log `c58ef8bb`): `584C0001` runs, Online mode through Insignia too (about 2.5 minutes, the launcher's switch in 144-151 ms); it didn't jump to the hard disk's online dashboard, so the 3 s limit is untested; it runs uncapped (843-1,120 frames a second) | GY + core `89950c0abc`: an XBE switch in process gives up after 3 s of waiting for the GPU and relaunches the process instead (GY's log: `584C0001`'s jump to the online dashboard hung there for good) | 1. `584C0001`: choose its Xbox Live option. Expected: within about 3 s the log's `XBE switch in process: the GPU didn't finish the last XBE's work; relaunching` and the online dashboard starts after a relaunch (or the switch completes in process). 2. Any game with XBE switches (`55530041`): as before, `XBE switch in process: ... in N ms` |
| GY (ZIP sha256 starts `4f0eee35e9a724b5`, identity `3f82ceb80c817861`): **answered** (log `b1add5f1`): the key pair works: `584C0008` runs (its videos, sounds), launches the game's XBE (`584C0001`), which switches in process and runs about 38 s (menus, cars and levels read from the disc; uncapped, about 1,120 frames a second). Then it asked for `Y:\XODash\xonlinedash.xbe` (launch type 1); the switch hung in `hle_tl_wait` (symbolized: `nc_core_reboot` -> `nc_hle_title_end` -> `hle_pbd_title_reset`) until the player quit; GZ | GW (confirmed) without GX's dashboard (`4a329b8` reverts `ea49428`; the ZIP has no `dashboard/`: 300 entries, the startup video in) + core `90e967d864`: XBEs encoded with a third entry/thunk key pair load (section "584C0001 doesn't start") | 1. `584C0001` from its disc (or `584C0008`, the disc's `default.xbe`): does it reach its menus and a race? Send the log if not: the lines after `xbe:` and any `stop:`. 2. Any other game: as GW (the pair is tried only after retail, debug and plain) |
| GX (ZIP sha256 starts `1fe3289949acccc1`, identity `aa7bc401efe5e691`): **withdrawn** (the owner decided against bundling it; reverted in GY) | GW + the open Xbox dashboard (`ea49428`, the owner asked for it): Ryzee119's xemu-dashboard (MIT) built from source with nxdk by `ps5/tools/build-dashboard.sh`, in the title folder as `dashboard/xboxdash.xbe`; the front end copies it to C: (`hdd/Partition2/xboxdash.xbe`) when C: has none, never over one. Its notices: four parts (xemu-dashboard with its libraries and fonts, nxdk, Mbed TLS, llhttp); the release check allows this one XBE by its sha256 | 1. On a hard disk with no dashboard: open the game list; the log's `dashboard: the open dashboard put on C: (... 2416640 bytes)`, and the "Xbox dashboard" card shows. Start it: does it run (its menu, system information, EEPROM settings: change the language there and start a game)? 2. On a hard disk with your own dashboard: nothing changes (no `dashboard:` line; your dashboard starts). 3. A game that quits to the dashboard: anything different from GW? Settings > Network's Insignia steps name the open dashboard's lack of Xbox Live pages |
| GW (ZIP sha256 starts `463cd0467c02f0a5`, identity `9c904ce4f14283de`): **works** (the owner: textures aligned correctly at higher resolutions) | GV + the game page's **Language** row (`45c10b1`, the owner's idea: X steps through Auto and the languages the disc lists in the Redump database, kept as the game's own setting; Auto shows the PS5 language it stands for) + core `c68e2fc386`: at 2x and up, a guest pixel's own sample is its block's first image pixel (positions, scaled-surface lookups, readbacks) | 1. Language: a multi-language game's page, step to a language, start: the game in it? The log's `library: ...: language xx from its page`. 2. At 2x or more (3x, 4x too), games with post effects (glow, blur, water, shadows: `4D5300D1`, `55530038`, `5443000D`, `4D530051`): anything shifted, seams, edges, a line along the frame's top or left, or ghosting different from GV at the same scale? At 1x nothing changes (the moves are 0) |
| GV (ZIP sha256 starts `71a5ff0bb0618df4`, identity `a47521d4584a02dc`) | 1.0.9 + `bbe911a`: Settings > Console > Language **Auto (PS5 language)** asks libSceSystemService for the PS5's system language (`sceSystemServiceParamGetInt(1, ...)`, a stub import never run on the console before) and maps it: Japanese, German, French (+Canada), Spanish (+Latin America), Italian, Korean, Chinese (both), Portuguese (+Brazil); anything else, or no answer, English. Was always English. Issue #44's first cause (do not comment on #44). The owner: PSFlycast follows the PS5's language the same way | Language on Auto, the PS5 set to a language other than English (German, say): does a multi-language game come up in it (the dashboard's or a game's settings)? With an explicit language chosen: as before. Send the log: `language: Auto, the PS5's system language N (answer 0x...)` (expected answer 0; N is the PS5's number, e.g. 4 German). #44's second cause stays open: a multi-region XBE always runs as NA; proposed (not built) to take the region from the language |
| GU (ZIP sha256 starts `90f49cb3326d4006`, identity `9d86fa630db6bebe`) | GT's front end + core `wg-inplace` `5067261a20`: the guest's XBE switch in process, behind Settings > Advanced > **Switch programs without restarting** (off by default; OGBox `b428a57`; section "Build GU") | With the setting on, at 120 Hz: `55530041` past its XBE switches (start a level, back to its menu). Does the picture hold (no black, no 120 Hz request) and the next XBE run normally: sound, controller, saves? Then a game from the list and back to the list. Send the log: `XBE switch in process: ... in N ms` per switch, or why it relaunched |
|  | **Log read** (`213b3da4`, identity `9d86fa630db6bebe`, scratchpad `gu1/`; the owner sent it without a word yet): setting on in every run; **6 switches in process, none fell back or failed**: `55530041` twice (383, 432 ms), `584C8014` (593 ms, `forza.xbe`), `5553000C` (184 ms), `5553005E` (645 ms). 120 Hz configured once per OGBox start only (`119.88 Hz configured in` 1922 / 2317 ms at the starts, never at a switch); the next XBE's first new frame 0.5-0.9 s after the switch began (GS: 5.1 s with the relaunch). `55530041`'s 120 fps mod held: 119.9 fps in `sc3.xbe` after the switch. No crash, fatal or Vulkan error; every run ended by the list or a quick-menu state load; states saved after a switch (`584C8014`, `5553005E`) loaded and ran. After `584C8014`'s switch its second XBE (title `4D53006E`) took Partitions 3 and 5 as cache drives and formatted them: the game's own doing (no cache drive of its own; the records read and written are logged), as on an Xbox. Cosmetic: the first push-buffer line after a switch showed wrapped counts (`kicks 4294958842`): fixed in core `d2dcec7e18` (in the work branch's `ps5.patch`; not in a build yet). Waiting on the owner's word on what they saw (picture held, sound, controller) before main |
| GT (ZIP sha256 starts `bfb1bb3705eab68b`, identity `b8ad63dcfa5100c3`) | GS + Mesa patch `0026`: when OGBox starts itself again at 120 Hz the output's rate is measured first and 119.88 Hz kept, not configured again; the video-out open timed (OGBox `8bd28cd`; section "Build GT") | The owner's idea. At 120 Hz: `55530041` past an XBE switch, a game from the list, back to the list. Shorter black than GS? Send the log: `wsi/videoout: a start again: ... 119.88 Hz kept` (or `configured as at a first start`: the console dropped 120 Hz between runs, and the idea saves nothing) and the `... ms` lines |
|  | **Answered: no benefit, taken out** (log `9927351c`, identity `b8ad63dcfa5100c3`, `55530041`: first start, its XBE switches, back to the list): at every start again the output was found at 59.94 Hz (16.66-16.68 ms; the console drops 120 Hz when the process ends), so the keep path never acted; it cost 114 ms. `wsi/videoout: 119.88 Hz configured in` 1931 ms (first start), 2164-2242 ms (XBE switches), 2914 ms (back to the list); `opened in` 3-18 ms; settle one round, ~55 ms. So at 120 Hz each start pays ~2.2-2.9 s of mode change. Taken out (`aa51b63`); `0026` is now `0026-wsi-videoout-open-timed` (timing lines only, Mesa `5eb0ec85cbb`). Not a way out: 60 Hz output also limits frame generation (up to 120 fps at 120 Hz; the owner plays `55530041` at 120 fps), so 120 Hz stays; the ~2.2 s is the console's mode change at each process start |
| GS (ZIP sha256 starts `7d7e4a2f6b04e134`, identity `e83e58a7b2fa40f6`) | Main (GR merged) + GP + start-up step lines and no takeover listing on a relaunch (OGBox `1b7d2f5`; section "Build GS") | `55530041` past its first XBE switch (and any game that starts another XBE): is the black between XBEs shorter than in GR? Send the log: its `start-up:` lines time each step to the frozen frame |
| GR (ZIP sha256 starts `f2bf882092f6a2da`, identity `9a4d5992e2325822`) | GQ's rule on by default (the setting stays, on) + a target's signed channels filtered in signed space (core `wg-glow` `734d3bbf47`, OGBox `044efb4`; section "Build GR") | 1. `4D5300D1` at 1x and at 6x: is the glow right now (no blotches)? The log's `signed targets filtered in signed space: on`. 2. `55530038`, `5443000D`, `4D530051` at 2x and up with no setting touched: the ghosting as small as GQ's with the setting on, nothing worse. 3. Any game with water or lighting effects: anything different from GQ |
|  | **Answered: works** (log `0a0774a3`, identity `9a4d5992e2325822`, 17 runs: `4D5300D1` at 4x and 6x, `4B4E0004`, `55530041`; no crash, Vulkan error or failed pipeline): **the owner: `4D5300D1` looks right now, ghosting reduced**. **Merged to main** (the owner's word): PR #41, `ce7d1df` (branch `claude/quirky-clarke-cb739s-gr` from main: the two settings commits and `ps5.patch` from `wg-glow` `734d3bbf47`; GP left out, unconfirmed). Pushing `wg-glow` to hakux-native was refused by this session (its GitHub access is OGBox's): the core changes are in main's `ps5.patch` |
| GQ (ZIP sha256 starts `9a82d5898114aed9`, identity `ab318f8b63af91b0`) | GP + core `wg-glow` `b1d79a904c` (on `0da5553`, local) + Settings > Graphics > Lighting and Effects > **Glow at Xbox resolution** (`586e778`, off by default): ghosting round lights above 1x (section "Build GQ") | `55530038`, `5443000D` (or `54430003`) and `4D530051` at 2x, in a spot with a bright light: once with the setting off, once on (per game; restart the game after changing it). Does the ghosting go with it on, and does anything else look worse (reflections, shadows)? Send the boot log: its `target made:` and `target read:` lines name each glow pass's targets and scales |
|  | **Answered** (log `0bc5e7b4`, identity `ab318f8b63af91b0`, 16 runs, no crash or Vulkan error): **the owner: ghosting less noticeable with it on**. The rule acted in every game: the glow chains' first step is a 256 x 256 swizzled target, scaled before, at 1x with it on. `55530038` in play: the frame -> 256 -> 128 -> 64 -> 32 -> 16 (swizzled) and back (all its runs had it on; its menu draws in 640 x 480 linear targets, untouched); `5443000D` (720 x 480 at 5x when 6x is asked): 720 x 480 -> 256 x 256 -> 256 x 128 -> 128 x 128 (off: the 256 x 256 at 5x); `4D530051`: 640 x 480 -> 256 x 256 -> 128 -> 64 -> 32 (off: 256 scaled); its `colour sign:` lines are a texture, not the chain. **`4D5300D1` glows wrongly, at 1x too (the owner)**: its glow reads 128 x 128 swizzled targets with 3 levels (surfaces 303/304, 94, 170) as signed, as stored (`colour sign: ... surf ... as stored f`), magnified over the 640 x 480 frame: filtered as stored, decoded after (`psh.c` `sgnraw`), texels of each sign blend to about 0x80, -1. Fixed in GR |
| GP (ZIP sha256 starts `478c050d19b34bfb`, identity `64e4354ad13aed4d`) | Main (1.0.8) + `0c98885`: the press that closes the quick menu no longer reaches the game (#40; section "Build GP") | `4D530064` and `4D530004`: open the quick menu, Resume with X in a cut scene (not skipped) and in play (no jump); close with CIRCLE in play (no melee); hold X through the close, let go, press again: a jump |
|  | **Answered: works** (the owner, 2026-12-08; tested in GR and GS, which carry it). **Merged to main** (the owner's word): PR #42, main `10c30b3` (branch `claude/quirky-clarke-cb739s-gp` from main: `0c98885` picked as `6a53a30`; pad tests pass) |
| GO (ZIP sha256 starts `8439e8ff0f8a8552`, identity `793268b2b04f1b08`) | GN + core `0da5553`: the Xbox Live Communicator in each controller's slot A, hearing that player's DualSense microphone; its speaker mixed into the game's sound; Settings > Controller > Voice: **Xbox Communicator** (off by default) and **Microphone volume** (section "Build GO") | Settings > Controller > Xbox Communicator on, then a game with voice chat (a game's own voice options, or Xbox Live through Insignia with another player): does the game see a headset (a voice or Communicator option that was greyed out comes alive), does it hear you (a voice test, a meter, the other player), and do you hear voices through the TV? The log's `microphone: player 1 ... open` line (or `refused` and the code), the `ohci: a Communicator in slot A` line, `communicator 1: N Hz` (the rate the game set) and every 10 s `communicator 1 in 10 s: ... heard, ... given ..., ... from it`. With it off: everything as GN |
| GN (ZIP sha256 starts `9b4cf21e05c51755`, identity `efabfcac68da3dd6`) | GM (`ps5.patch` from core `f6aba00`) + five libraries moved to their newest master (the owner's word: nightly sources, a test build before 1.0.8): libslirp `8fd8cf0` (was `26be815`, 176 commits: Insignia's NAT), libnfs `03882db` (was `7613236`, 85: NFS shares), dsp56300 `425e1cd` (was `b36db2c`, 14: mostly Rust and CI bumps; OGBox's two patches apply), libchdr `72db197` (was `47d7941`, 7: CHD discs), rapidjson `297637b` (was `24b5e7a`, 1: a write overflow fix) | Before 1.0.8: a game from a CHD; a game with sound (the DSP, e.g. menu music); Insignia (the dashboard signs in, a game online); a game from an NFS share if one is set up; the updater's check (RapidJSON). Anything different from GM |
| GM (ZIP sha256 starts `16c44c371f17b886`, identity `adc6d25231d4b018`) | GL + core `f6aba00`: a state's load keeps the console's accounts (section "Build GM") | GL's three questions, and: with a gamertag on the console, load a state saved before it was made (a slot, or Continue): the gamertag is still there afterwards. The owner lost a gamertag: the log of that session would show which load took it |
|  | **Answered: works** (the owner: GM works and the gamertag stays). Log `8e02f411` (identity `adc6d25231d4b018`): `55530041 v2`'s page `saves under UDATA\55530038 (looked under 55530041, 55530038)` (the Import Saves fix works); Online mode on, the dashboard ran; one state load, `apply.state` saved 2 s before (a setting changed), and a `slot1.state` saved: no load of a state older than the gamertag in this log, so the fix's case itself was not exercised; no `Too many open files`, no `host files:` line (fewer than 128 hard disk files open, nothing parked). Folded into ps5.patch |
|  | **GL's log** (`8e5b4b0a`, `ogbox-boot.previous.log`, identity `ff7aa6c5a0f59694`): `4D53004A` in Online mode, its cache drive now Partition4: three runs each logged `host files: handles on files by partition: ... 4:127` and `the first parked: 127 open, 1 parked`: **the parking acted where 1.0.7 ran out**. In the whole log: 0 `Too many open files`, 0 failed reopens, 0 "out of files"; the save's files read (`PSO_SYSTEM`, `PSO_CHARACTER_00`-`03`, `PSO_GUILDCARD_00`-`03`); the game page `saves under UDATA\4D53004A`. The 529 `c000003a` are the game looking for its update's files under `T:\$u\dvd\...` (absent), not the save drive. Whether a new save was made isn't in the log (writes aren't logged) |
| GL (ZIP sha256 starts `40eabf6c471a0ca7`, identity `ff7aa6c5a0f59694`) | GK + the settings renamed (Texture upscaling filter / sharpening) + the game page's saves found under the disc root's other XBEs (`fda55a3`) + core `ee445cb`: hard disk files parked past 128 open (section "Build GL") | 1. `4D53004A.4` (issue 37): play past the point where it said "not enough free blocks" (some 30 s in); create a save; the log has no `Too many open files`, and its `host files:` lines (parks, reopens, any `reopening ... failed`). 2. `55530041 v2`'s page says Saves, and the log's `game page: saves under UDATA\55530038`. 3. Any game that saves or uses a cache drive still loads and saves |
| GK (ZIP sha256 starts `a2dcf42c84bae2e1`, identity `d3c81fee4cb54e87`) | GJ's core + RTE as settings (Graphics > Textures > Texture upscaling filter, Texture upscaling sharpening; RTE's Edge-keeping the default) + the front end's name and hard disk fixes (section "Build GK") | Texture upscaling on with no boot.txt lines: the log's `RTE by Press5elect` line; each filter looks right; Built-in gives the old pass. `55530041 v2` chosen in the list keeps its name; the Xbox hard disk screen shows one entry for it, by its full name; its page says Saves, not Import Saves |
|  | **Log `d3c81fee4cb54e87`** (`55530041 v2`, 4x, no boot.txt lines): the settings reach the core (`NC_HLE_RTE=1`, `NC_HLE_RTE_ALGO=lanczos3`, then `easu-rcas` with `NC_HLE_RTE_SHARPNESS=0.5`, High); Lanczos-3 368 images, FSR 1 + sharpening 375, none by the fallback, RTE's GPU at most 1.3 ms a frame, 118.6 and 118.0 fps on average (GJ 117.6), no Vulkan error. The hard disk screen was not opened in this log (no `hard disk:` line); the name and Saves not in the log: the owner's word **The owner:** no filter clearly best (Edge-keeping stays the default); RTE the default filter, texture upscaling itself off by default (it is: `tex_upscale` "0"); "Upscaling filter" twice in the settings: now **Texture upscaling filter** and **Texture upscaling sharpening** (not built yet). **The owner: the game keeps its full name when chosen** (the name fix works); **the hard disk screen: one entry a game** (the empty-folder fix works); **the page still said Import Saves** (log `04fd9f5e`: the page, then the hard disk screen): this disc's `default.xbe` does not list `55530038` among its alternate title IDs. Fixed after GK, not built: `ogbox_game_info` adds the title IDs of the disc root's other XBEs (`\\sc3.xbe`: 55530038; the core's own walk `nc_xdvdfs_walk`, the root's table 240 bytes here), checked in a harness with ASan and UBSan; the page logs `game page: saves under UDATA\\<id> (looked under ...)` or `game page: no saves under ...` |
| GJ (ZIP sha256 starts `39c7feaa42d25496`, identity `040ec89004f045cd`) | Texture upscaling's images made by RTE when `env NC_HLE_RTE=1` (section "Build GJ"); off: as main | With texture upscaling at 2x, then 4x, in one spot: RTE on against off, which looks better; the frame rate both ways; the log's `rte:` and `RTE:` lines |
|  | **Answered in part: RTE works** (two logs, identity `040ec89004f045cd`, `55530041 v2` at 4x): the `rte:` lines on RADV NAVI21 (Vulkan 1.4.368, BC1-BC3, push descriptors), 374 images by RTE and 0 by the fallback in 44 windows, its GPU 0.04-2.3 ms in a frame that makes images, recording 0.27 ms an image (own pass 0.155), no Vulkan error or crash. Frame rate 117.6 on average (off 117.7); two stretches at 101-113 fps with the game's own GPU work at 86-88 % (submissions to 10 ms), through windows of 0-1 RTE images: the game's load, in spots the off run never reached (its most 794 ms/s), so no A/B yet. **The owner: RTE's textures looked better.** **Without RTE, same settings and spots** (log `040ec89004f045cd`, no RTE line): the same two stretches dip as deep (103.0 fps at the least; on: 101.4) with the game's GPU work at 860-881 ms/s. Windows at 830 ms/s or more: 114.2 fps off, 113.7 on; the rest 119.5 both. **RTE costs no frame rate that can be measured and looks better: GJ answered, works.** Next: RTE's switches as front-end settings (the owner: never boot.txt lines), then the core change into ps5.patch |
| GI (ZIP sha256 starts `9a0cfcbb5126a469`, identity `bffa4c180e500d9d`) | GH + the game-fixes download keeps a test build's own files (section "Build GI") | GG's question, again: the log must have no `fixes: updated gamedata/patches.db` line, and `the title update's file: 4 records applied` |
|  | **Answered: works** (log `bffa4c180e500d9d`): `fixes: gamedata/patches.db: the build's own kept`, `the title update's file: 4 records applied` at every start; the owner: it works. Pushed and merged to main |
| GH (ZIP sha256 starts `e9a0b46e60d956a9`, identity `46829dd0bf3f0a09`) | GG with the 60 FPS patch's two sc3.xbe finds shortened so they are in the update too; replaces GG, which would leave the patch out of the update | GG's question |
|  | **Answered: the 60 FPS patch didn't work on the update** (log `46829dd0bf3f0a09`): the console's game-fixes download replaced GH's `patches.db` with main's (`fixes: updated gamedata/patches.db`), whose finds hold the moved bytes: `left out: bytes it looks for are there 0 times`. The 120fps mod worked (its file kept) |
| GG (ZIP sha256 starts `94b05ed0aff68797`, identity `c20daeaf76400641`, not to be tested) | `55530041 v2` with its title update installed: one patch for the disc and the update (section "Build GG"); core `wg-tu` `c3b1425fa1` | With the update installed, the 60 FPS patch on and **no** `60fps-update` mod (it is gone): the game at 60 and the cave's water light at the no-patch pace; the log's `patch …: [$u\sc3.xbe] the title update's file: N records applied` line. Then the 120fps mod: the same at 120 |
| GF (ZIP sha256 starts `6e7915e0e75495a1`, identity `2f3b69ee4d611875`) | Animated textures with no frame rate of their own at 30 frames a second (section "Build GG") | **Answered: works** ("everything is working correctly"), with the 120fps mod and `60fps-update` |
| GE (ZIP sha256 starts `46449a947545993c`) | `55530041 v2`'s title update: mods' `[$u\<xbe>]` sections; `60fps-update` | Answered with GF: works |
| GD (ZIP sha256 starts `5017a7720d515f0e`, identity `8df47e1a03f778ff`) | GC + Frame generation rate (`7a51e79`, section "Build GD" below); core `80eabc096d` | At 120 Hz with frame generation on, a game at 30 fps: Settings > Picture > Display > Frame generation rate, Up to 60 fps against Up to 120 fps (changes at once in a game): the FPS overlay's shown rate 60 against 120, the log's `framegen: up to 60 fps` and the 10 s `framegen:` line (about 300 made in 10 s at 60, 900 at 120); which looks better while the camera moves. Plus GC's questions |
| GC (ZIP sha256 starts `e5eaa7aaa5e2295b`, identity `d0295d2694d17333`) | The audit, all of it (section "Build GC" below); core `80eabc096d`; replaces GB, which was not tested | Insignia on for a game: no quick menu, OPTIONS held 1.5 s back to the list, Play (no Continue/Load State), log's `Online mode` lines; Insignia off: everything as before. The new views (touch pad cycles them), the Settings pages (Performance and sound; Advanced only with Interface > Show advanced settings), and games as usual |
| GB (ZIP sha256 starts `4cb316aa7025f3a1`, identity `ced51ebacbd5186c`) | GA + the game page's Xbox Live button (`953bdae`); replaces GA, which was not tested | GA's questions, with Insignia turned on and off from the game page's Xbox Live: Off / On; the buttons on two rows read right |
| GA (ZIP sha256 starts `440f7fe9548fa24e`, identity `857d8782718a1fee`) | FZ's core (`wg-sharp`) + Insignia per game (`c8ea564`, section below) | A game: Settings > Network > Xbox Live: Insignia on; its Game Patches (page and quick menu) refused with the message; a game with a 60 fps patch on runs without it (log `ogbox: Xbox Live (Insignia)`, `mods: Online mode` lines); Insignia off: the patch back. A state saved without Insignia refused with it on |
| FZ (ZIP sha256 starts `04998535678da580`, identity `a8c13b0ce1e0aa6a`) | `4B4E0034`'s blur at 2x and above without `NC_HLE_HALFSCALE=0`: FY's core + `d5e4332ed1` (hakux-native `wg-sharp`, local): its small linear targets (the 320 x 240 and 160 x 120 depth-of-field chain) scaled with the frame by default for that title only, the configuration FY ran right with the switch. Other titles unchanged (`5553001D`'s glow still at 1x). PC: compiles; no PC test renders `surf_scale` | 4B4E0034 at 6x with **no** `NC_HLE_HALFSCALE` line in boot.txt: is the picture sharp, and do spikes and lawn stay right? The log should say `small linear targets scaled for title 4b4e0034` |
|  | **Answered: fine** (log `67ba908c`, identity `a8c13b0ce1e0aa6a` in all 13 runs): `small linear targets scaled for title 4b4e0034` at 6x with no switch; the owner tested 4B4E0034, 4D530039, 55530041, 5553001D, 4D530064 and 4D530004 and noticed no issue. `report gate: off for title` for both 4D530004 and 4D530064 (FT's question answered with it). `wg-sharp`'s `d5e4332ed1` is the change to keep: push it and fold it into ps5.patch when the owner says so |
| FY (ZIP sha256 starts `58b47454ee244e68`, identity `58fa1fb2a942f8e7`) | `4B4E0034`'s spikes (and maybe its white lawn): FT's core (`4dbb4dab98`) + `5307ea8374` (hakux-native `wg-defrag-ft`, local): a blit reaching past its source target's image goes through memory. The title's heap moves a 203,520-byte vertex buffer as 160 x 318 at pitch 640 from where a 160 x 120 target was; the core copied the target's 120 rows image to image and wrote no memory (open-work.md's row). Not in it: FX's hot-block change (no benefit shown). PC: `tests/cohalias defrag` fails before in every GPU timing at 16 KiB and 4 KiB pages, passes after; the whole cohalias suite on this core: 252 runs, 0 failed | 4B4E0034 at 2x, `NC_HLE_HALFSCALE=0` kept, attacking at the spots that broke for longer than it took before: do the spikes stay away, and does the lawn stay right? |
|  | **Answered: fixed** (log `d17876f2`, identity `58fa1fb2a942f8e7` confirmed, `NC_HLE_HALFSCALE=0`, 2x then 6x, ~130 s at 59.9-60 fps): the owner reports it fixed. No 160 x 318 object in the log (every broken run had one). `wg-defrag-ft`'s `5307ea8374` is the change to keep: push it to hakux-native and fold it into ps5.patch when the owner says so |
| FN | Frame generation still guard (PSGopher's) | Do still screens stop shimmering with frame generation on? |
| FO | Nexus Core theme | Does the theme look and read right on the TV? |
| FX (ZIP sha256 starts `4942c6b5886825f1`, identity `0e0a1a99fcd63d13`) | `4B4E0034`'s white lawn at 2x+: FT's core (`4dbb4dab98`) + `4b34329ba4` (hakux-native `wg-hotblock`, local): a hot 16 KiB block's guards land before the block is given back (the cause, found on the PC: open-work.md's row). FV's and FW's changes not in it. PC: cohalias 240 runs, 0 failed; chaos seed 2 and 3 (16 KiB) match memory at every texel; coh16k all pass (L1, L2, L5, L6 fail without the fix) | 4B4E0034 at 2x, `NC_HLE_HALFSCALE=0` kept, attacking at the lawn spot for longer than it took to turn white before: does the lawn stay right? The log's "accesses beside guards served N (hot pages N)" line, and the frame rate against FT's |
|  | **Answered: still broken** (log `9b8fba6d`, identity confirmed, 2x, `NC_HLE_HALFSCALE=0`): the fix ran (landings ~72 a second more, 22 hot blocks, 59.9 fps) and the lawn still turned white. So it is not the console's cause, or not the only one; out of the next builds per the rules (`wg-hotblock` kept, not merged). Still unknown: whether 1.0.2 itself stays right at 2x with the same long attacking (its good log `4613b1798cc25798` ran at 6x) |
| FV | `4B4E0034`'s white lawn and spikes at 2x+: fq-work + `8eb415d45e`, rt_cpu_upload uploads the CPU's rows alone only where they reach below the rows the GPU draws (`895f78f804`'s case, 534300FD), else the whole memory as before; cohalias 240 runs, 0 failed. Identity `779937c2f4c3eebc` | 4B4E0034 at 2x, `NC_HLE_HALFSCALE=0` kept, the lawn spot: lawn and geometry right? The log's "rt upload … the whole memory uploaded" lines. Then 534300FD in play: no flashes (the case the commit was for) **Lawn broken, spikes** (log `779937c2f4c3eebc`): none of the fix's log lines; it never acted |
| FW (diagnostic) | fq-work + `a85ef5c205`: rt_cpu_upload uploads the whole memory unless `HAKUX_HLE_PB_RTROWS=1` (`895f78f804`'s rows alone off), its first 16 cases logged ("rt upload … the CPU's rows"). Not for main: cohalias cpurows (534300FD's case) fails without the variable. Identity `d2c5906c1c45aeee` | 4B4E0034 at 2x, `NC_HLE_HALFSCALE=0`, the lawn spot: lawn right? Fine: the rows alone are the cause on this core too (the log's cases show which targets). Broken: something else on today's core breaks it as well (bisect the line after FUH). **No issues** (log `d2c5906c1c45aeee`, a longer run: rt uploads 9421 against FV's 3651), yet **no case logged**: rt_cpu_upload never found the CPU's rows alone, so this run took the same path FV would have. FV's broken run had none of its lines either: it took that path too, or the kept case (the rows reaching below the drawn ones, not logged). Not settled; next, the same build with `env HAKUX_HLE_PB_RTROWS=1` (the rows alone on, as fq-work) **With it: white lawn, spikes** (log `d2c5906c1c45aeee`, the variable read, rt uploads 5053), and again **no case logged**, no log lines dropped. The variable only acts in a case that is logged: none happened in either run, so the two runs took the same path and one was fine, one broken. The fault comes and goes between runs of one build: the bisect's fine results (FUA, FUC, FUH, FW) can be luck; its broken ones stand. Next: FW again without the variable (the run that was fine), to see whether it repeats **The owner: it turns white after a while of attacking**, as documented (1.0.2's notes; hakux-native a9ff2923ea: the heap moves the effect buffers now and then, the next frame reads the 320 x 240 picture at the new address). The bisect's runs did not all attack for long, so FUA, FUC, FUH and FW fine are not evidence; FUD, FUF, FUE, FV, FW with the variable broken stand. Known: 1.0.2 (`83fdde92af`) fine (its release test), FUE (`e6ce99399c` + `a2cc0187ac` + `895f78f804`) broken. Next: FUH again, attacking as long as a broken build takes **No more console runs (the owner); the XBE given instead** (4B4E0034 v2, XDK 5849 D3D8/D3DX8/XGRAPHC, a copy in the scratchpad's `wg-xbe/`, not in any repository). Read so far: tests/cohalias already models this title's passes and its heap moving them (`shift`, `soak`, `flash`, `lawn`, `carry`; all pass on fq-work), but its back end is a stand-in at 1x; the decoder (pbdraw.c) has no scale in its decisions, so a fault seen only at 2x+ points at the Vulkan back end (images at different scales: copies, landings `hle_surf_down`, uploads). The 1.0.2 log's "kept as the newer" fired 42 times for the 256 x 256 swizzled target over 678 seconds, about 0 per 110 s in today's runs, fine or broken. The XBE alone can't take the game to the lawn on the PC (`native/run/xboxrun` needs the disc's files, and has no pad input) |
| FUA-FUD (bisect, 1.0.3's front end) | `4B4E0034`'s white lawn and spikes, between 1.0.2 (good) and 1.0.3 (broken, the owner's photo): cores on 3ea63db762's first-parent line, FUA `eaeffd4eaf` (mainline: hot pages `c1fd0df7de`, `3fa3d6f8a5`), FUB `cf1c8fffb4` (+ kernel, io, arena merges), FUC `e6ce99399c` (+ xg2: small swizzled depth at 1x, top-left copy, texture slots), FUD `63458df474` (+ xg1: the writeback and landing changes) | At 2x, `NC_HLE_HALFSCALE=0`, the lawn spot: white lawn / spikes, yes or no, each. **FUA fine**, **FUC fine** (`1c198f8c8a2a51a4`), **FUD broken** (`3d45497dd0656507`): the cause is in xg1 (`a2cc0187ac`..`d629552df8`). Next round ready, FUC (`e6ce99399c`) merged with xg1 up to: FUE `895f78f804` (2 commits), FUF `9f633d7bf5` (5), FUG `0268c0c28e` (8); hakux-native local branches `bis-fue`..`bis-fug`. **FUF broken** (`e04684f15ef73eba`): the cause is in xg1's first five commits (`a2cc0187ac`..`9f633d7bf5`); FUE next (broken: `a2cc0187ac`/`895f78f804`; fine: `df8fad0ffc`/`1d39581132`/`9f633d7bf5`). Built for the round after: FUH `a2cc0187ac` only (`bis-fuh`, identity `759830bb9ab16839`), FUI to `df8fad0ffc` (`bis-fui`, `ac857d9303687cfa`), FUJ to `1d39581132` (`bis-fuj`, `f8b756bc21d55be9`). **FUE broken** (`1aed8f89551335b6`): the cause is `a2cc0187ac` (land_rows) or `895f78f804` (rt_cpu_upload rows); FUH decides. **FUH fine** (`759830bb9ab16839`): the cause is `895f78f804`. (FUA's log identity `21895b49e47fc186`; "kept as the newer" 0 there too, so that counter is no sign) |
| FT (ZIP sha256 starts `f0aae1bfef0a93a4`) | FS + no report gate for `4D530004` and `4D530064` (`50530dc709`); FR's frame-end re-shut taken out (`4dbb4dab98`, no benefit) | Both titles with no boot.txt lines: `4D530004` 30 fps, `4D530064` shadows and lighting right; log line `report gate: off for title` |
| FS (answered) | FR + no depth clamp for EQUAL passes that write no depth (`6d1b29a957`) | `4D530064`'s character shadows solid, no streaks or flicker; `HAKUX_HLE_EQ_CLAMP=1` is FR's behaviour |
| FR (ZIP sha256 starts `fe60d5684211b814`) | FQ + the report page shut again at a frame's end (`ed0719473f`) + FP's report submits back (`cbbc05fcf0`) | `4D530064`'s shadows at close range as on FP; `4D530004` at 30 fps in the slow scenes; no boot.txt lines |
| FQ (answered) | Report-beside fix; Insignia on; Online mode; dashboard entry; guide (ZIP sha256 starts `c5ef3aaf8f1acce3`) | Below |

FQ's questions, one per area:
1. `4D530004` and `4D530064` with **no boot.txt lines**: 30 fps in the scenes that were slow, and
   `4D530064`'s shadows at close range as solid as on FP (no flicker). The log's "report gate"
   line counts "pages given back for an access beside them"; the dirty-fault rate should be near
   FP's VISGATE=0 run (at most ~100/s). A/B: `env HAKUX_HLE_RPT_BESIDE=0` is FP's behaviour.
2. Insignia: Settings > Network and shares > Connection Insignia; the Setup Assistant disc started
   as a game; the dashboard (owner's own `xboxdash.xbe` in `hdd/Partition2`) from the new entry;
   sign-in from a game. Never run on a PS5 before: any step may fail; the log says where.
3. Online mode: with Insignia, the log's `core: Online mode` and `mods: Online mode` lines; a
   game with a 60 fps patch on runs without it.

## Build IQ: xBRZ for pixel art and text; Save textures as one setting (RTE `16538855aa`, core `9c8968da09`, OGBox `7fe056d`)

**IQ's log (`e240e057`, identity `0fb51dd0f6ba16b4`)**: 55530041 (its 120 fps mod) and 4D530039 at 4x,
Upscale pixel art and text on: `RTE: pixel art: ...` at each start, but 1 xBRZ image in 37 ten-second
reports (20 to 190 images by the other filter in each); no Vulkan error; 59.9 fps mostly. Eight
`hang vCPU` reports during play, each by a file open or a kernel call (not RTE's: no xBRZ work then).
Save textures was not tried. The owner: keep it off (the default) and push.

IP's two runs (4D57002C at 4x, USB drive 0): 200 textures written, then all 200 read back, 9
networks against hundreds, 59.9 fps both times. The owner: the textures look sharp; Keep improved
textures stays off by default; then the next phase (B, xBRZ for pixel art). The owner also asked
why Dump textures and Keep improved textures were two switches, and chose one setting with a
choice of place.

**RTE** (`16538855aa`): `Algo::Xbrz` (`xbrz`), `shaders/xbrz.comp`: a port of Zenju's xBRZ 1.8, its
ARGB variant, 2x to 6x, one output texel an invocation from a 5 x 5 neighbourhood; past the edge
the texels repeat or wrap as the texture samples (xBRZ's ARGB reads transparent there). Its blend
tables (`shaders/xbrz_tables.glsl`) are read out of xBRZ's own Scaler2x..6x by
`tools/xbrz-tables.cpp`. xBRZ 1.8 itself is in `tests/xbrz/` (GPL-3.0), the GPU tests' reference
only. Lavapipe (Mesa main): pixel-art images bit for bit at 2x-6x in every edge mode; noise and
gradients 0.006% of texels off (float against double near ties); the backend test byte for byte,
BC included. Rounding the distances to 1/256 was tried and made it worse (0.012%): taken out.

**Core** (`9c8968da09`, `vk/draw.c`): `NC_HLE_RTE_PIXELART=1`: `up_stage_ok` also lets a stage
with point magnification through (colour or alpha role), returning 2 for it; `up_stage_slot` marks
such a texture `upix` when it has no image yet, and a point stage samples only an xBRZ image
(`g_up.pix`); a texture marked so is made with `RTE_ALGO_XBRZ` (never `fast`, never upgraded to
esr, no fallback to OGBox's own pass). A texture whose image another filter made first keeps it
for linear stages; its point stages keep the original. The 10 s line counts xBRZ's images.

**OGBox** (`7fe056d`): **Upscale pixel art and text** (`tex_pixelart`, off; shown unless upscaling
is off or Built-in). **Save textures** (`tex_save`: Off, Originals, Improved; per game) replaces
Dump textures and Keep improved textures; `Settings::load` turns `tex_dump=1` into Originals and
`tex_save=1` into Improved (both: Improved), in the app's file and a game's. **Textures saved on**
(`tex_save_place`: "" this console, or `/mnt/usbN`), chosen from a list (`texPlaceMenu`: this
console and the USB drives plugged in): Originals go to `textures/<title ID>/dump` in the data
folder or the drive's `OGBox`, Improved to `saved-textures/<title ID>/esr-<f>x` the same way; a
chosen drive not plugged in: nothing saved, logged. Shares are not offered (the core writes plain
files). RTE pin `16538855aa`; the notices name xBRZ.

Checked on the PC: RTE's 8 test suites (gcc, and clang builds clean); OGBox's PC tests (settings:
134 options, 133 on the screen); IQ builds with 0 errors; the release check passes (224 files).
Not checked: anything on a console; the settings' carrying over (Settings::load reads
`/data/ogbox`, which the PC test does not have).

## Build IP: Real-ESRGAN the default; Keep improved textures (core `123deac756`, OGBox `d8204e9`)

IO's log (55530041 at 4x, Real-ESRGAN): 119.9 fps while it ran once the game had loaded, no refresh
skipped then; 13 to 25 ns a layer and source texel (a 256 x 256 texture about 25 to 35 ms of GPU
time, spread), 3 to 4 textures a second, 54 waiting at most, then 12 to 19; no Vulkan error, no
network let go. 79 refreshes skipped in the 10 s the game loaded (with 126 edge-filter images and
the game climbing from 83 to 116 fps): Real-ESRGAN's share of them is not known. The owner: make it
the default, then the next phase (C, keeping the improved textures, as an option).

**OGBox** (`d8204e9`): Texture upscaling filter's default **Real-ESRGAN** (was Edge-keeping); the
setting's text says so. New Graphics > Textures > **Keep improved textures** (`tex_save`, off,
shown only with Real-ESRGAN and upscaling on): `NC_HLE_TEXSAVE_DIR` = the first USB drive holding
`OGBox/saved-textures/<title ID>/esr-<factor>x`, else the first USB drive plugged in, else the data
folder's `saved-textures/...` (a folder of its own, never inside the HD texture pack's, so another
filter or size never reads them).

**Core** (`79e26c56e9`, `123deac756`): esr's cost until learnt 25 ns (was 50). `tex/texpack.c`:
`NC_HLE_TEXSAVE_DIR`'s files are replacements as a pack's, below the pack's own (a key in both
keeps the pack's file); `hle_texpack_save` queues an image for the writer thread once a key: DXT
as DDS with every level, the rest as PNG of the first level (up to 2048 x 2048: a 6x image of a
source over 341 texels a side is not saved). `vk/draw.c`: when esr's image is made and its key is
wanted, `up_save_copy` copies its levels to a host-visible buffer in the same recording (the image
to TRANSFER_SRC and back to SHADER_READ_ONLY, a buffer barrier to the host); `up_save_poll` at
the next frames hands it to the writer once the timeline passes that submission; four in flight at
most (a fifth: saved in a later run). Lines: `saved textures: <folder>: N there, M of them used`,
the 10 s `N esr images copied to be saved, M not`, `saved textures: N written to <folder> this run`.

Checked on the PC: `tests/hle/test_texpack.c` (gcc with ASan and UBSan, clang with TSan): the saved
folder read below the pack, once a key, a DDS written with every level and read back byte for byte,
a PNG through the codec, a too-large PNG not saved. IP builds (0 errors); OGBox's PC tests pass;
the release check passes (224 files). Not checked: the GPU copy and the files in a game (no game
here), anything on a console. Keep improved textures is off by default.

## Build IO: Real-ESRGAN as a filter, spread over frames (RTE `0eb75f7`, core `9b637cec3d`, OGBox `cdbafd7`)

The owner, after IN's log: make Edge-keeping first the default (`c2574be`), push, and the next
phase, chosen as "A and C (as an option)": A, a stronger network drawn within the spread budget
(this build); C, keeping improved textures as a texture pack for later starts, as an option (not
started).

**OGBox** (`cdbafd7`): Graphics > Textures > Texture upscaling filter gains **Real-ESRGAN**
(`NC_HLE_RTE_ALGO=esr`), not the default. FSRCNN precision and FSRCNN loading stay greyed with it
(Real-ESRGAN is always spread). RTE pin `0eb75f7`; `ps5/cmake/hakux.cmake` compiles
`reference_esr.cpp` (the embedded weights); `components.json` ships
`licenses/Real-ESRGAN-LICENSE.txt` (BSD-3-Clause: its text goes with every binary).

**RTE** (`8d8b469`..`0eb75f7`): Real-ESRGAN's compact network (SRVGGNetCompact,
`realesr-general-x4v3`, 1.2 M parameters, about 1.2 M multiply-adds a source texel: 100 times
FSRCNN's), weights embedded as half pairs. Shaders `esr_first`, `esr` (32 body layers), `esr_last`
(pixel shuffle and the input added, an rgba16f 4x image) and `esr_merge` (to the factor, with the
edge filter's alpha); activations half pairs, arithmetic fp32 (no shaderFloat16 needed). Sources
up to 512 x 512. `netBegin` / `netStep` / `make` with the network / `netCancel` spread the layers
over frames, and `gpuStats` learns a layer's cost a source texel from frames that only stepped.
On lavapipe: CPU reference against NumPy 4e-6 (NumPy against PyTorch 2e-6); the GPU against the
reference at most 1 in 255 (colour times alpha) at 2x, 4x and 6x; 7 frames of 5 layers give the
same bytes as one recording; synchronization validation clean. The weights are decoded at their
first use only.

**Core** (`9b637cec3d`, `vk/draw.c` `up_esr`): with esr, a texture's image is the edge filter's at
once (as Edge-keeping first). In a frame that made no new image, one network at a time: its first
layer for a texture sampled in the last two frames whose image is the edge filter's; then as many
layers a frame as fit `NC_HLE_RTE_SPREAD_MS` (2 ms) by RTE's learnt cost (50 ns a layer and
source texel until learnt; one layer over the budget at most every 4 frames); then the last layer
and the image in the edge filter's place, for every texture of these texels. The network is let go
when its texture's texels, entry or size change. Textures over 512 x 512 keep the edge filter's
image. 10 s line: networks begun, let go, layer texels, one in flight.

Rough cost on the console, not measured: a 256 x 256 texture is about 157 GFLOP (each of 34
layers about 4.6 GFLOP); at a few TFLOPS reached, some tens of ms in all, so at 2 ms a frame one
texture takes some tens of frames, and an area of 100 textures some minutes. The log's learnt
cost will say.

Checked on the PC: IO builds (0 errors, no warning); OGBox's PC tests pass; the release check
passes on the title folder (224 files); RTE's 8 tests pass on Mesa main's lavapipe, clang 20 and
gcc `-Werror` clean. The core's `up_esr` is not run anywhere: no game here. Not checked: anything
on a console. Not the default.

Found on the way: RTE's backend test fails its BC checks on the system's old lavapipe (LLVM 20),
whose BC1 decoding is up to 255 off `rte::bc_decode` (punch-through alpha) and BC3 up to 6;
Mesa main's matches within 1. A driver difference, not RTE's (RTE README `3443498`).

## Build IN: FSRCNN spread over frames; Half the default (RTE `f7ccdb7`, core `65d64bc432`, OGBox `972ee71`)

**IN's answer** (the owner's boot log `05be67a4`, identity `e1783a14542cdf63`, `54540019` at 6x
with FSRCNN in half precision, After the frame and **Edge-keeping first**, one run of 392 s):
`fsrcnn spread` on; the first 20 s made 64 + 103 images by the edge filter, and 61 + 97 were made
again by fsrcnn in the same windows (3, then 9 waiting), 0 waiting from the fourth window on,
none that could not be; every image by RTE; RTE's longest measured frame 8.6 ms (IM: up to 37).
The presenter: 3 refreshes skipped in the whole run, all within the game's first 2 s (5.4-7.3 s,
before any image was due: 27.1, 54.2 and 14.1 ms), then none in 385 s; its longest gap 8.4 ms in
every 10 s window after the first. IM's Half run (All at once, the same start): 33 skipped, the
longest 38.7 ms. 59.9 fps throughout; no Vulkan error; a clean exit. The CPU's recording rose
(114 and 163 ms in the first two windows, against 69 and 83): the upgrades' recording, spread
over frames. RTE's learnt costs a Mpx: edge-lanczos2 0.26-0.94 ms, fsrcnn 2.2-13.8 ms; the
measured frames cluster at 0.51, 1.36, 2.5, 4.9 and 8.4 ms, so on the one ring the timestamps
seem to take in other work too: rough, though the budget held.

The owner, after IM's log: make Half the default, then the next phase, chosen as spreading
FSRCNN's work (IM's and IL's logs: what remains is the burst while an area loads, 160 images in
a few seconds, up to 16 images or 8 Mpx a frame).

**OGBox** (`3fc978b`): FSRCNN precision defaults to Half. (`972ee71`) Graphics > Textures >
**FSRCNN loading**: All at once (default, as before) or Edge-keeping first; greyed unless the
filter is FSRCNN. RTE pin `f7ccdb7`.

**RTE** (`f7ccdb7`): `rte_vk_gpu_stats`: the measured frames since the last reset (count, GPU
time, the longest frame, images, level-0 texels), and each filter's GPU time per output texel,
learnt (a running mean) from frames that used that filter alone. Tested on lavapipe: every image
counted, the cost learnt, the reset.

**Core** (`65d64bc432`, `vk/draw.c`): with `NC_HLE_RTE_SPREAD=1` and fsrcnn, a texture's image is
made by the edge filter (cheap) when it is due, as before but with that filter, and marked
(`fast[e]`). In a frame that made no new image, `up_upgrades` makes FSRCNN's image of textures
sampled in the last two frames, as many as fit `NC_HLE_RTE_SPREAD_MS` (2 ms) of GPU time by RTE's
learnt cost a texel (4 ns until learnt); one over the budget only alone in its frame and 4 frames
after the last such. The new image takes the old one's place for every texture of those texels
(relinked at once, so no frame samples the small texture), and the old image is retired as an
eviction is. An upgrade RTE cannot make leaves the edge filter's image (no fallback to OGBox's own
pass). Frames of upgrades alone are FSRCNN alone, so RTE learns its cost on the console. The 10 s
RTE line now adds: frames measured, images, Mpx, GPU ms (sum, the longest frame), the cost a Mpx
of edge-lanczos2 and fsrcnn; with spread on, a line `N images made again by fsrcnn in place of the
edge filter's (M could not be), K waiting`.

Checked on the PC: IN builds (0 errors, no warning in the new code); OGBox's PC tests pass; RTE's
8 tests pass, clang 20 and gcc `-Werror` clean. The core's upgrade path is not run anywhere: no
game here. Not checked: anything on a console. Default All at once.

## Build IM: FSRCNN in half precision (RTE `3b70ded`, core `95bd13c907`, OGBox `8617d70`)

**IM's answer** (the owner's boot log `f404116b`, identity `68fc90479f59c0cb`, `54540019` at 6x
with FSRCNN and After the frame; one fresh start with Full, then one with Half, the setting
changed in between): the log says `FSRCNN yes, in 32 bits`, then `FSRCNN yes, in half
precision`, so `shaderFloat16` is enabled and used on the console. Like for like (163 images in
the first 20 s with Full, 163 with Half): refreshes skipped 47 against 33, over 33 ms 9 against
1, over 50 ms 2 against 0, the longest 61.5 ms against 38.7; the hitch monitor's lines 72 against
51; 59.9 fps once loaded in both; every image by RTE; no Vulkan error, a clean exit. One run of
each: a clear gain, not yet a measured one per image (RTE logs one frame's GPU time per 10 s).
Whether Half looks different: not reported yet.

**IL's answer** (the owner's boot log `c00eee98`, "it works, proceed to next phase"): identity
`a79ebd7bb2e0aa1a` (IL), `54540019` at 6x with FSRCNN: 220 images, about 1 GB, all by RTE, none
by OGBox's own pass, 59.9 fps once loaded; while an area loaded RTE's GPU time reached 37 ms in a
frame and the longest gap between two frames 73.5 ms. 6x works on the console. **After the frame
was not on in that run** (no `NC_HLE_TEXUP_SIDE`): IL's question is still open. The log also
says `rte: shaderFloat16 yes`, so the owner chose FSRCNN in fp16 as the next phase.

**RTE** (`3b70ded`, local, not pushed): `fsrcnn16.comp` keeps the weights as packed f16 pairs and
each layer in shared memory as f16 channel pairs (12 KB instead of 23 KB), and reads each input
value once for all the outputs it feeds; the last layer and the level correction stay fp32. It
runs when the application asks (`RteVkHost.float16`) on a device that enabled `shaderFloat16`,
else the fp32 shader as before; `logCaps()` says `FSRCNN yes, in half precision`. Checked on the
PC (lavapipe, validation layer on, 0 messages): colour times alpha within 3 in 255 of the fp32
reference (mean 0.14); the stored colour can differ more where alpha is near 0 (dividing by a
tiny alpha), traced to the f16 weights alone; BC blocks from it 0.6% further from the texels than
the reference's; 2x, 4x and 6x. RTE's 8 tests pass; clang 20 and gcc with `-Werror` clean.
lavapipe's times (fp32 against fp16, 6x 91-103 against 75-82 ms) are a CPU's, not the console's.

**Core** (`95bd13c907`, `vk/vkdev.c`, `vk/draw.c`): `NC_HLE_RTE_FP16=1` (with `NC_HLE_RTE=1`) on
a 1.3 device that offers `shaderFloat16` enables it in the device (`caps.f16`) and sets
`RteVkHost.float16`. Without the switch the device is made exactly as before. The one-device
path checks the title's device has it like any other feature.

**OGBox** (`8617d70`): Graphics > Textures > **FSRCNN precision**: Full (default) or Half;
greyed unless texture upscaling is on with the FSRCNN filter. RTE pin `3b70ded`.

Checked on the PC: IM builds (0 errors; the build says `+dirty` for this file only); OGBox's PC tests pass. Not checked: anything on a
console, above all whether Half is faster there. Default Full.

## Build IL: texture upscaling's work after the frame (core `351a56fe93`, OGBox `e0cd77e`)

**IL's answer** (the owner's boot log `13e60e82`, identity `a79ebd7bb2e0aa1a`, `54540019` at 6x
with FSRCNN, After the frame on; compared with `c00eee98`, the same build and game with it off):
the side submission works on the console (`its work in a submission of its own, after the
frame's`; every image by RTE, none by OGBox's own pass; no Vulkan error, no hang; 59.9 fps once
loaded; a clean apply through a state and a clean exit). Like for like (a fresh start, 162 images
in its first 20 s against 163): refreshes skipped 46 against 48, over 33 ms 9 against 13, over
50 ms 2 against 5, the longest 61.9 ms against 73.5. After applying a setting (the state loaded,
167 images made in its first 10 s at once): over 50 ms 7, the longest 68.6 ms. The presenter's
own submit still waits 28-38 ms in the worst frames with it on: on the one ring its work queues
behind the upscaling whichever submission carries it. So a smaller loading hitch on a fresh start,
none shown after a state load; not a clear win. It stays a choice, default With the frame.

The owner asked to run texture upscaling on a separate thread. The evidence first: GP's log
(4x, FSRCNN) has the CPU recording 0.2 to 3 ms in 10 s in play and 65 to 67 ms in 10 s while
an area loads, and RTE's GPU time 7.3, 14.0 and 16.7 ms in single frames: the GPU time, not
the CPU's, is what reaches 60 fps's 16.7 ms. So the question became a second GPU queue.

**The queue, checked:** the console's RADV (`PS5_Mesa`, `08965df` "a compute and transfer queue
family on the graphics ring") offers a compute family of four queues, but its submissions go to
the one graphics ring through `sceAgcDriverSubmitDcb`, in turn with graphics. GP's log shows
the one ring (`radv: queue: allocating the ring`). Real concurrency needs AGC's asynchronous
compute queues (`sceAgcDriverSubmitAcb`), whose console probe is designed and not run
(`PS5_Vulkan` `docs/CTS_GAPS.md` backlog, `docs/RADV_PHASE.md` 2026-09-27). A second queue on
the PS5 today would gain nothing over one.

**What IL does instead** (`NC_HLE_TEXUP_SIDE=1`, the setting's "After the frame"): until now
`hle_draw_texup_frame` recorded the upscaling into the frame's command buffer before the
picture, so the presenter, which waits for the frame's timeline value, waited for it too. Now
it records after the swap's submit, into a frame slot of its own submitted without a timeline
value (`side_submit` in `vk/back.c`): the frame's value signals before the upscaling runs, and
the GPU does it while the CPU emulates the next frame. The slot's value becomes the next
submit's (its signal follows the side submission in the queue's order, which covers all earlier
commands); whatever the upscaling retired is stamped by that submit; `flush_idle` clears it.
The images are linked at once as before: the next frame's commands come after them in the
queue, with `cb_get`'s memory barrier. A frame that makes images uses two of the three frame
slots, so while an area loads the CPU can run one frame ahead instead of two.

**Not done, and why:** recording on a worker thread. It would save the 65 ms in 10 s while
loading, but the recording shares the bindless descriptor set, the texture objects and RTE's
state with the render thread; that is a larger change for the smaller cost. Worth it if IL's
log shows the render thread, not the GPU, holding the frames back.

Checked on the PC: IL builds (0 errors); OGBox's PC tests pass. No game ran on the PC (no
game files here): the side submission is not run anywhere yet.

Not checked: anything on a console. Default off.

## Build IK: 6x texture upscaling and FSRCNN on 1.1.2 (RTE `065ef4e`, core `68982d824d`)

**GP's answer** (the owner's boot log `5d06e61a`, `54540019`, 4x, FSRCNN, identity
`efc02c37fe6c70cc`): `FSRCNN yes`, 65,536 bytes of shared memory, RADV NAVI21, Vulkan 1.4.366;
240 images by RTE, none by the fallback; RTE's GPU time in a measured frame median 0.56 ms, p90
7.3 ms, at most 16.7 ms (frames that made images); 59.9 fps in 111 of 118 windows (the dips at
loading, or in windows where RTE made little); no Vulkan error; a clean exit. FSRCNN works on the
console. The owner then asked for the next phase and for 6x, as Crux2 has it.

**6x** (core `68982d824d`, `tex/texup.h` and `vk/draw.c`): `NC_HLE_TEXUP=6`, the setting's
new "6x" choice. 6 is not a power of two, so no level of a 6x image is the game's size; as in
Crux2 and RTE's plan, the image is made by RTE, RGBA8 whatever the game's format (none of the
game's levels copied). Unlike Crux2's three levels (6x, 3x, 1.5x), OGBox's image has a full chain
halved from level 0 down to 1 x 1: OGBox's games minify upscaled textures through their mipmaps,
and without the small levels distant textures would shimmer. The GPU's LOD on the image is the
guest's plus log2(6) = 2.585 levels, so the stage's LOD clamps move by 662/256 of a level
(`HLE_TEXUP_LOD6`; `slot_shift` now holds 1/256ths); a stage without mipmapping (base 0) blends
the 1.5x and 0.75x levels when minified, the nearest the image has to the game's 1x. A texture
too large for 6x (a side over 341) takes 4x, then 2x. OGBox's own pass makes no 6x image: with
Built-in, or RTE off or unable, the factor is 4x (logged), and an image RTE refuses is made at
4x. The budget is 2 GiB at 6x (a 6x image is 2.25 times a 4x one; Crux2 does the same).

**FSRCNN** (RTE `cbd1970`): the network on a texture's premultiplied luma in one compute pass a
model; colour and alpha Edge-keeping's, its luma moved to FSRCNN's within [0, alpha]; 2x and 4x
their own model, 6x x2 then x3; weights Saafke's FSRCNN_Tensorflow (Apache-2.0, in the notices).
OGBox: `fsrcnn` in Texture upscaling filter; `fetch-rte.sh` pins `065ef4e65f`.

Checked on the PC: hakux-native's `test_texup` (gcc and clang 20, `-Werror`): the 6x plan (sizes,
a full chain, RGBA8 bytes, 6x to 4x to 2x past the side), the budget, the LOD clamps at 6x
(log2(6) within half a 1/256th) and every 2x/4x check as before in 1/256ths. RTE's tests
(lavapipe, Mesa main `8a34e9a0`, the validation layer `0c94381` with synchronization
validation): the backend's 6x images, no validation message. IK builds (0 errors); OGBox's PC
tests: all pass (gcc, `--fetch`).

Not checked: anything of 6x on a console (its look, its GPU time, its memory). 6x needs the
GPU to make 2.25 times the texels of 4x: expect longer RTE frames while a new area loads.

## Build GU: the guest's XBE switch in process (core `wg-inplace` `5067261a20`, OGBox `b428a57`)

The owner (2026-12-08): a game at 120 Hz (`55530041` with its 120 fps mod) should never ask for
120 Hz again while OGBox runs; the relaunch at an XBE switch drops the mode (GT: the console resets
it per process, 1.9-2.9 s to ask again). Built as planned in `xbe-switch-in-process.md`:

- Core `nc_core_reboot` (`native/core/core.c`), after `nc_core_run` returns with `kernel.relaunch`
  and `NC_XBE_INPLACE=1` (native CPU only, not after a state load or for the dashboard): the HLE
  GPU's decoder stopped, `HLE_OP_TITLE_RESET` (the GPU idle, every texture and surface destroyed),
  the decoder, kelvin, barrier and dirty tables cleared in place, the display's unshown frames
  dropped (the shown one stays: the picture holds); devices paused and quiesced (5 s), then NV2A,
  APU (output kept open), ACI, OHCI (hubs and pads reset, still attached), NIC reset; interrupt
  lines, code patches, every kernel file's run state (`nc_kernel_reset_run`: io drains its writes
  and readers first); the VM's maps taken back and RAM zeroed, the host's entries in physical page
  0 kept throughout (`nc_vmhost_low_reset`); then `nc_core_boot` again with the devices, the disc
  and the memory kept (`g_again`), the relaunch file's XBE and launch page as a relaunch would.
  Returns 0 (any step before the boot can't: the process relaunches as before), 1, or -1 (the
  boot failed: the error screen).
- OGBox: the vCPU thread loops on it (`hakux_core.c`, state stays RUNNING, `pshx_core_switching`,
  `pshx_core_switches`); the setting adds `NC_XBE_INPLACE=1` to the core's words. With the
  setting off nothing changes: every new path is first-call guarded or only reached from
  `nc_core_reboot`.
- Linux (`xboxrun`, scratchpad `nbuild`, ISO from `tools/mkswitchiso.py`: two XBEs launching each
  other through the launch data page): 49 switches in one process, 24-40 ms each (median 29),
  the page's counter carried; with the host entries at 0x80000000 (`NC_TEST_WINDOW_LOW=2`) they
  are there and callable after all of them; RSS levels at ~220 MB (the zeroing touches guest RAM's
  pages, bounded). `NC_TEST_WINDOW_LOW=1`'s old self-test fails on the base too (it doesn't skip
  the entries' call counter). No HLE drawing tested (no title on Linux).
- PC: every test passes except `update` (fails on main too). Not run on the console.
- Risks to watch in the log: a device thread not quiescing (`didn't stop; relaunching`), a texture
  or target of the last XBE drawn in the next (should be none: ids start over after the reset),
  the pipeline cache's title path (same title ID: fine).

## Build GS: the black between a game's XBEs (OGBox `1b7d2f5`)

The owner: in `55530041` (and others) the screen goes black at an XBE switch until the next XBE
draws. The front end already keeps the last frame (0.0.2: `saveFrozenFrame`, shown by the new run
until the next XBE's first). GR's log, run 9 -> 10 (`default.xbe` -> `sc3.xbe`): 26.1 s the core
stops; 28.2 s the frame saved (2 s for the cache drives' writes, the last frame still shown); 28.4 s
the title relaunches itself (the console's display goes black); new process: 0.3-2.9 s the takeover
(its scans 15 ms, about 380 log lines at some 2.5 ms each), 3.75 s RADV's physical device, **2.1 s
unlogged**, 5.9 s the frozen frame, 7.5 s the next XBE's first. A switch without the relaunch would
need the core torn down in process (the guest's window over libc.prx's range): not proposed.

- The takeover's per-value lines (`ListHits`, `Rewrite`) not logged on a relaunch (`ListMax`):
  counts and failures still are. The first start lists them as before.
- `prepare()` logs `start-up:` after each step (device shared, swap chain and frame buffers,
  presenter passes, first picture ready): the next build moves the frozen frame before whatever
  the 2.1 s turns out to be.
- PC: every test passes except `update` (fails on main too). Not run on the console.
- **Answered** (the owner's log, scratchpad `gs1/`): after a relaunch the takeover ends at 0.46 s
  (was 2.9), the display is set up at 3.74 s, the frozen frame at 3.86 s (was 5.9), the next XBE's
  first at 5.1 s. Left: ~2.4 s between `start-up: the device shared with the core` (1.38 s) and
  `wsi/videoout: 119.88 Hz selected`, inside RADV's video-out open (2.0 s at a first start, 3.1 s
  back to the list); no `settled after` line, so its settle loop ran one round. Followed in GT.

## Build GT: 119.88 Hz kept at a start again (OGBox `8bd28cd`, Mesa patch `0026`)

The owner's idea: keep the output's mode across OGBox's own relaunches instead of setting it at
each one. `ps5/src/ogbox_display.cpp` sets `PS5_VIDEOOUT_KEEP_MODE=1` when the run is a relaunch
and 120 Hz is set. `0026` (PS5_Mesa `crux2-radv` `4277178d279`, archive `radv-crux2`): with it, the
open measures the vblank period before `sceVideoOutConfigureOutput(HIGH_FRAME_RATE)`, and at
<= 12.5 ms skips the configure. Unset (first start, 60 Hz) the code is as it was. New lines:
`wsi/videoout: opened in N ms`, `a start again: the output found at a vblank every X ms ...`,
`119.88 Hz configured in N ms`, `the rate measured in N round(s), N ms`.
- Not proven: that the configure is the 2.4 s, and that the console keeps 120 Hz between
  processes. The log settles both; if neither holds, `0026`'s keep path is taken out again (the
  timing lines can stay).
- PC: every test passes except `update` (fails on main too). Not run on the console.

## Build GR: GQ's rule by default; signed targets filtered signed (core `wg-glow` `734d3bbf47`, OGBox `044efb4`)

- `vk/surf.c` `surf_scale`: swizzled targets up to 256 x 256 at 1x unless `NC_HLE_GLOWRULE=0`
  (the setting Glow at Xbox resolution, now on by default; off sends the 0). Logged once:
  `swizzled targets up to 256 x 256 at 1x (NC_HLE_GLOWRULE)`.
- Signed target channels (`sgn_raw`, colour sign read as stored: render targets, formats not
  converted at upload): where every such stage magnifies linearly, the key gets `HLE_PSH_SGNF`
  (`vol` bit 7, free before) and `samp()` passes its texel to `sgnfilt` (`shader/psh.c`): per signed
  channel, `textureGather` of the bilinear footprint (the sampler's addressing and border), each
  texel as two's complement, blended with the footprint's fractions, rounded back to the byte
  `sgnraw()` reads. Minified (LOD > 0): as before. Those stages leave the B-spline (it would blend
  the bytes again). Keys without the flag keep their shader text (cached SPIR-V stays).
  `NC_HLE_SGNFILT=0`: as before (no front-end setting: a fix, not an option). Logged once:
  `signed targets filtered in signed space: on`. The NV2A filters a signed texture in signed space
  (that is what the filter register's sign bits are for; xemu issue 587, open upstream).
- PC: `tests/hle/test_psh` (33 cases, `test_sign_filter` new) built with gcc and the deps from
  `.deps/src`; the generated shader compiles with glslang (Vulkan 1.2). Not run on the console.
- GQ's logging (`target made:` / `target read:`) stays: it costs nothing below 1x and 160 lines a run.

## Build GQ: ghosting round lights above 1x (core `wg-glow` `b1d79a904c`, OGBox `586e778`)

The owner sees it in `55530038`, Ninja Gaiden (`54430003`/`5443000D`) and `4D530051` (also xemu
issue 1926, open, no cause found there): above 1x the glow round lights is shifted, a ghost; 1x
looks right. A glow chain shrinks the frame in steps and blurs each with taps at texel corners and
half-texel offsets, which blend texels only at 1x; scaled, each tap reads inside one texel. The core
keeps such targets at 1x (`vk/surf.c` `surf_scale`): swizzled up to 128 x 128, linear up to 360 x 288
(not for `4B4E0034`). `4D530051`'s bloom target is 256 x 256 (`pb/pbdraw.c` `object_view`'s note),
so it is scaled. Not known for the other two.

- Candidate rule: `NC_HLE_GLOWRULE=1` (the setting) keeps swizzled targets up to 256 x 256 at 1x
  too, with their paired depth buffers (same size). Logged once: `swizzled targets up to 256 x 256
  at 1x`. Risk: a 256 x 256 reflection or render-to-texture target then drawn at 1x (softer).
- Logging above 1x, both ways: `target made: surface N WxH linear|swizzled fmt ... scale S` (the first
  96) and `target read: surface A ... into surface B ...: shrinks|grows` (the first 64 distinct
  pairs, `vk/draw.c` `rt_read_note`). The chain is the run of `shrinks` lines; the scaled ones in it
  are the suspects.
- If the rule fixes all three and nothing else looks worse: make it the default (and drop the
  setting). If not: the logs show which pass is scaled, and the fix follows from that.
- PC: every PC test passes except `update`, which fails without this change too (it did before).
  No PC test renders `surf_scale`. Not run on the console.
- `wg-glow` is local to hakux-native (pushing it needs the owner's word: another repository).

## Build GP: the quick menu's closing press kept from the game (#40; OGBox `0c98885`, 1.0.8's core)

Issue #40 (since the first builds): Resume's X skips a cut scene or jumps, CIRCLE melees. In
`feedControllers()`, `gameMenuControls()` closes the menu on the press, then the same frame's
`menu` is false and the controller goes to the game with that button down (and the tap latch can
hold a tap 50 ms more). Now `quickClose()` arms each player's `ReleaseGate` (`ogbox_pad.h`): the
buttons down at the close stay kept from the game until let go; buttons not down are free at
once. Every way the menu closes goes through `quickClose()`. PC: the pad test's new case (with the
tap latch); every PC test passes. The issue's log couldn't be fetched here (GitHub attachments are
outside this session's reach); not needed for the cause. Not seen on the console.

## Build GO: the Xbox Live Communicator (OGBox, core `0da5553`)

The owner asked for microphone support before 1.0.8 ("my psflycast have microphone implementation
already"). The Xbox's voice chat goes through the Xbox Live Communicator, a USB headset in a
controller's expansion slot; hakuX had none, and its OHCI skipped isochronous EDs, the only
transfers the Communicator uses.

Core (hakux-native `0da5553`):
- `native/dev/xblc.c`: the device as xemu's `hw/xbox/xblc.c` describes it (USB 045e:0283, two
  class-0x78 interfaces, isochronous OUT 4 speaker and IN 5 microphone, 48 bytes a frame, 16-bit mono
  at the rate the game sets with a vendor SET_FEATURE: 8000, 11025, 16000, 22050 or 24000 Hz, 16 kHz
  at first). The microphone comes in at 16 kHz, is low-passed below the game's half rate (PSFlycast's
  two-pole filter) and resampled; each 1 ms frame gives the game its share once 20 ms are in; the
  speaker goes into the console's output. Each side keeps the last 100 ms.
- `native/dev/ohci.c`: isochronous EDs in the periodic list (OHCI 1.0a 4.3.2: a packet a frame from
  the TD's starting frame, the status words written back, a TD whose frames went by retired with
  DataOverrun, a short IN packet no error, as QEMU's); `nc_dev_ohci_set_communicators` plugs the
  device into every controller's hub port 2 (slot A, xemu's numbering) at boot, or while a game runs
  (`nc_usb_hub_plug`: the game sees a connection change). A 10 s line per Communicator.
- USB state v2: each player's Communicator's rate (v1 states load: 16 kHz).

OGBox: `src/platform.c`'s `mic_set` reads each player's own user's microphone with
`sceAudioInOpen(user, 0 voice chat, 0, 256, 16000, S16 mono)`, PSFlycast's call, which its builds
65 to 78 proved on the console (the DualSense's microphone opened and a game read it; its
`docs/history/console-testing.md`), types 1 and 5 after it; `sceAudioInInput` blocks a block (16 ms),
a 10 s level line. `ps5/stubs/audio_in_link_stub.c` names libSceAudioIn's imports (the SDK has no
import library; `link-title.sh` links it as PSFlycast's `ps5-link.sh` does). The Microphone volume
(25-400 %) is applied before the core. The APU's output (`hakux/apu/out_ps5.c`) adds the speaker's
samples into the game's 48 kHz sound. Settings > Controller > Voice: Xbox Communicator (off by
default until a console shows it working) and Microphone volume; both take effect at once.

PC: every OGBox PC test passes (gcc), the front end type-checks. `tests/native/usb` (fixed: it had lost its stubs) enumerates the Communicator behind the
controller's hub, sets 8 kHz and the gain, takes a 1 kHz tone pushed at 16 kHz through isochronous IN
TDs (nothing until 20 ms are in, then 8 samples a frame, the tone's level kept), a late TD retired
with DataOverrun, OUT TDs to the speaker mixed at 48 kHz, and the device pulled out; passes with gcc
ASan and UBSan and with clang -O2. `statelock.py`: 17 sections match. GO's eboot imports
`sceAudioInOpen`, `sceAudioInInput` and `sceAudioInClose` from `libSceAudioIn.prx`, as PSFlycast's.
Not checked: anything on the console; which games use the Communicator and how they react to it;
whether the voice through the TV comes back into the microphone (no echo cancelling of our own;
the console's voice-chat input may do its own).

## Build GM: a state's load keeps the console's accounts (OGBox `c47f4ad`, core `f6aba00`)

The owner lost a gamertag. The disk's config area (`<hdd>/raw-partition0.bin`, 512 KiB before the
first partition) holds XAPI's cache drive table (sector 4, 0x800) and the console's own data, its
Xbox Live accounts and network settings among it. A savestate keeps a copy of the whole file
(`nc_cache_state_save`, partition 0 always), and its load wrote the copy back whole
(`O_TRUNC`), or deleted the file when the state had none. So any load of a state saved before a
gamertag was made (a slot, Continue's quit state) took the gamertag away. Now the load writes only
the cache drive table's sector into the file and leaves the rest. The owner's logs here show only
`apply.state` loads (a setting changed in a game: saved just before, no loss); which load took the
gamertag is not known without that session's log. Recovery on a build before GM: Xbox Live off for
the game, load a state saved while the gamertag existed (it brings the whole area back).

PC: `tests/statecache` adds both cases (a state from before the account; a state with no config
area): both fail on the old code, pass with the fix; the rest of the suite passes; cache.c compiles
with no warnings. Not checked: on the console.

## Build GL: hard disk files parked (issue 37); saves under a start program's game (OGBox `fda55a3`, core `ee445cb`)

Issue 37 (`4D53004A.4`, a player's log `4a12f1ad`, release 1.0.7): "not enough free blocks", no save
or game data. In both sessions of the log, some 34 s in, the host ran out of files
(`regrow \Device\Harddisk0\Partition5\dvd\plLcap06.nj: reopening it failed: Too many open files`),
then the core couldn't read `Partition5` or `Partition1`, `NtOpenFile u:\` failed (`c000003a`), and
the shader cache wasn't written. A PS5 title holds about 249 files opened by path (PROBE.md, "Open
files"). The game opens its disc's ~2000 files and keeps them (free: in the image) and, it seems,
its Z: cache copies too (one host file each); the log's open list stops after 2000 opens, all disc
files, so the holder isn't proven. Ruled out: the 31 `NtClose` failures (`c0000008`, handles already
closed: no host file), the closer queue, the reader's and the write-back's duplicates.

The core (`native/kernel/io_hostfd.h`, used by io.c) now holds at most 128 hard disk files really
open (`NC_HOST_FILES` for tests). Past that the ones used longest ago are parked: a socket put under
the descriptor number with dup2 (the number stays taken; sockets don't count against the limit), and
at the handle's next use (file_of, a query by file object, a close, a share of the number) the path
is opened again, checked to be the same device and inode, and put back under the number. An open or a
folder read that still runs out parks half the open ones and tries once more. Logged: the first park
and every running out, with the handles per partition (`host files: ...`), and the first 20 failed
reopens.

PC: `tests/native/linux/hostfd.c` with ASan and UBSan (gcc) and clang -O2: 300 files under a limit of
16, never more than 16 open, each read back under its own number in three orders (1191 parks, 904
reopens), a number shared by two handles, a rename through the other handle, a replaced file refused
and left parked. io.c compiles with no new warnings. Not checked: anything on the console (dup2 of a
socket over a file's number on the PS5's kernel is what PS5_PayloadSDK's fdv does, measured on its
host tests, not by me on the console), the reopen cost in a game.

## Build GK: RTE as settings; a game's name kept; the hard disk screen (OGBox `f4aaa81`, core `af3951a`)

The owner: no more boot.txt lines, switches in the front end. New per-game settings, Graphics >
Textures, shown with texture upscaling on: **Texture upscaling filter** (renamed after GK: "Upscaling filter" was already the picture's) (Edge-keeping, the default;
Lanczos-3; FSR 1; FSR 1 + sharpening; Built-in, the pass before RTE: `NC_HLE_RTE=1` for all but
Built-in, `NC_HLE_RTE_ALGO`), and **Texture upscaling sharpening** with FSR 1 + sharpening only (Low,
Medium, High: `NC_HLE_RTE_SHARPNESS` 2, 1, 0.5, as FSR1 sharpening's).

The owner's report: choosing `55530041 v2` in the list changed its name to "Splinter Cell-CT vs",
and the Xbox hard disk showed a second entry with no save. Found (`48d5f65`):
- the chosen game's details and its page showed `default.xbe`'s certificate title (a short
  label), not the file's name: now the file's name everywhere (patches' name rule too);
- the disc's `default.xbe` (`55530041`) only starts the title update's `sc3.xbe` (`55530038`): the
  kernel opens `UDATA\55530041` and `TDATA\55530041` for it (empty for good), the saves are under
  `UDATA\55530038`. The hard disk screen listed both, named from `TitleMeta.xbx` (the label):
  now the game database's name first, and folders with no save and no data left out (not deleted);
- the game page looked for saves under `55530041` only ("Import Saves" with saves there): now
  also under the certificate's alternate title IDs (`OgboxGameInfo.alt_ids`), and Saves opens the
  one with saves. Whether this disc lists `55530038` there is not known yet.

PC: the front end type-checks, `ogbox_mods.c` compiles against the patched core, every PC test
passes; GK's `eboot.bin` holds the settings' text and RTE; the startup video in the ZIP. Not
checked: anything on the console.

## Build GJ: texture upscaling's images by RTE (`NC_HLE_RTE=1`; OGBox `2913d4e`, core `af3951a`)

RTE (Runtime Texture Enhancement, the shared engine for OGBox and Crux2, `/home/user/RTE`) makes
the upscaled image in `up_make` when `NC_HLE_RTE=1`; everything else about texture upscaling is
OGBox's own (the cache, slots, LOD shift, which textures qualify). Any image RTE can't make falls
back to OGBox's own pass. RTE records into the frame's command buffer after flushing the batch,
never submits or waits, gives its temporaries to the retire list (32 free entries checked first),
and gets no pipeline cache (no NVMe writes). Switches: `NC_HLE_RTE_ALGO` = edge-lanczos2
(default), lanczos3, easu, easu-rcas; `NC_HLE_RTE_SHARPNESS` = 0..8 (default 1). Off (no line):
the build behaves as main. Also in the core: DXT slots' LOD shift was read from an uninitialized
local after `goto made`; now `p->shift`.

Checked on the PC: RTE's tests (core, C ABI, the Vulkan backend on lavapipe with validation and
synchronization validation, ASan and UBSan); the core compiles with and without `HLE_RTE`; the GJ
`eboot.bin` holds RTE's strings and its notices RTE at `13fefc06f3`; the startup video in the ZIP;
every PC test passes (gcc). Not checked: anything on the console.

What to test, `/data/homebrew/PPSA99251/boot.txt`, texture upscaling on (the in-game setting or
`env NC_HLE_TEXUP=...`):
1. Without `NC_HLE_RTE`: as main (the reference picture and frame rate).
2. With `env NC_HLE_RTE=1`: the log's `rte:` capability lines and `RTE by Press5elect: ...` (or
   `RTE: not available` and why); every 10 s an `RTE:` line (made, fell back, lost).
3. The same spot at 2x and 4x, on against off: sharper, softer, halos, wrong textures? The frame
   rate both ways. Optionally `env NC_HLE_RTE_ALGO=easu-rcas` or `lanczos3`.

## Build GI: a test build's own game-fix files kept (OGBox, core `c3b1425fa1`)

GH's log: the patch the core was given was main's, not GH's. `ogbox_fixes_fetch.cpp` kept a
developer build's file only if the console had never fetched it; this console fetched
`patches.db` under 1.0.7, so every test build's database was replaced by main's at its start.
Now the record keeps each fetched file's SHA-256, and a developer build replaces a file only if
it is the copy fetched last (a path-only line from before: kept). PC: the fixes test's new case
5c fails on the old code and passes; every PC test passes.

## Build GG: one patch for a disc's XBE and its title update (core `c3b1425fa1`)

The owner, after GF worked: `60fps-update` shouldn't be called 60 fps (with the 120fps mod on it
runs at 120); can it be merged, and will other games' updates need more mods? Now the front end
(`ogbox_patches.c`) writes, after its `file` lines, a `ufind`/`ucount` line for each F and N record
of every applied patch that changes an `.xbe` (a patch with any other record, O, is left out). The
core (`mods.c`) groups them per patch and applies a patch to the update's file of that name only if
every find is there exactly once (a count exactly as written), all or nothing, logged either way.
The update's XBE is looked up under its own title ID (sc3.xbe: 55530038, version 402). So the 60
FPS patch covers the update and `60fps-update` is deleted; a mod by offsets still needs its own
`[$u\<xbe>]` section (the 120fps mod has one). GF's fix (UTexture's Tick, MaxFrameRate 0 written
as 35.0: frames at 30 a second at 30, 60 and 120 fps; disc 0x17901F, update 0x179AE6) is in the 60
FPS patch's F record and the 120fps mod, rebuilt from the GF ZIP's files.

Checked: the patches PC test (three patches: F, N+F, F+O; the manifest's update lines for the
first two only); the core's update code in a harness with ASan and UBSan (find once, twice, none,
counts, groups, mixed lines); against the owner's two sc3.xbe files (re-uploaded after GG): two of the
four finds were **not** in the update (an address and a call offset moved), so GG's patch is
left out there; they end before those bytes now (build GH), all four once in both, the disc's
result unchanged, the update's bytes those of the 120fps mod's update lines; every PC test passes. Built on a new container: LLVM 20.1.8,
radv-crux2 from Mesa `c0c87054f18` (PS5_Vulkan `7f492b4`'s pin + `ps5/patches/mesa-27`). Not
checked: anything on the console.

## Build GD: Frame generation rate (OGBox `7a51e79`, core `80eabc096d`)

The owner asked for frame generation to be kept to 60 fps (from 30) or go to 120 fps. New setting `framegen_rate` (per game, Picture > Display, shown with frame generation on): Up to 120 fps (default, as before) / Up to 60 fps. At a 120 Hz display Up to 60 fps holds each picture two refreshes (`Pacer::TimeHeld`): a 30 fps game gets one made frame (t 0.5), a 60 fps game none; the same made picture is not made again on the second refresh. Applied only with `output_refresh=120` and the measured refresh not 60 Hz. PC: a pacer simulation (30/40/60 fps games at 120 Hz), the front end type-checks, all PC tests pass. Not seen on the console.

Before it, the owner asked for PSGopher's MihawkGen improvements against shimmer: none exist. PSGopher's MihawkGen library is byte-identical to OGBox's, both upstream `c57232a` (upstream's only commit); its one shimmer fix is the optical-flow still guard (`76234fa`), already in OGBox as `8134eb1`. Told the owner; waiting on where else it might be.

## Build GC: the audit, all of it (OGBox `40bb99b`..`cc2dca0`, core `80eabc096d`)

The owner asked for all of them fixed in that order, with all views from Crux2, then a build, and with
Insignia on no quick menu (it pauses the game): holding OPTIONS goes back to the game list.

1. **Crashes and saves** (`40bb99b`): the cover cache's crash; the sync's pending retry and the
   place's identity; an export that deleted the backup first; a move's fsync; an exit that waited
   for a stuck sync for good (30 s now); `Name.2.iso` hidden; extracted games named by folder.
2. **Insignia closed** (`5a96e51`): the core leaves out boot.txt's `NC_SPEED`, `mods=` and
   `loadstate=` online, and `net=nat`/`dns=` without `online`; a game fix counts online only if its
   mod.txt is one OGBox ships (`ogbox_gamefix_list.h`, made by `game-fixes-index.py`); no 128 MB for
   patches left out. **No quick menu** with Insignia: OPTIONS is Start, held 1.5 s back to the game
   list (a toast at 0.5 s, and one at the start saying so); **no save states** loaded or saved;
   the game page and Home show Play, no Load State; the forgeable `.insignia` marker gone; the page's
   Xbox Live off writes `0` over a settings.txt `insignia = 1`; a failed quit save is said.
3. **Other bugs** (`54b7a00`, core `80eabc096d`): a test build's own fixes no longer replaced by
   main's at its first start; need-128 reads every patch; toggles show a change only when written;
   the dashboard starts through the game start's checks; an options-only boot.txt line kept; the
   share password's spaces; popups fit; no rumble during the exit wait; the data folder's move
   deletes only what is at the new place; hard disk jobs and the sync apart; the trainer header's
   32-bit wrap (core).
4. **Wording** (`6d55611`): one name each (Game Patches, Where you left off), choices named for what
   they do (As on the Xbox, Off, Normal), popups action first and Go back last, hints capitalised.
5. **Settings** (`94c1897`): Picture; Performance and sound (new); Advanced hidden until Interface >
   Show advanced settings (shown anyway with one of its settings changed); rows only where they
   apply; the sync's settings under Network; Insignia's sign-up one row with a popup.
6. **Views** (`9027cc1`, merged): Shelves, Grid, Flow, Bookcase, Table, Showcase, Wheel, Wall,
   Discs after Covers and List (Game list > layout); the touch pad's click cycles them.

Checked on the PC: every PC test passes (fixes, shares, storage 80 checks, save sync 75, saves
files 14, the front end type-checks); the views' and settings' pictures looked at; the 73 older
UI pictures unchanged by the views. The core files changed (`hakux_core.c`, `ogbox_mods.c`,
`trainer.c`) compile against the core tree; the SHA-256 in `ogbox_mods.c` matches `sha256sum` at
the lengths around its block edges. Not checked: anything on the console; the hold to leave; the
views' frame rate with a large list; GPU seams on the Discs view.

## FS's log (scratchpad `fs1/`): answered

- `4D530064`: shadows right, no dropped frames (the owner). The depth-clamp fix holds.
- `4D530004`: still 22-28 fps. Against FP's `VISGATE=0` run (scratchpad `fp3/`), same work
  (~1.6M ARRAY_ELEMENT16 and ~14k draws a second), but ~5,000 dirty faults a second (vs 71), the
  decoder dry ~3,500 times a second (vs ~0) and 24-40 ms a frame of "methods between" draws (vs 3.5).
  The gate costs a fault per visibility test. Its one recorded reason (`4D530064`'s close-range
  shadow flicker with the gate off) was the depth clamp. Asked the owner: FS with
  `env HAKUX_HLE_PB_VISGATE=0`, both titles. `4D530004`: locked 30 fps (scratchpad `fs2/`: ~7,100
  tests and ~8,000 submits a second, decoder never dry). FT turns the gate off for the two titles
  only (the gate's origin is the core's first commit, no title on record: others keep it).

## FS + `VISGATE=0` across titles (scratchpad `vg0/`)

- The owner ran FS with `env HAKUX_HLE_PB_VISGATE=0` in `4D530064`, `55530041`, `4D530039`,
  `4B4E0034` and `534300F7`. The only serious problem was `4B4E0034`: a blurry picture whatever the
  settings.
- Wrong at first: "no visibility tests" came from a `VISGATE=0` log, where the gate logs nothing.
  With the gate on (`wg1/`, `wg3/`) it waits on 400-1000 reads a run; "pages given back for an
  access beside them" stays 0 and no "depth clamp" line: FQ's and FS's changes don't act here.
  Earlier note: Its three runs log `zread: a 640x480 texture over the depth target at 01258000 ...
  reads the memory (that target is carried on)`: its depth-of-field pass reads its depth buffer's
  memory, which the GPU never writes (`f5081a1d09`: given the depth it drew coloured triangles).
  Likely the blur, not proven. Asked the owner whether an older build was sharp.
- Render-target dumps (FS, swaps 3000-3005; scratchpad `wg1/` at 1x, `wg3/` at 2x): the owner
  says 1x looks right and 2x is already blurry. The pass order is the same at both (15 snapshots a
  frame: the 640x480 frames 1 and 7, 320x240 and 160x120 chains at guest resolution). The DoF's
  depth read is not scale-dependent (depth never lands in memory at any scale: readbacks are colour
  only), so it isn't the 2x cause. At 2x the 160x120 chain (322, 1118, 1119) carries white shapes
  that are black at 1x (different scenes, so not a clean comparison). Next: A/B at 2x with
  `env NC_HLE_HALFSCALE=0` (the small chain scaled with the frame).
- The owner's photo at 2x (swap 3001's scene): stretched walls, saturated green/magenta, white
  lawn: the 1.0.2 fixes' symptoms back (exploding meshes, white ground: scaled images written
  back over game memory; gone at 1x then too). Not acting here: report-beside, the depth-clamp
  change. The 1.0.2 fixes (PR #24: `bade22a226` .. `83fdde92af`, hakux-native `tiers6`) are all
  ancestors of `fq-work`, unreverted. Of the 107 core commits since, the suspect is `3ea63db762`
  (2026-11-23, for `5553001D`'s halos): linear targets <= 360x288 at 1x. `4B4E0034`'s 320x240 and
  160x120 targets share memory with each other and the 640x480 frames, which 1.0.2's landing order
  was made for at one scale; at 1x render scale the change does nothing (1x looks right). Also
  since: `14c50f1156` (B-spline reads of 1x targets, `NC_HLE_SMALLRT_FILTER=0`), `10442e6384`
  (`cpu_used` expiry, no switch). Asked: 2x with `env NC_HLE_HALFSCALE=0`.

## FQ's log (scratchpad `fq1/`): answered

- `4D530004`: faults down to 4–6k/s (from 40–150k/s) and gate waits small, but the seconds with
  3,500–4,100 forced report submits run at 23–27 fps (the decoder's "methods between" draws
  20–36 ms a frame); under ~500 submits, 30 fps. FQ had taken out `c3305bd19c`, whose benefit the
  faults had hidden in FP: put back (`cbbc05fcf0`).
- `4D530064`: 30 fps throughout, but the shadows wrong again. Cause (from the code): the access
  beside the page gave it back in the frame its test was pushed (nothing late), so the read in
  the next frame found it open. `ed0719473f`: at a FLIP_INCREMENT_WRITE the scout passes, a page
  open with reports of earlier frames unwritten is shut again (coh16k R3/R4). Not proven on the
  console that this is the whole cause: FR answers it.
- Insignia: NAT started with Insignia's DNS in each run; the dashboard ran (its menus, sounds);
  its second run sent 32 frames and got 10. The owner hasn't said how far sign-up got.
- The next log (`fr1/`, FQ): the Setup Assistant ran 40 s (18 frames out, 15 in) and left to the
  dashboard; the dashboard relaunched into `XODash\xonlinedash.xbe` (the online dashboard), which
  ran 9 minutes with 125 frames out and 203 in, no crash. Whether the account was made: ask.

## `4D530064`'s striped shadow (the owner's clip from FQ; FP the same)

- The clip (scratchpad `vid1/`): the shadow under a character is missing in most frames and,
  when drawn, is rows of thin dark dashes, not a soft patch. Present in FP too (gate on), so
  older than FQ: FR's frame-end re-shut is not expected to fix it (take it out if FR shows no
  benefit).
- Suspect, not proven: `03fe5000` bound as a 64x64 linear target (format 12, pitch 256) and a
  64x64 swizzled one (format 06, pitch 0), in FP's three logs and FQ's. The twin rule
  (`twin_take`) needs the same pitch: it never acted (0 "its twin" lines), so
  `HAKUX_HLE_PB_TWINS=0` changes nothing.
- Draw log from FQ (scratchpad `fr1/`, `h2.log`; settings 6x, SSAA, ANISO 16, TEXUP 2, PCF 3):
  each frame draws four shadows, each as: clear 580 (`02b1b000`, 128x128 pitch 512) white;
  9-13 silhouettes into 580; a blur quad into 581 (`02b2b000`) from 580; a blur quad back into
  580 from 581 (blending off); then 9-12 floor draws reading 580 with border addressing (border
  `00ffffff`) and multiplying the floor by it. After the four shadows, the bloom ping-pongs
  14 (`02b1b000` 160x120 pitch 640) and 15 (`02b31800`): the same memory as 580 and 581, as on
  the Xbox. The "rt upload" of 580 and 581 (memory into the image) comes once a frame, just
  before the clear of 580 and the blur quad into 581, so the bloom's bytes are drawn over. 580 and
  581 render at 1x (`surf_scale`: linear, at most 360x288; `NC_HLE_HALFSCALE=0` scales them).
- Ruled out by reading the code: shadow compare (580 is a colour format: `shadow_fmt` 0), PCF and
  aniso (not mipmapped), the rect clamp (`lin_rect`: the texture is the whole target),
  `target_part` (no target of pitch 512 before 580: the floor reads 580's image).
- The clip's bad frame: a band of thin vertical streaks from a straight edge, as from one row of
  an image stretched. Not found yet what gives that row. Asked the owner for A/Bs without a build
  (`env NC_HLE_HALFSCALE=0`; 1x and no anti-aliasing for `4D530064`; texture upscaling off).
- Cause found (FR's render-target dump, `HAKUX_HLE_RTDUMP_SWAPS=2400-2409` at 1x, scratchpad
  `rtd2/`): the 128x128 shadow image is right in every frame; the floor after its receiver draws
  is bare or striped. The receivers test EQUAL without writing depth and set ZCLAMP_EN (`zmm 10`);
  every depth-writing draw and 379 other EQUAL passes have it off. The rasterizer's clamp also
  turns off near/far clipping (RADV), so near-clipped floor triangles rasterize a step off. FS
  (`6d1b29a957`) leaves the clamp off for EQUAL passes that write no depth.
- `NC_HLE_HALFSCALE=0` (FR, scratchpad `hs0/`): the streaks stay, so 580/581 at 1x is not the
  cause. FR's frame-end re-shut acted once in the run.

## FQ's core fix (`b8eac0e231`)

On a 16 KiB host page the shut report page (`00060000` in both titles) closes its block, and the
titles' hot data at `00061000-00063fff` faulted on every access (40k–150k/s), emulated each time.
`hle_mem_stale_access_rw` now, for an access to a page that is not a shut report page, checks the
other 4 KiB pages of its host block: a shut report page there is taken as read (`rpt_access`:
it waits for an earlier frame's report as a read of it would, then unshuts it), and the block
opens. The gate itself stays (the owner saw `4D530064`'s shadows flicker at close range with
`HAKUX_HLE_PB_VISGATE=0`; NOVIS=1 broke the lighting and stayed under 20 fps).
Checked: `tests/coh16k/run.sh` R1 (this frame's report: 1 fault, then 0, no wait) and R2 (an
earlier frame's report written 5 ms later: 1 fault, a 5.3 ms wait, then 0) pass at 16 KiB and
4 KiB, fail with `HAKUX_HLE_RPT_BESIDE=0`; L1..L10 unchanged. Not checked: whether a title reads
its report right after the scout shuts it often enough that the earlier wait costs (the log's
gate waits line will say).

## FQ's front end (`0852aab`, also in FR)

- Insignia no longer greyed (`ogbox_settings.cpp`, `net=nat`, `dns=`).
- `online_mode`: "insignia" (default: on with the Insignia connection), "1", "0".
  `Settings::online()`; `coreArgs` adds `online` and drops `uncap`; `speedLimit()` 100.
  The core (`hakux_core.c`) pre-scans for `online`, drops `uncap`, `NC_SPEED=`, `trainer=`,
  `trainer_options=`, refuses live speed changes; `ogbox_patches_prepare` turns every XBE patch
  off; `ogbox_mods_prepare` turns mods (not game fixes) and cheats off. The front end skips the
  trainer.
- Settings > Network and shares: a warning row (Insignia without Online mode), "Sign up for
  Insignia" (three info rows) and "Open the Xbox dashboard" (library only; leaves the settings
  first so they are written). `docs/insignia.md` is the guide.
- PC tests all pass (front end type-checks). The UI tests' `network.png` doesn't draw the new rows.

## Build IE's review: left open

Found by the review of IE and not changed (risk or no evidence); each is a candidate for its own build.

- Same-drive data-folder move renames the parts before `storage.txt` is rewritten (`ogbox_storage.cpp`
  about line 960): a cut in that window leaves the old folder without its parts.
- The sync place's mark: a failed read is taken for "no mark" (`ogbox_saves.cpp` about line 934).
- `RingWriteOut` (`ps5_bootlog.cpp`) unlocks before `s_keeping` is set: a short window.
- `g_discInfoMutex` may be held on the UI thread across disc reads in `openMods` (unconfirmed).
- `readBootConfig` takes a missing image path with `=` in its first word as options.
- `mic_give`/`mic_user` races (`platform.c`); the trainers' roots snapshot; `find_named` has no
  visited guard; XPR format 0x11 has no decoder.
- Patch database statics read without the mutex from `coreArgs` (runs in the game's process, where
  no library threads run; unconfirmed).
- Checked and not bugs: the refused guest relaunch (the core has already stopped); the updater
  installing without a checksum when the release has none (deliberate); a cover fetch's 3xx taken
  as "has none" (deliberate, commented).
- Small dead items left: the `if (false && ...)` notice screen, `ST_COUNT`, `cardsSub`,
  `pshx_core_switching`/`switches`/`take_frame`, `pshakux_sandbox_tried`, `pad_readings`,
  `pad_light_bar`, `StoragePlace::usable`, `Removal::foundHere/foundThere`, the `/nfs/` and FTP
  branches in `syncPlaces`, `LocalProgress::test`, `m_began`, an always-false operand near the HUD's
  `trouble` test. Test-only, no front-end entry: `PS5Update::Reinstall` and `Cancel`, `outerMidstate`.
- **For the owner to decide** (template leftovers, large): the NIS class (~240 lines) and
  `third_party/nis`; the FTP share backend (~720 lines, never mounted); the host reference build
  (`platform_host.c`, `host-reference.sh`, `record-reel.sh`); the samples menu, launcher and
  `PS5_UI` blocks; unused vfs stdio functions and `ps5vfs_load_network_config`; the timing limiter;
  unused `OpticalFlowFG` debug members; unreferenced tools (`compare-run.py`, `contact-sheet.py`,
  `package-release.py`); `imgui_demo.cpp` in the build.

## Open tasks

- **Readable crash codes** (the owner's wish, 2026-12-30; nothing built): when a game or OGBox stops, a short code and the reason in plain words on the screen, for a photo in a report in place of the log. Today: a game that can't start has a sentence (`nc_hle_set_fatal`), one that stops in play only "The game stopped (see ogbox-boot.log)" (`ps5/src/core/hakux_core.c`), and after a crash of OGBox itself the next start says once that it happened (`crashNotice`, `ps5/src/ogbox_main.cpp`). Wanted: one code for each cause (start, savestate, GPU lost, an instruction or memory fault with the guest's address, KeBugCheck with its number, out of memory), the title ID and the build with it, the same code in the log, and a list of the codes in the repository.
- **Stand-in kinds known before a title's first start**: built (`860b8642ad`), tested in JT; extended by `c9c6d4fb1a` (section "Build JU").

- **Firmware 14.xx: games don't start** (**on `main`** since 2026-12-28, the owner's word, a tester has since said a 1.1.8 test build works on 14.23, and a log shows a game starting there; logs from 14.10 show a game starting there; version 1.1.8, no release; without `4B4E001F.1`'s mod, which the owner tests longer): both fixes in build JQ (section "Build JP"). On 14.10 a game starts, but leaves because its save folder can't be written (section "Build JP"): solved: build JR plays there, in 1.1.8.
- **`4B4E001F.1`'s four mods are confirmed** by the owner and on `main` (sections "`4B4E001F.1`"). Open: a build for the message that names the games (section "Games named where OGBox announces new mods").
- **Release 1.1.7 is published** (the owner, 2026-12-27): tag `v1.1.7` on `df88583feddd`, the ZIP and its `.sha256` only. Read back: the downloaded ZIP is ours byte for byte, the release check passes on it, the body is `docs/releases/v1.1.7.md` as committed, no game named; #69 and #72 are closed. The commit on `main` is `df88583feddd` (on `b9975e9`, one commit, merged into the work branch; **pushed to `main`**), core `tiers20` = `44dd5558d3` (pushed). `dist/release-v1.1.7/OGBox-v1.1.7.zip` was built from it, clean: identity `1ffe23697192c7fe`, SHA-256 `e5921ed0e1fae4abc31443425bfa9f9daef387f8dd47f650a12249864133283f`, 348 entries, the release check passes. Notes: `docs/releases/v1.1.7.md`.
- **Builds IZ, JA and JB are confirmed** by the owner (section "Build JB").
- **Build JG is confirmed** by the owner.
- **Release 1.1.5 is published** (the owner, 2026-12-25): tag `v1.1.5` on `a7cb263ac9a4`, the ZIP and its `.sha256` only. Read back: the downloaded ZIP's SHA-256 is ours (`e58661819dd69c59fcc9b7379b07858b1b0ab5ec83a3932a160a3ebe0ed9ea70`), 332 entries, identity `37e4ea734b0f15a9`; the body is `docs/releases/v1.1.5.md` as committed. The build of `9797b465f104` (`dist/release-v1.1.5-old-9797b46/`) was never published.
- **#65: titles stay at the loading screen at 60 Hz** (the default; 1.1.0 to 1.1.5): fixed, section "Build JH"; **confirmed** by the owner at 60 Hz and by the reporter. The issue is closed.
- **#67: invert a stick left and right** (section "Build JI"): **confirmed** by the owner; in 1.1.6. The issue is open: the owner closes it.
- **#72: `4541007D.2`, debris on the street flips between dark and white**, and at times the whole street is gone for a frame: both causes found and fixed in the core, in build JL (section "Build JL"). **The debris is confirmed fixed on the console** (build JM); on `main`. In 1.1.7; the issue is closed.
  - The earlier reading (fixed-function draws, their lights) was wrong: the planks are drawn by a vertex program, and the carried fog, noted then as a fault of its own, was the cause.
- **`4541007D.2`: slow at 4x, soft picture**: a core fix and a mod, in build JN (section "Build JN"). The mod is confirmed and on `main`. The core fix (`f940679`) is not on `main`: at 4x the title still fell to about 32 fps; build JO goes on (section "Build JO"). **Confirmed on the console with JO.**
- **`4541007D.2`: 30/31 fps without mods, 60 fps, 16:9**: three mods (section "`4541007D.2`: mods for a steady 30 and 60 fps, and 16:9"). **Confirmed**; on `main`.
- **`4541007D.2`: lights through the walls**: fixed in the core, in build JM (section "Build JM"). **Confirmed on the console with build JM**; on `main`.
- **`4D570002.1`: black bar at the right**: fixed in the core, in build JL (section "Build JL"). **Confirmed on the console with build JL**; on `main`.
- **`43430001.1`: no shadow under the characters**: fixed in the core, in build JL (section "Build JL"). **Confirmed on the console with build JL**; on `main`.
- **A pbkit program hangs at its start about once in 100 runs** (PC, the mesh test program; 2 of 150 with core `4b8fab61cf`, 1 of 150 with `dec3934ddf`, so older than JL): it polls the pusher's cache status (`0xFD003214` bit 4, `0xFD003220`) after its first commands and never sees it empty. Not looked into; no title is known to do this.
- **#69: `4D4A0009` freezes when Start skips a cutscene**: fixed in build JJ (section "Build JJ"), **confirmed** by the owner; on `main` with 1.1.7, released. The issue is closed.
- **#71: pixel art of `43430008` is upscaled late** (texture upscaling; read only): a texture is upscaled only after 60 unchanged frames (`HLE_TEXUP_STABLE`), pixel art too, which explains the report; no log confirms it. A shorter wait for pixel art alone would answer it. The owner put it off.
- **Release 1.1.6 is published** (the owner, 2026-12-26): tag `v1.1.6` on `b192948618ac` (#66, then #68 with #67's sticks), the ZIP and its `.sha256` only. Read back: the downloaded ZIP's SHA-256 is ours (`3778c98232a76d03ba2235de9170d7a0ebdcc48bf306048c920bcb862213f079`), the body is `docs/releases/v1.1.6.md` as committed. Release build identity `7de856550385931e`; core `tiers19` = `d4544e4898` (pushed). The build of `9dccd056b245` (`dist/release-v1.1.6-old-9dccd05/`) was never published.
- **Builds JF, JE and JD are confirmed** by the owner with JF's console run.
- **Build IY ran on the console** with no harm reported (section "Build IZ"); its 25 items are in section "Build IY". One that shows harm later is taken out again. Which one bettered the contrast is open. Left from the list: blending on surface formats 6 and 7.
- **Future proofing counts:** a proven difference from the console may go on the todo list with no title known to need it, if the fix is small and leaves the titles that work unchanged.
- **#44: games start in English whatever the language chosen** (AlexHL94; two multi-language
  USA/Europe discs of one series; not replied to, the owner's
  word). No log. Two causes found in the code, either enough:
  1. Settings > Console > Language **Auto is English** (`ogbox_settings.cpp` coreArgs: `lang=1`
     unless a language is chosen); it does not follow the PS5's system language. If the reporter
     changed the PS5's language, the games got English.
  2. **A disc for several regions boots as North America** (core `native/kernel/xbe_load`/`ex.c`:
     `k->game_region = region & 1 ? 1 : ...` from the XBE certificate). A USA/Europe XBE gets the NA
     region and NTSC AV region; a game that offers its European languages only on a European console
     shows English for German or Italian even with the EEPROM language set (as a US Xbox would).
  Proposed fix (not built): Auto follows the PS5's language (`sceSystemServiceParamGetInt`, LANG);
  and when the XBE allows several regions, the one matching the language (Europe for de/fr/es/it/pt,
  Japan for ja) with the AV region PAL 60 Hz where the video setting has 60 Hz. Risk: a PAL region may
  run a game at 50 Hz where it doesn't honour PAL60; a test build should check a few USA/Europe discs.

- **The guest's XBE switch in process** (the owner asked for it, 2026-12-08: the relaunch drops
  120 Hz and costs 1.9-2.9 s of black, GT). Surveyed; the plan and the map of what the core keeps
  for one run: `docs/dev/xbe-switch-in-process.md`. **Built: test build GU** (section "Build GU");
  its log shows 6 switches in process, none failed; waiting on the owner's word.
- **#34's new comment: `4D530064 v3` doesn't go on after mission 5's end** (the reporter, 1.0.7
  `67fef0e`, identity `435f2810132f0d0d`, 4x, no mods or patches; log `7ed77b21`, 57,042 lines, one
  run of 3,690 s started from a state). Read with scripts, not replied to (the owner's word):
  - The emulator stayed healthy: 30 fps the whole hour; no error, failed read or refused call; all
    126,674 reads completed; one 508 ms hang at 1807 s (a pipeline compile).
  - At ~1807 s the game opened its profile, looked for `launch.txt` (not on the disc, as usual) and
    opened the next mission's `maps\04a_gasgiant.map`; its copy to the cache drives was written
    behind the game by 2154 s (320 MiB written, 0-1 MiB held). No file was opened after it.
  - From ~3626 s (the mission's end) the game sits in a steady low state and never leaves it:
    kernel calls ~2,300 -> ~950 a second, system ops ~30,000 -> 6,000, sound voices down to 7 2D
    and ~20 multipass, its GPU work a steady 42 ms a second (was 50-90), 370 draws a frame, a frame
    flipped 117 ms late every few frames. The main thread's loop at `0012b336`-`0012b342` is its
    usual frame wait (busiest the whole hour), not a hang. Reads go on at ~4 a second.
  - Not found: what the game waits for. The log has no file opens, read details or the game's
    state at the end (the read log and the open log stop logging after their first lines; the
    hang probe only fires on a stalled frame). The reporter's state saved at the blank screen
    reproduces it, and is the evidence to ask for, with a log from 1.0.8.
  - With the owner's `default.xbe` (CRC-32 `302E6C4F`, the log's; scratchpad `h2xbe/`, not in any
    repository): the busy loop is the vblank wait (spins on the 64-bit vblank count at `0x485AB0`,
    `0x12b330`); `d:\launch.txt` is read by a developer start-up check (`0x138f10`). So 1807 s is
    Metropolis's start: the game opens the next level's map and copies it to its cache drive in the
    background (the game's streaming), through the cache drives' write-back (`wback.c`). At the level's end
    (3626 s) it loads that copy through handles already open, which is why no open shows.
  - Suspect, not shown: the next map's cached copy as the game reads it back (the write-back's held
    bytes, or a state's copy-back of the cache drives: this run began from a state, `18 files on the
    drives as saved, 728.1 MiB copied back`). It fits the blank save reproducing it (a state carries
    the cache drives). Against it: no error anywhere, the copy written with 0-1 MiB held. A 1.0.8 log
    of loading the blank save logs each handle's first reads after the load (`read log`): which cache
    file and offsets the game reads while stuck; then compare that copy against the disc's map.
- `4D530004` (#33) and `4D530064` (#34): FQ answers them if the fix holds 30 fps with the gate on.
- #32 FPS counter in the quick menu: in FP and FQ; awaits the owner's word.

## Waiting on others

- Chihiro plan: the owner's approval.
- `4D570029` report: the reporter's full log with "Always written".
- `4541007B` menu blur: a screenshot and a log.

## `42530007`: the sound library's effect data written out of RAM

The owner's log (`4e316fa4`, build IS, identity `eaddcff417d758cd`; the XBE and the log in the scratchpad, `coc/in`, never in the repository): settings scale 4, texture upscaling 6x, MSAA 4x, full DSP (`NC_APU_DSP=1`, Sound mixing as the game has it), 64 MiB. 1.7 s after the core starts, right after the game reads its own DSP image `\Sound\bin\cocdspcombined.bin` (22872 bytes, into `83695014`), the run ends: `seh: t8 access violation at 001d25a2, writing 08542904`, no handler; no frame drawn.

What the XBE shows (static, from its DSOUND section; nothing built or run):
- `001d25a2` is `rep movsl` in a copy helper (`1d2588`, thiscall): destination = `*(obj->0x10)` + an offset. Here that base is `836d4000` and the offset `84e6e904` (both from the fault's registers and stack).
- The caller `1cccba` is reached from `1c8bd0`, a 5-argument DirectSound method (by its shape SetEffectData): offset = the effect's state address (effect map entry +8) + 4 x `[base+0x804]` + `0x17d0618` + the caller's offset. At the fault the state address is `8369e2b4`.
- The effect map is relocated once when the image is loaded (`1cc9b4`, at `1ccab2`..`1ccaed`): +0 code += ..., +8 state += 4 x (`ffa0be7a` - `[base+0x804]`) (= `fe82f9e8` - 4n), +0x10 Y += `fe836000`, +0x18 scratch += ... - `0xc000`. So SetEffectData's write lands at base + the file's state offset + its offset, if `[base+0x804]` (n, copied from the image file's header at +0x804, `1ccc4f`) is the same at both times.
- The relocated state `8369e2b4` gives file state - 4n = `84e6e8cc`: not a small offset. So either the image's header or effect map in `base` (`836d4000`, DSound's copy of the image: header at +0x800, then from +0x818) was not what the file holds when the map was relocated, or n changed between the two. Something other than DSound may write into that copy: the full-DSP GP program's DMA into system memory is the first suspect.

Sound mixing **Fast** (`NC_APU_DSP=0`) tried on 1.1.3's release (log `6ea5a168`, identity `48a8f501107073df`): the same fault at the same addresses, the same registers and stack, the same disc reads. So it is not the DSP emulation, and it is the same every run.

Read again with that: the stack shows the effect entry SetEffectData found (`1ccb29`'s out value, in its first argument's slot) is `8369e2ac`, and its +8 holds `8369e2b4`, its own address: an empty list head, not an effect's state address. So the effect table DSound copied (`1ccb00`, into a block from `1cbe7e`: the game-supplied heap through `1ced44` when `[1e7034]` is set, else the pool with the tag `DSob`) holds another object's fields by then: the block was handed out twice, or freed and reused, or written over. The next step needs a diagnostic build (the owner asked for none yet): log `1cbe7e`'s and the kernel pool's blocks around the image load, and who writes the table's range after `1ccb00`.

**IT's log (`280baad8`, identity `0085d86718b72393`):** every probe placed; the disc an XDVDFS image (from 0) on an SMB share. The DSP image is read whole (22872 bytes) into a pool block (`83695010`, `ExAllocatePoolWithTag` 0x595c, tag `DSda`); the library copies it to its image memory `X` = `836d4000` (`1ccc86`: 0x5140 bytes from +0x818). At the map's relocation (`1cc9dd`) the map is at `X`+0x818, so `[X+0x804]` + `[X+0x80c]` = 0, and the table it then allocates is 0xc bytes (`ExAllocatePoolWithTag` from `1ccc9b`, tag `DSob`, `8369e260`): a count of **0 effects** (the copy at `1ccb03`: 8 bytes). SetEffectData then asks for effect **6** (`1ccce8`: entry `8369e32c` = the table + 8 + 6 x 32, `[X+0x804]` 0, the state 0); `1ccb29`'s check is `index <= count - 1`, unsigned, so with 0 effects every index passes and the entry is the pool's next blocks (the word at `8369e2b4` is its own address by then: a list head). The image's own free (`ExFreePool 83695010`) comes after. No store into the watched bytes was logged.

So the image the library parsed says it has no effects, where the game uses at least 7: the bytes at the file's +0x804, +0x80c and the map at +0x818 + 4 x (their sum) as read were zero. Either the file on this disc holds that (a bad dump), or the core's read of it gave zeros past its first 2048 bytes (the read logs only the first 8 bytes: `00000800 2ff71600`). The file itself (`\Sound\bin\cocdspcombined.bin`, 22872 bytes) tells which: asked of the owner.

**Answered: the disc image is damaged, not the emulator.** The owner sent the five files of the disc's `Sound\bin` (copies in the scratchpad, `coc/files`; never in the repository). `CoCDSPCombined.bin`'s first 2048 bytes are an XDVDFS directory table, the folder's own: its five entries (`CoCDSPCombined.bin` at sector `0x16f72f`, 22872 bytes; `CoCDSPEffect.bin` `0x16f73b`, `CoCDSPEffectDH.bin` `0x16f744`, `CoCDSPEffectDH_.bin` `0x16f74d`, `dsstdfx.bin` `0x16f757`), padded with `ff`. So the table and the file share sector `0x16f72f`: the table was written over the file's first sector when this image was made. The core read the same bytes (its log's `00000800 2ff71600` are the table's first entry). The real file's first sector is not in the image. Nothing for OGBox to fix; a dump that matches Redump is the remedy. IT's switches taken out again (a revert of `1d0ad16`).
