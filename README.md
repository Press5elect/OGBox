# OGBox

<img width="2560" height="800" alt="ogbox-banner" src="https://github.com/user-attachments/assets/78ce3f48-8183-441a-b84e-7047800667e1" />

**The original Xbox, on your PS5.** OGBox is an unofficial port of
[hakuX](https://github.com/rfandango/hakuX), an emulator for Microsoft's 2001 console, made into
a homebrew title (`PPSA99251`) for jailbroken PlayStation 5 consoles. It's made by Press5elect,
and it was called PSHakuX up to version 0.1.5.

**What's new in 1.1.9:**
- New shaders hardly hold a game up any more: they're compiled in the background, on by default now, and a
  general shader draws until each is ready. A short stop is still possible the first time a game
  shows something.
- With texture upscaling on, the picture no longer comes late at a game's start and then hurries to
  catch up.
- Every game's drawing takes less work, and a busy GPU's finished frames are all shown. `55530041`'s
  first level holds 120 fps at 4x with its mod.
- Fixed: `4D5300D1`'s first start, the glow of `4D53000D`, and a crash as a mission of `5345000A` ended.

**From 1.1.8:**
- Games start on firmware 14.00 and later, and USB drives and fast writes work there (up to 14.42).
- A game no longer leaves at once because its save folder was made by another user of the console.
- Leaving a game in the middle of its save waits until the save is whole.

**From 1.1.7:**
- Games that reuse their own picture run faster, most of all at high internal resolutions.
- Fixed: lights shining through walls, missing character shadows, flickering objects on the ground, a
  black bar beside the picture, a smeared edge above the original resolution, and a freeze when a
  cutscene was skipped.
- New mods: 30 and 60 fps, widescreen and a sharp picture for `4541007D.2`; 30, 60 and 120 fps for
  `4D4A0009.1`.

**From 1.1.6:**
- Games no longer stay at "Starting the game" with the display at 60 Hz, the default setting.
- Either stick can be inverted left and right too, not only up and down.

**Latest release: [v1.1.9](https://github.com/Press5elect/OGBox/releases/tag/v1.1.9).** Download
`OGBox-v1.1.9.zip` and copy it to your console. If you already have 0.0.2 or newer, you don't need
to: OGBox offers the update itself the next time it starts.

> **It's free, and it lives here only.** OGBox costs nothing and is only published on this
> GitHub page. If someone is asking you to pay for it, or offering it from somewhere else, that
> isn't this project.
>
> **No piracy, ever.** There are no games, Xbox BIOS, boot ROM, EEPROM, firmware or keys in this
> repository or in any release, and there never will be. Play backups of games you own, made
> yourself.
>
> **Please report problems here, not to hakuX.** OGBox is built on hakuX (by rfandango and
> contributors) and on xemu's sound chip emulation, but neither project makes or supports it.

## What to expect

This is **experimental** software. 1.1.9 is the twenty-eighth public release, after a long run of
bring-up builds (0.1.1 to 0.1.59). Some games boot and play well. Others won't start, stop
partway, slow down, or lose their graphics or sound. Crashes and in-game glitches can happen.

If you're curious how it works: the Xbox's own x86 code runs directly on the PS5's processor, in
its compatibility mode, instead of being translated. Calls into the Xbox kernel go through a gate
to the emulator's own kernel, the graphics are redrawn through the PS5's Vulkan driver (RADV), and the
sound comes out of the PS5's normal audio output.

When something goes wrong, the file `ogbox-boot.log` in the title folder says what happened (the
run before it is kept as `ogbox-boot.previous.log`). Please attach both when you open an issue.
After a crash, the next start says so once on the game list and copies the crash report to
`ogbox-crash.log` in the title folder, where it stays until the next crash.

**Before you report a game's problem**, please:
1. Use a dump of your own disc that matches Redump (the names in OGBox's game database are
   Redump's). A bad or modified dump causes faults OGBox can't fix.
2. Try the game with every mod, cheat or trainer and XBE patch turned off (and default settings,
   if you can), and say whether it still happens.
3. Include `ogbox-boot.log` (choose **Save the Log** in the quick menu first if it wasn't a crash),
   the game's **Title ID** as its page shows it (with the version after the dot, as in
   `4D530039.1`), your OGBox version and your firmware.

Never attach or link game files, BIOS files or keys.

## Getting started

1. **Install it.** Copy the `PPSA99251` folder from the ZIP to `/data/homebrew/` on the console.
2. **Bring your games.** OGBox reads disc images as `.iso` or `.xiso`, compressed `.cci` and `.cso`
   (the original Xbox's: Cerbios's and Stellar's), images split in parts (`game.1.iso`, `game.2.iso`,
   `game.1.cso`, `game.2.cso`), CHDs made with `chdman createdvd`, and extracted games: a folder with
   its `default.xbe` shows as the game, and any other `.xbe` starts with its folder as the disc. So one
   copy of your games serves both an original Xbox (CCI on Cerbios, CSO on Stellar, folders on any
   modded console) and OGBox. Sega Chihiro games are read from Redump's GD-ROM images (`.cue` or
   `.gdi`, or a CHD made from them) with the game's MAME zip, holding the dump of your own security
   chip, in the same folder or the folder above. Put them wherever suits you:
   - on the console's storage, under `/data/`;
   - on a USB drive or extended storage;
   - on a computer or NAS on your network. In OGBox, open the **Network** tab and pick
     **Add a network share**. It can find SMB servers on your network for you, and NFS works too.

   With the payload loader (elfldr, port 9021) running, OGBox leaves the PS5's sandbox when it
   starts, so USB drives and extended storage show up. To keep it sandboxed, put an empty file
   named `elevation-off.txt` in the title folder.
3. **Start it** from the PS5 home screen. Press CROSS past the experimental notice. The first time,
   OGBox asks where to keep its data (the emulated Xbox hard disk, caches, covers and screenshots):
   the console's storage, a folder of your own, a USB drive or extended storage. A USB drive is
   recommended (OGBox lists it first): games write to the Xbox hard disk and the caches as they
   play, and the console slows a title's writes to its own storage down after a few GB, which slows
   the game; on a USB drive it doesn't. You can change it later in Settings > Data folder, and
   OGBox moves everything for you.
4. **Pick a game.** Your games show as covers, or as a list if you prefer (Settings > Game list).
   - **L1 / R1** switch between the **Internal**, **USB** and **Network** tabs.
   - The **D-pad** moves along your games. **UP** goes to the strip above them: the folders, the
     Xbox dashboard and adding a network share. **DOWN** comes back to the games.
   - **CROSS** opens a folder or starts a game, **SQUARE** starts it from the beginning, **CIRCLE**
     goes back.
   - **L2 / R2** jump a letter back or forward.
   - **TRIANGLE** opens a game's Game Details: its cover, description, Load State, settings,
     patches and saves.
   - **OPTIONS** opens Settings.
   - A USB keyboard works too.
5. **Play.** Press **OPTIONS** in a game for the **quick menu**. The game pauses and a panel slides
   in with Resume, Save state and Load state (10 slots, each with a picture of the moment), Where
   you left off, the game's settings and mods, Restart and Quit. Most settings change the game as it goes
   on; the few it reads only as it starts (the internal resolution, for one) put **Apply Change Now** at the
   top, which starts the game again right where you are. Quit offers to save where you are,
   and the game offers to carry on from there next time.

### The controller

Your DualSense is an Xbox controller: CROSS is A, CIRCLE is B, SQUARE is X, TRIANGLE is Y, R1 is
Black and L1 is White, and L2 / R2 are the triggers. Click the left half of the touch pad for
Back and the right half for Start. OPTIONS is the quick menu for player 1 and Start for the other
players. If you'd rather have OPTIONS as Start, Settings > Interface > **Quick menu button** puts
the quick menu on a half-second hold instead. Each signed-in user's controller is a player (1 to 4),
and the menus show each face button in its Xbox colour (A green, B red, X blue, Y yellow).

**Settings > Controller** changes any of it: which DualSense button is each Xbox button, trigger,
D-pad direction, Start and Back, the sticks (swapped, or inverted: up and down, left and right, or both), and deadzones
for each stick and the triggers, for a worn stick that drifts. A game can have its own (its page >
Settings, or the quick menu), and a change applies at once, even in a game.

**Voice chat:** Settings > Controller > **Xbox Communicator** puts an Xbox Live Communicator (the
Xbox's headset) in each player's controller. Games with voice chat then hear that player's
DualSense microphone, or a headset plugged into the DualSense. The voices a game plays to the
headset (voice chat, or a game that talks to you through it) come out of the TV with the game's
sound; **Headset sound** can put them on that player's controller speaker instead (they go back to
the TV if the controller's speaker can't be used). **Microphone volume** sets how loud you are to the
game. It is off by default.

### Updates

OGBox checks GitHub for a newer release each time it starts (you can turn that off in
Settings > Updates), or when you choose **Updates** in Settings. It tells you what's new and
downloads nothing without asking. The download is checked against GitHub's SHA-256, then only
OGBox's own files are replaced. Your settings, the Xbox hard disk, save states, `boot.txt` and
games are left alone. OGBox then closes, ready to be started again, and if a power cut interrupts
an update, it's undone at the next start.

The first start after an update opens a **What's new** page with the changes since the version
you had, and **Settings > Updates > What's New?** shows every version's changes at any time (UP and
DOWN or a stick scroll, L1 and R1 go a page).

The offer's **What's new** shows the notes of every release since yours (the right stick scrolls),
and **Skip this version** stops that version being offered at each start; a newer one is offered
again, and **Updates** in Settings still installs it. After an update, the files of the version it
replaced are kept in the title folder's `.previous` (until the next update; not when the drive has
less than 256 MB left, and removed first when an update needs their room). **Settings > Updates >
Go back to <version>** puts that version back the same careful way and closes OGBox.

## Settings

Everything hakuX can change, and OGBox's own options, sorted into pages, and on each page into
groups of settings that belong together. The box under the list explains whatever you've
highlighted. LEFT and RIGHT change a setting, TRIANGLE puts it back to its default, SQUARE puts back
the whole page.

**The defaults are the Xbox's own picture and sound.** Anything that changes the look (higher
resolution, anti-aliasing, sharpening and so on) is off until you turn it on.

