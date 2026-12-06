# Xbox Live through Insignia

[Insignia](https://insignia.live) runs replacement Xbox Live servers. OGBox connects a game to them
when you turn it on for that game: on the game's page, press **Xbox Live: Off** (it becomes
**Xbox Live: On**; press it again to turn it off). The same switch is in the game's Settings >
Network. It is off for every game until you turn it on for one. The Xbox's traffic then goes out through the
PS5's connection, and its names are looked up with Insignia's DNS server, `46.101.64.175`, unless
you set another under Settings > Network and shares > DNS server. The app's Connection (off, LAN,
XLink Kai) is for system link only; a game with Insignia on uses Insignia whatever it says.

The Xbox dashboard, started with no disc, has a switch of its own: Settings > Network and shares >
**Xbox dashboard on Insignia**.

**Untested on the console.** It has not been run against Insignia's servers on a PS5 yet.

## No cheating online

Insignia bans players whose games run patched or faster than on an Xbox, and nobody plays online
with an advantage from OGBox. While a game has Insignia on:

- its **Game Patches** screen doesn't open, from the game's page or from the quick menu: OGBox says
  Xbox Live (Insignia) is on, and that turning it off in the game's Settings > Network brings
  patches and mods back;
- every XBE patch, mod, cheat and trainer is left out at the start (the core's `online` word), the
  speed limit and the uncapped frame rate held at the Xbox's, and so are a `boot.txt`'s `mods=`,
  `NC_SPEED` and save state. The game fixes that can't be turned off stay: they only make a game run as
  it does on the Xbox, and only those OGBox ships count (their checksums are built in,
  `ps5/src/core/ogbox_gamefix_list.h`: a mod that calls itself a game fix is still a mod);
- Insignia's connection (`net=nat`, `dns=`) comes only from the game's setting, with all of the above:
  a `boot.txt` that asks for it on its own is not connected;
- there are **no save states**: a state can hold the game patched or cheated. The game's page shows
  Play (from the start) and no Load State; where you left off without Insignia is kept for later;
- there is **no quick menu**: it pauses the game, and an online game can't wait. OPTIONS is the Xbox's
  Start; **hold OPTIONS** for a second and a half to go back to the game list.

Your choices on the Game Patches screen are not changed: with Insignia off again, the patches, mods,
cheats and trainer you had on are on again.

Picture settings (resolution, anti-aliasing, upscaling, frame generation) change only how OGBox
shows the picture, not the game, and are not affected.

## Signing up

Settings > Network and shares > Sign up for Insignia shows these steps.

1. **insignia.live/connect** (on a computer or phone): choose *Xbox Live*, and for *Which console or
   emulator will you use?* choose *Xemu*.
2. **Get the Setup Assistant**: the latest from
   [setup-assistant-release](https://github.com/insignia-live/setup-assistant-release/releases),
   `Insignia-Setup.iso` or `default.xbe` (in a folder of its own). Put it with your games.
3. **Register the console, once**: on the Setup Assistant's page, press Xbox Live to turn it on; start it, register the Xbox, and wait for the message that it was registered.
4. **Test the connection**: exit the Setup Assistant, turn **Xbox dashboard on Insignia** on, open
   the Xbox dashboard (Settings > Network and shares > Open the Xbox dashboard, or its card on Home),
   go to its Xbox Network Settings and run the Connection Test.
5. **Your subscription**: give your email address in step 6 of insignia.live/connect to get your
   subscription address, then make or recover your account in the dashboard's Xbox Live pages.
6. **Play**: on the game's page press Xbox Live to turn it on, start the game and sign in from its Xbox
   Live menu.

OGBox includes no Xbox file. Steps 4 and 5 need the Xbox dashboard from **your own** Xbox: copy
`xboxdash.xbe` and its folders from your Xbox's C: drive (dashboard 5960) into the emulated hard
disk's C: drive, `hdd/Partition2` in OGBox's data folder (Settings > Network and shares shows the
full path).

Unlike xemu, which emulates the Xbox's hardware and needs its boot ROM, BIOS and a hard disk image,
OGBox emulates the Xbox's kernel itself and needs none of them: only the dashboard above.
