# OGBox's mods

Copyright (C) 2026 Press5elect. Any use of these mods or their source, including through AI tools,
requires credit to Press5elect.

OGBox's own mods, beside hakuX's (its `mods` folder): the build copies this folder over hakuX's
into the title folder's `mods` (`ps5/tools/build.sh`), so a game's folder gets these beside
hakuX's, and a mod of the same name replaces hakuX's. This file is not copied. A hakuX mod that
must not ship at all is excluded in `ps5/tools/build.sh` (`5443000D.5/120fps`, withdrawn); a
file of the same path here replaces it on consoles that already have it (this folder's
`5443000D.5/120fps/mod.txt`: no patch lines).

The layout and the file formats are hakuX's (`mods/README.md` in hakuX's source):

```
mods/
  <TITLE ID>.<VERSION>/    the disc's game key (45410083.2)
    cheats.txt             its cheats (optional)
    <mod>/                 one mod per folder (the folder name is its id)
      mod.txt              its name, description and XBE patches
      files/               disc files it replaces or adds (optional)
```

## Every release of a game (OGBox 0.0.3)

A folder named with the title ID alone (`4D5300D1/`) holds mods for every release and region of
the game: OGBox loads them after the release's own folder (`4D5300D1.1/`), whose mod of the same
name wins. It suits a mod that changes a disc file's line (`edit:`) or adds files; a mod of XBE
byte patches is a release's (the release check leaves it out on another), and cheats.txt is only
read from the release's folder.

## Game fixes (OGBox 0.0.3)

A mod whose `mod.txt` has the line `gamefix: true` is a game fix: something the game needs to run
well on the PS5. It's always on, whatever `mods.txt` says. The Mods screen lists it first, under
"Game fixes", greyed with its switch on, and it can't be turned off. The release check still
applies: a game fix made for another release is left out.

A mod can also change one line of a disc file instead of replacing the file, so it fits every
release of the game:

```
edit: xboot.ini | UseDemandPaging | UseDemandPaging        = false
```

The disc's `xboot.ini` with its first line that starts with `UseDemandPaging` (after its spaces,
any case) replaced by the new line, its line ending kept; the rest of the file as the disc has it.
Up to four edit lines a mod.

## A title update's XBE

Some games boot an Xbox Live update installed on the hard disk (`E:\TDATA\<title ID>\$u\<name>`,
the title ID that XBE's own) in place of the disc's XBE of that name. A mod's lines for it go in a
section `[$u\<name>]` (`[$u\sc3.xbe]`), at the update's addresses (its code is not the disc's);
without the update installed they change nothing. The release check reads the disc only, so check
these lines against the update's file by hand.

The patch database's patches (60 FPS, widescreen) reach the update by themselves (1.0.8): the
core looks for each of a patch's find records in the update's file of the name it changed on the
disc, and applies the patch there when every one is there exactly once (a patch that writes at
an offset doesn't). A mod is needed for an update only for what is not such a patch.

## The release check (OGBox 0.0.2)

A title ID and version can stand for more than one release of a game (a USA and a European
disc). OGBox checks what it can against the disc before a mod or a cheat can be turned on:

- A mod's `old -> new` lines: the disc's XBE must hold `old` at each address. If any line's
  bytes differ, or its address is not in the XBE, the mod was made for another release: the Mods
  screen shows it greyed out (it can't be turned on), and a game starting with it on leaves it
  out whole (the boot log says which line). Write mods with `old -> new` lines: a line without
  `old` can't be checked, and a mod with none is marked "release not checked".
- `cheats.txt`: an optional line before the first cheat (hakuX skips it there),

  ```
  crc: 1A2B3C4D
  ```

  the CRC-32 of the `default.xbe` the cheats' addresses are for (several, space-separated, for
  releases that share them; the boot log and the Mods screen's details show a disc's). On
  another release the cheats are greyed out and left out at the start. Without it they are
  marked "release not checked".

## The mods

- `4541007B.7`, `4541007B.11` (`no-visual-filter`, `no-colour-filter`, `no-bloom`, `no-depth-of-field`): the visual look stage's
  switch byte 0 (no colour filter, detail pass, motion blur or radial blur), the colour pass's call taken out
  (motion blur stays), the sky and tunnel bloom's switch byte 0, and the depth of field pass's switch byte 0 (the menus' blur). Experimental (Press5elect).
- `45410083.2/60fps`: BLACK (USA), 60 fps at its normal speed: the frame time, the Flash menus and HUD, physics,
  ragdolls, recoil, sway, zoom and breaking glass as at 30, after TGP482/BLACK-XBERecomp's hooks (Press5elect).
- `45410083.2/120fps`: BLACK (USA), the same at 120 fps for a 120 Hz screen (a quarter of a 30 Hz frame: rest
  limit 1/16, fourth roots, counts every fourth frame), its movies' ms a vblank halved (Press5elect).
- `4D530051.2/orphan-free-fix`: Conker: Live and Reloaded (v2), a game fix: a texture release that no
  heap owns is skipped instead of crashing the game (Press5elect).
- `5345000A.1/stale-buffer-fix`: Jet Set Radio Future (USA), a game fix: a character's file buffer is freed
  once, not twice, so a mission's end no longer reads memory freed by mistake (Press5elect).
- `4B4E001F.1/60fps`: Silent Hill 4: The Room (USA), 60 fps at its normal speed: the engine's rate and
  animation clock, and the timers, steps, damping and blends that count pictures. Films keep their rate (Press5elect).
- `4B4E001F.1` (`widescreen`, `no-film-grain`, `no-depth-of-field`): Silent Hill 4: The Room (USA): 16:9 with
  natural proportions, the films, menus, text and on-screen display at 4:3 (in place of the built-in Widescreen
  patch); the grain over the whole picture off; the blur of scenes out of focus off (Press5elect).
- `4D530031.5` (`480p`, `no-blur`, `widescreen`): Kung Fu Chaos (USA, Asia): the fights drawn with all 480
  lines, not with half of them and the picture before mixed in (progressive when 480p is on); the depth of
  field's blur taken out; the cameras' ratio 16:9, the menus' film strip and overlaid objects at 4:3 (Press5elect).
- `4E4D0009.3/60fps`: Breakdown (USA, v3), 60 fps: the game's frame interval 1 vblank instead of 2 (Press5elect).
- `4E4D0009.3/120fps`: Breakdown (USA, v3), 120 fps for a 120 Hz screen: play at 1 vblank, menus at 2 (60 fps), the
  frame time's floor half a 60 Hz vblank, its movies' ms a vblank halved, held-button repeat, rumble and a HUD
  pulse counted in time instead of frames (Press5elect).
- `55530041.2/120fps`: Splinter Cell Chaos Theory (v2), 120 fps for a 120 Hz screen: the 60 FPS patch's
  changes with the main loop's 1/60 s minimum frame made 1/120 and a view's 0.015 s minimum 1/128,
  and animated textures without a frame rate of their own held to 30 frames a second; for the
  disc's `sc3.xbe` and the Xbox Live update's (Press5elect).
