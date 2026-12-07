/*
 * OGBox - hakuX for PS5
 * Copyright (C) 2026 Press5elect
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Additional terms (GPL-3.0 section 7(b)): keep the attribution "OGBox by Press5elect"; see NOTICE.
 *
 * Link-time names for libSceAudioIn, the console's audio input (the DualSense's microphone,
 * src/platform.c's mic_set), which the payload SDK has no import library for. ps5/tools/
 * link-title.sh builds this into one, as PSFlycast does: the linker and the packaging tool only read
 * the names, which become imports from libSceAudioIn in the eboot. The bodies are never part of the
 * title.
 */
#include <stdint.h>

int32_t sceAudioInOpen(int32_t user, uint32_t type, uint32_t index, uint32_t len, uint32_t freq, uint32_t param)
{
    (void)user, (void)type, (void)index, (void)len, (void)freq, (void)param;
    return -1;
}

int32_t sceAudioInInput(int32_t handle, void *dest)
{
    (void)handle, (void)dest;
    return -1;
}

int32_t sceAudioInClose(int32_t handle)
{
    (void)handle;
    return -1;
}
