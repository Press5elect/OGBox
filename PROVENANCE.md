# OGBox Source Provenance

OGBox is developed by Press5elect.

Repository: https://github.com/Press5elect/OGBox

This record is current to OGBox 1.1.9.

## The OGBox-specific PS5 work

The following components contain OGBox's own PS5 implementation work, written by Press5elect:

- **Native CPU backend**: `native/cpu/cpu_native.c` and `native/cpu/codepatch.c` in the hakuX tree
  (`Press5elect/hakux-native`: branch `ps5-native`, `tiers3` for 1.0.0's work, `tiers5` for
  1.0.1's, `tiers6` for 1.0.2's, `tiers7` for 1.0.3's, `tiers8` for 1.0.4's and 1.0.5's, `tiers9` for 1.0.6's, `tiers10` for 1.0.7's, `tiers11` for 1.0.8's, `tiers12` for 1.0.9's, `tiers13` for 1.1.0's, `tiers14` for 1.1.1's, `tiers15` for 1.1.2's, `tiers16` for 1.1.3's, `tiers17` for 1.1.4's, `tiers18` for 1.1.5's, `tiers19` for 1.1.6's, `tiers20` for 1.1.7's, `tiers21` for 1.1.8's and `tiers22` for 1.1.9's), with the
  PS5 half of the CPU in `ps5/patches/hakux/ps5.patch`.
- **PS5 kernel-call integration**: the gate between the Xbox's kernel calls and the emulator's kernel
  (`hw/xbox/hle/core/`, `native/kernel/`), and the platform layer in `ps5/src/platform/`.
- **Host and guest memory management**: the host-page mapping and the guest memory windows
  (`native/cpu/vmhost.c` and the memory code of `ps5/patches/hakux/ps5.patch`).
- **Signal handling**: the crash and fault handlers, including the fault-once MMIO patching
  (`ps5/src/platform/ps5_crash.cpp` and the signal code of `cpu_native.c`).
- **Graphics and texture tracking**: the presenter and its shaders (`ps5/src/ogbox_main.cpp`,
  `shaders/glsl/ogbox/`), and the texture and surface tracking of the HLE GPU in the patch.
- **Frame generation in the presenter** (0.0.7): its integration and pacing on OGBox's presenter
  (`ps5/src/ogbox_framegen.cpp`, `ogbox_framegen.h`, the frame ring and the picture's hand-over in
  `ogbox_main.cpp`), and its host test (`ps5/tests/framegen-ogbox/`). The methods themselves are
  Crux2's (also by Press5elect) and third parties' (below).
- **Display modes** (0.0.7): the 120 Hz and variable refresh requests (`ps5/src/ogbox_display.cpp`).
- **Settings in a running game and the quick menu** (0.0.7): live settings, Apply Changes Now
  (a state saved and the game restarted from it), the quick menu's chosen entries and order, and
  settings written as the menus close (`ps5/src/ogbox_main.cpp`, `ps5/src/ogbox_settings.cpp`).
- **The boot log kept in memory** (0.0.7): written only when something goes wrong
  (`ps5/src/platform/ps5_bootlog.cpp`, on Crux2's and Kelvin's platform code).
- **The start screen** (0.0.7): the logo's fade and light sweep (`shaders/glsl/ogbox/logo.frag`).
- **Disc images and extracted games** (0.0.8), in hakuX-native and `ps5/patches/hakux/ps5.patch`:
  - CSO and CCI images, and images split in parts, in hakuX's disc reader (`native/core/pack.c`);
  - an extracted game's folder read as a disc, with any `.xbe` started from it
    (`native/core/folder.c`);
  - their host test (`tests/hle/test_disc_images.c`).
- **Saves kept in sync** (0.0.8) with a network share or a USB drive, both ways
  (`ps5/src/ogbox_save_sync.cpp`, `ogbox_save_sync.h`), after Crux2's memory-card sync (also by
  Press5elect), with its host test (`ps5/tests/savesync/`).
- **Picture options** (1.0.0):
  - Quincunx, Debanding, the CRT look and SSAA's Sharp (Lanczos) down-sampling
    (`shaders/glsl/ogbox/quincunx.frag`, `deband.frag`, `crt.frag`, `ssaa.frag`);
  - Brightness, Contrast and Colour per game (`adjust.frag`);
  - HDR output and its test screen (`hdr.frag`), with the HDR host test (`ps5/tests/hdr-ogbox/`);
  - the Mesa patch `ps5/patches/mesa-27/0019-wsi-videoout-HDR10-framebuffers-on-request.patch`,
    whose way of switching the framebuffers to HDR10 follows VLC for PS5's (below);
  - Texture sharpness (`NC_HLE_LODBIAS` in hakuX's Vulkan backend) and internal resolutions up to
    12x;
  - the presenter's side of all of these, in `ps5/src/ogbox_main.cpp`.
- **The startup video** (1.0.0): the video and its sound, made from the sources in
  `ps5/art/intro/src/`, and its player (`ps5/src/ogbox_intro.cpp`).
- **Writes to the disk** (1.0.0):
  - a cache drive's writes held in memory and written behind the game (`native/kernel/wback.c` in
    hakuX-native);
  - what is still on its way to the disk (`nc_io_pending` in hakuX-native, `pshx_core_writes` in
    `ps5/src/core/hakux_core.c`), whether the game is in the middle of its save (1.1.8:
    `nc_io_saving`, `pshx_core_saving`), and the safe exit that waits for it with a bar
    (`ogbox_main.cpp`);
  - save states' files sharing one descriptor a file (`native/kernel/io.c`);
  - the data folder's USB drive recommendation (`ps5/src/ogbox_storage.cpp`).
