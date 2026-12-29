/* OGBox - the game fixes this build knows: ps5/tools/game-fixes-index.py writes this (the PC
 * tests check it is current). The sha256 of each mod.txt with "gamefix: true" in ps5/mods:
 * with Xbox Live (Insignia) on, a mod stays on only as one of these (core/ogbox_mods.c).
 * SPDX-FileCopyrightText: 2026 Press5elect
 * SPDX-License-Identifier: GPL-3.0-or-later */
static const char *const k_gamefix_sha256[] = {
    "6deb235a3f0bb7573c346badb77a2f92ad4ed09d2e9a366dd6670814be109a06",   /* mods/45410049.1/smooth-frame-pacing/mod.txt */
    "bd5ce4285ab131add735e1a7c133d432067a2ccfe7ab775fa7aac29f6aa73401",   /* mods/4D53000D/no-demand-paging/mod.txt */
    "a05521c083abd4108765e85ce0cad7f5827790ae0876380fc35ee1001f3ea92d",   /* mods/4D530051.2/orphan-free-fix/mod.txt */
    "5d0232e3ad714988b1e7692a3b027a0e1036ae68c52ce0f5f79e42915b21a98a",   /* mods/4D5300D1/no-demand-paging/mod.txt */
    "66fce65ae14e40c1dd81f9fef3cbc061c11125bd26b80256072e5f4481bb7207",   /* mods/5345000A.1/stale-buffer-fix/mod.txt */
    0
};
