/*
 * OGBox - hakuX for PS5
 * Copyright (C) 2026 Press5elect
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Additional terms (GPL-3.0 section 7(b)): keep the attribution "OGBox by Press5elect"; see NOTICE.
 *
 * The HLE GPU's presenter on the console: a host-owned image. On Android hakuX draws its front
 * frame into the activity's window through a swapchain of its own (hw/xbox/hle/vk/swapchain.c);
 * on the console the title owns the display (the template's VK_KHR_display swapchain), so the
 * HLE GPU only hands the front frame over and the title draws it.
 *
 * This first form copies: the front image is read back into memory the CPU sees and given to the
 * title as RGBA8 rows, which it uploads into its own image (ps5/src/ogbox_main.cpp). It is the
 * bring-up path, simple and independent of how the two Vulkan devices relate. The zero-copy form
 * shares the image (one device, or memory exported between the two) behind the same calls.
 */
#ifndef PSHAKUX_PRESENT_HOST_H
#define PSHAKUX_PRESENT_HOST_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The HLE GPU is up and its device not lost: frames can come. */
bool pshx_present_ready(void);

/* The front frame, when it is newer than *seen (a frame counter the caller keeps, 0 at first):
 * its size in *w, *h, and its pixels, RGBA8, top row first, copied into dst (pitch bytes a row;
 * at most max_w x max_h: a larger frame is refused). *seen becomes the frame's. false: no new
 * frame (dst untouched), or none fits. On the title's render thread; the HLE GPU's render thread
 * goes on meanwhile (the slot read is held until the copy is done). */
bool pshx_present_take(uint64_t *seen, void *dst, uint32_t pitch, uint32_t max_w, uint32_t max_h, uint32_t *w,
                       uint32_t *h);

/* OGBox 0.0.4: as pshx_present_take, dst being dst_bytes of memory mapped from the title's own
 * Vulkan device (its upload buffer): when the HLE GPU's device can take it as its own
 * (VK_EXT_external_memory_host), the frame is copied straight into it, with no copy by the CPU.
 * Rows packed (pitch = w * 4) for that; otherwise, and with dst_bytes 0, as pshx_present_take. */
bool pshx_present_take_into(uint64_t *seen, void *dst, size_t dst_bytes, uint32_t pitch, uint32_t max_w,
                            uint32_t max_h, uint32_t *w, uint32_t *h);
/* OGBox 1.0.4: the same without the wait (the two devices' handoff off the title's render thread's
 * critical path). take_start submits the front frame's copy into dst, when newer than *seen, and
 * returns: PSHX_TAKE_STARTED (in flight: dst is written by the HLE GPU until take_poll says DONE or
 * FAILED; the title neither reads, writes nor frees it before), PSHX_TAKE_NONE (nothing new, or none
 * fits: nothing started) or PSHX_TAKE_PENDING (PSHX_TAKE_COPIES are in flight already; through the
 * CPU, NONE while one is). take_poll reads the oldest one's fence, no wait: PSHX_TAKE_DONE (the frame is in dst, its size in *w, *h, *seen its),
 * PSHX_TAKE_PENDING (not yet: a line each 2 s, never given up on), PSHX_TAKE_FAILED (the GPU lost,
 * or dst forgotten: it holds no frame) or PSHX_TAKE_NONE (none in flight). The display slot is let go
 * once the copy is submitted. Both on the title's render thread. */
#define PSHX_TAKE_COPIES 3      /* (ogbox_take.h kTakeCopies) */
enum { PSHX_TAKE_NONE, PSHX_TAKE_STARTED, PSHX_TAKE_PENDING, PSHX_TAKE_DONE, PSHX_TAKE_FAILED };
int pshx_present_take_start(const uint64_t *seen, void *dst, size_t dst_bytes, uint32_t pitch, uint32_t max_w,
                            uint32_t max_h);
int pshx_present_take_poll(uint64_t *seen, uint32_t *w, uint32_t *h);
/* dst is going (the title frees its upload buffer): the HLE GPU's device lets go of it first (a copy
 * in flight waited for). */
void pshx_present_forget(void *dst);

/* The front frame's size without taking it (0 x 0: none yet). */
void pshx_present_size(uint32_t *w, uint32_t *h);

/* Frames presented, and those taken by the title. */
void pshx_present_counts(uint64_t *presented, uint64_t *taken);

/* Releases what the presenter made (before the HLE GPU's device goes). */
void pshx_present_shutdown(void);

/* One device (core/ogbox_core.h's pshx_core_gpu_* and pshx_core_take_slot, the types there): the
 * title's device given to the HLE GPU (vk/vkdev.c hle_vk_needs, hle_vk_share), and its display
 * image handed to the title instead of read back. */
struct PshxGpuNeeds;
struct PshxGpuShare;
struct PshxSlotFrame;
bool pshx_present_gpu_needs(void *instance, uint32_t api_version, void *physical_device, struct PshxGpuNeeds *needs,
                            char *why, unsigned why_size);
void pshx_present_gpu_share(const struct PshxGpuShare *share);
bool pshx_present_gpu_shared(void);
bool pshx_present_slot_take(uint64_t *seen, struct PshxSlotFrame *frame);
void pshx_present_slot_done(int slot);

#ifdef __cplusplus
}
#endif

#endif