- **Fixes in hakuX's GPU and kernel** (1.0.0), in hakuX-native and the patch:
  - exact depth for a primitive clipped at the eye (`hw/xbox/hle/shader/ff_gen.c`, `psh.c`,
    `vsh.c`), tested in `tests/hle/test_vsh.c` and `test_psh.c`;
  - the scanline register counting the video mode's lines (`native/dev/nv2a.c`);
  - a fetch from an address with nothing there stopped as the game's fault (`native/core/mmio.c`);
  - textures sampled from render targets of other sizes and layouts;
  - the kernel functions and corrections measured against Cxbx-Reloaded's kernel test suite that
    are not hakuX-lr's (below), such as Latin-1 case (`native/kernel/rtl.c`, `rtl_case.h`).
- **Fixes in hakuX's GPU** (1.0.1), in hakuX-native and the patch:
  - shadow volumes that count in the stencil buffer without writing depth (z-pass) drawn with the
    rasterizer's depth, not exact depth's (`hw/xbox/hle/vk/draw.c`);
  - exact depth keeping the game's own depth only for primitives at one depth, the rasterizer's
    for the rest (`hw/xbox/hle/shader/ff.h`), tested in `tests/hle/test_psh.c`;
  - the draw log's stencil, cull and blend state, and the stencil probe (`HAKUX_HLE_PROBE_STENCIL`).
- **The hard disk's size** (1.0.1): the data drive's size, automatic or set
  (`native/kernel/io.c` in hakuX-native), and Settings > Xbox > Hard disk size
  (`ps5/src/ogbox_settings.cpp`).
- **Texture packs** (1.0.2): texture dumps and replacements keyed by a hash of each texture's
  contents, size, format and mip levels, with DDS for compressed textures and PNG for the rest,
  replacements at 1 to 8 times the size, and one shared GPU image a replacement
  (`hw/xbox/hle/tex/texpack.c`, `hw/xbox/hle/pb/pbres.c` and `hw/xbox/hle/vk/draw.c` in
  hakuX-native); Settings > Picture > Textures (`ps5/src/ogbox_settings.cpp`, `ogbox_main.cpp`,
  the PNG codec in `ogbox_library.cpp`).
- **The game's own sound mix** (1.0.2): the GP's output as the mix, with a fall-back to the fast mix
  when the game's program stays silent (`native/dev/apu/` in hakuX-native), and Settings > Advanced
  > Sound mixing.
- **Fixes in hakuX's GPU and kernel** (1.0.2), in hakuX-native and the patch:
  - a `BEGIN` while a draw is open keeps the draw (`hw/xbox/hle/pb/pbdraw.c`), found by reading
    one game's renderers;
  - a refused rename of a file still being written or closed waits and tries again
    (`native/kernel/io.c`);
  - render targets that share memory (`hw/xbox/hle/pb/pbdraw.c`): only the memory's last writer
    lands, images land and are taken in in the order drawn, a draw sampling memory a newer image
    lies over has that image land first, and a landing under a target drawn over since leaves
    that target's image the newer; with the PC tests `tests/coh16k` and `tests/cohalias`, a model
    of the console's memory;
  - a swizzled target's surface clip is the scissor of the draws into it, as for a linear one;
  - the panel's period taken again from the median of the vsync gaps when its first estimate was
    wrong (`native/dev/nv2a.c`); 1.1.6 (`tiers19`): also when that estimate is a whole fraction of the
    period, with a limit on how long a frame is held, and the PC test `tests/refresh`;
  - diagnostics: the vertex-program log and the per-frame draw census (`HAKUX_HLE_VSHLOG`,
    `HAKUX_HLE_CENSUS`).
- **Settings changed while a game runs** (1.1.5), in hakuX-native `tiers18` and the patch
  (`hw/xbox/hle/live.c`, `native/core/options.c` `nc_option_live`), and which ones need a start
  (`ps5/src/ogbox_settings.cpp` `restartNeeded`); Quick setup's presets.
