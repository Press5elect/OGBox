#!/usr/bin/env python3
# OGBox - the list of game fixes OGBox fetches from GitHub at start (src/ogbox_fixes_fetch.h).
# SPDX-FileCopyrightText: 2026 Press5elect
# SPDX-License-Identifier: GPL-3.0-or-later
# Additional terms (GPL-3.0 section 7(b)): keep the attribution "OGBox by Press5elect"; see NOTICE.
#
#   ps5/tools/game-fixes-index.py          # writes ps5/game-fixes.txt
#   ps5/tools/game-fixes-index.py --check  # fails when it isn't current (the PC tests run this)
#
# Every file of ps5/mods (not README.md) and gamedata's XBE patches (patches.db, files/), by its
# path in the title folder (build.sh copies ps5/mods to mods/ and ps5/gamedata to gamedata/).
# Commit the list with the change to a mod or a patch: consoles fetch what main's list names.
import hashlib, os, re, sys

ps5 = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
out = os.path.join(ps5, 'game-fixes.txt')
SAFE = re.compile(r'^[A-Za-z0-9_.-]+$')


def files():
    for top, title in (('mods', 'mods'), ('gamedata/files', 'gamedata/files')):
        root = os.path.join(ps5, top)
        for d, dirs, names in os.walk(root):
            dirs.sort()
            for n in sorted(names):
                if top == 'mods' and n == 'README.md':
                    continue
                rel = os.path.relpath(os.path.join(d, n), root).replace(os.sep, '/')
                yield os.path.join(d, n), title + '/' + rel
    yield os.path.join(ps5, 'gamedata', 'game-names.txt'), 'gamedata/game-names.txt'
    yield os.path.join(ps5, 'gamedata', 'patches.db'), 'gamedata/patches.db'


def check_names():
    """OGBox says by name which games got mods: each game of mods/ must have one, in gamedata/games.db or,
    for a title ID Redump's list doesn't know, gamedata/game-names.txt (fetched with the mods)."""
    known = set()
    for name in ('games.db', 'game-names.txt'):
        for line in open(os.path.join(ps5, 'gamedata', name), encoding='utf-8'):
            if re.match(r'[0-9A-F]{8}\t', line):
                known.add(line[:8])
    for key in sorted(os.listdir(os.path.join(ps5, 'mods'))):
        if re.match(r'[0-9A-F]{8}(\.|$)', key) and key[:8] not in known:
            sys.exit(f'game-fixes-index: mods/{key}: no name for {key[:8]}: add it to ps5/gamedata/game-names.txt')


def build():
    lines = ['# OGBox game fixes 1',
             '# <sha256> <bytes> <path in the title folder>: ps5/tools/game-fixes-index.py writes this']
    for path, title in files():
        parts = title.split('/')
        if not all(SAFE.match(p) and not p.startswith('.') for p in parts):
            sys.exit(f'game-fixes-index: {title}: only letters, digits, . _ - in names (OGBox refuses others)')
        data = open(path, 'rb').read()
        lines.append(f'{hashlib.sha256(data).hexdigest()} {len(data)} {title}')
    return '\n'.join(lines) + '\n'


def known():
    """src/core/ogbox_gamefix_list.h: the sha256 of every mod.txt that is a game fix ("gamefix: true").
    With Xbox Live (Insignia) on, only these stay on (core/ogbox_mods.c): a mod can't name itself one."""
    lines = ['/* OGBox - the game fixes this build knows: ps5/tools/game-fixes-index.py writes this (the PC',
             ' * tests check it is current). The sha256 of each mod.txt with "gamefix: true" in ps5/mods:',
             ' * with Xbox Live (Insignia) on, a mod stays on only as one of these (core/ogbox_mods.c).',
             ' * SPDX-FileCopyrightText: 2026 Press5elect',
             ' * SPDX-License-Identifier: GPL-3.0-or-later */',
             'static const char *const k_gamefix_sha256[] = {']
    for path, title in files():
        if title.startswith('mods/') and title.endswith('/mod.txt'):
            data = open(path, 'rb').read()
            if re.search(rb'(?mi)^\s*gamefix\s*:\s*(true|1|yes)\s*$', data):
                lines.append(f'    "{hashlib.sha256(data).hexdigest()}",   /* {title} */')
    lines += ['    0', '};']
    return '\n'.join(lines) + '\n'


check_names()
header = os.path.join(ps5, 'src', 'core', 'ogbox_gamefix_list.h')
text = build()
head = known()
if '--check' in sys.argv[1:]:
    have = open(out).read() if os.path.exists(out) else ''
    if have != text:
        sys.exit('game-fixes-index: ps5/game-fixes.txt is not current: run ps5/tools/game-fixes-index.py')
    if (open(header).read() if os.path.exists(header) else '') != head:
        sys.exit('game-fixes-index: ps5/src/core/ogbox_gamefix_list.h is not current: run ps5/tools/game-fixes-index.py')
    print('game-fixes-index: current')
else:
    open(out, 'w').write(text)
    open(header, 'w').write(head)
    print(f'game-fixes-index: {out} ({text.count(chr(10)) - 2} files), {header} ({head.count('/* mods/')} game fixes)')
