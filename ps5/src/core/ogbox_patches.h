/*
 * OGBox - hakuX for PS5
 * Copyright (C) 2026 Press5elect
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Additional terms (GPL-3.0 section 7(b)): keep the attribution "OGBox by Press5elect"; see NOTICE.
 *
 * OGBox 0.1.45: XBE patches from the title folder's gamedata/patches.db (ps5/tools/import-gamedata.py
 * writes it): Jay's PatchHub .JMP patches (jayxbox.com), icup321's XboxGraphicalPatches (IPS, BPS)
 * and OgXHD's databases, by title ID. Chosen per game in /data/ogbox/mods.txt ("<key> patch <id>",
 * the mods and cheats screen), applied when the game starts: the disc's file read, the patches'
 * records applied to it in the order of the database, the result written beside the run's manifest
 * and handed to the core as a file of the disc (native/core/mods.h "file"). A patch whose bytes are
 * not found, or whose file is not the release it was made for (a CRC-32, a region), is left out and
 * the boot log says why; the game starts without it.
 */
#ifndef OGBOX_CORE_PATCHES_H
#define OGBOX_CORE_PATCHES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct OgboxPatch {
    char id[128];          /* 1.0.4: the player's own patches' "user:<file>" (16 before) */
    char category[16];     /* Widescreen, 720p, 480p, 60 FPS, Misc; the player's: "Your patches" */
    char name[160];
    char author[64];
    char note[320];
    char source[64];
    char region[16];
    bool on;
    /* 0.0.2: the release check (ogbox_mods.h OGBOX_FIT_*: the last ogbox_patches_check for the game)
     * and why it doesn't fit */
    int fit;
    char fit_why[192];
} OgboxPatch;

/* The patches the database has for the game of key ("%08X.%u"): those for its title ID and its
 * version or any. With which are on (mods.txt). How many (at most max). */
int ogbox_patches_catalog(const char *key, OgboxPatch *out, int max);
/* 0.0.2: how many the database has for key (its title ID and version, or any version). */
int ogbox_patches_count(const char *key);

/* 0.1.47: whether a patch on for key needs the 128 MB RAM upgrade: its notes say so (0.1.52: PatchHub's
 * own flag, "(needs 128 MB)" in the notes, or "128 MB required / only / mandatory"; the boot log names it). */
bool ogbox_patches_need_128(const char *key);

/* 0.1.52: the disc's default.xbe's CRC-32 for key (0: unknown): the catalog marks the patches made for
 * another release (their CRC-32 another) OGBOX_FIT_NO (0.0.2; 0.1.52 left them out), as they would be
 * left out at the start anyway. */
void ogbox_patches_set_disc_crc(const char *key, uint32_t crc);

/* ---- 1.0.4: the player's own patches ----
 * .jmp, .ips and .bps files the player copies into the data folder's patches/ (and one level of
 * folders in it), each joined to its game by what it says of itself: a BPS by its source's CRC-32
 * (and size), a JMP by the CRC-32 or the title ID of its version= line; one that says nothing (an
 * IPS, a JMP without either) by the title ID in its name or its folder's, the game's name in its
 * name, or by hand (attached on the game's Game Patches screen, remembered in attach_file). They
 * follow the database's in the catalog, as "user:<path in the folder>", off till turned on (mods.txt),
 * with the same release checks. Nothing OGBox does writes in that folder. */

/* The folder and the file the attachments are kept in (the front end's: <data folder>/patches and
 * /data/ogbox/user-patches.txt); "" or NULL: no player's patches. */
void ogbox_patches_set_user_dir(const char *dir, const char *attach_file);
/* The game's name as the game list shows it (the name rule); for the last 16 title IDs given. */
void ogbox_patches_set_game_name(const char *key, const char *name);

/* A file of the folder that can be attached to a game by hand: one that says nothing of its game and
 * no rule joins to this one. attached: it is (it can be detached). */
typedef struct OgboxUserPatchFile {
    char rel[128];          /* its path in the folder */
    bool attached;
} OgboxUserPatchFile;
int ogbox_patches_user_files(const char *key, OgboxUserPatchFile *out, int max);
/* One attached to key's title ID (any version), or detached; false if attach_file can't be written. */
bool ogbox_patches_attach(const char *key, const char *rel, bool on);

/* OGBox FQ: Online mode (Settings > Network and shares), for Insignia, which bans players whose games
 * run patched or faster: at the game's start no XBE patch, mod, cheat or trainer is applied (game fixes,
 * which only make a game run as on the Xbox, are). Set by the core from its "online" word. */
void ogbox_online_set(bool on);
bool ogbox_online(void);

struct NcDisc;
/* At the game's start: the patches on for key applied to the disc's files, each patched file
 * written into work_dir and a "file" line for it into the manifest. How many files. */
int ogbox_patches_prepare(const struct NcDisc *disc, const char *key, const char *work_dir, FILE *manifest);

/* ---- the engine (also for the tests) ---- */

typedef struct OgboxBuf {
    uint8_t *data;
    size_t size, cap;
} OgboxBuf;

/* An IPS or BPS patch over buf; false (buf unchanged) with the reason in why. */
bool ogbox_apply_ips(OgboxBuf *buf, const uint8_t *ips, size_t n, char *why, size_t why_len);
bool ogbox_apply_bps(OgboxBuf *buf, const uint8_t *bps, size_t n, char *why, size_t why_len);
uint32_t ogbox_crc32(const uint8_t *p, size_t n);

struct NcDisc;
/* 0.0.2: the release check of key's patches (all of them, on or off): each tried alone on the
 * disc's files as they are, default.xbe (xbe, as read) and those up to 16 MiB, and on the disc's
 * region; kept for ogbox_patches_catalog (fit). How many there are. */
int ogbox_patches_check(const struct NcDisc *disc, const char *key, const OgboxBuf *xbe);

/* The database's patch records of one patch for one target, applied in order ("F find repl",
 * "O offset hex", "A hex", "C crc", "I file", "B file": files_dir holds the IPS and BPS files;
 * 1.0.4: "N find count", the find in the file exactly count (hex) times as it is there);
 * false (buf unchanged) with the reason. 1.0.3: also for a record it cannot read (of another kind,
 * short of its fields, over 8191 characters, a number that isn't one, a file outside files_dir). */
bool ogbox_apply_records(OgboxBuf *buf, char *const *records, size_t n, const char *files_dir, char *why,
                         size_t why_len);

#ifdef __cplusplus
}
#endif

#endif
