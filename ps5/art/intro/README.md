# The startup video

`intro_a.ivf` to `intro_d.ivf` (VP9, 1920 x 1080, 60 frames a second, 8 s each) and `intro.wav`
(48 kHz 16-bit stereo) play when OGBox starts (ps5/src/ogbox_intro.cpp; Settings > Interface >
Startup video). Inside a dark machine full of green fog, drops gather into a liquid orb between an
upper crown of seven pods and a receiver bowl; the pods light, the orb pulses and flares, and the
OGBox logo comes forward out of the light. The four files are the same eight seconds along four
camera paths (a: Ascent, b: Crown, c: Sweep, d: Approach); OGBox picks one at each start, and the
sound is the same for all of them: a low drone and rumble, metal groans, radio static and distant
garbled transmissions, a boom at the flare and one deep hit at the logo.

All of it is made from the sources in `src/`, by Press5elect, GPL-3.0-or-later like the rest of
OGBox: the models are built from primitives in `main.js`, the sound is synthesized in `audio.py`
(no recordings), and the logo is `ps5/art/ogbox-logo.png`.

To make them again (Node.js 18+, Python 3 with NumPy, ffmpeg with libvpx, Playwright's Chromium):

```sh
cd ps5/art/intro/src
npm install three@0.187.0 playwright      # three.js (MIT): the renderer, not shipped
cp ../../ogbox-logo.png logo.png
node render.js                            # video_a.mp4 .. video_d.mp4, every frame drawn in Chromium
                                          # (SwiftShader): about 2 min a path
python3 audio.py ../intro.wav             # the sound, timed to main.js's timeline (T)
for k in a b c d; do for p in 1 2; do ffmpeg -y -i video_$k.mp4 -an -c:v libvpx-vp9 -b:v 0 -crf 22 \
  -pass $p -passlogfile vp9_$k -row-mt 1 -tile-columns 2 -g 120 -auto-alt-ref 1 -lag-in-frames 25 \
  -deadline good -cpu-used 1 -pix_fmt yuv420p -f ivf \
  $([ $p = 1 ] && echo /dev/null || echo ../intro_$k.ivf); done; done
```

The colours are BT.601 studio range (ffmpeg's default from RGB), as the player turns them back.
`node render.js stills a 1.0 2.6 5.6` writes single frames of a path (`s_a_<t>.png`) to look at.
A new camera path is one more entry in `main.js`'s `PATHS`, its file in `ps5/assets.json`, and its
letter in `ogbox_main.cpp`'s `introFrame`.