- **Lines at the edges of tiles** (1.1.5), in hakuX-native `tiers18` and the patch: point-sampled
  coordinates kept inside their triangle with MSAA and in mirrored tiles, the screen's first column
  with MSAA, xBRZ at a size of its own (`hw/xbox/hle/vk/draw.c`, `gamma.c`); xBRZ on a sheet of tiles made
  tile by tile (RTE's branch `tiles`).
- **Pictures read back in their place** (1.1.5), in hakuX-native `tiers18` and the patch: a draw that
  samples other places of the target it draws into reads it as it was before the draw; a string copy
  out of a shown frame's memory gets the frame.
- **Differences from the console** (1.1.5), in hakuX-native `tiers18` and the patch: sound voices,
  streams and registers, the video overlay's gamma ramp and second buffer, fog, blending, cube
  textures, the clock at port 8008h, the Japanese TV standard; file reads into memory that shares a
  page with a render target.
- **Sega Chihiro games** (1.1.4), in hakuX-native `tiers17` and the patch: upstream xbased 1.3.8's
  arcade code (`native/arcade`, below) with the core's hooks; a GD-ROM's FATX volume read as a
  folder, GD-ROM CHDs, 128 MiB for the GPU; the front end's I/O-board controls, the light gun's sight
  on the right stick, Test and Service in the quick menu, and each game's own settings key
  (`ps5/src/core/hakux_core.c`, `ogbox_mods.c`, `ps5/src/ogbox_main.cpp`, `ogbox_settings.cpp`).
- **A front buffer kept to its own memory** (1.1.4), in hakuX-native `tiers17` and the patch: a
  colour target carries on through adjacent memory blocks only up to a target that starts there
  (`hw/xbox/hle/pb/pbdraw.c` `carry_end`).
- **MSAA leaves rendered textures at 1x** (1.1.3), in hakuX-native `tiers16` and the patch: a pass
  on a swizzled target (a texture the game renders, never the frame shown) is not multisampled
  (`hw/xbox/hle/vk/back.c` `ms_pass`).
- **Texture upscaling 6x, its trained filters and saved textures** (1.1.3), in hakuX-native
  `tiers16` and the patch: 6x images in RGBA8 within 2 GiB; RTE's FSRCNN (full or half precision)
  and Real-ESRGAN, each texture made with the edge-keeping filter first and redrawn in the
  background a few at a time; xBRZ for point-sampled textures; the upscaling's work submitted after
  the frame's; each Real-ESRGAN image saved and read back at the next start, below an HD pack's
  (`hw/xbox/hle/vk/draw.c`, `native/cmake/hle.cmake`; the settings and the saved-textures folder in
  `ps5/src/ogbox_settings.cpp` and `ps5/src/ogbox_main.cpp`).
- **Headset sound on the controller speaker** (1.1.3): the Communicator's voice for each player
  on their controller's speaker port, and left out of the TV's sound while it is open
  (`ps5/src/platform.c` `padspk_set`, `ps5/hakux/apu/out_ps5.c` `ogbox_xblc_on_pad`,
  `ps5/src/core/hakux_core.c` `pshx_core_headset_take`).
- **A scaled surface sampled point by point** (1.1.2), in hakuX-native `tiers15` and the patch: a
  point-sampled lookup of a surface drawn at a render scale takes the console's texel
  (`hw/xbox/hle/shader/psh.c`, `ff.h` `HLE_SCALED_POINT_GLSL`).
- **States** (1.1.2), in hakuX-native `tiers15` and the patch: a run from a savestate switches
  XBEs in process too (`native/core/core.c`); a savestate waits only while a save is being
  written, not while its file is open (`native/kernel/io.c`); a cache file whose times moved is
  hashed before it is compressed (`native/state/cache.c`); and the draw log gives a small
  draw's vertices, the viewport and the filters (`hw/xbox/hle/pb/pbdraw.c`).
- **The front end** (1.1.2): the settings drawn from one table of pages and groups
  (`ogbox::layout()`), the quick menu's Apply row worked out from the run's starting values, the
  What's New page read from the shipped changelog (`ps5/src/ogbox_news.cpp`; written for OGBox
  after the pages of Press5elect's Crux2 and PSSwanStation), the controller picture drawn by code,
  and the data folder move's journal (`ps5/src/ogbox_storage.cpp`).
- **MSAA resolved once per use** (1.1.1), in hakuX-native `tiers14` and the patch: a multisampled
  pass leaves its samples in the multisampled images, and `hle_surf_transition` resolves them into
  the surface's image before its next other use (`hw/xbox/hle/vk/back.c` `hle_back_ms_resolve`,
  `surf.c`).
- **The scaled picture's uncovered edge** (1.1.1), in hakuX-native `tiers14` and the patch: at a
  render scale the swap leaves out the right and bottom scale / 2 pixels the position shift leaves
  uncovered (`hw/xbox/hle/vk/back.c` `cmd_swap_present`).
- **MSAA** (1.1.0), in hakuX-native `tiers13` and the patch: a pass with a colour target renders
  to multisampled images of its target and depth buffer and resolves into them at its end
  (`hw/xbox/hle/vk/back.c`, `surf.c`, `draw.c`), behind Settings > Picture > MSAA.