**Quick setup** (the first row of Picture, for every game or one game) sets the picture in one go:

| | Original | Performance | Beautiful |
| --- | --- | --- | --- |
| For | the Xbox's picture, how OGBox comes | heavy games | a 4K screen |
| Internal resolution | 1x | 1x, scaled up by FSR1 | 4x |
| Edges and sharpness | as the Xbox | as the Xbox | MSAA 4x, sharpening |
| Textures | as the Xbox | as the Xbox | upscaled 4x, anisotropic filtering 16x |
| 16-bit dithering | as the Xbox | as the Xbox | scaled, too fine to see |
| Lights and shadows | as the Xbox | as the Xbox | per-pixel lights, softer shadows |
| Shaders in the background | on | on | on |

Every setting can still be changed afterwards. Aspect ratio, HDR, refresh rate, frame generation,
brightness and sound are left alone.

**Show more settings**, at the end of a page, brings out the detailed ones most games never need. One
that isn't at its default always shows.

- **Picture:** Quick setup, internal resolution (up to 6x), aspect ratio and cropping the overscan;
  *Edges and sharpness* (anti-aliasing: FXAA, SMAA, MSAA, SSAA or Quincunx; the upscaling filter,
  sharpening, the CRT look); *Brightness and Colour*; *HDR*; *Refresh rate and frame generation* (60 or 120 Hz, VRR).
