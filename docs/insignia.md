# Xbox Live through Insignia

[Insignia](https://insignia.live) runs replacement Xbox Live servers. OGBox connects to them with
Settings > Network and shares > Connection: **Xbox Live: Insignia** (the Xbox's traffic then goes out
through the PS5's connection, and its names are looked up with Insignia's DNS server,
`46.101.64.175`, unless you set another under DNS server).

**Untested on the console.** This is the first build with Insignia turned on; it has not been
run against Insignia's servers on a PS5 yet.

## Online mode: keep it on

Insignia bans players whose games run patched or faster than on an Xbox. **Online mode** (same
page) makes a game run as on the Xbox: no frame-rate patches, mods, cheats or trainers, and the
speed limit and uncapped frame rate held at the Xbox's. Game fixes stay on: they only make a game
run as it does on the Xbox. Its default, *With Insignia*, turns it on whenever the connection is
Insignia; *Always* and *Off* are the other choices. With Insignia and Online mode off, the page
warns you.

Picture settings (resolution, anti-aliasing, upscaling, frame generation) change only how OGBox
shows the picture, not the game, and are not affected.

## Signing up: three steps

OGBox includes no Xbox file. You need, from **your own** Xbox:

- nothing for steps 1 and 3;
- for step 2, the Xbox dashboard: copy `xboxdash.xbe` and its folders from your Xbox's C: drive
  (dashboard 5960) into the emulated hard disk's C: drive, `hdd/Partition2` in OGBox's data
  folder (Settings > Network and shares shows the full path).

1. **Register the console, once.** Get the Insignia Setup Assistant disc image from insignia.live
   (its Connect guide), put it with your games and start it like a game, with the connection set
   to Insignia. It registers this console with Insignia.
2. **Create or recover your account.** Settings > Network and shares > **Open the Xbox dashboard**
   (it shows once the dashboard is on the hard disk; the dashboard's card on Home starts it too).
   In its Xbox Live pages, make a new account, or recover one you made before.
3. **Sign in from a game.** Start a game that plays on Xbox Live, open its Xbox Live menu and sign
   in. Keep Online mode on while you play.

Unlike xemu, which emulates the Xbox's hardware and needs its boot ROM, BIOS and a hard disk image,
OGBox emulates the Xbox's kernel itself and needs none of them: only the dashboard above, and only
for the account pages.