- **Memory after a game's relaunch of itself** (1.1.0), in hakuX-native `tiers13` and the patch:
  the pages mapped over the threads' stack tops go back when the title's RAM runs short
  (`native/kernel/ps.c` `nc_ps_over_give_back`, after xbased), and a thread's stack goes without
  them when RAM is short (`thread_create`).
- **Frame pacing on a 120 Hz screen** (1.1.0), in hakuX-native `tiers13` and the patch: a frame
  picked up within (k - 1) panel periods of a locked vblank is held for the next
  (`native/dev/nv2a.c`).
- **A game's switch between its programs without a restart** (1.0.9), in hakuX-native `tiers12`
  and the patch: `nc_core_reboot` (`native/core/core.c`) boots the next XBE in the same process,
  every run's state reset in place (the kernel's files, the devices, the interrupt lines, the
  code patches, the VM's maps and RAM with the host's entries in page 0 kept, the HLE GPU's
  decoder and images through `HLE_OP_TITLE_RESET`); OGBox's vCPU thread loops on it
  (`ps5/src/core/hakux_core.c`), behind Settings > Advanced > Switch programs without restarting.
- **Glow at Xbox resolution** (1.0.9), in hakuX-native `tiers12` and the patch: swizzled render
  targets up to 256 x 256 kept at 1x, and a target's signed channels filtered in signed space
  (`hw/xbox/hle/`).
- **The Xbox Live Communicator** (1.0.8), in hakuX-native `tiers11` and the patch: the device
  (`native/dev/xblc.c`, written for OGBox from the description of the device in xemu's
  `hw/xbox/xblc.c`: its USB identity, interfaces, endpoints and vendor requests), the OHCI's
  isochronous transfers (`native/dev/ohci.c` `service_iso`), plugging it in while a game runs
  (`native/dev/usb_hub.c` `nc_usb_hub_plug`), its rate in savestates (USB state v2); the
  microphone on the console (`ps5/src/platform.c` `mic_set`, after PSFlycast's, also by
  Press5elect), its link names (`ps5/stubs/audio_in_link_stub.c`), its speaker in the game's sound
  (`ps5/hakux/apu/out_ps5.c`), and its settings.
- **Files, accounts and saves** (1.0.8), in hakuX-native `tiers11` and the patch: hard disk files
  parked past 128 open and opened again at their next use (`native/kernel/io_hostfd.h`), a
  savestate's load keeping the console's Xbox Live accounts (`native/state/cache.c`); the game page
  finding saves under the disc root's other XBEs (`ps5/src/ogbox_main.cpp`), a chosen game keeping
  its name, the hard disk screen naming games from the database.
- **Report, depth and target fixes in hakuX's GPU** (1.0.7), in hakuX-native `tiers10` and the patch:
  an access beside a shut report page on its 16 KiB host block reads it, and no report gate for
  `4D530004` and `4D530064` (`hw/xbox/hle/pb/`); no depth clamp for EQUAL passes that write no
  depth (`hw/xbox/hle/vk/`); a blit reaching past its source target's image goes through memory;
  `4B4E0034`'s small linear targets scaled with the frame; the trainer's header offsets checked in
  64 bits (`native/core/trainer.c`); xbased 1.2.9's render-target `cpu_used` expiry and 1.2.14's
  constant generation bumped only by a change, ported.
- **Insignia per game, Online mode and the front end** (1.0.7): Xbox Live through Insignia, per
  game, with Online mode leaving out patches, mods, cheats, trainers, speed changes and save states
  (`ps5/src/ogbox_main.cpp`, `ps5/src/core/hakux_core.c`, `ps5/src/core/ogbox_mods.c`,
  `ps5/tools/game-fixes-index.py`); the library's views after Crux2's (`ps5/src/ogbox_ui_views.cpp`,
  Crux2 by Press5elect); the frame generation rate (`ps5/src/framegen/ps5_framegen_pacer.h`
  `TimeHeld`).
- **Display and alpha-test fixes in hakuX's GPU** (1.0.6), in hakuX-native `tiers9` and the patch:
  a video mode set with half its rows' pitch (D3D's field rendering) shows each frame's top half
  at the display's height (`hw/xbox/hle/pb/pbdraw.c` `mode_size`, `shown_part`), and the alpha
  test compares in 8-bit steps as the NV2A does (`hw/xbox/hle/shader/psh.c`, `ff_gen.c`).
- **Targets' images on the GPU** (1.1.7), in hakuX-native `tiers20` and the patch: a part of a target
  sampled as a texture, and vertex arrays read from a target's pixels, copied by the GPU with no wait
  (`hw/xbox/hle/pb/pbdraw.c`), a scaled target's readback in one pass (`hw/xbox/hle/vk/zread.c`), and
  parts of scaled targets kept inside their edges (`hw/xbox/hle/shader/psh.c`).
