# The changes Crux2's RADV carries, on Mesa main (27.0-devel)

`CRUX2_MESA_PATCHES=ps5/patches/mesa-27 ps5/tools/build-radv-crux2.sh` applies these, in order, to
PS5 Mesa at the revision PS5_Vulkan pins, and builds the archive Crux2 links
(`.deps/native/radv-crux2` in PS5_Vulkan). Without the variable the script uses `ps5/patches/mesa`
(Mesa 26.2.5), as before. Applied to the pin, they give the tree of branch `crux2-radv-27` in
PS5_Mesa (its merge commit `7d698f21d65`, on branch `crux2-radv-27b`; the merge of 2026-10-23, `ebe30d18aca`, is on `crux2-radv-27`).

| Patch | From | What it does |
| --- | --- | --- |
| `0001` to `0011` | Crux2, PS5CEMU-HAR | The same files as in `ps5/patches/mesa` (see its README): they apply to the pin before the merge |
| `0012-mesa-27.0-devel` | [Mesa](https://gitlab.freedesktop.org/mesa/mesa) main at `0618bfe0ffb` (2026-10-31, 27.0.0-devel; MIT), merged by Crux2 | Mesa's development branch merged into the PS5 RADV, in place of the 26.2.4/26.2.5 merge (which it contains). Files the PS5 port never changed are main's as they are; the PS5 changes are merged onto main with both kept. The PS5 winsys follows main's interfaces: buffers are zeroed when created (main dropped `RADEON_FLAG_ZERO_VRAM` and relies on the kernel clearing memory), CP DMA headers are tracked per chunk, and emulated task shaders stay enabled. The merge commit's message lists every conflict and its resolution |
| `0013-disk-cache-index-without-map-fixed` | Crux2 | As in `ps5/patches/mesa`: the shader cache's index is mapped where the system chooses when a reserved range (MAP_FIXED) is refused |
| `0014-radv-ps5-gfx101-hardware-workarounds` | Crux2 | The GPU keeps GC 10.1.3's shader core and fixed-function bugs under its GFX10.3 identity, so Mesa's GFX10-only workarounds are applied to it too: ACO's GFX10.1 hazard mitigations (VMEMtoScalarWrite, VcmpxPermlane, VcmpxExecWAR, SMEMtoVectorWrite, LdsBranchVmemWAR, NSAToVMEM waits, the 0x3f branch fix, NSA at most 5 addresses and out of hard clauses, no negative unaligned scratch offsets, no `s_inst_prefetch`, the NGG barrier before GS_ALLOC_REQ) through a new `ac_compiler_info.has_gfx101_hazards`, GFX10's late-alloc limits (LATE_ALLOC_GS at most 64, CU2-CU3 kept out), and the bug flags `has_ngg_fully_culled_bug`, `has_htile_stencil_mipmap_bug`, `has_zero_index_buffer_bug` and `has_two_planes_iterate256_bug`. Instruction selection and register programming stay GFX10.3's. `RADV_PS5_GFX101_WORKAROUNDS=0` turns them off (on by default); each device logs `radv/ps5: GFX10.1 hardware workarounds on/off`. The memory clock is reported as 875 MHz, 448 GB/s (it was 896) |
| `0015-wsi-videoout-119.88-Hz-on-a-VRR-display` | PSFlyCast (Press5elect), as it is | After the high-frame-rate mode is taken, a VRR display with nothing flipped yet refreshes at the 48 Hz floor of its window (about 20.8 ms); the settle check took that for a display still at 60 Hz and restored 59.94 Hz. A period of 19.5-22.5 ms is now 119.88 Hz on a VRR display, and `PS5_VIDEOOUT_59HZ` keeps a title at 59.94 Hz whatever `param.json` declares. Each outcome is logged (`wsi/videoout: 119.88 Hz selected ...`) |
| `0016-wsi-videoout-variable-refresh-on-request` | PSFlyCast (Press5elect), as it is | With `PS5_VIDEOOUT_VRR=1` before the first Vulkan call, the output is asked to leave its fixed rate once 119.88 Hz is configured; the variable then reads `on` or `refused`, and a refusal configures the mode again as it was |
| `0017-wsi-videoout-variable-refresh-found-at-run-time` | Crux2 | `sceVideoOutVrrUnpegFromFixedRate` (0016) is not exported by every firmware, and a title importing it would not start there: the driver calls a weak hook, `ps5_title_videoout_vrr_unpeg`, which Crux2 answers after looking the function up by its NID (`T4ucGB8CsnM`); without it variable refresh is refused |

`0012` is a binary-safe `git diff --binary` from the pin with `0001`-`0011` to the merged tree
without `0013`, about 59 MB. It is plain text that `git apply --index` takes; the build script
commits it as `Crux2: 0012-mesa-27.0-devel`.

What main brings for the console's GPU (GFX10.3, NGG) since 26.2, among about 620 RADV, 60 ACO
and 200 common AMD commits: cheaper draw calls (vertex, task/mesh and compute user SGPRs emitted
before the barrier, PS inputs and VGT state precomputed per shader, per-draw helpers and user SGPR
lookups inlined, depth bias and line stipple registers emitted only when needed); fewer cache
flushes and waits (queries no longer wait per query nor invalidate L2/VMEM after writes,
ACQUIRE_MEM in ME, L2 metadata flushed only when dirty, CS_PARTIAL_FLUSH dropped with CB/DB
timestamp events on GFX10+); HTILE fixes (HiZ range reset after decompression, layer ranges,
fills instead of read-modify-write shaders, VMEM invalidation before HTILE passes, Z copy fixups)
and DCC fixes (cleared-image compression state, decompression order in copies); mrtz exported in
the PS epilog; the SMEM cache line size used for uploads; and addrlib 10.9.

Mesa's licences apply to all of them (the PS5 winsys is MIT, like the code around it;
PS5CEMU-HAR's patches are published under GPL-3.0). Crux2's own changes: Crux2 by Press5elect.

OGBox 0.0.9 adds `0019-wsi-videoout-HDR10-framebuffers-on-request.patch` (OGBox's, after
[VLC for PS5](https://github.com/ZiZc3/VLC)'s `patches/mesa/0001-videoout-hdr10.patch`, GPL-3.0
like VLC for PS5; the WSI code it changes is MIT). `wsi_videoout_set_hdr10(1)` retypes every registered set of
framebuffers in place as HDR10 (pixel format `0x8100070400000000`: 10:10:10:2 in the buffers' B, G, R
order, BT.2020, PQ), and `(0)` back to SDR; a set registered later follows, or every set goes back to
SDR (`wsi_videoout_hdr10()` says which). `wsi_videoout_output_range()` reads the output's dynamic
range (1 SDR, 2 HDR). `sceVideoOutSubmitChangeBufferAttribute2` and `sceVideoOutGetOutputStatus` are
reached through weak hooks the title answers after looking them up by NID (`HuViW4HnrOw`,
`utPrVdxio-8`), as 0017 does. VideoOut takes the HDR10 type only from a title whose `param.json`
attribute carries `0x20000000` (`0x80290003` without it).

OGBox 0.1.28 adds `0018-radv-ps5-back-a-large-buffer-with-several-direct-memory-ranges.patch`:
PS5_Mesa's own commit 53cc83ff82b (Mihawk, newer than PS5_Vulkan's pin), with its one conflict
against `0001-diagnostic-breadcrumbs` merged (the breadcrumb kept before the fallback). A large
GPU buffer is backed by several direct-memory ranges when no single free range is big enough.

OGBox 1.0.5 adds three of Crux2's later patches, as they are (Crux2 `d47b51b`, v1.0.25; Crux2 by
Press5elect), applied after `0019`:
- `0021-ps5-stream-zero.patch`: with `RADV_PS5_STREAM_ZERO=1` (read once; off by default, which is
  the code as it was) a new buffer is zeroed with AVX2 non-temporal stores and one SFENCE instead
  of `memset` and a cache flush. OGBox sets it from Settings > Advanced > Diagnostics > Fast buffer
  clearing, before the first Vulkan call (`ps5/src/ogbox_display.cpp`).
