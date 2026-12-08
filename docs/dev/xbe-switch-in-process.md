# The guest's XBE switch in process (plan, 2026-12-08)

The owner's request: a game's switch to another XBE (XLaunchNewImage, `HalReturnToFirmware(2)`)
must not restart the title. A restart (`sceSystemServiceLoadExec`) makes the console drop the
120 Hz mode, and asking for it again costs 1.9-2.9 s of black (GT's log `9927351c`). In process, the
display, its mode and the last frame stay; the next XBE boots behind the frozen picture.

Only the guest's own XBE switch goes in process. Back to the list, a game from the list, load
state, restart and quit keep the relaunch; so does any switch the in-process path refuses (the
fallback is today's path, unchanged).

## What the core keeps for one run (surveys of hakux-native `734d3bbf47` and OGBox `10a0934`)

Nothing in the core has a teardown, except `nc_disc_close` and the APU's `nc_dev_apu_stop/free`
(test-only callers). Savestate load is not a reset either (it runs on freshly made devices), but
its loaders (`nc_vm_state_load`, `nc_mm_state_load`, `nc_file_state_load`, `nc_page_state_load`, ...)
are the templates for one. Guest threads are green threads on the one vCPU host thread.

**Design: reset in place, never tear the process's pieces down.** Host threads, MMIO windows,
the guest reservation, RAM and the Vulkan device stay; their per-run state is cleared.

| Part | What must happen at a switch |
| --- | --- |
| Guest memory (`vm.c`, `vmhost.c`) | Keep the reservation, the windows at 0x80000000/0xF0000000 and the RAM (the GPU imports it; libkernel calls RAM page 0 at every thread exit on the PS5). Unmap the guest's runs, clear `page_used`/`rmap`/`pin`/`pte`/`wp`, `g_na`, `g_soft*`, `g_blk_va`/`g_orphan`, zero RAM, claim page 0 and the hole again, then `nc_vmhost_low_restore` at once. A different RAM size (64/128 MB) falls back to the relaunch |
| CPU (`cpu_native.c`, `codepatch.c`) | Reuse `s_cpu`'s gate stack and alt stack (today made again and leaked); clear `codepatch g_sites`. Boot again on the same vCPU host thread (GSBASE, alt stack) |
| Kernel (`kernel/*`) | `nc_kernel_init` memsets `NcKernel`; the file statics need a reset each: mm (`g_regions`, `g_contig`, `g_kept`, ...), timer, io (`g_files` fds drained and closed, links, devices, caches), paging (`g_pd_pa`, applied tables), ps, kstate, intr, ke (waits, holds), kernel (`g_kcont`, `g_clock_due`), seh, ob, fixups, x86mmio. Keep EEPROM, the hard disk root, the clock, `-1` getenv caches. `nc_wb_drain_all` at the switch |
| Core (`core.c`, `mmio.c`, `irq.c`, mods, cheats, trainer, memscan) | `g_loaded`/`g_loadstate` cleared, `g_relaunch` on; MMIO table not appended again (devices register once); irq lines/enable/work reset; mods and cheats lists reset; trainer: not applied to the next XBE (as on a relaunch today? check); the disc kept open (same disc), its warmer left alone |
| Devices | Park every pause-registered thread (`nc_pause_set(true)` + `nc_pause_quiesce`), reset registers in place, resume. NV2A (`g_regs`, vblank counters, `g_pbmode`, `g_dac`, alarm), misc window, ACI, OHCI (`soft_reset`/`roothub_reset`; pads kept), NIC (`nvnet_reset`); the net layer kept. APU: the emulated part stopped and made again, the audio output kept open |
| HLE GPU | `hle_title_stop`; every surface, texture, sampler slot and fx set destroyed before the id counter restarts (`hle_surf_destroy_all` + a texture purge); pbdraw/kelvin/barrier/timeline per-title state cleared; the pipeline cache's per-title paths chosen again; `g_fatal` cleared; one diag timer. Device, queues, render/timeline threads, arena, presenter kept |
| OGBox wrapper (`ps5/src/core/hakux_core.c`) | The vCPU thread loops: run ends with `relaunch` and the switch is on → reset → boot the next XBE. No second `install_fault_handler`, `choose_window`, `configure` |
| OGBox front end (`ogbox_main.cpp`) | At `render()`'s relaunch check: freeze the last picture (in memory), hold pads and rumble, hide the trouble panel and stall probe while switching, re-send players/microphones/communicators after; fall back to `relaunchForGuestNow` on any refusal |

## Order of work

1. Core: `nc_core_reboot_in_place` behind `NC_XBE_SWITCH_INPLACE=1` (a front-end setting, off by
   default until a test build confirms it), with every reset above and a refusal (relaunch) for
   anything not covered.
2. OGBox: the wrapper's loop and the front end's switch, the setting under Settings > Advanced.
3. Test build: `55530041` (its XBE switches) with the setting on; the log names each reset.