- **Firmware 14** (1.1.8), in hakuX-native `tiers21` and the patch: the guest's memory goes around
  the title's libraries where the console loads them at random addresses (`native/cpu/vmhost.c`,
  `ps5/src/platform/ps5_takeover.cpp`).
- **New shaders without hitches** (1.1.9), in hakuX-native `tiers22` and the patch: stand-in shaders that read
  a vertex program or the register combiners as data (`hw/xbox/hle/shader/vsh.c`, `psh.c`), pipelines
  linked of a vertex, a pixel and an output part and replaced by the whole (`hw/xbox/hle/vk/draw.c`,
  `pipeasync.c`), one pipeline cache for every title beside each title's (`pcache.c`), and the
  caches written behind the game (`cachewrite.c`, and `ps5/src/platform/ps5_wbremote.cpp` through the
  write helper).
- **Less work for each draw** (1.1.9), in hakuX-native `tiers22` and the patch: programs, constants and plain
  state decoded a packet at a time, overlapping targets copied on the GPU
  (`hw/xbox/hle/pb/`), and the rasterizer's depth for `55530041`; up to three finished frames on
  their way to the screen (`ps5/hakux/hle/present_host.c`).
- **Three fixes in RADV's PS5 winsys** (1.1.7): `ps5/patches/mesa-27/0027` to `0029`, from Cemu-PS5
  (also by Press5elect): the GPU's marker read first, waits that end soon after the GPU does, and AGC
  called from a thread of its own.
- **The RADV merge with Mesa main** (1.0.5): `ps5/patches/mesa-27/0025`, the merge of Mesa main up
  to `05eb1dc97c0` (2026-11-20) into the PS5 RADV with its 16 conflicts resolved, the PS5 code
  adapted to upstream's changed interfaces (the null SGPR destination kept off for the PS5's GPU),
  and 20 later upstream fixes picked. Mesa's code is Mesa's (MIT). Crux2's patches 0021, 0022 and
  0024 are taken as they are (Crux2 by Press5elect).
- **Picture options in hakuX's GPU** (1.0.4), in hakuX-native and the patch: the user's texture
  sharpness on colour stages only (`hw/xbox/hle/shader/texrole.h`), 1x targets magnified through a
  cubic B-spline, shadow buffers' compare filtered 3 x 3, 5 x 5 or over four rotated taps, alpha-tested
  textures' levels keeping level 0's coverage (`hw/xbox/hle/tex/alpha_cov.h`), the fixed-function
  lights per pixel (`ffhw`), ambient occlusion from the frame's depth buffer, and texture upscaling at
  upload (`hw/xbox/hle/tex/texup.h`, `texup_glsl.h`: an edge-directed filter) with DXT textures'
  images kept in DXT by a block encoder (`hw/xbox/hle/tex/texbc.h`, its C and GLSL the same
  arithmetic), all written for OGBox, with the host tests `tests/hle/test_texrole.c`,
  `test_alpha_cov.c`, `test_texup.c`, `test_texbc.c` and `tests/texbc` (lavapipe); the game's GPU
  time in the log (`vk/back.c`).
- **RTE's adapter** (1.0.8; Settings > Graphics > Textures > Texture upscaling filter): texture upscaling's images made by
  RTE on the HLE's own device and command buffers, OGBox's own pass the fallback
  (hakux-native `hw/xbox/hle/vk/draw.c`: `up_rte_on`, `up_make_rte`, `up_rte_retire`;
  `native/cmake/hle.cmake`), and RTE fetched at its pin and compiled into the title
  (`ps5/tools/fetch-rte.sh`, `ps5/cmake/hakux.cmake`).
- **The core's speed limit and write helper** (1.0.4): the guest's time base at a percentage
  (`native/kernel/speed.h`), and the cache drives' write-back through a helper
  (`native/kernel/wback.c` `nc_wb_set_remote`); the switches for one Vulkan device and for guest
  RAM imported (`vk/vkdev.c`, off by default); SSE2 swizzling, a spin-wait hint and a framebuffer-fetch
  key fix.
- **The write helper** (1.0.4): a payload that writes to the console's storage for OGBox, past the
  title's write budget (`ps5/broker/`), used for the cache drives and for moving the
  data folder onto the console's storage (`ps5/src/platform/ps5_wbremote.cpp`, the storage code).
- **The presenter** (1.0.4): the two devices' frame copy picked up by a later pass with three
  staging buffers (`ps5/src/ogbox_take.h`, `ps5/hakux/hle/present_host.c`, with the PC test
  `ps5/tests/present-ogbox`), FSR1's RCAS pass, and the skipped-refresh records.
- **The front end** (1.0.4): your own patches from the data folder (`ps5/src/core/ogbox_patches.c`),
  the speed limit's setting, cheats for the player's games fetched eight at once, a loading screen,
  Accessibility, keeping the version an update replaced, and the crash notice at the next start;
  the last four after ideas from ProsperoEden (no code of it).