- `0022-wsi-videoout-acquire-wait-statistics.patch`: counts the title's acquires, those that
  waited and why (a vblank, the GPU, a full queue, images all held), with their time;
  `wsi_videoout_take_wait_stats` hands them over. OGBox logs them every 10 s in a game
  (`presenter: acquire: ...`). Nothing changes in what the driver does.
- `0024-ps5-zombies-freed-before-allocating.patch`: a destroyed buffer's memory, kept until the GPU
  has run what was submitted before, is freed before each allocation, and when an allocation fails
  with such memory left the GPU is waited for (up to 2 s) and it is tried once more. Always on.
- `0026-wsi-videoout-open-timed.patch`: the video-out open, the 119.88 Hz configure and the
  settle loop log their times (`wsi/videoout: ... ms`). Nothing else changes. (Test build GT also
  skipped the configure when OGBox started itself again with the output still at 119.88 Hz: the
  console's log showed the output back at 59.94 Hz at every start, so that was taken out.)
- `0027-ps5-completed-not-ahead-of-the-gpu.patch`: the marker the GPU writes is read before the last
  submitted number. Read after it, with another thread submitting in between, "completed" could run
  2^32 ahead for good, and no wait waited any more (Cemu-PS5's 0039). Always on.
- `0028-ps5-waits-end-soon-after-the-gpu.patch`: a wait past 1.5 ms sleeps a sixteenth of the time
  waited, 50 us to 1 ms, where it slept 1 ms each time (Cemu-PS5's 0005). `RADV_PS5_WAIT_SLEEP_US`
  is the longest sleep.
- `0029-ps5-agc-on-its-own-thread.patch`: `sceAgcDriverSubmitDcb` is called by a thread of its own
  (Cemu-PS5's 0031). `RADV_PS5_SUBMIT_THREAD=0` calls it in place.

Crux2's `0023-ps5-top-down-direct-memory.patch` is not taken: it changes the same allocation code
as `0018` and does not apply over it. Crux2's `0020` is OGBox's `0019` (the same content).

OGBox 1.0.5 adds `0025-mesa-main-2026-11-20-and-later-fixes.patch`, applied last: Mesa main merged
into the tree the patches before it give, up to `05eb1dc97c0` (2026-11-20, the commit before
upstream moved RADV's pipeline and shader code into new files), and 20 later upstream fixes picked
one by one (up to `afec8ff3038`, 2026-11-28). It is a `git diff --binary` from that tree to branch
`ogbox-radv-main` at `60b479e941f` of the working PS5_Mesa tree (the merge commit `8d28844e4e4`
lists each of the 16 conflicts and its resolution). Mesa's licences apply (MIT); OGBox's part is
the merge.
- Brought by main since `0618bfe0ffb`: the rewrite of clear synchronisation and its later fix
  (`545c8f6`, `334b1c9`), DCC and HTILE hazard fixes, binning fixes on GFX9/GFX10, fragment shaders
  through `ac_nir_lower_ps_early`, the push-constant and descriptor binding rework, ACO's scheduler
  and multiply work, and the per-device shader cache for PS epilogs enabled reliably (`108edde`).
- Adapted for the PS5's GPU: ACO no longer uses the null SGPR as a destination when
  `has_gfx101_hazards` is set (upstream's `2fb9fc1` does that below GFX10.3 only; Crux2's refresh of
  2026-11-15, which hung at a game's first start, had the change this fixes and not the fix).
- The fixes picked after the merge target: 6c2135a, af38c52, f667287, cd330a0, 3c11538, c5ef4bd,
  39b0570, c950b8d, 108edde, 334b1c9, b5578b0, 7918498, 9f70fb8, 6b330ab, 5c09eb5, 76c1e74, a94bb9e,
  3d0dc4e, dcf1989, c9a08fb.
- Left out of the patch: upstream's removal of 1,175 test models under
  `src/gallium/targets/teflon/tests/models` (112 MiB of binary diff; nothing RADV builds), so those
  files stay in the tree.
- Known differences in what the GPU is told (see `docs/dev/open-work.md`): compute units per shader
  array read 9 from the winsys's bitmap where the old formula gave 8 (NGG late alloc 36 waves, was
  32).