- **Textures and effects:** *Textures* (texture upscaling with its filter, upscaled pixel art and
  text, anisotropic filtering, texture sharpness, foliage coverage); *HD texture packs* (and saving a
  game's textures); *Lighting and Effects* (softer shadows, per-pixel lighting, ambient occlusion).
- **Performance and sound:** the speed limit (100% to 300%, or Unlimited) and Fast disc drive;
  *Frame rate* (the FPS counter, frame pacing, an uncapped frame rate); *Shaders* (compiling in the
  background, building cached shaders at start); *Sound* (sound mixing: as on the Xbox, or Fast;
  HRTF, the Xbox's positional filters on 3D voices).
- **Controller:** which DualSense button is each of the Xbox's, the sticks and their deadzones,
  the rumble's strength, and the Xbox Communicator.
- **XBOX:** language; *Video* (the video cable, screen format, 480p, 720p, 1080i, PAL 60); *Clock*;
  *Xbox hard disk* (its size, and its saves and caches).
- **Advanced** (shown with Interface > Show all settings): *Graphics* (internal resolutions
  above 6x, exact depth, the GPU on its own cores); *Sound* (the resampler: Normal, Sinc or Linear);
  *Xbox* (memory: 64 MB, or the 128 MB upgrade some patches need, Auto picks it when such a patch is
  on; switching programs without restarting); *Storage and log*; *Diagnostics*.
- **Network and shares:** *Xbox Live* through Insignia per game (see
  [docs/insignia.md](docs/insignia.md): no patches, mods or cheats while it is on; signing up);
  *System link* (off, LAN or XLink Kai, with their addresses); *Saves* kept in sync with a share or
  a USB drive; and the network shares.
- **Game list:** which places show, the view (Covers, List, Shelves and more), covers and
  descriptions, the order, and disc sizes.
- **Interface:** the theme (Dark, or Code with its falling green code) and the startup video;
  *DualSense* (the quick menu button, Circle confirms, vibration, the light bar); *Accessibility*
  (larger text, high contrast, reduce motion).
- **Updates:** looking for updates and downloading game fixes at start, cheats, and going back to
  the version before.

Any game can have its own Picture, Performance and sound, Controller, XBOX and Advanced settings:
open its page and choose **Game settings** (TRIANGLE puts one back to Default). Settings are kept
in `/data/ogbox/settings.txt`, and each game's in `/data/ogbox/games/<title ID>.<version>.txt`.

## More to explore

**Covers and descriptions.** OGBox finds each game's cover on libretro's thumbnails first (by the
disc's Redump name, or its title ID), then MobCat's box art (looked up by the disc's title ID and
version, so your own release's box, or its thumbnail where there is no scan), and finally the
picture inside the disc itself. A whole folder's covers download in one go, with a progress bar, and are kept in the
data folder's `covers`, named after the game's file (`Halo 2 (USA).iso` gets `Halo 2 (USA).png` or
`.jpg`). Want a different cover? Put your own picture there under the game's file name: it wins
over every download, and OGBox never deletes it. Game descriptions come from Wikipedia. You can
turn downloads off in Settings > Game list.

**Mods, patches and cheats.** A game's page lists what's available for it:
- hakuX's mods (60 and 120 fps mods, game fixes) and OGBox's own;
- XBE patches for widescreen, 60 fps and video modes, gathered from Jay's PatchHub and GitHub
  collection, icup321's XboxGraphicalPatches and OgXHD, all off by default;
- cheats.

Everything is checked against your exact release of the game first. One made for a different
release is greyed out, so it can't be turned on by mistake. **Game fixes** are mods a game needs
to run properly: they're always on and shown greyed out, so you can see what's applied.
`ps5/mods/README.md` explains how to write your own. When it starts, OGBox fetches the mods and
patches that are new or changed in this repository (Settings > Updates > Download game fixes at
start, on by default), checks each against its listed checksum, and says which games got fixes.

**Your own patches.** Copy `.jmp` (Jay's Magic Patcher), `.ips` and `.bps` patches into the data
folder's `patches` folder (`/data/ogbox/patches` unless you chose another data folder; one level of
folders inside it is fine, to keep it tidy). OGBox works out which game each is for: a BPS by the
checksum of the `default.xbe` it was made from, a JMP by the checksum or title ID on its `version=`
line, and an IPS (or a JMP that says neither) by the title ID or the game's name in its file or
folder name (`4D530064 hud.ips`, `4D530064/hud.ips`, `Starfall Tactics 60fps.ips`). They show on
the game's Game Patches screen under **Your patches**, off until you turn them on. A file nothing
ties to a game is listed under **Add a patch from the patches folder** on every game's screen:
pick it to attach it to that game (and again to detach it). The same checks apply as for the
other patches: one made for another release, or a `.jmp` with a line OGBox can't read (the line
number is shown), is greyed out. An IPS file can't say which release it is for, so attach one only
to the game it was made for. Files over 4 MiB, names with `/`, `\`, `:` and the like or `..`, and
more than 64 for one game are left out; the boot log lists every file it found for the game and
whether it was applied. OGBox's updates, game-fix downloads and rollbacks never write in that
folder (moving the data folder in Settings > Data folder moves it with the rest).

**HD texture packs.** OGBox can replace a game's textures with your own. Set **Save textures** to
**Originals** (Settings > Textures and effects, for one game) and play: each texture the game uses is
saved once into the data folder's `textures/<title ID>/dump` (or a USB drive's `OGBox/textures/<title
ID>/dump`, if **Textures saved on** names one), compressed ones as DDS and the rest as PNG,
named `tex_<16-digit code>_<width>x<height>_<format>`. Edit or upscale a file to 1 to 8 times its
size (2x, 4x, 8x), keep `tex_<code>` in its name, and put it in `textures/<title ID>` (any
subfolder but `dump`): with **HD texture packs** on (the default) it replaces that texture. PNG
packs go up to 2048 x 2048; DXT1, DXT3 and DXT5 DDS files can be larger. The log says how many
replacements it found and why any was refused. [`docs/texture-packs.md`](docs/texture-packs.md)
has the details.

**Trainers.** OGBox runs the Xbox's `.etm` and `.xbtf` trainers, the way Evolution-X and
XBMC4Xbox did. It doesn't come with any: copy yours into the data folder's `trainers` folder,
`/data/ogbox/trainers`, or a USB drive's `OGBox/trainers`, or use **Settings > Updates > Download
cheats for your games**, which downloads the Xbox scene's trainers that xbased keeps on GitHub into
the data folder's `trainers` folder (third-party files, not part of OGBox: only for games you own;
files already there are kept). "Your games" are the ones OGBox has seen: in the folders the game
list opened, played, or with saves on the Xbox hard disk; **Download all cheats** gets every game's
(about 960 files). A game's page also downloads its own cheats in the background when it has none
yet. Each game lists the trainers made for
it; ones made for another release are greyed out. Pick one, set its options, and they apply as the
game starts. Options marked IGK can also be switched in the game with the controller, just like on
the Xbox.

**The Xbox hard disk.** The hard disk manager (on the left, and in Settings) lists every game with
saves, newest first, and each save by name, date and size. You can copy saves out, move them,
delete them, or bring them back in from the data folder's `backups/saves` or a USB drive's
`OGBox/saves`. **Empty the cache drives** clears X:, Y: and Z:, which games simply fill again.

**Saves in sync between consoles.** In the hard disk manager, **Keep saves in sync with...** picks a
network share (or a USB drive). From then on your saves are kept the same both ways with
`OGBox/Saves/UDATA` there: when OGBox starts, after each game, and with **Sync now**. Every PS5 that
syncs with the same share has the same saves, as Crux2 does with its memory cards. The folder is
laid out like the Xbox's own `E:\UDATA`; the saves in it are signed as OGBox signs them (see the
next paragraph), so other OGBox and hakuX installs take them as they are, and a real Xbox doesn't. A
save changed on both sides keeps the newer one, and the other goes to `OGBox/Saves/.older` (on the
console, the data folder's `backups/older saves`), so nothing is lost. A save deleted on one side
only comes back from the other, so while the saves are kept in sync, **Delete** in the hard disk
manager asks whether to delete it **here and on** the share too (or only here). **Saves on
<share>...** lists the saves on the share by game, those of other consoles too, and deletes a save,
or all of a game's, there (and on this console when it has it as well), so the next sync doesn't
bring it back. Deleting can't be undone; another PS5 syncing with the same share still has its own
copy and sends it back, so delete it there too. Settings > Network and shares turns the sync on or off.

**Saves from a console.** Xbox games sign their saves with keys of the console's, which OGBox doesn't
have (it signs as a console of its own), so a save made on an Xbox, in xemu or by an Xbox 360's
backward compatibility is refused by the game ("Unable to load"). OGBox can re-sign them, as hakuX's
Android app does, with your own dumps: put `mcpx.bin` (the MCPX 1.0 boot ROM, 512 bytes) and
`bios.bin` (that console's BIOS) in the data folder's `console` folder, and for saves locked to the
console that console's `eeprom.bin` too (an Xbox 360's HD key, as 32 hex digits, can go in
`hdkey.txt` instead). Then copy the saves to the hard disk as usual (bring them in, sync or FTP):
when the game starts, OGBox re-signs its saves that the other console signed, and leaves every other
file as it is (the boot log's `saves:` lines say what it did). The keys are read when a game starts
and never kept or sent anywhere; OGBox includes none.

**The Xbox dashboard.** OGBox doesn't include it, but if your emulated hard disk has `xboxdash.xbe`
on its C: drive (`hdd/Partition2` in the data folder), an **Xbox dashboard** entry appears on the
left.

**`boot.txt`** (copy `boot.example.txt`) holds hakuX options (`scale=2`, `uncap`, ...) for every
game, on top of the settings. If its first line names a disc image and it has an `autoboot` line,
that game starts straight away, skipping the list.

**Where your data lives.** The Xbox hard disk is in the data folder's `hdd`, save states in
`states` and shader caches in `cache` (the data folder is `/data/ogbox` unless you chose another).
All of it sits outside the title folder, so updating is just replacing that folder. If you're
coming from 0.1.5 or older, the first start renames the old `/data/pshakux` for you.

One quirk: hakuX can't yet stop a game and start another in the same run, so starting a new game
or loading a state restarts the title with arguments (`--boot <image>`, `--loadstate <file>`,
`--relaunch`, `--hdd <folder>`, `--option <opt>`). A game that switches to another of its own XBEs
restarts the same way, keeping its last frame on screen meanwhile.

## Building it yourself

You'll need **LLVM 20's clang** (clang 18 can't link RADV's weak imports) and my PS5 stack checked
out next to this repository:
- `PS5_Vulkan`: the RADV archive, the link recipe, the native tool and `libc.prx`;
- `PS5_PayloadSDK`: the SDK fork, pinned;
- `PS5_Mesa`, only if you want to rebuild the RADV archive.

```bash
PS5_CLANG=/usr/lib/llvm-20/bin/clang bash ps5/tools/build.sh       # dist/PPSA99251/
PS5_CLANG=/usr/lib/llvm-20/bin/clang HAKUX_SRC=<a hakuX tree> bash ps5/tools/build.sh
                                                    # hakuX from a work tree instead
python3 ps5/tools/stage-notices.py --check dist/PPSA99251   # the release check
tests/run-pc-tests.sh --fetch                       # every PC test (patches, images, shares,
                                                    # updater, menus); CI runs it on each push
ps5/tools/deploy.sh                                 # upload over the console's FTP server
```

hakuX's source isn't kept here. `ps5/tools/fetch-hakux.sh` fetches it at the pinned revision into
`vendor/hakuX`, and `ps5/tools/prepare-hakux.sh` copies it (or the tree `HAKUX_SRC` names) into
`build/hakux-src` and applies `ps5/patches/hakux/ps5.patch` on top. That one patch is every change
OGBox makes to hakuX: the native CPU backend, save states, trainers, CHD images, the PS5
adaptations, and the work merged from hakuX-lr. Its header lists the commits it was made from,
with their authors. So this repository at a release's tag, plus hakuX at the pin, is that
release's complete source.

What the PS5 needs in place of hakuX's Android parts lives in `ps5/hakux/`:

| hakuX on Android | OGBox on the PS5 |
| --- | --- |
| FEXCore (the guest CPU, `native/cpu/cpu.cpp`) | the native backend (`native/cpu/cpu_native.c`, `NC_CPU=native`), a weak stub until it is there (`ps5/hakux/cpu/cpu_stub.c`) |
| AAudio (`native/dev/apu/out.c`) | `sceAudioOut`, 48 kHz, 256-sample blocking writes (`ps5/hakux/apu/out_ps5.c`) |
| the activity's window and its swapchain (`hw/xbox/hle/vk/swapchain.c`) | a host-owned image: the front frame handed to the title, which draws it on its own display (`ps5/hakux/hle/present_host.c`) |
| AHardwareBuffer guest RAM (zero copy) | hakuX's own copy fallback |
| system properties, prctl, eventfd, gettid, memfd | `ps5/hakux/compat` (properties from `boot.txt` and `props.txt`; memfd through the platform layer) |
| SDL3, JNI, the app (`native/app`) | OGBox's front end, `ps5/src/ogbox_main.cpp`, on the Core seam (`ps5/src/core/ogbox_core.h`) |

The front end talks to the emulator only through the Core (`ps5/src/core/ogbox_core.h`).

## Credits

The source history of OGBox's own PS5 work, and the attribution it requires, are in
[`PROVENANCE.md`](PROVENANCE.md). The legal terms are in [`NOTICE`](NOTICE).



- **hakuX** by rfandango and its contributors (GPL-3.0-or-later): the emulator. Its MCPX APU is
  xemu's (LGPL-2.1-or-later), with Hatari's DSP56300 emulation (GPL-2.0-or-later); its kernel
  export table is nxdk's (CC0). The voice processor's measured behaviour is from raddad772's
  tests on a retail console (xemu pull request #3105, LGPL-2.1-or-later), by way of
  CallistoNTG's hakuX port.
- **xemu**'s Xbox Live Communicator (Ryan Wendland and Fred Hallock, LGPL-2-or-later): the
  description of the device that OGBox's own follows.
- **OGBox's logo** (the green X and the name) by Press5elect: `ps5/art/ogbox-logo.png`, the
  title's icon and launcher pictures (`ps5/tools/make-title-art.py`) and the start screen.
- **Crux2** and **Kelvin** by Press5elect: the console platform code (the boot log, the crash
  report, the clock, the thread priorities, the virtual file layer), the build and release tools,
  and the high-base link.
- **PS5 Vulkan Template, PS5_Vulkan, PS5_Mesa and the payload SDK fork** by Mihawk: the
  foundation, RADV on the console and the platform layer.
- **Crux2's frame generation** (Press5elect; GPL-3.0-or-later), with **AMD FidelityFX** (FSR 3 optical
  flow; MIT), **MihawkGen** (Mihawk; GPL-3.0-or-later) and NVIDIA Image Scaling (MIT, carried in the
  compute passes but not used by OGBox): Settings > Picture > Refresh rate and frame generation.
- **hakuX-lr** (PortareOS and its contributors; GPL-3.0-or-later): graphics, audio, disc and kernel
  improvements taken into the core.
- **xbased** (crazyriddler's hakuX fork, by way of Prodigy488's xbased-modern-gui; GPL-3.0-or-later):
  CPU, GPU and kernel fixes taken into the core.
- The hakuX contributors whose open pull requests to hakuX were taken in: Jbbrack03, Robby Czesany
  and Möhle Jonas. **Cxbx-Reloaded's xbox_kernel_test_suite** (the Cxbx-Reloaded team; GPL-2.0)
  measured the kernel against a console: no code of it is in OGBox.
- **libchdr** (Romain Tisserand; BSD-3-Clause), with the LZMA SDK, zstd and dr_flac: CHD images.
- **SMAA** (Jorge Jimenez, Jose I. Echevarria, Belen Masia, Fernando Navarro, Diego Gutierrez; MIT):
  the SMAA anti-aliasing shader and its area and search textures.
- **XBMC4Xbox** (Team XBMC, from team xored; GPL-2.0-or-later): the trainers' formats and the
  loader's functions that trainers call (hakuX-native's `native/core/trainer.c`).
- curl, OpenSSL, libpsl, libzip, RapidJSON and Mozilla's certificate list (as certifi carries it):
  the updater, as Crux2 has it.
- libslirp, nv2a_vsh_cpu, xxHash, glslang, volk, Dear ImGui, libktx, tinygltf, GLM, libsmb2,
  libnfs, zlib, Mesa, LLVM's runtime: every part, its authors and its licence are in
  `ps5/notices/components.json`, and in `licenses/README.txt` in the title folder.

## Licence

OGBox is GPL-3.0-or-later (`LICENSE`). Press5elect's own code carries an attribution term
under the GPL's section 7(b): keep "OGBox by Press5elect" (and "Crux2 by Press5elect" or
"Kelvin by Press5elect" for the files made from those projects) in the source notices and the
legal notices of any work based on it, however it is made, with AI tools included. The term
covers Press5elect's code and logo only, not hakuX's or xemu's. `NOTICE` has it in full.

"Xbox" is a trademark of Microsoft Corporation; "PlayStation", "PS5" and "DualSense" are
trademarks of Sony Interactive Entertainment. This project is not affiliated with either.

## Release notes and history

- [`docs/releases/`](docs/releases/README.md): the notes of every release, and a short
  [changelog](docs/releases/CHANGELOG.md).
- [`docs/history/bring-up.md`](docs/history/bring-up.md): the builds before the first release
  (0.1.0 to 0.1.59), and why the port is built the way it is.
- [`docs/README.md`](docs/README.md): the index of all the documentation, for users and for
  people (and agents) working on OGBox.