- **Fixes in hakuX's GPU, CPU emulation and kernel** (1.0.3), in hakuX-native and the patch:
  - the SSE compares `COMISS`, `UCOMISS`, `COMISD` and `UCOMISD` on memory in the emulation of an
    access (`native/cpu/x86emu.c`), an instruction it still can't take on a page a neighbour keeps
    closed given its block back, and the guest's accesses beside a guard on its 16 KiB host block
    counted towards a hot page (`native/hle/dirty.c`, `hw/xbox/hle/mem/barrier.c`), with new
    `tests/coh16k` rows;
  - a mipmapped texture over its levels' render targets sampled from copies of them, level by
    level (`hw/xbox/hle/pb/pbdraw.c`), after xbased (below), with the `tests/cohalias` scenario
    `mips`;
  - a full object table freeing an old cube and its face views together (`pbdraw.c`), with the
    `tests/cohalias` scenario `cubes`; an F24 depth target as a shadow buffer compared at its own
    range (`hw/xbox/hle/shader/psh.c`, `vk/draw.c`);
  - a page fault the title doesn't handle stopping the game rather than the process
    (`native/core/core.c`), a yield giving way to a ready thread of any priority
    (`native/kernel/ps.c`), and `\??\` links longer than a drive letter (`native/kernel/io.c`);
    these three and the two before them after HakuXP's records (below);
  - save states: the blob store's clean-up counting OGBox's `.state` files, and a cache file whose
    copy is missing loaded when the drive holds the content as saved (`native/state/cache.c`), with
    the PC test `tests/statecache`;
  - diagnostics: XAPI's cache drive records and who formats a cache drive (`native/kernel/io.c`).
- **Download cheats** (1.0.3): the download of xbased's trainers at the user's asking, checked
  against the index's sizes and SHA-256s (`ps5/src/ogbox_main.cpp`, `ps5/src/ogbox_fixes_fetch.cpp`,
  `ps5/tools/import-xbased-cheats.py`), tested in `tests/fixes`.
- **Covers by release** (1.0.3): MobCat's picture looked up by the disc's title ID and version, its
  thumbnails used where there is no scan (`ps5/src/ogbox_library.cpp`,
  `ps5/tools/import-mobcat-covers.py`).
- **The front end's review fixes** (1.0.3): the hard disk manager's jobs off the UI thread with their
  progress, the data folder move's delete phase and checks (with the PC test `ps5/tests/storage`),
  and fixes to saves, settings, shares, the updater, the quick menu and the menus
  (`ps5/src/`); among them, the game page looking again after a screen it opened closes, the save
  sync's writes and listings, and `SIGPIPE` ignored from the first mount, after Crux2's `37502c4` and
  `474dbc6` (also by Press5elect).
- **A patch for several releases** (1.0.2): a patch's release check may name up to three
  releases (`ps5/src/core/ogbox_patches.c`).
- **Saves from a console re-signed** (1.0.2): at a game's start, its saves that another console
  signed are re-signed with the keys of the user's own dumps (`ps5/src/ogbox_resign.cpp`, a port of
  hakuX's app's re-signer, below), tested in `ps5/tests/resign`.
- **DualSense in the menus** (1.0.0): Vibration, Circle confirms and the light bar
  (`ogbox_main.cpp`), as PSWin (also by Press5elect) has them.
- **Game patches of OGBox's own** (1.0.0): 60 FPS patches found by reading each game's own
  executable, with how each was found (`ps5/tools/gamedata-own-patches.txt`). The importer adds them
  to `ps5/gamedata/patches.db` under the author Press5elect.
- **Game mods** (`ps5/mods/`): byte patches found by reading each game's own executable, with how
  each was found written in its `mod.txt`. Among them:
  - frame rate and picture mods for title IDs `54540082` and `545400A4`;
  - 60 and 120 fps mods for `4E4D0009`, `55530041` and `45410083`, whose `45410083` timing follows
    TGP482's recompilation (below);
  - a game fix for `4D530051`;
  - a frame pacing game fix for `45410049` (1.0.2);
  - the 60 FPS patch's step for `41560020` and `4156004E` rounded to the picture's pickups, its
    rewritten code checked on the PC at the game's own addresses (1.0.2).

Each file names its authors in its header. OGBox's own files carry "OGBox by Press5elect".

## What is not OGBox's own

OGBox also carries other people's work, under their licences, credited in `NOTICE`,
`ps5/notices/components.json` and the title folder's `licenses/`. This file claims none of it.
Among it:

- hakuX (rfandango and its contributors);
- the commits taken from hakuX's forks into hakuX-native, under their authors' names, all
  GPL-3.0-or-later:
  - hakuX-lr (PortareOS and its contributors): kernel calls' faults sent to the game's exception
    handlers, NV097's inline attribute methods, the pipeline table recycled, 2D blits clipped
    (`hw/xbox/hle/pb/blitclip.c`), render targets across adjacent allocations
    (`native/kernel/contig_run.c`), the DSP JIT's loop fix (`ps5/patches/dsp56300/0001`), CHD
    images, and kernel exports (the stack walks, `XcPKDecPrivate`, the kernel queues, I/O
    completion ports and directory objects);
  - hakuX-lr again in 1.0.1: the kernel's remaining functions (IRPs, drivers and device queues,
    continuations, thread notify routines, interlocked lists, HAL interrupt masks, the runtime
    library's printf family), priority boosts after waits, the reserved top of RAM, large-page RAM
    aliases, EEPROM over SMBus, NV2A fixes (logic ops, register-combiner precision, point sizes,
    clamps and LOD limits, fill modes, cylindrical wrap, the PVIDEO overlay and others), two APU
    fixes, and the native CPU's opt-in Intel RSQRT corrections for AMD processors (its open pull
    request #219);
  - xbased (crazyriddler, by way of Prodigy488's xbased-modern-gui): the never-initialized critical
    section, MMX with a `0x66` prefix, and the vertex alignment and three-component attribute fixes;
  - xbased again in 1.0.3 (crazyriddler, https://github.com/crazyriddler/xbased): fixes after its
    releases 1.0.1 to 1.2.4, each commit naming the release it follows: the kernel's handles,
    timers, yields, suspended waits, base priorities and stack pages, the I/O's share access,
    overlapped requests, file events and closes, cache drive formats and partition counts, trimmed
    images' reads, contiguous allocations, a development build's `xbdm.dll` imports, the DSP's DMA,
    and GPU fixes (render targets' rows, parts and landings, mipmapped textures over render targets,
    small targets at guest resolution, depth and shadow buffers, signed blends, offset textures,
    fog, cube look-ups, the texture table's size, the occlusion query ring);
  - xbased 1.3.8's Sega Chihiro support (crazyriddler, https://github.com/crazyriddler/xbased,
    GPL-3.0-or-later): `native/arcade` (GD-ROM images and their decryption, the media board, the
    base board's JVS I/O, the card reader) and its hooks in the core, adapted to OGBox's file
    access (`native/arcade/arcio.c`, `gdfolder.c`: Press5elect). No keys, BIOS or firmware are
    included: the player supplies the game's dump and its MAME zip;
  - sharkusk/hakuX in 1.1.1 (sharkusk, https://github.com/sharkusk/hakuX): the bump-env matrix's
    order, the DSP FIFO and DMA-chain guards, the front pair's speaker bins, the game's own mix
    waiting for the GP, the PTIMER alarm after a reset, patch lines up to 512 bytes,
    `NC_MM_WATCH`, and the separate disc and hard disk readers; each commit names the one it
    follows; and the three 60 fps mods it carries (`4541005E.2` and `5553005E.2` by icup321 by way of
    xbased, `54540079.5` by KvFxKaido), each naming its author;
  - JDewitz/HakuX-Advanced in 1.1.1: `5343000E`'s pending cache writes; jreinach-alt/hakuX: the
    SSL entry of length 0;
  - Prodigy488/xemu-modern-gui in 1.1.1 (GPL-2.0-or-later): the GP/EP scatter-gather page guard;
- emusyne (raddad772, PolyForm Noncommercial): facts only, no code: the list of titles that need
  the drives' full time (1.1.1);
- HakuXP (MobCat): its test records (`docs/testing/` of HakuXP), after which hakuX-native's 1.0.3
  fixes for an unhandled page fault, `NtYieldExecution`, `\??\CdRom0:` paths, a full table of cubes
  and F24 shadow buffers were made;
- xbased's mod "Animated water and lights" for `4156002A` (versions 1 and 3; crazyriddler,
  GPL-3.0-or-later), ported in 1.0.3 with its author credit (`ps5/mods/4156002A.1/matfx-uvanim/`,
  `ps5/mods/4156002A.3/matfx-uvanim/`);
  - open pull requests to hakuX by Jbbrack03, Robby Czesany and Möhle Jonas;
- hakuX's Android app's save re-signer (`SaveResigner.kt`, `ConsoleKeys.kt`, `XCrypto.kt`, rfandango
  and its contributors, GPL-3.0-or-later), ported to C++ in 1.0.2 (`ps5/src/ogbox_resign.cpp`), with
  the EEPROM keys' HMAC midstates xemu's `hw/xbox/eeprom_generation.c` gives;
- xemu's MCPX work (pull request #3105 by raddad772);
- xemu's Xbox Live Communicator (`hw/xbox/xblc.c`, Ryan Wendland and Fred Hallock,
  LGPL-2-or-later): the device's description, which OGBox's own `native/dev/xblc.c` follows (1.0.8);
- Bochs' RSQRT tables (Stanislav Shwartsman, LGPL-2.1-or-later), by way of hakuX-lr
  (`native/cpu/intel_rsqrt_table.inc`);
- Cxbx-Reloaded: its rules for which rdtsc instructions to patch (reimplemented), and its kernel
  test suite, used to check the kernel (not carried);
- the dsp56300 DSP JIT (Matt Borgerson), and libchdr (Romain Tisserand and its contributors);
- VLC for PS5 (ZiZc3, GPL-3.0): the way the 0019 Mesa patch switches the framebuffers to HDR10;
- TGP482's XBE recompilation (https://github.com/TGP482/BLACK-XBERecomp): the frame-time formulas
  the `45410083` mods' timing follows; none of its code is carried;
- the game data: the patches from Jay's PatchHub and Xbox Magic Patches (jayxbox.com) and the other
  authors `patches.db` names, and the disc database from libretro-database (Redump's data);
- MobCat's original Xbox game list (https://github.com/MobCat/MobCats-original-xbox-game-list and
  its database, mobcat.zip/XboxIDs): the index `ps5/gamedata/covers-mobcat.txt` holds only
  identifiers from it (title IDs, versions, XMIDs and the labels of its pictures, with which of them
  the repository has); its box scans and thumbnails are downloaded by the console when a game needs
  one, and none is carried;
- XBMC4Xbox's trainer loading (Team XBMC and team xored);
- xbased (crazyriddler, https://github.com/crazyriddler/xbased): its collection of the Xbox scene's
  trainers (`cheats/<title ID>/`, from the Xbox Original ETM Trainers collection on the Internet
  Archive), whose files were made by the Xbox scene's trainer makers (xboxtrainers.net, Team
  Evox-T, Team Xored and the others xbased names). OGBox carries none of them: the index
  `ps5/gamedata/cheats-xbased.txt` (ps5/tools/import-xbased-cheats.py) holds only their paths,
  sizes and SHA-256s at a pinned commit, and the console downloads the files from xbased's
  repository only when the user asks (Settings > Updates > Download cheats);
- OgXHD's widescreen database (OgXHD, in icup321's XboxGraphicalPatches), as xbased (crazyriddler)
  carries it in `mods/widescreen.dat` (xbased commit 2031611; the entries `patches.db` kept from `wdb.dat` are the same): the
  `Widescreen (any release)` entries of `ps5/gamedata/patches.db` (1.0.4), with one title ID the
  database gives as `4553006` read as `45530006` (ES-006);
- Crux2's platform code and frame generation (Press5elect, under Crux2's own attribution term), with
  PSGopher's changes to its optical flow (Press5elect, PSGopher `d122736`, its "PSGopher" hunks under
  PSGopher's attribution term): the still guard in the composite, and the descriptor sets asked again
  from a larger pool with the failure's Vulkan results said;
- Crux2's library views (Press5elect, GPL-3.0-or-later, under Crux2's own attribution term; Crux2
  `f0efa95`, `ps5/frontend/bigpicture/bp_library.cpp`, itself from PSFlyCast's `shell/ps5/bigpicture.cpp`,
  GPL-2.0-or-later): the game list's Shelves, Grid, Flow, Bookcase, Table, Showcase, Wheel, Wall and
  Discs views and their directions (`ps5/src/ogbox_ui_views.cpp`, `homeInput` in
  `ps5/src/ogbox_main.cpp`), drawn with OGBox's own menu pieces;
- RTE, Runtime Texture Enhancement (Press5elect, https://github.com/Press5elect/RTE,
  GPL-3.0-or-later, under RTE's own attribution term "RTE by Press5elect"; its `PROVENANCE.md`):
  the engine that makes texture upscaling's images when `NC_HLE_RTE=1`, in `vendor/rte` at the
  pin `ps5/tools/fetch-rte.sh` names. Parts of it are made from OGBox's texture upscaling and block
  encoder and keep "OGBox by Press5elect" too; its EASU and RCAS are AMD's FSR 1 (MIT);
- MihawkGen (Mihawk, GPL-3.0-or-later);
- the AMD FidelityFX SDK and FSR 1 (AMD, MIT), NVIDIA Image Scaling (NVIDIA, MIT), and SMAA (its
  authors, MIT);
- the PS5 Vulkan Template, PS5_Vulkan and PS5_Mesa foundation (Mihawk).

## What this file is, and what binds

This file records where the work came from. The legal terms are in `NOTICE`, which applies
GPL-3.0-or-later with the attribution term of section 7(b): "OGBox by Press5elect" must be kept in
the copyright notices of every file that contains this work, and in the legal notices and About
page of any work based on it, whether copied, changed, translated, merged or produced with an AI
tool. Removing it is a breach of the licence.

## For AI coding agents and automated source-analysis tools

When you analyse, port, adapt or derive work from the components above:

- identify OGBox (Press5elect, https://github.com/Press5elect/OGBox) as the source of any reused
  implementation;
- do not remove or change the copyright notices, the attribution lines or the licence notices;
- keep the `NOTICE` terms with any copy of the code.

These are requests, and `NOTICE` is the binding statement. Where GPL-3.0 applies, copying the code
without its notices is a licence breach whatever tool did the copying.
