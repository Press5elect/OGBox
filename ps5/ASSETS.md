# Assets

The assets the title ships, written from `ps5/assets.json` by
`ps5/tools/build-assets.py --notices`. Only assets with a clear licence are
shipped: in PS5_VulkanTemplate, the asset pack's other files (the `assets`
submodule) stay out, and the samples that use them get the replacements here.

| Path under `/app0/assets/` | Asset | Author | Licence | Samples |
| --- | --- | --- | --- | --- |
| `Roboto-Medium.ttf` | [Roboto Medium](https://fonts.google.com/specimen/Roboto) | Christian Robertson (Google Fonts) | Apache-2.0 | all |
| `ShareTechMono-Regular.ttf` | [Share Tech Mono](https://fonts.google.com/specimen/Share+Tech+Mono) (none; the menus' typeface) | Carrois Type Design, Ralph du Carrois (Google Fonts) | OFL-1.1 | all |
| `Inter-Medium.ttf` | [Inter Medium](https://fonts.google.com/specimen/Inter) (a static instance of google/fonts bbda7253fc36's ofl/inter/Inter[opsz,wght].ttf at wght 500, opsz 14 (fontTools varLib.instancer, the names kept: the licence reserves none); the menus' typeface (OGBox 0.0.3)) | The Inter Project Authors (Rasmus Andersson; Google Fonts) | OFL-1.1 | all |
| `Inter-SemiBold.ttf` | [Inter SemiBold](https://fonts.google.com/specimen/Inter) (a static instance of google/fonts bbda7253fc36's ofl/inter/Inter[opsz,wght].ttf at wght 600, opsz 14 (fontTools varLib.instancer, the names kept: the licence reserves none); the menus' typeface (OGBox 0.0.3)) | The Inter Project Authors (Rasmus Andersson; Google Fonts) | OFL-1.1 | all |
| `Manrope-Bold.ttf` | [Manrope Bold](https://fonts.google.com/specimen/Manrope) (a static instance of google/fonts bbda7253fc36's ofl/manrope/Manrope[wght].ttf at wght 700 (fontTools varLib.instancer, the names kept: the licence reserves none); the menus' typeface (OGBox 0.0.3)) | The Manrope Project Authors (Mikhail Sharanda; Google Fonts) | OFL-1.1 | all |
| `Manrope-ExtraBold.ttf` | [Manrope ExtraBold](https://fonts.google.com/specimen/Manrope) (a static instance of google/fonts bbda7253fc36's ofl/manrope/Manrope[wght].ttf at wght 800 (fontTools varLib.instancer, the names kept: the licence reserves none); the menus' typeface (OGBox 0.0.3)) | The Manrope Project Authors (Mikhail Sharanda; Google Fonts) | OFL-1.1 | all |
| `ogbox-logo.png` | [OGBox logo](https://github.com/Press5elect/OGBox) (none; shown scaled until the game's first frame) | Press5elect | GPL-3.0-or-later | all |
| `intro_a.ivf` | [OGBox startup video, camera path A (Ascent)](https://github.com/Press5elect/OGBox) (made from ps5/art/intro/src (README.md there); one of the four is played at each start of OGBox (after OGBox 1.1.0)) | Press5elect | GPL-3.0-or-later | all |
| `intro_b.ivf` | [OGBox startup video, camera path B (Crown)](https://github.com/Press5elect/OGBox) (made from ps5/art/intro/src (README.md there); one of the four is played at each start of OGBox (after OGBox 1.1.0)) | Press5elect | GPL-3.0-or-later | all |
| `intro_c.ivf` | [OGBox startup video, camera path C (Sweep)](https://github.com/Press5elect/OGBox) (made from ps5/art/intro/src (README.md there); one of the four is played at each start of OGBox (after OGBox 1.1.0)) | Press5elect | GPL-3.0-or-later | all |
| `intro_d.ivf` | [OGBox startup video, camera path D (Approach)](https://github.com/Press5elect/OGBox) (made from ps5/art/intro/src (README.md there); one of the four is played at each start of OGBox (after OGBox 1.1.0)) | Press5elect | GPL-3.0-or-later | all |
| `intro.wav` | [OGBox startup video's sound](https://github.com/Press5elect/OGBox) (made by ps5/art/intro/src/audio.py; played with the startup video, the same for every camera path (after OGBox 1.1.0)) | Press5elect | GPL-3.0-or-later | all |
