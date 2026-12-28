/*
 * OGBox - hakuX for PS5
 * Copyright (C) 2026 Press5elect
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Additional terms (GPL-3.0 section 7(b)): keep the attribution "OGBox by Press5elect"; see NOTICE.
 *
 * The settings (ogbox_settings.h). The words and defaults are hakuX's (android/app/src/main/res/
 * values/strings.xml, data/AppPrefs.kt) where the setting is hakuX's; a few say what differs on
 * the console (no phone: "auto" is English, the network's addresses are written in the file).
 */
#include "ogbox_settings.h"

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <deque>
#include <dirent.h>
#include <string>

#include <sys/stat.h>
#include <unistd.h>

#include "platform/ps5_bootlog.h"
#include "core/ogbox_patches.h"
#include "ogbox_pad.h"

// libSceSystemService (the SDK's stub): the PS5's settings, parameter 1 its system language
extern "C" int sceSystemServiceParamGetInt(int param_id, int *value);

namespace ogbox {

namespace {


constexpr const char *kSettingsFile = "/data/ogbox/settings.txt";
constexpr const char *kGamesDir = "/data/ogbox/games";

const std::vector<Choice> kOnOff = { { "0", "Off" }, { "1", "On" } };

/* 0.0.9: a choice for each step of a range, its words made here and kept as long as the options;
 * at 0 the words zero says, at the low end the words low says (nullptr: the number). */
std::vector<Choice> rangeChoices(int from, int to, int step, const char *zero, const char *low = nullptr,
	const char *unit = "", const std::vector<int> &extra = {})
{
	static std::deque<std::string> words;
	std::vector<int> values;
	for (int v = from; v <= to; v += step) {
		values.push_back(v);
	}
	values.insert(values.end(), extra.begin(), extra.end());
	std::sort(values.begin(), values.end());
	std::vector<Choice> out;
	for (int v : values) {
		words.push_back(std::to_string(v));
		const char *value = words.back().c_str();
		if (v == 0 && zero) {
			words.push_back(zero);
		} else if (v == from && low) {
			words.push_back(std::to_string(v) + " " + low);
		} else {
			words.push_back((from < 0 && v > 0 ? "+" : "") + std::to_string(v) + unit);
		}
		out.push_back({ value, words.back().c_str() });
	}
	return out;
}

} // namespace

/* 0.0.9: HDR's white levels and peaks (the settings' choices, and Adjust HDR brightness's steps) */
std::vector<Choice> hdrWhiteChoices()
{
	static const std::vector<Choice> c = [] {
		std::vector<Choice> v = rangeChoices(80, 400, 10, nullptr, nullptr, " nits", { 203 });
		for (Choice &x : v) {
			if (std::strcmp(x.value, "203") == 0) {
				x.label = "203 nits (reference)";
			}
		}
		return v;
	}();
	return c;
}

std::vector<Choice> hdrPeakChoices()
{
	static const std::vector<Choice> c = [] {
		std::vector<Choice> v = rangeChoices(400, 1000, 100, nullptr, nullptr, " nits", { 1250, 1500, 1750, 2000, 2500, 3000, 4000 });
		v.insert(v.begin(), Choice{ "0", "Off" });
		return v;
	}();
	return c;
}

namespace {

std::vector<Option> makeOptions()
{
	std::vector<Option> o;
	/* In the settings screen's order: its pages and, on each, the groups of layout() below (the words
	 * and choices are kept short; the keys and values never change, so settings.txt and a game's
	 * settings carry over). settings.txt is written in this order too. */
	// ---- Picture
	o.push_back({ "render_scale", Section::Graphics, "Internal resolution",
		"1x: the Xbox's default. 2x for a 1080p screen, 3x for a 1440p screen, 4x for a 4K screen. Above that the "
		"picture is drawn larger than the screen and shrunk to it, smoother, at a much higher cost (7x to 12x: "
		"Settings > Advanced).",
		{ { "1", "1x (Xbox default)" }, { "2", "2x" }, { "3", "3x" }, { "4", "4x" }, { "5", "5x" }, { "6", "6x" },
			{ "7", "7x" }, { "8", "8x" }, { "9", "9x" }, { "10", "10x" }, { "11", "11x" }, { "12", "12x" } },
		"1", true });
	o.push_back({ "aspect", Section::Graphics, "Aspect ratio", "The picture's shape on the TV. Auto: as the game draws it.",
		{ { "auto", "Auto" }, { "4:3", "4:3" }, { "16:9", "16:9" }, { "stretch", "Stretch to the screen" } },
		"auto", true });
	/* 0.1.59: the overscan a TV hides, cropped (hakuX-lr's 3/80 a side: the picture keeps its shape) */
	o.push_back({ "crop_overscan", Section::Graphics, "Crop overscan",
		"Hides the picture's edges (3.75% a side) as a TV of the time did, where some games leave garbage or black "
		"borders.", kOnOff, "0", true });
	/* 0.1.58: the anti-aliasing (the key stays "fxaa": its "1" is FXAA, as before). 1.1.5: MSAA is one of its
	 * choices (an option of its own, "msaa", before: aaMerge), alone or with SMAA for what it leaves (cut-out
	 * textures): aaFilter and aaSamples say what a value is made of. MSAA is the core's (hakuX-native's
	 * vk/back.c, NC_HLE_MSAA 2 or 4), the others are OGBox's */
	o.push_back({ "fxaa", Section::Graphics, "Anti-aliasing",
		"Smooths jagged edges. FXAA: the lightest and softest. SMAA: sharper. MSAA: smooth edges on 3D shapes with "
		"sharp textures; 4x is smoother and costs more, the more at higher internal resolutions. + SMAA: also "
		"smooths the edges the first one leaves. SSAA: the best picture quality, but it may tank performance. "
		"Quincunx: the original Xbox's default, very smooth and soft (it raises the internal resolution to the "
		"screen's at least; Sharpening brings back detail).",
		{ { "0", "Off" }, { "1", "FXAA" }, { "smaa", "SMAA" }, { "msaa2", "MSAA 2x" }, { "msaa4", "MSAA 4x" },
			{ "msaa2_smaa", "MSAA 2x + SMAA" }, { "msaa4_smaa", "MSAA 4x + SMAA" }, { "ssaa", "SSAA" },
			{ "ssaa_smaa", "SSAA + SMAA" }, { "quincunx", "Quincunx" } }, "0", true });
	/* 0.0.9: SSAA's down-sampling filter (ssaa.frag: the box average, or Lanczos-2) */
	o.push_back({ "ssaa_filter", Section::Graphics, "SSAA down-sampling",
		"For SSAA: Soft: default. Sharp: a Lanczos filter, crisper edges and less shimmer on fine patterns, with a "
		"faint halo along hard edges.",
		{ { "soft", "Soft" }, { "sharp", "Sharp (Lanczos)" } }, "soft", true });
	/* 0.0.6: Bilinear (Sharp) and FSR1 (AMD's EASU) in place of Snapdragon GSR ("sgsr" reads as FSR1) */
	o.push_back({ "upscale", Section::Graphics, "Upscaling filter",
		"Bilinear: the default. FSR1 scales the picture up to 4K; it does nothing at an internal resolution above 4x.",
		{ { "bilinear", "Bilinear" }, { "sharp", "Bilinear (Sharp)" }, { "fsr", "FSR1" } }, "bilinear", true });
	/* FSR1's second pass, RCAS (AMD's sharpening after EASU: ogbox_main.cpp, rcas.frag), shown with FSR1
	 * only (settingsModel); its stops as AMD's FsrRcasCon takes them: 2, 1 and 0.5 */
	o.push_back({ "fsr_sharpness", Section::Graphics, "FSR1 sharpening",
		"For FSR1: AMD's sharpening after the upscale (RCAS), as FSR1 is meant to be used. Medium: the default. "
		"Off: FSR1's upscale alone, softer.",
		{ { "off", "Off" }, { "low", "Low" }, { "medium", "Medium" }, { "high", "High" } }, "medium", true });
	o.push_back({ "sharpen", Section::Graphics, "Sharpening", "CAS: sharpens the picture's edges and details.",
		{ { "0", "Off" }, { "30", "Low" }, { "60", "Medium" }, { "90", "High" } }, "0", true });
	/* 0.0.9: the CRT look (crt.frag), the picture's last pass */
	o.push_back({ "crt", Section::Graphics, "CRT look",
		"The picture as a TV of the time showed it: the scanlines between the game's lines (and, Strong, the "
		"screen's red, green and blue stripes). Replaces the upscaling filter. Best on a 4K screen.",
		{ { "off", "Off" }, { "light", "Light" }, { "strong", "Strong" } }, "off", true });
	/* 0.0.7: the display's mode, asked of the driver at the title's start (Crux2's switches) */
	o.push_back({ "output_refresh", Section::Graphics, "Display refresh rate",
		"60 Hz: the default. 120 Hz: the console's display is put into its 119.88 Hz mode; each frame of a 60 fps game is "
		"shown twice, the game itself keeps its speed. Needs a TV that accepts 120 Hz. Takes effect at the next start of OGBox.",
		{ { "60", "60 Hz" }, { "120", "120 Hz" } }, "60", false });
	o.push_back({ "vrr", Section::Graphics, "Variable refresh rate (VRR)",
		"At 120 Hz only: lets the TV follow the frames the console sends. Needs a TV with VRR. Takes effect at the next "
		"start of OGBox.", kOnOff, "0", false });
	/* 0.0.7: frame generation (Crux2's three methods): a picture made between two of the game's, shown on the
	 * refresh a new one arrives; a game that draws 30 a second looks like 60 */
	o.push_back({ "framegen", Section::Graphics, "Frame generation",
		"Makes extra frames between the game's frames, so a game at 30 fps looks like 60 (and at 120 Hz, 60 like 120). "
		"Adds about one refresh of delay. Crux2's own: the lightest. FSR 3 optical flow: AMD's motion finder. MihawkGen: "
		"a small neural network, the heaviest; its Blend is a plain mix of the two frames. Best up to 4x internal "
		"resolution. Nothing is made for a game that already draws a frame every refresh.",
		{ { "off", "Off" }, { "own", "Crux2 (own motion search)" }, { "flow", "FSR 3 optical flow" },
			{ "neural", "MihawkGen (neural network)" }, { "blend", "MihawkGen (blend)" } }, "off", true });
	/* 1.0.4: frame generation's rate: at 120 Hz, up to 120 frames a second (a game at 30 has three made between
	 * two of its frames) or up to 60 (one made, each frame shown for two refreshes) */
	o.push_back({ "framegen_rate", Section::Graphics, "Frame generation rate",
		"Up to 120 fps: at a Display refresh rate of 120 Hz, a game at 30 fps gets three made frames between two of "
		"its own, a game at 60 fps one. Up to 60 fps: a game at 30 fps gets one made frame and is shown at 60 fps, "
		"a game at 60 fps gets none; fewer made frames, so less work and fewer flaws on moving edges. At 60 Hz the "
		"two are the same.",
		{ { "120", "Up to 120 fps" }, { "60", "Up to 60 fps" } }, "120", true });
	o.push_back({ "framegen_quality", Section::Graphics, "Optical flow quality",
		"For FSR 3 optical flow: the picture the motion is found on (at most 540, 720 or 1080 lines).",
		{ { "0", "Performance" }, { "1", "Balanced" }, { "2", "Best" } }, "1", true });
	/* 0.0.9: the game's picture lighter or darker, its contrast and its colour (adjust.frag, a pass over
	 * the picture before it is scaled: ogbox_main.cpp recordPost); a game's own, at once in a game */
	o.push_back({ "pic_brightness", Section::Graphics, "Brightness",
		"For a game that is too dark or too bright.",
		rangeChoices(-50, 50, 5, "0 (default)"), "0", true });
	o.push_back({ "pic_contrast", Section::Graphics, "Contrast",
		"Spreads the game's darks and lights apart (+) or brings them together (-), about the middle grey. Much more "
		"than +20 loses detail in the darkest and brightest parts.",
		rangeChoices(-50, 50, 5, "0 (default)"), "0", true });
	o.push_back({ "pic_colour", Section::Graphics, "Colour",
		"More (+) or less (-) colour in the game's picture; -50 is black and white.",
		rangeChoices(-50, 50, 5, "0 (default)", "(monochrome)"), "0", true });
	/* 0.0.3: dithering into 16-bit targets (hakuX's vk/draw.c NC_HLE_DITHER); 0.0.6: with Force 32-bit
	 * colour (NC_HLE_FORCE32) as one of its choices */
	o.push_back({ "dither", Section::Graphics, "16-bit dithering",
		"Games that draw in 16-bit colour hide its colour bands with a fine pattern of dots. As on the Xbox: its "
		"pattern, by the game's pixels (at a higher internal resolution it shows as a grain). Scaled dithering: "
		"the same pattern by screen pixel, too fine to see. Force 32-bit: drawn in 32-bit colour, with no bands and "
		"no dots; a few games look wrong with it. Off: no dots, but visible colour bands.",
		{ { "off", "Off" }, { "xbox", "As on the Xbox" }, { "fine", "Scaled dithering" }, { "force32", "Force 32-bit" } },
		"xbox", true });
	/* 0.0.9: a pass over the picture before it is scaled (ogbox_main.cpp recordPost) */
	o.push_back({ "deband", Section::Graphics, "Debanding",
		"Smooths the colour bands in skies, fog and dark gradients, more visible at high internal resolutions; edges "
		"and detail are kept. Low: the fine steps of 32-bit colour. High: the wider ones of 16-bit colour.",
		{ { "0", "Off" }, { "low", "Low" }, { "high", "High" } }, "0", true });
	/* 0.0.9: HDR output (ogbox_main.cpp hdrUpdate, hdr.frag; the driver's ps5/patches/mesa-27/0019).
	 * The app's, for the menus too: not a game's own. */
	{
		Option hdr{ "hdr", Section::Graphics, "HDR",
			"Sends the picture to the TV as HDR10, with the game's brightest parts brighter (HDR highlights). Needs "
			"the console's own HDR on (Settings > Screen and Video > Video Output) and a TV that takes HDR; without "
			"them the picture stays SDR. The TV goes into HDR mode while OGBox runs whether this is on or off.",
			kOnOff, "0", false };
		hdr.now = true;
		o.push_back(hdr);
		Option white{ "hdr_white", Section::Graphics, "HDR white level",
			"203 nits is HDR's reference level; raise it if the picture looks dim.",
			hdrWhiteChoices(), "203", false };
		white.now = true;
		o.push_back(white);
		Option peak{ "hdr_highlights", Section::Graphics, "HDR highlights",
			"Set it to the TV's peak brightness. Off: the SDR picture.",
			hdrPeakChoices(), "1000", false };
		peak.now = true;
		o.push_back(peak);
	}
	/* 0.0.4: anisotropic filtering and sharpening (hakuX's NC_HLE_ANISO and NC_HLE_SHARPEN) */
	o.push_back({ "aniso", Section::Graphics, "Anisotropic filtering",
		"Textures seen at a slant stay sharp. Off: as the game draws them.",
		{ { "0", "Off" }, { "2", "2x" }, { "4", "4x" }, { "8", "8x" }, { "16", "16x" } }, "0", true });
	/* 0.0.9: the mip levels' bias (hakuX's NC_HLE_LODBIAS) */
	o.push_back({ "lod_bias", Section::Graphics, "Texture sharpness",
		"Textures stay sharper into the distance, the more so at a higher internal resolution. Some games' fine "
		"patterns may shimmer.",
		{ { "0", "Normal" }, { "-0.5", "Sharper" }, { "-1", "Sharpest" } }, "0", true });
	/* 1.0.4: Texture sharpness and Anisotropic filtering on colour textures only (hakuX-native's
	 * shader/texrole.h, NC_HLE_TEXROLE, the core's default on); shown with either above its default
	 * (settingsModel) */
	o.push_back({ "tex_role", Section::Graphics, "Sharpness for colour textures only",
		"For Texture sharpness and Anisotropic filtering: only the textures you see take them; masks, normal maps, "
		"shadows and effects keep the game's filtering. Off: every texture, as before (some games' "
		"characters look too bright).",
		kOnOff, "1", true });
	/* OGBox 1.0.2: texture packs (hakuX's tex/texpack.h: NC_HLE_TEXPACK_DIR and NC_HLE_TEXDUMP_DIR,
	 * <data folder>/textures/<title ID>, ogbox_main.cpp) */
	o.push_back({ "tex_replace", Section::Graphics, "HD texture packs",
		"Replaces the game's textures with the PNG and DDS files in the data folder's textures/<title ID> "
		"folder, each named after the texture it replaces (tex_ and its 16-digit code, as the dumps are), at 1x "
		"to 8x the texture's size.",
		kOnOff, "1", true });
	/* 1.0.4: texture upscaling at upload (hakuX-native's tex/texup.h, NC_HLE_TEXUP 2, 4 or 6; its memory
	 * budget, NC_HLE_TEXUP_MIB, left at the core's: 1 GiB, 2 GiB at 6x). 6x as Crux2 has it: RTE's
	 * filters only (Built-in, or RTE unable to start, makes 4x), the image uncompressed */
	o.push_back({ "tex_upscale", Section::Graphics, "Texture upscaling",
		"Draws the game's textures again at 2x, 4x or 6x their size with an edge-keeping filter, once each stays "
		"the same for a second. Text, masks, normal maps and pixel-art textures stay as they are. Uses up to 1 GB "
		"of the GPU's memory, 2 GB at 6x. 6x keeps every upscaled texture uncompressed and needs one of the "
		"filters other than Built-in (with Built-in it is 4x). An HD texture pack's textures are not upscaled "
		"again.",
		{ { "0", "Off" }, { "2", "2x" }, { "4", "4x" }, { "6", "6x" } }, "0", true });
	/* RTE (Runtime Texture Enhancement, vendor/rte): the upscaled images made by RTE's compute filters
	 * (NC_HLE_RTE=1, NC_HLE_RTE_ALGO), or by the core's own pass (Built-in). Test build GJ on the
	 * console: RTE looked better at no frame-rate cost that could be measured, so it is the default.
	 * FSRCNN (RTE's step 5): a choice, not the default, until a console has shown what it costs.
	 * Real-ESRGAN (RTE's esr, NC_HLE_RTE_ALGO=esr): always spread (the edge filter's image first, its own
	 * later in its place, one texture at a time). The default since build IO's console run (55530041 at
	 * 4x: 119.9 fps while it ran, no refresh skipped after loading; 13 to 25 ns a layer and source texel,
	 * 3 to 4 textures a second). */
	o.push_back({ "tex_upscale_filter", Section::Graphics, "Texture upscaling filter",
		"How texture upscaling draws the larger textures. Edge-keeping: sharp edges without halos. "
		"Lanczos-3: sharper, with faint halos on hard edges. FSR 1: AMD's edge-adaptive upscale. FSR 1 + "
		"sharpening: with AMD's sharpening after it. FSRCNN: a small trained network that redraws fine detail, "
		"heavier on the GPU while textures are being made. Real-ESRGAN: a larger trained network that redraws "
		"colour and detail, trained to undo blur and blocky compression too; each texture shows Edge-keeping first and "
		"is redrawn in the background, a few a second (the default). Built-in: "
		"the upscaler OGBox had before RTE.",
		{ { "edge-lanczos2", "Edge-keeping" }, { "lanczos3", "Lanczos-3" }, { "easu", "FSR 1" },
			{ "easu-rcas", "FSR 1 + sharpening" }, { "fsrcnn", "FSRCNN" }, { "esr", "Real-ESRGAN" },
			{ "builtin", "Built-in" } },
		"esr", true });
	/* FSR 1 + sharpening's RCAS strength, in AMD's stops as FSR1 sharpening's (NC_HLE_RTE_SHARPNESS) */
	o.push_back({ "tex_upscale_sharp", Section::Graphics, "Texture upscaling sharpening",
		"For the FSR 1 + sharpening filter: how much AMD's sharpening adds to the upscaled textures.",
		{ { "low", "Low" }, { "medium", "Medium" }, { "high", "High" } }, "medium", true });
	/* FSRCNN in half precision (RTE's fsrcnn16, NC_HLE_RTE_FP16=1; the core enables shaderFloat16 for it):
	 * colour within 3 in 255 of full precision on the PC. Half by default since build IM's console run
	 * (54540019 at 6x: frames over 33 ms while loading 1 against Full's 9, the longest 38.7 ms against
	 * 61.5); a device without shaderFloat16 computes in full precision whatever the choice */
	o.push_back({ "tex_upscale_fp16", Section::Graphics, "FSRCNN precision",
		"For the FSRCNN filter: Full computes the network in 32-bit numbers. Half uses 16-bit numbers, which "
		"is faster on the PS5's GPU (the default), with colours at most 3 steps in 255 away from Full's. Where "
		"the GPU cannot do it, Full is used.",
		{ { "0", "Full" }, { "1", "Half" } }, "1", true });
	/* FSRCNN spread over frames (hakuX-native vk/draw.c up_upgrades, NC_HLE_RTE_SPREAD=1): each image by
	 * the edge filter first, FSRCNN's in its place later, in frames that make no new image, within 2 ms
	 * of GPU time a frame by RTE's learnt cost a texel. The default since build IN's console run (54540019
	 * at 6x: no refresh skipped after the game's first 2 s, against 33 with All at once) */
	o.push_back({ "tex_upscale_spread", Section::Graphics, "FSRCNN loading",
		"For the FSRCNN filter: All at once makes each texture with FSRCNN as soon as it is ready, so many "
		"at once (while a new area loads) can hold the picture back. Edge-keeping first gives each texture "
		"the quick Edge-keeping filter at once, then redraws it with FSRCNN a few at a time while nothing "
		"else is being made (the default: no stutter while an area loads).",
		{ { "0", "All at once" }, { "1", "Edge-keeping first" } }, "1", true });
	/* 1.0.4: upscaled DXT textures kept in DXT (hakuX-native's tex/texbc.h; NC_HLE_TEXUP_BC=0 for RGBA8) */
	o.push_back({ "tex_upscale_bc", Section::Graphics, "Upscaled texture format",
		"For compressed (DXT) textures, which most games use: Compressed keeps the upscaled texture in the same "
		"compressed format as the original, so the GPU reads 4 to 8 times less memory for it. Uncompressed stores "
		"every texel in full: slower at 4x, with no block steps in the new detail.",
		{ { "1", "Compressed" }, { "0", "Uncompressed" } }, "1", true });
	/* Texture upscaling's GPU work in a submission of its own after the frame's (hakuX-native vk/back.c,
	 * NC_HLE_TEXUP_SIDE=1): the console's RADV has one ring (its compute queues share the graphics
	 * ring), so the work cannot run beside the game's; after the frame, the picture is not held back
	 * by it. After the frame by default since build IL's console run (log 13e60e82: it works, a
	 * smaller loading hitch on a fresh start, none after a state load; the owner asked for it on) */
	o.push_back({ "tex_upscale_work", Section::Graphics, "Texture upscaling work",
		"When the GPU draws the upscaled textures. With the frame: before the picture is shown, so a frame "
		"that makes many of them (while a new area loads) is shown later. After the frame: once the picture "
		"has gone to the screen, while the next frame is being prepared.",
		{ { "0", "With the frame" }, { "1", "After the frame" } }, "1", true });
	/* xBRZ for textures a game samples with point (nearest) magnification: pixel art, fonts, menus
	 * (RTE's xbrz, hakuX-native tex/texup.h NC_HLE_RTE_PIXELART). Those textures were never upscaled
	 * before (no smooth filter suits them); now they get xBRZ's image, and point stages sample no
	 * other. Its own size since build JD, texture upscaling on or off; "1", the only On before, stays:
	 * texture upscaling's size */
	o.push_back({ "tex_pixelart", Section::Graphics, "Upscale pixel art and text",
		"Textures a game draws with hard square pixels on purpose (fonts, menus, icons, pixel art) are left as "
		"they are by the other filters. 2x, 4x or 6x redraws them at that size with xBRZ, which keeps their edges "
		"hard and turns stair steps into smooth lines, with Texture upscaling on or off. Same as textures: at the "
		"size Texture upscaling is set to (nothing when that is off).",
		{ { "0", "Off" }, { "2", "2x" }, { "4", "4x" }, { "6", "6x" }, { "1", "Same as textures" } }, "0", true });
	/* Build IQ: Dump textures (1.0.2, NC_HLE_TEXDUMP_DIR) and Keep improved textures (build IP,
	 * NC_HLE_TEXSAVE_DIR: Real-ESRGAN's images, read again as a pack's) as one setting, and where they go
	 * chosen (tex_save_place: a USB drive's root, or "" the data folder; ogbox_main.cpp texPlaceMenu).
	 * Settings::load turns the two old ones into this. Off by default */
	o.push_back({ "tex_save", Section::Graphics, "Save textures",
		"Originals: each texture the game uses is saved once as it is (compressed ones as DDS, the rest as "
		"PNG), to edit or upscale into an HD texture pack (copy them to textures/<title ID> in the data "
		"folder). Improved: each texture the Real-ESRGAN filter redraws is saved once, and used straight away "
		"the next time the game starts, with no redrawing (below an HD texture pack's own). Writing them can "
		"slow the game the first time it shows them.",
		{ { "0", "Off" }, { "orig", "Originals" }, { "improved", "Improved" } }, "0", true });
	{
		Option place{ "tex_save_place", Section::Graphics, "Textures saved on",
			"This console (the data folder) or a USB drive (its OGBox folder). If the USB drive chosen is not "
			"plugged in when a game starts, nothing is saved.",
			{}, "", false };
		place.text = true;
		o.push_back(place);
	}
	/* 1.0.4: alpha-tested textures' smaller levels keep level 0's coverage (hakuX-native's tex/alpha_cov.h,
	 * NC_HLE_ALPHA_AA 1 or 2) */
	o.push_back({ "alpha_aa", Section::Graphics, "Foliage coverage",
		"Leaves, grass and fences that thin out and flicker in the distance stay as full as up close. Alpha-tested: "
		"the cut-out textures. And blended: blended ones too, for a game whose foliage is also see-through.",
		{ { "0", "Off" }, { "1", "Alpha-tested" }, { "2", "Alpha-tested and blended" } }, "0", true });
	o.push_back({ "ff_pixel_light", Section::Graphics, "Per-pixel lighting",
		"The game's lights worked out for each pixel instead of each corner of a model: rounder highlights, no "
		"lights that pop on large flat surfaces. Only for games lit without vertex programs; the log says if a game is.",
		kOnOff, "0", true });
	o.push_back({ "shadow_pcf", Section::Graphics, "Shadow softness",
		"For games with shadow maps: softer shadow edges. Xbox (2x2): the Xbox's own filter. Soft, wide: as wide as Softer for the cost of Soft (four turned taps; a fine grain at 1x).",
		{ { "0", "Xbox (2x2)" }, { "3", "Soft (3x3)" }, { "4", "Soft, wide (4 taps)" }, { "5", "Softer (5x5)" } }, "0", true });
	/* 1.0.4: the core's lighting and shadow options (hakuX-native): 1x glow and blur targets read through a
	 * B-spline (NC_HLE_SMALLRT_FILTER, the core's default on), shadow buffers' compare over 3 x 3 or 5 x 5
	 * (NC_HLE_SHADOW_PCF), fixed-function lights per pixel (NC_HLE_FF_PIXEL_LIGHT), ambient occlusion from
	 * the frame's depth buffer (NC_HLE_AO and its _STRENGTH, _RADIUS, _NEAR, _FAR, _FOV); all read at the
	 * game's start */
	o.push_back({ "smallrt_filter", Section::Graphics, "Smooth small effects",
		"Glows and blurs the game draws at the Xbox's resolution are smoothed when stretched to the internal "
		"resolution, instead of showing as shimmering blocks. Off: as before.",
		kOnOff, "1", true });
	/* builds GQ, GR: glow and blur passes in swizzled targets up to 256 x 256 at the Xbox's
	 * resolution, the core's default (off: NC_HLE_GLOWRULE=0, up to 128): ghosting round lights
	 * above 1x */
	o.push_back({ "glow_rule", Section::Graphics, "Glow at Xbox resolution",
		"Draws glow and blur effects at the Xbox's resolution, as the Xbox blends them: less ghosting round "
		"lights above 1x. Off: more of them at the internal resolution.",
		kOnOff, "1", true });
	o.push_back({ "ao", Section::Graphics, "Ambient occlusion",
		"Darkens corners and creases from the game's depth, drawn under the HUD. Works by itself for games without "
		"vertex programs; for the others set Near and Far below (the log says which a game is and why none is drawn).",
		kOnOff, "0", true });
	o.push_back({ "ao_strength", Section::Graphics, "Ambient occlusion strength", "How dark the corners and creases are made.",
		{ { "50", "Light" }, { "100", "Normal" }, { "150", "Strong" } }, "100", true });
	o.push_back({ "ao_radius", Section::Graphics, "Ambient occlusion radius",
		"How far around each point it looks, as a share of the picture's height.",
		{ { "2", "Small (2%)" }, { "4", "Normal (4%)" }, { "6", "Large (6%)" } }, "4", true });
	o.push_back({ "ao_near", Section::Graphics, "Ambient occlusion near",
		"For games drawn with vertex programs: the game camera's near plane, in its own units. Not set: none for them.",
		{ { "0", "Not set" }, { "0.1", "0.1" }, { "0.5", "0.5" }, { "1", "1" }, { "2", "2" }, { "5", "5" }, { "10", "10" } },
		"0", true });
	o.push_back({ "ao_far", Section::Graphics, "Ambient occlusion far",
		"For games drawn with vertex programs: the game camera's far plane, in its own units. Not set: none for them.",
		{ { "0", "Not set" }, { "100", "100" }, { "500", "500" }, { "1000", "1000" }, { "2000", "2000" }, { "5000", "5000" },
			{ "10000", "10000" }, { "50000", "50000" } },
		"0", true });
	o.push_back({ "ao_fov", Section::Graphics, "Ambient occlusion field of view",
		"For games drawn with vertex programs: the camera's vertical field of view.",
		{ { "45", "45 degrees" }, { "60", "60 degrees" }, { "75", "75 degrees" }, { "90", "90 degrees" } }, "60", true });
	// ---- Performance and sound
	/* OGBox 1.0.4: the speed limit (after ProsperoEden's): the Xbox's whole clock at a percentage (hakuX-native's
	 * NC_SPEED: its timers, RDTSC, vblank and sound); changed in a running game it applies at once
	 * (pshx_core_set_speed) */
	o.push_back({ "speed_limit", Section::Performance, "Speed limit",
		"How fast the game runs, as a percentage of the Xbox: above 100% the whole game runs faster (intros, menus, "
		"grinding), its timers, animations and music too, and the sound plays faster and higher. Where the PS5 "
		"can't keep up, the game runs as fast as it can. Unlimited: as fast as the PS5 allows (the speed follows "
		"the game). Not a frame-rate unlock. Changing it in a running game applies at once.",
		{ { "100", "100% (Xbox speed)" }, { "150", "150%" }, { "200", "200%" }, { "300", "300%" }, { "0", "Unlimited" } },
		"100", true });
	/* 0.0.6: "Drive timing" turned over ("console_timing" 0 reads as on) */
	o.push_back({ "fast_drive", Section::Console, "Fast disc drive", "Faster game loads; might freeze some games.",
		kOnOff, "0", true });
	/* 0.0.6: which corner ("1", as before: the top right) */
	o.push_back({ "show_fps", Section::Interface, "FPS counter",
		"The frame rate and frame time in a corner while playing.",
		{ { "0", "Off" }, { "tl", "Top left" }, { "1", "Top right" }, { "bl", "Bottom left" }, { "br", "Bottom right" } }, "1", false });
	// OGBox 0.1.29: hakuX PR #14 (pjperez), the app's "Frame pacing" (off by default)
	o.push_back({ "frame_pacing", Section::Performance, "Frame pacing",
		"Helps the input lag of a game whose drawing can't keep up.", kOnOff, "0", true });
	o.push_back({ "uncapped", Section::Performance, "Uncapped frame rate", "For debugging only.", kOnOff, "0", true });
	// 0.0.2: off by default (the console draws everything); on, a draw whose shader isn't built yet is skipped
	o.push_back({ "async_shaders", Section::Performance, "Compile shaders in the background",
		"The first time a game runs, expect hitches while this is off. On, the hitches are gone, but some textures or "
		"loading screens might be missing.",
		kOnOff, "0", true });
	o.push_back({ "prebuild_shaders", Section::Performance, "Build cached shaders at start",
		"Builds the shaders a game used before, before it starts.", kOnOff, "1", true });
	/* OGBox 1.0.2: the game's own mix, its DSP program's (the GP's output: NC_APU_MON=gp), by default;
	 * the fast mix's routing of the 3D and effect bins (6 and up) is a table of DirectSound's, and
	 * the reverb send is left out of it, so some games' balance was off */
	o.push_back({ "audio_mixing", Section::Audio, "Sound mixing",
		"As on the Xbox: the game's sound program mixes, as on the console: voices, music and effects "
		"balanced as the game sets them, with its reverb. Fast: OGBox mixes the voices itself; lighter, "
		"without the game's effects. If the game's program stops making sound, that run switches to Fast.",
		{ { "game", "As on the Xbox" }, { "fast", "Fast" } }, "game", true });
	/* the 3D voices' HRTF filters (NC_APU_HRTF; the core's default is on) */
	o.push_back({ "audio_hrtf", Section::Audio, "HRTF",
		"Positional sound: the filters the Xbox puts on 3D voices so their direction can be heard on headphones. "
		"Turn off for a plain pan.",
		kOnOff, "1", true });
	// ---- Controller
	{
		for (int i = 0; i < static_cast<int>(XboxControl::Count); i++) {
			const XboxControl c = static_cast<XboxControl>(i);
			const bool startBack = c == XboxControl::Start || c == XboxControl::Back;
			std::vector<Choice> choices;
			for (const PadSource &s : padSources()) {
				if (s.bits != src::automatic || startBack) {
					choices.push_back({ s.value, s.label });
				}
			}
			const PadMap def;
			const char *defValue = "none";
			for (const PadSource &s : padSources()) {
				if (s.bits == def.source[i]) {
					defValue = s.value;
					break;
				}
			}
			Option p{ padKey(c), Section::Controller, padLabel(c), "",
				std::move(choices), defValue, true };
			p.now = true;
			o.push_back(p);
		}
		const std::vector<Choice> dead = { { "0", "Off" }, { "5", "5%" }, { "10", "10%" }, { "15", "15%" }, { "20", "20%" },
			{ "25", "25%" }, { "30", "30%" }, { "35", "35%" }, { "40", "40%" } };
		const auto add = [&](const char *key, const char *label, const char *description, std::vector<Choice> choices,
			const char *def) {
			Option p{ key, Section::Controller, label, description, std::move(choices), def, true };
			p.now = true;
			o.push_back(p);
		};
		add("pad_sticks", "Sticks", "Swapped: the left stick is the Xbox's right, and the right its left.", { { "normal", "Normal" }, { "swapped", "Swapped" } }, "normal");
		/* (one row a stick; "1" as it was when only up and down could be inverted) */
		const std::vector<Choice> invert = { { "0", "Off" }, { "1", "Up and down" }, { "2", "Left and right" }, { "3", "Both" } };
		add("pad_invert_ly", "Invert left stick", "Up and down: up is down and down is up. Left and right: left is right and right is left.", invert, "0");
		add("pad_invert_ry", "Invert right stick", "Up and down: up is down and down is up. Left and right: left is right and right is left. For a game whose camera turns the other way.", invert, "0");
		add("pad_dead_l", "Left stick deadzone", "How far the stick moves before the game sees it: raise it if a game drifts.", dead, "0");
		add("pad_dead_r", "Right stick deadzone", "How far the stick moves before the game sees it: raise it if a game drifts.", dead, "0");
		add("pad_dead_t", "Trigger deadzone", "How far a trigger is pressed before the game sees it.", dead, "0");
		/* 0.0.6: the rumble's strength, as PSWin's game profiles have it (a percent of what the game asks for) */
		add("pad_rumble", "Rumble strength", "How strongly the controller rumbles when a game asks.", { { "0", "Off" }, { "10", "10%" }, { "20", "20%" }, { "30", "30%" },
			{ "40", "40%" }, { "50", "50%" }, { "60", "60%" }, { "70", "70%" }, { "80", "80%" }, { "90", "90%" }, { "100", "100%" } },
			"100");
		/* 1.0.8: the Xbox Live Communicator (native/dev/xblc.c): a headset in each controller's slot A,
		 * hearing that player's DualSense microphone; its speaker in the game's sound. Off until a
		 * console has shown it working. */
		add("comm", "Xbox Communicator", "A headset in each controller's first slot, for games with voice chat: the "
			"game hears your DualSense's microphone (or a headset on it), and the voices it plays come out where "
			"Headset sound says.", kOnOff, "0");
		/* 1.1.3: the Communicator's speaker on the TV with the game's sound (the default, as the owner
		 * chose after test build IS), or on each player's own controller speaker (platform.c
		 * padspk_set; IS's log 3eace623: the port refused 0x8026000f at first, open on the retry 3 s
		 * later); the TV's sound where the console refuses the port */
		add("comm_out", "Headset sound", "Where the voices a game plays to the Xbox headset come out (a game that "
			"talks to you through it, or voice chat): the TV with the game's sound, or your controller's "
			"speaker. If the controller's speaker cannot be used, they come out of the TV.",
			{ { "tv", "TV" }, { "pad", "Controller speaker" } }, "tv");
		add("comm_volume", "Microphone volume", "How loud your microphone is to the game.", { { "25", "25%" }, { "50", "50%" },
			{ "75", "75%" }, { "100", "100%" }, { "150", "150%" }, { "200", "200%" }, { "300", "300%" }, { "400", "400%" } },
			"100");
	}
	// ---- XBOX
	o.push_back({ "language", Section::Console, "Language",
		"Affects the in-game language. Auto uses the PS5's system language, or English where the Xbox has no such language.",
		{ { "auto", "Auto (PS5 language)" }, { "en", "English" }, { "ja", "Japanese" }, { "de", "Deutsch" },
			{ "fr", "Fran\xC3\xA7" "ais" }, { "es", "Espa\xC3\xB1ol" }, { "it", "Italiano" }, { "ko", "Korean" },
			{ "zh", "Chinese" }, { "pt", "Portugu\xC3\xAAs" } },
		"auto", true });
	o.push_back({ "av_pack", Section::Video, "Video cable", "The cable the Xbox thinks it has: it decides which video modes games may use.",
		{ { "hdtv", "HDTV (component): all modes" }, { "standard", "Standard AV (composite): 480i only" },
			{ "svideo", "S-Video: 480i only" } },
		"hdtv", true });
	o.push_back({ "screen_format", Section::Video, "Screen format",
		"The TV the Xbox thinks it has. Games that support widescreen or letterbox use it.",
		{ { "normal", "Normal (4:3)" }, { "letterbox", "Letterbox" }, { "widescreen", "Widescreen (16:9)" } },
		"normal", true });
	o.push_back({ "480p", Section::Video, "480p", "Progressive 640x480 instead of interlaced.", kOnOff, "1", true });
	o.push_back({ "720p", Section::Video, "720p",
		"1280x720 in games that offer it. Heavier: consider a lower resolution scale.", kOnOff, "0", true });
	o.push_back({ "1080i", Section::Video, "1080i",
		"1920x1080 in the few games that offer it. Much heavier: use resolution scale 1x.", kOnOff, "0", true });
	o.push_back({ "pal60", Section::Video, "PAL 60 Hz",
		"European games run at 60 Hz instead of 50 Hz where they offer it.", kOnOff, "1", true });   // 1.1.5: on
	{
		Option days{ "clock_days", Section::Console, "Clock offset: days",
			"Moves the Xbox's clock from the PS5's time. Games date their saves by it, and some hold events on given "
			"days. 0 days and 0 hours: the PS5's time.", {},
			"0", false };
		days.minimum = -3650;
		days.maximum = 3650;
		days.unit = " days";
		o.push_back(days);
		Option hours{ "clock_hours", Section::Console, "Clock offset: hours",
			"Added to the days above.", {}, "0", false };
		hours.minimum = -23;
		hours.maximum = 23;
		hours.unit = " hours";
		o.push_back(hours);
	}
	/* OGBox: the Xbox hard disk's size the kernel reports (hakuX's NC_HDD_SIZE_GB): the folder has no
	 * size of its own; a retail-sized E: holding more than it had nothing free for a game */
	o.push_back({ "hdd_size", Section::Console, "Hard disk size",
		"The size games see. Automatic: E: (saves and downloads) as large as what it holds plus the free space "
		"of an empty Xbox hard disk, never more than this console has free. A fixed size can leave E: full, "
		"and a large one shows games more free space than an Xbox ever had.",
		{ { "auto", "Automatic" }, { "8", "8 GB (the Xbox's)" }, { "16", "16 GB" }, { "32", "32 GB" },
			{ "64", "64 GB" }, { "128", "128 GB" } },
		"auto", false });
	// ---- Advanced
	/* 0.0.9: 7x to 12x only when asked for (Settings > Advanced) */
	o.push_back({ "high_res", Section::Graphics, "Internal resolutions above 6x",
		"Unlocks Internal resolution's 7x to 12x. Warning: performance may vary, and it may crash OGBox or the "
		"console. A 720p game stops at 6x.",
		{ { "0", "Off" }, { "1", "On" } }, "0", false });
	/* 0.0.1: the depth vertex programs store, exactly their screen-space z (hakuX-native's
	 * shader/ff.h HLE_ZEXACT_IN_GLSL); off: the GPU's own, with its early depth test */
	o.push_back({ "exact_depth", Section::Graphics, "Exact depth",
		"Helps games that struggle with flickering textures.", kOnOff, "1", true });
	/* 0.0.1: the HLE GPU's two threads (the push-buffer decoder, the renderer) on cores of their own */
	o.push_back({ "gpu_cores", Section::Performance, "GPU on separate cores",
		"Runs the Xbox GPU on processor cores of its own. Turn it off when a game stutters or freezes.", kOnOff, "1",
		true });
	/* the MCPX's own resampler (xemu PR #3105, measured on a console) is the default */
	o.push_back({ "audio_resampler", Section::Audio, "Resampler",
		"Normal: the Xbox's own 8-point interpolation. Sinc: cleaner highs than the Xbox. Linear: a little dull.",
		{ { "mcpx", "Normal" }, { "sinc", "Sinc" }, { "linear", "Linear" } }, "mcpx", true });
	o.push_back({ "console_ram", Section::Console, "Memory",
		"The Xbox's RAM. Auto: 128 MB only when a patch needs it to run. 64 MB: the Xbox's default.",
		{ { "auto", "Auto" }, { "64", "64 MB" }, { "128", "128 MB" } }, "auto", true });
	/* 1.0.9 (test build GU): the game's XBE switch in process (hakuX-native's nc_core_reboot) */
	o.push_back({ "xbe_switch", Section::Console, "Switch programs without restarting",
		"When a game starts another of its programs (some do between the menus and a level), the next "
		"one starts in place: the last picture stays on screen and a 120 Hz screen mode is kept. Off: OGBox starts "
		"again with it and the screen goes black meanwhile, as before. Takes effect at the next start of a game.",
		kOnOff, "1", true });   // 1.0.9: on by default (the owner's word, after GU)
	/* 1.0.4: the cache drives' write-back through the write broker (platform/ps5_wbremote.h): the console
	 * holds a title's own writes back after about 1.3 GiB, the broker's (a payload) not */
	o.push_back({ "fast_writes", Section::Performance, "Fast writes on the console's storage (helper)",
		"On: with the data folder on the console's storage, a helper started with the game writes what the game puts on "
		"its cache drives (the console slows OGBox's own writes down after about 1.3 GB written, the helper's not). If "
		"the helper can't start or stops, OGBox writes them itself. Nothing changes with the data folder on USB storage. "
		"Takes effect at the next start of a game.", kOnOff, "1", false });
	/* 0.0.7: the boot log kept in memory, written only when something goes wrong (ps5_bootlog.cpp) */
	o.push_back({ "log_mode", Section::Performance, "Boot log",
		"Only when something goes wrong: the log is kept in memory and written to ogbox-boot.log only after a crash, a "
		"failed game, a game that leaves in its first minute, 15 s without a new frame, or the quick menu's Save the Log (no writing to the drive otherwise). "
		"Always written: every line goes to the file as it happens. Takes effect at the next start of OGBox.",
		{ { "problems", "Only when something goes wrong" }, { "always", "Always written" } }, "problems", false });
	/* 1.0.4: Settings > Advanced > Diagnostics: two of the core's A/B switches for a test run (coreArgs: the
	 * environment switches hakuX-native reads); they were one "Core experiment" choice until 1.0.4 */
	o.push_back({ "one_gpu_device", Section::Performance, "One GPU device",
		"For testing only: the emulator's graphics render on the same GPU device as OGBox's own and the picture is "
		"copied on the GPU, not read back. Off: two devices, as normal. Takes effect at the next start of a game.",
		kOnOff, "0", true });
	o.push_back({ "guest_ram_import", Section::Performance, "Guest RAM imported",
		"For testing only: the Xbox's RAM is imported into the GPU, so vertex data is read in place instead of "
		"copied. Off: copied, as normal. Takes effect at the next start of a game.", kOnOff, "0", true });
	/* 1.0.5: Crux2's Mesa patch 0021 (RADV_PS5_STREAM_ZERO, read once by the driver: ogbox_display.cpp sets it
	 * before the first Vulkan call, so a change waits for OGBox's next start); on by default from 1.0.5's
	 * release, after test build FI ran with it on */
	o.push_back({ "stream_zero", Section::Performance, "Fast buffer clearing",
		"The graphics driver clears new memory with a faster method (it can shorten hitches when large render "
		"targets are made). On: the default. Off: the usual way. Takes effect the next time OGBox starts.", kOnOff, "1", false });
	// ---- Network and shares
	/* 1.0.4: Xbox Live through Insignia, a game's choice (off unless chosen for it): with it on the game runs
	 * as on the Xbox (Settings::online: no patch, mod, cheat or trainer, the Xbox's speed; the menus keep
	 * the Mods screen shut). Insignia bans players whose games run patched or faster, and nobody plays
	 * online with an advantage from OGBox. The choices made for the game stay as they were. */
	o.push_back({ "insignia", Section::Network, "Xbox Live: Insignia",
		"This game plays on Xbox Live through Insignia's replacement servers (insignia.live), whatever the Connection. "
		"While it is on, the game runs as on the Xbox: its mods, patches, cheats and trainers are off and can't be opened, "
		"the speed stays at the Xbox's, and there are no save states and no quick menu (hold OPTIONS to go back to the game "
		"list). Game fixes stay on. Turned off, everything comes back as you had it. Insignia needs your console registered once and an Xbox "
		"Live account: see Sign up for Insignia in Settings > Network and shares.",
		kOnOff, "0", true });
	o.push_back({ "dash_insignia", Section::Network, "Xbox dashboard on Insignia",
		"The Xbox dashboard (started with no disc) connects to Insignia: its Xbox Live pages make or recover an account. "
		"Games connect to Insignia only with Xbox Live: Insignia on in their own settings.",
		kOnOff, "0", false });
	{
		Option dns{ "insignia_dns", Section::Network, "DNS server",
			"Insignia's (46.101.64.175) when empty. Change it only if your provider blocks that one.",
			{}, "", false };
		dns.text = true;
		o.push_back(dns);
	}
	o.push_back({ "network", Section::Network, "Connection",
		"System link: play with the consoles on your network, or over the Internet through XLink Kai. Xbox Live through "
		"Insignia is set for each game: a game's Settings > Network.",
		{ { "off", "Off (no cable)" }, { "lan", "LAN: consoles on this network" },
			{ "kai", "XLink Kai: over the Internet" } },
		"off", false });
	{
		Option peers{ "lan_peers", Section::Network, "Other consoles",
			"Consoles the network's broadcasts don't reach, by address, separated by commas: 10.147.17.5, 10.147.17.9:3075.",
			{}, "", false };
		peers.text = true;
		o.push_back(peers);
		Option kai{ "kai_engine", Section::Network, "XLink Kai engine",
			"The address of the computer running the XLink Kai engine, as 192.168.1.20.",
			{}, "", false };
		kai.text = true;
		o.push_back(kai);
	}
	// 0.0.8: the saves kept in sync with a share or a USB drive (ogbox_save_sync.h)
	o.push_back({ "save_sync", Section::Network, "Keep saves in sync",
		"The Xbox hard disk's saves (E:\\UDATA) kept the same both ways with OGBox/Saves on a network share or a USB "
		"drive, as Crux2 keeps its memory cards: every console that syncs with the same share has the same saves. When "
		"OGBox starts, after each game, and with Sync now in the hard disk manager, where the place is chosen. A save "
		"changed on both sides: the newer is kept, the other put in OGBox/Saves/.older (on the console: backups/older saves).",
		kOnOff, "0", false });
	o.back().now = true;   // (OGBox's own, between games)
	{
		Option place{ "save_sync_place", Section::Network, "Saves kept in sync with",
			"A share's folder or a USB drive, as /smb/<share>; easiest chosen in the hard disk manager (Keep saves in sync with...).",
			{}, "", false };
		place.text = true;
		place.now = true;
		o.push_back(place);
	}
	// ---- Game list
	{
		const auto place = [&o](const char *key, const char *label, const char *description,
						 std::vector<Choice> choices, const char *def) {
			Option p{ key, Section::Library, label, description, std::move(choices), def, false };
			p.now = true;
			o.push_back(p);
		};
		place("list_games", "OGBox's games folder",
			"The games folder in OGBox's own folder, when there is one.", kOnOff, "1");
		place("list_internal", "Internal storage", "The console's own storage (/data).", kOnOff, "1");
		place("list_usb", "USB drives",
			"The console's USB drives (/mnt/usb0 to usb7). Connected ones: only a drive that is plugged in.",
			{ { "0", "Hidden" }, { "1", "Connected ones" }, { "2", "All eight" } }, "0");
		place("list_ext", "Internal NVMe", "The console's M.2 storage (/mnt/ext0, ext1), when there.", kOnOff, "1");
		place("list_network", "Network shares", "The shares of /data/ogbox/network.cfg.", kOnOff, "1");
		// 0.1.45: how the list looks
		place("list_covers", "Covers and descriptions",
			"Each disc's box art, downloaded the first time it is shown and kept in the data folder's covers: "
			"libretro's thumbnails by its Redump name, else MobCat's scans of the boxes by the disc's serial, else "
			"the picture in the disc's own default.xbe. A game's page shows its description from Wikipedia.",
			kOnOff, "1");
		place("home_layout", "View", "How the games are shown. Covers: a row of covers with the chosen one's details over "
			"them. List: a list with the chosen one's cover and details at the right (for big folders). Shelves: the games "
			"played last and all of them in rows. Grid and Wall: every cover in rows. Flow: the covers in a row, the "
			"others turned aside. Bookcase: the games as books. Table: a row for each game with its region, languages, "
			"when it was played and its size. Showcase: the chosen one large over a strip of covers. Wheel: the names "
			"on a wheel. Discs: the games' discs, the chosen one turning. The touch pad's click on the game list goes "
			"through them.",
			{ { "covers", "Covers" }, { "list", "List" }, { "shelves", "Shelves" }, { "grid", "Grid" }, { "flow", "Flow" },
				{ "bookcase", "Bookcase" }, { "table", "Table" }, { "showcase", "Showcase" }, { "wheel", "Wheel" },
				{ "wall", "Wall" }, { "discs", "Discs" } },
			"covers");
		place("list_sort", "Order", "The folder's discs by name, or the ones played last first.",
			{ { "name", "By name" }, { "played", "Last played first" } }, "name");
		place("list_sizes", "Disc sizes", "Each disc's size beside its name.", kOnOff, "1");
	}
	// ---- Interface
	{
		/* 0.1.52 */
		Option theme{ "theme", Section::Interface, "Theme",
			"How the menus look. Dark: a dark ground lit by the chosen game's colours. Code: black and green, with the "
			"falling code.",
			{ { "dark", "Dark" }, { "code", "Code" } }, "dark", false };
		theme.now = true;
		o.push_back(theme);
	}
	{
		Option rain{ "rain", Section::Interface, "Code rain",
			"The falling code behind the menus (the Code theme).", kOnOff, "1", false };
		rain.now = true;
		o.push_back(rain);
	}
	{
		/* 0.0.9: the startup video (ogbox_intro.h); after 1.1.0: the reactor, along one of four camera paths */
		Option intro{ "startup_video", Section::Interface, "Startup video",
			"The reactor intro with sound when OGBox starts, seen from one of four camera paths each time. "
			"CROSS or CIRCLE skips it.", kOnOff, "1", false };
		intro.now = true;
		o.push_back(intro);
	}
	{
		/* 0.1.53 */
		Option qm{ "quick_menu", Section::Interface, "Quick menu button",
			"The button that opens the quick menu in a game. OPTIONS: the Xbox's Start and Back are the touch pad's right "
			"and left halves. OPTIONS held: a short press is Start, held half a second it opens the menu. With a "
			"combination, OPTIONS is the Xbox's Start and the touch pad its Back (Settings > Controller can change both). "
			"TRIANGLE in the quick menu chooses what it shows and in what order.",
			{ { "options", "OPTIONS" }, { "options_hold", "OPTIONS held" }, { "combo", "L1+L2+R1+R2+OPTIONS" },
				{ "touch_hold", "Touch pad held" }, { "l3r3", "L3+R3" } }, "options", false };
		qm.now = true;
		o.push_back(qm);
		/* 0.0.7: what the quick menu shows, in its order (TRIANGLE in the menu edits it): "resume", "save",
		 * "load", "settings", "mods", "drawlog", "restart", "quit" and "opt:<setting>", by commas; "": the default */
		Option layout{ "quick_layout", Section::Interface, "Quick menu layout",
			"What the quick menu shows and in what order. Press TRIANGLE in the quick menu to change it.", {}, "", false };
		layout.text = true;
		layout.now = true;
		o.push_back(layout);
	}
	{
		/* 0.0.9: the DualSense in the menus, as PSWin has it */
		Option vib{ "menu_vibration", Section::Interface, "Vibration",
			"A short buzz at the end of a list and when a game starts. A game's rumble is set in Settings > Controller.",
			kOnOff, "1", false };
		vib.now = true;
		o.push_back(vib);
		Option swap{ "circle_confirms", Section::Interface, "Circle confirms",
			"Circle confirms and Cross goes back, in OGBox's menus only (the games' buttons stay as they are).",
			kOnOff, "0", false };
		swap.now = true;
		o.push_back(swap);
		Option bar{ "light_bar", Section::Interface, "Light bar",
			"The controller's light: in the menus, the chosen game's colour (or the theme's); in a game, each player's "
			"colour, as the PS5 gives them: blue, red, green, pink. Left as the console has it: from the next start.",
			{ { "colours", "Menu and player colours" }, { "console", "Left as the console has it" } }, "colours", false };
		bar.now = true;
		o.push_back(bar);
	}
	{
		/* 1.0.4: accessibility (idea after ProsperoEden): for the menus only, every game alike */
		Option text{ "text_size", Section::Interface, "Larger text",
			"The menus' smaller words drawn larger: Large about a sixth, Larger nearly a third. The titles stay as they are. "
			"Sharpest from OGBox's next start.",
			{ { "normal", "Normal" }, { "large", "Large" }, { "larger", "Larger" } }, "normal", false };
		text.now = true;
		o.push_back(text);
		Option contrast{ "high_contrast", Section::Interface, "High contrast",
			"Brighter secondary words, solid panels with a clearer edge, and a white outline around what the controller is on. "
			"The chosen game's cover shows fainter behind the menus.",
			kOnOff, "0", false };
		contrast.now = true;
		o.push_back(contrast);
		Option still{ "reduce_motion", Section::Interface, "Reduce motion",
			"No sliding, fading or drifting in the menus: screens and choices change at once, the covers don't glide or grow, "
			"the background stays still and the Code theme's falling code stops. The spinners still turn.",
			kOnOff, "0", false };
		still.now = true;
		o.push_back(still);
		/* 1.0.4: the Advanced page hidden till asked for (it shows anyway where one of its settings is changed) */
		Option adv{ "show_advanced", Section::Interface, "Show all settings",
			"Every page with its detailed settings too, and the Advanced page: the emulator's own switches, for a game "
			"that needs one or a problem report. One that is changed shows anyway.",
			kOnOff, "0", false };
		adv.now = true;
		o.push_back(adv);
	}
	// ---- Updates
	{
		/* 0.0.1: the updater (Crux2's) */
		Option up{ "update_check", Section::Interface, "Look for updates at start",
			"Asks GitHub whether a newer OGBox is out each time OGBox starts, and offers it with what is new. "
			"Nothing is downloaded without asking. Settings > Updates asks at any time.",
			kOnOff, "1", false };
		up.now = true;
		o.push_back(up);
	}
	{
		/* 1.0.2: game fixes from GitHub (ogbox_fixes_fetch.h) */
		Option fx{ "fixes_fetch", Section::Interface, "Download game fixes at start",
			"Each time OGBox starts, fetches the newest game fixes, mods and XBE patches from OGBox's GitHub, "
			"so a fixed game needs no new OGBox. Says which games got fixes.",
			kOnOff, "1", false };
		fx.now = true;
		o.push_back(fx);
	}
	return o;
}

std::string trim(const std::string &s)
{
	size_t a = 0, b = s.size();
	while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r')) {
		a++;
	}
	while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\n')) {
		b--;
	}
	return s.substr(a, b - a);
}

void readFile(const std::string &path, std::map<std::string, std::string> &out)
{
	out.clear();
	FILE *f = std::fopen(path.c_str(), "r");
	if (!f) {
		return;
	}
	char part[1024];
	std::string whole;
	for (;;) {
		/* a line of any length (the quick menu's layout can pass one buffer's: its end was cut off) */
		const bool got = std::fgets(part, sizeof(part), f) != nullptr;
		if (got) {
			whole += part;
			if (whole.back() != '\n') {
				continue;   // (more of this line to come, or the file's end: the next read says)
			}
		} else if (whole.empty()) {
			break;
		}
		const std::string s = trim(whole);
		whole.clear();
		if (s.empty() || s[0] == '#') {
			continue;
		}
		const size_t eq = s.find('=');
		if (eq == std::string::npos) {
			continue;
		}
		const std::string key = trim(s.substr(0, eq));
		const std::string v = trim(s.substr(eq + 1));
		if (option(key) || key == "msaa" || key == "tex_dump") {   // (the last two: load() makes today's of them)
			out[key] = v;
		} else if (key == "force32" && v == "1" && !out.count("dither")) {
			out["dither"] = "force32";     // 0.0.6: Force 32-bit colour is one of the dithering's choices
		} else if (key == "core_experiment") {
			/* 1.0.4: the Core experiment choice became two switches; the two that stay carry over, the rest are dropped */
			if (v == "one_device" && !out.count("one_gpu_device")) {
				out["one_gpu_device"] = "1";
			} else if (v == "ram_import" && !out.count("guest_ram_import")) {
				out["guest_ram_import"] = "1";
			}
		} else if (key == "console_timing" && v == "0" && !out.count("fast_drive")) {
			out["fast_drive"] = "1";       // 0.0.6: Drive timing off is Fast disc drive on
		}
	}
	std::fclose(f);
	if (out.count("upscale") && out["upscale"] == "sgsr") {
		out["upscale"] = "fsr";            // 0.0.6: Snapdragon GSR gave way to FSR1
	}
}

void writeFile(const std::string &path, const std::map<std::string, std::string> &values, const char *head)
{
	const std::string tmp = path + ".new";
	FILE *f = std::fopen(tmp.c_str(), "w");
	if (!f) {
		pshakux_log("settings: %s cannot be written", tmp.c_str());
		return;
	}
	/* 1.0.3: put in place only when it was written whole (a full drive left a cut-off file there, and
	 * the settings after its last line were lost) */
	bool ok = std::fprintf(f, "# %s\n", head) >= 0;
	for (const Option &o : options()) {
		const auto it = values.find(o.key);
		if (it != values.end()) {
			ok = std::fprintf(f, "%s=%s\n", o.key, it->second.c_str()) >= 0 && ok;
		}
	}
	ok = std::fflush(f) == 0 && ok;
	ok = fsync(fileno(f)) == 0 && ok;
	ok = std::fclose(f) == 0 && ok;
	if (!ok || std::rename(tmp.c_str(), path.c_str()) != 0) {
		pshakux_log("settings: %s cannot be written: %s", path.c_str(), std::strerror(errno));
		std::remove(tmp.c_str());
	}
}

} // namespace

const std::vector<Option> &options()
{
	static const std::vector<Option> all = makeOptions();
	return all;
}

const Option *option(const std::string &key)
{
	for (const Option &o : options()) {
		if (key == o.key) {
			return &o;
		}
	}
	return nullptr;
}

const std::vector<Group> &layout()
{
	static const std::vector<Group> l = {
		// ---- Picture: what is seen first, then the screen
		{ Page::Picture, "", { "render_scale", "aspect", "crop_overscan" } },
		{ Page::Picture, "Edges and sharpness", { "fxaa", "ssaa_filter", "upscale", "fsr_sharpness", "sharpen", "crt" } },
		{ Page::Picture, "Brightness and Colour", { "pic_brightness", "pic_contrast", "pic_colour", "deband", "dither" } },
		{ Page::Picture, "HDR", { "hdr", "hdr_white", "hdr_highlights" } },
		{ Page::Picture, "Refresh rate and frame generation", { "output_refresh", "vrr", "framegen", "framegen_rate",
			"framegen_quality" } },
		// ---- Textures and effects (1.1.5: a page of its own): the game's textures and lights
		{ Page::Effects, "Textures", { "tex_upscale", "tex_upscale_filter", "tex_upscale_sharp", "tex_upscale_fp16",
			"tex_upscale_spread", "tex_pixelart", "tex_upscale_bc", "tex_upscale_work", "aniso", "lod_bias", "tex_role",
			"alpha_aa" } },
		{ Page::Effects, "HD texture packs", { "tex_replace", "tex_save", "tex_save_place" } },
		{ Page::Effects, "Lighting and Effects", { "shadow_pcf", "ff_pixel_light", "ao", "ao_strength", "ao_radius", "ao_near",
			"ao_far", "ao_fov", "smallrt_filter", "glow_rule" } },
		// ---- Performance and sound: what a player tunes most
		{ Page::Performance, "", { "speed_limit", "fast_drive" } },
		{ Page::Performance, "Frame rate", { "show_fps", "frame_pacing", "uncapped" } },
		{ Page::Performance, "Shaders", { "async_shaders", "prebuild_shaders" } },
		{ Page::Performance, "Sound", { "audio_mixing", "audio_hrtf" } },
		// ---- Controller: the buttons on the controller's picture, in its order (left column, then right)
		{ Page::Controller, "", { "pad_lt", "pad_lthumb", "pad_up", "pad_down", "pad_left", "pad_right", "pad_back", "pad_rt",
			"pad_y", "pad_x", "pad_b", "pad_a", "pad_white", "pad_black", "pad_start", "pad_rthumb" } },
		{ Page::Controller, "Sticks and triggers", { "pad_sticks", "pad_invert_ly", "pad_invert_ry", "pad_dead_l", "pad_dead_r",
			"pad_dead_t" } },
		{ Page::Controller, "Rumble", { "pad_rumble" } },
		{ Page::Controller, "Voice", { "comm", "comm_out", "comm_volume" } },
		// ---- XBOX: the Xbox's own settings, as its dashboard has them
		{ Page::Xbox, "", { "language" } },
		{ Page::Xbox, "Video", { "av_pack", "screen_format", "480p", "720p", "1080i", "pal60" } },
		{ Page::Xbox, "Clock", { "clock_days", "clock_hours" } },
		{ Page::Xbox, "Xbox hard disk", { "hdd_size" } },
		// ---- Advanced: the emulator's own switches (hidden till asked for)
		{ Page::Advanced, "Graphics", { "high_res", "exact_depth", "gpu_cores" } },
		{ Page::Advanced, "Sound", { "audio_resampler" } },
		{ Page::Advanced, "Xbox", { "console_ram", "xbe_switch" } },
		{ Page::Advanced, "Storage and log", { "fast_writes", "log_mode" } },
		{ Page::Advanced, "Diagnostics", { "one_gpu_device", "guest_ram_import", "stream_zero" } },
		// ---- Network and shares
		{ Page::Network, "Xbox Live", { "insignia", "dash_insignia", "insignia_dns" } },
		{ Page::Network, "System link", { "network", "lan_peers", "kai_engine" } },
		{ Page::Network, "Saves", { "save_sync", "save_sync_place" } },
		// ---- Game list
		{ Page::List, "Places", { "list_games", "list_internal", "list_usb", "list_ext", "list_network" } },
		{ Page::List, "How it looks", { "home_layout", "list_covers", "list_sort", "list_sizes" } },
		// ---- Interface: OGBox's menus
		{ Page::Interface, "", { "theme", "rain", "startup_video" } },
		{ Page::Interface, "DualSense", { "quick_menu", "circle_confirms", "menu_vibration", "light_bar" } },
		{ Page::Interface, "Accessibility", { "text_size", "high_contrast", "reduce_motion" } },
		{ Page::Interface, "Advanced", { "show_advanced" } },
		// ---- Updates
		{ Page::Updates, "", { "update_check", "fixes_fetch" } },
	};
	return l;
}

bool unlisted(const std::string &key)
{
	return key == "quick_layout";   // (edited in the quick menu: TRIANGLE there)
}

bool applies(const std::string &key, const std::function<std::string(const char *)> &value)
{
	const auto is = [&](const char *k, const char *v) { return value(k) == v; };
	const auto off = [&](const char *k) { return value(k).empty() || is(k, "0") || is(k, "off"); };
	if (key == "fsr_sharpness") {
		return is("upscale", "fsr");
	}
	if (key == "ssaa_filter") {
		return is("fxaa", "ssaa") || is("fxaa", "ssaa_smaa");
	}
	if (key == "framegen_quality") {
		return is("framegen", "flow");
	}
	if (key == "framegen_rate") {
		return !off("framegen");
	}
	if (key == "vrr") {
		return is("output_refresh", "120");
	}
	if (key == "hdr_white" || key == "hdr_highlights") {
		return is("hdr", "1");
	}
	/* colour textures only: with Texture sharpness or Anisotropic filtering above their default */
	if (key == "tex_role") {
		return !is("lod_bias", "0") || !is("aniso", "0");
	}
	if (key.compare(0, 3, "ao_") == 0) {
		return is("ao", "1");
	}
	if (key == "tex_upscale_filter") {
		return !off("tex_upscale");
	}
	if (key == "tex_upscale_sharp") {
		return !off("tex_upscale") && is("tex_upscale_filter", "easu-rcas");
	}
	if (key == "tex_upscale_fp16" || key == "tex_upscale_spread") {
		return !off("tex_upscale") && is("tex_upscale_filter", "fsrcnn");
	}
	/* pixel art is RTE's work: with texture upscaling off (then alone) or by any filter but Built-in */
	if (key == "tex_pixelart") {
		return off("tex_upscale") || !is("tex_upscale_filter", "builtin");
	}
	if (key == "tex_upscale_bc" || key == "tex_upscale_work") {
		return !off("tex_upscale") || !(off("tex_pixelart") || is("tex_pixelart", "1"));
	}
	if (key == "tex_save_place") {
		return !off("tex_save");
	}
	if (key == "comm_out") {
		return is("comm", "1");
	}
	if (key == "kai_engine") {
		return is("network", "kai");
	}
	if (key == "lan_peers") {
		return is("network", "lan");
	}
	if (key == "save_sync_place") {
		return is("save_sync", "1");
	}
	return true;
}

static bool among(const std::string &key, std::initializer_list<const char *> keys)
{
	return std::any_of(keys.begin(), keys.end(), [&](const char *k) { return key == k; });
}

int aaSamples(const std::string &aa)
{
	return aa.rfind("msaa", 0) != 0 ? 0 : aa[4] == '2' ? 2 : aa[4] == '4' ? 4 : 0;
}

std::string aaFilter(const std::string &aa)
{
	if (!aaSamples(aa)) {
		return aa;
	}
	return aa.size() > 5 ? aa.substr(6) : "0";
}

bool aaMerge(std::map<std::string, std::string> &values, const std::string &filter, const std::string &samples)
{
	const auto own = values.find("fxaa"), ms = values.find("msaa");
	if (own == values.end() && ms == values.end()) {
		return false;   // (nothing of its own: it follows the app's)
	}
	const std::string f = own == values.end() ? filter : own->second, n = ms == values.end() ? samples : ms->second;
	const bool had = ms != values.end();
	values.erase("msaa");
	std::string aa = f;
	if (!aaSamples(f) && (n == "2" || n == "4")) {
		/* FXAA and SMAA over MSAA: SMAA; SSAA and Quincunx average the whole picture already: alone */
		aa = f.empty() || f == "0" ? "msaa" + n : f == "1" || f == "smaa" ? "msaa" + n + "_smaa" : f;
	}
	const bool changed = had || aa != f;
	if (changed) {
		values["fxaa"] = aa.empty() ? "0" : aa;
	}
	return changed;
}

bool pictureLive(const std::string &key)
{
	return among(key, { "aspect", "crop_overscan", "fxaa", "upscale", "fsr_sharpness", "show_fps", "framegen",
		"framegen_quality", "framegen_rate", "deband", "ssaa_filter", "crt", "pic_brightness", "pic_contrast", "pic_colour" });
}

/* Texture upscaling's: the core makes its images again when one changes */
static bool upscaling(const std::string &key)
{
	return among(key, { "tex_upscale", "tex_upscale_filter", "tex_upscale_sharp", "tex_upscale_spread", "tex_upscale_bc",
		"tex_upscale_work", "tex_pixelart" });
}

bool coreLive(const std::string &key)
{
	return upscaling(key) || among(key, { "sharpen", "dither", "aniso", "lod_bias", "tex_role", "alpha_aa", "shadow_pcf",
		"smallrt_filter", "exact_depth", "ao", "ao_strength", "ao_radius", "ao_near", "ao_far", "ao_fov", "async_shaders",
		"frame_pacing", "uncapped", "fast_drive", "audio_hrtf", "audio_resampler" });
}

bool savesImproved(const ValueOf &now)
{
	const std::string up = now("tex_upscale");
	return now("tex_save") == "improved" && now("tex_upscale_filter") == "esr" && (up == "2" || up == "4" || up == "6");
}

bool restartNeeded(const Option &o, const ValueOf &was, const ValueOf &now, bool live, bool saving)
{
	const std::string k = o.key, a = was(o.key), b = now(o.key);
	if (a == b || o.now || o.section > Section::Network) {
		return false;
	}
	if (k == "fxaa") {
		/* taken at once (MSAA by the core, the others by OGBox), but SSAA and Quincunx also raise the internal
		 * resolution at the start */
		if (!live && aaSamples(a) != aaSamples(b)) {
			return true;
		}
		const auto kind = [](const std::string &v) { return v == "ssaa" || v == "ssaa_smaa" ? 1 : v == "quincunx" ? 2 : 0; };
		return kind(a) != kind(b);
	}
	/* the speed has its own way into the core; the cached shaders are only built before a game starts */
	if (pictureLive(k) || k == "speed_limit" || k == "prebuild_shaders") {
		return false;
	}
	if (!applies(k, now)) {
		return false;   // it does nothing with the other values: the one that turned it off waits, if any
	}
	if (k == "insignia_dns") {
		return now("insignia") == "1" || now("dash_insignia") == "1";
	}
	if (k == "high_res") {
		return std::atoi(now("render_scale").c_str()) > 6;   // (it only allows them)
	}
	if (k == "tex_save") {
		/* what is written: the originals, the improved images, nothing */
		const auto kind = [](const ValueOf &v) { return v("tex_save") == "orig" ? 1 : savesImproved(v) ? 2 : 0; };
		return kind(was) != kind(now);
	}
	if (!live) {
		return true;
	}
	if (k == "dither") {
		return (a == "force32") != (b == "force32");   // 32-bit colour: the game's targets are made so
	}
	if (upscaling(k) && (saving || savesImproved(now))) {
		return true;    // the folder of the saved images is the start's filter and size
	}
	return !coreLive(k);
}

/* The core's live words: native/core/options.h nc_option_live, hw/xbox/hle/live.h */
static const char *const kLiveWords[] = { "uncap", "pace", "asyncpipe", "devtime", "NC_APU_HRTF", "NC_APU_RESAMPLER",
	"NC_HLE_SHARPEN", "NC_HLE_SHADOW_PCF", "NC_HLE_DITHER", "NC_HLE_EXACT_DEPTH", "NC_HLE_SMALLRT_FILTER", "NC_HLE_ALPHA_AA",
	"NC_HLE_AO", "NC_HLE_AO_RADIUS", "NC_HLE_AO_STRENGTH", "NC_HLE_AO_NEAR", "NC_HLE_AO_FAR", "NC_HLE_AO_FOV", "NC_HLE_ANISO",
	"NC_HLE_LODBIAS", "NC_HLE_TEXROLE", "NC_HLE_MSAA", "NC_HLE_TEXUP", "NC_HLE_TEXUP_BC", "NC_HLE_TEXUP_SIDE", "NC_HLE_RTE",
	"NC_HLE_RTE_ALGO", "NC_HLE_RTE_SHARPNESS", "NC_HLE_RTE_SPREAD", "NC_HLE_RTE_PIXELART" };

std::vector<std::string> coreWordChanges(const std::vector<std::string> &was, const std::vector<std::string> &now)
{
	const auto word = [](const std::vector<std::string> &words, const std::string &name) {
		for (const std::string &w : words) {
			if (w == name || w.compare(0, name.size() + 1, name + "=") == 0) {
				return w;
			}
		}
		return std::string();
	};
	std::vector<std::string> v;
	for (const char *name : kLiveWords) {
		const std::string a = word(was, name), b = word(now, name);
		if (a != b) {
			v.push_back(b.empty() ? std::string(name) + "=" : b);
		}
	}
	return v;
}

bool detail(const std::string &key)
{
	static const char *const keys[] = { "dither", "tex_upscale_fp16", "tex_upscale_spread", "tex_upscale_bc", "tex_upscale_work",
		"tex_role", "alpha_aa", "tex_save", "smallrt_filter", "glow_rule", "frame_pacing", "uncapped", "prebuild_shaders",
		"audio_hrtf", "insignia_dns", "kai_engine" };
	for (const char *k : keys) {
		if (key == k) {
			return true;
		}
	}
	return false;
}

const std::vector<Preset> &presets()
{
	/* Beautiful: the values the owner's console runs (build JC's log), but Scaled dithering: Force 32-bit
	 * looks wrong in a few games; and pixel art as drawn: xBRZ's look is a matter of taste */
	static const std::vector<Preset> p = {
		{ "Original", "The picture as the Xbox made it, with nothing added: how OGBox comes.",
			{ { "render_scale", "1" }, { "fxaa", "0" }, { "upscale", "bilinear" }, { "sharpen", "0" },
				{ "dither", "xbox" }, { "aniso", "0" }, { "tex_upscale", "0" }, { "tex_pixelart", "0" }, { "shadow_pcf", "0" },
				{ "ff_pixel_light", "0" }, { "ao", "0" }, { "async_shaders", "0" } } },
		{ "Performance", "For heavy games: the lightest picture, scaled up by FSR1, and shaders made in the background "
			"(fewer hitches; something may be missing on the screen for a moment).",
			{ { "render_scale", "1" }, { "fxaa", "0" }, { "upscale", "fsr" }, { "sharpen", "0" },
				{ "dither", "xbox" }, { "aniso", "0" }, { "tex_upscale", "0" }, { "tex_pixelart", "0" }, { "shadow_pcf", "0" },
				{ "ff_pixel_light", "0" }, { "ao", "0" }, { "async_shaders", "1" } } },
		{ "Beautiful", "Sharp on a 4K screen: 4x resolution, smooth edges, larger and clearer textures, softer shadows. A "
			"heavy game may run slower.",
			{ { "render_scale", "4" }, { "fxaa", "msaa4" }, { "upscale", "sharp" }, { "sharpen", "60" },
				{ "dither", "fine" }, { "aniso", "16" }, { "tex_upscale", "4" }, { "tex_pixelart", "0" }, { "shadow_pcf", "5" },
				{ "ff_pixel_light", "1" }, { "ao", "0" }, { "async_shaders", "1" } } },
	};
	return p;
}

int presetOf(const std::function<std::string(const char *)> &value)
{
	for (size_t i = 0; i < presets().size(); i++) {
		bool all = true;
		for (const auto &v : presets()[i].values) {
			all = all && value(v.first) == v.second;
		}
		if (all) {
			return static_cast<int>(i);
		}
	}
	return -1;
}

std::string gameSettingsPath(const std::string &key)
{
	return std::string(kGamesDir) + "/" + key + ".txt";
}

static std::string gameHead(const std::string &key)
{
	return "the settings of " + key + " (the others: the app's)";
}

void Settings::load(const std::string &key)
{
	flush();   // 0.0.7: what was changed, kept before reading again
	gameKey = key;
	discWithoutKey = false;
	readFile(kSettingsFile, globalValues);
	/* 1.0.4: Insignia a game's choice: the app's Connection "insignia" (FQ's) and Online mode taken out */
	const auto net = globalValues.find("network");
	if (net != globalValues.end() && net->second == "insignia") {
		globalValues.erase(net);
		dirtyGlobal = true;
		pshakux_log("settings: Connection Xbox Live: Insignia is set for each game now: the app's back to Off");
	}
	if (globalValues.erase("online_mode")) {
		dirtyGlobal = true;
	}
	/* build IQ: Dump textures (tex_dump on) is Save textures' Originals, Keep improved textures (tex_save 1)
	 * its Improved (both on: Improved) */
	const auto saveMerged = [](std::map<std::string, std::string> &m) {
		bool changed = false;
		const auto d = m.find("tex_dump");
		if (d != m.end()) {
			if (d->second == "1" && !m.count("tex_save")) {
				m["tex_save"] = "orig";
			}
			m.erase("tex_dump");
			changed = true;
		}
		const auto s = m.find("tex_save");
		if (s != m.end() && s->second == "1") {
			s->second = "improved";
			changed = true;
		}
		return changed;
	};
	if (saveMerged(globalValues)) {
		dirtyGlobal = true;
		pshakux_log("settings: Dump textures and Keep improved textures are Save textures now: %s",
			global("tex_save").c_str());
	}
	/* 1.1.5: MSAA is one of Anti-aliasing's choices. A game's file may hold only one of the two: with the app's
	 * MSAA on, every game's is put right here, while what it followed is known */
	if (globalValues.count("msaa")) {
		const std::string filter = global("fxaa"), samples = globalValues["msaa"];
		if (DIR *d = opendir(kGamesDir)) {
			std::vector<std::string> names;
			while (const dirent *e = readdir(d)) {
				const std::string n = e->d_name;
				if (n.size() > 4 && n.compare(n.size() - 4, 4, ".txt") == 0) {
					names.push_back(n.substr(0, n.size() - 4));
				}
			}
			closedir(d);
			for (const std::string &n : names) {
				std::map<std::string, std::string> m;
				readFile(gameSettingsPath(n), m);
				if (aaMerge(m, filter, samples)) {
					saveMerged(m);
					writeFile(gameSettingsPath(n), m, gameHead(n).c_str());
				}
			}
		}
		aaMerge(globalValues, "0", "0");
		if (globalValues["fxaa"] == "0") {
			globalValues.erase("fxaa");
		}
		saveGlobal();
		dirtyGlobal = false;
		pshakux_log("settings: MSAA is one of Anti-aliasing's choices now: %s", global("fxaa").c_str());
	}
	/* its row in the quick menu too (one there twice is shown once) */
	const auto quick = globalValues.find("quick_layout");
	const size_t row = quick == globalValues.end() ? std::string::npos : quick->second.find("opt:msaa");
	if (row != std::string::npos) {
		quick->second.replace(row, 8, "opt:fxaa");
		dirtyGlobal = true;
	}
	gameValues.clear();
	if (!gameKey.empty()) {
		readFile(gameSettingsPath(gameKey), gameValues);
		if (saveMerged(gameValues)) {
			dirtyGame = true;
		}
		if (gameValues.count("msaa") && aaMerge(gameValues, aaFilter(global("fxaa")), "0")) {
			dirtyGame = true;   // (the game's own MSAA, the app's off)
		}
		for (auto it = gameValues.begin(); it != gameValues.end();) {
			const Option *o = option(it->first);
			it = (o && o->perGame) ? std::next(it) : gameValues.erase(it);
		}
	}
}

std::string Settings::global(const std::string &key) const
{
	const auto it = globalValues.find(key);
	if (it != globalValues.end()) {
		return it->second;
	}
	const Option *o = option(key);
	return o ? o->def : "";
}

std::string Settings::override_(const std::string &key) const
{
	const auto it = gameValues.find(key);
	return it == gameValues.end() ? std::string() : it->second;
}

std::string Settings::value(const std::string &key) const
{
	const std::string v = override_(key);
	return v.empty() ? global(key) : v;
}

int Settings::number(const std::string &key) const
{
	return std::atoi(value(key).c_str());
}

void Settings::setGlobal(const std::string &key, const std::string &v)
{
	const Option *o = option(key);
	if (!o) {
		return;
	}
	{
		/* 1.1.1: as it is already (a direction held at the end of its choices): nothing written or logged */
		const auto it = globalValues.find(key);
		if (v == o->def ? it == globalValues.end() : it != globalValues.end() && it->second == v) {
			return;
		}
	}
	if (v == o->def) {
		globalValues.erase(key);
	} else {
		globalValues[key] = v;
	}
	dirtyGlobal = true;
	pshakux_log("settings: %s = %s", key.c_str(), v.c_str());
}

void Settings::setOverride(const std::string &key, const std::string &v)
{
	const Option *o = option(key);
	if (!o || !o->perGame || gameKey.empty()) {
		return;
	}
	{
		const auto it = gameValues.find(key);
		if (v.empty() ? it == gameValues.end() : it != gameValues.end() && it->second == v) {
			return;   // (1.1.1: as it is already)
		}
	}
	if (v.empty()) {
		gameValues.erase(key);
	} else {
		gameValues[key] = v;
	}
	dirtyGame = true;
	pshakux_log("settings: %s: %s = %s", gameKey.c_str(), key.c_str(), v.empty() ? "(the app's)" : v.c_str());
}

void Settings::clearOverrides()
{
	gameValues.clear();
	dirtyGame = true;
}

void Settings::flush()
{
	if (dirtyGlobal) {
		saveGlobal();
		dirtyGlobal = false;
	}
	if (dirtyGame) {
		saveGame();
		dirtyGame = false;
	}
}

void Settings::saveGlobal() const
{
	mkdir("/data/ogbox", 0777);
	writeFile(kSettingsFile, globalValues, "OGBox's settings (the menu writes them; a line missing: the default)");
}

void Settings::saveGame() const
{
	if (gameKey.empty()) {
		return;
	}
	mkdir(kGamesDir, 0777);
	const std::string path = gameSettingsPath(gameKey);
	if (gameValues.empty()) {
		std::remove(path.c_str());
		return;
	}
	writeFile(path, gameValues, gameHead(gameKey).c_str());
}

std::string Settings::label(const Option &o, const std::string &v)
{
	for (const Choice &c : o.choices) {
		if (v == c.value) {
			return c.label;
		}
	}
	if (o.text) {
		return v.empty() ? "Not set" : v;
	}
	if (o.choices.empty()) {
		return v + o.unit;
	}
	return v;
}

std::string Settings::step(const Option &o, const std::string &v, int by)
{
	if (o.text) {
		return v;
	}
	if (o.choices.empty()) {
		int n = std::atoi(v.c_str()) + by;
		if (n < o.minimum) {
			n = o.maximum;
		} else if (n > o.maximum) {
			n = o.minimum;
		}
		return std::to_string(n);
	}
	int at = 0;
	for (size_t i = 0; i < o.choices.size(); i++) {
		if (v == o.choices[i].value) {
			at = static_cast<int>(i);
		}
	}
	const int n = static_cast<int>(o.choices.size());
	at = ((at + by) % n + n) % n;
	return o.choices[static_cast<size_t>(at)].value;
}

/* 1.0.4: Xbox Live through Insignia: a game's "insignia" (Settings > Network of the game); with no game
 * (the Xbox dashboard), "dash_insignia". FQ's Online mode ("online_mode") is gone: Insignia is the mode. */
bool Settings::online() const
{
	if (gameKey.empty()) {
		/* the dashboard's choice for the dashboard only: a game whose key can't be read is not the dashboard */
		return !discWithoutKey && global("dash_insignia") == "1";
	}
	/* a Sega Chihiro game (its key's title ID 6764xxxx, profiles.h): an arcade board, no Xbox Live */
	if (gameKey.rfind("6764", 0) == 0) {
		return false;
	}
	return value("insignia") == "1";
}

/* 1.0.4: the speed limit: a percentage, 0 Unlimited; a value not among the choices: 100% */
unsigned Settings::speedLimit() const
{
	if (online()) {
		return 100u;   // FQ: with Insignia, the Xbox's speed
	}
	const std::string v = value("speed_limit");
	return v == "150" ? 150u : v == "200" ? 200u : v == "300" ? 300u : v == "0" ? 0u : 100u;
}

// The Xbox language (1 English .. 9 Portuguese, the EEPROM's numbers) for the PS5's system
// language, as PSFlycast follows it. English where the Xbox has no such language, or the
// PS5 does not answer.
int Settings::systemLanguage()
{
	static int s_lang;   // asked once: the PS5's setting doesn't change while OGBox runs
	if (s_lang) {
		return s_lang;
	}
	s_lang = 1;
	int ps5 = -1;
	const int result = sceSystemServiceParamGetInt(1, &ps5);
	pshakux_log("language: Auto, the PS5's system language %d (answer 0x%08x)", ps5, (unsigned)result);
	if (result != 0) {
		return s_lang;
	}
	switch (ps5) {
	case 0: s_lang = 2; break;                   // Japanese
	case 4: s_lang = 3; break;                   // German
	case 2: case 22: s_lang = 4; break;          // French, French (Canada)
	case 3: case 20: s_lang = 5; break;          // Spanish, Spanish (Latin America)
	case 5: s_lang = 6; break;                   // Italian
	case 9: s_lang = 7; break;                   // Korean
	case 10: case 11: s_lang = 8; break;         // Chinese (traditional, simplified)
	case 7: case 17: s_lang = 9; break;          // Portuguese, Portuguese (Brazil)
	default: break;                     // English and the rest
	}
	return s_lang;
}

std::vector<std::string> Settings::coreArgs() const
{
	std::vector<std::string> a;
	if (online()) {   // FQ: with Insignia, the core leaves the rest out (hakux_core.c)
		a.push_back("online");
	} else if (on("uncapped")) {
		a.push_back("uncap");
	}
	{
		/* 0.0.9: above 6x only with Settings > Advanced > Internal resolutions above 6x on */
		int scale = std::atoi(value("render_scale").c_str());
		if (scale > 6 && global("high_res") != "1") {
			scale = 6;
		}
		a.push_back("scale=" + std::to_string(std::max(1, scale)));
	}
	// the console's video settings (AppPrefs.videoFlags) and its language (xboxLanguage)
	unsigned flags = 0;
	const std::string format = value("screen_format");
	if (format == "widescreen") {
		flags |= 0x00010000u;
	} else if (format == "letterbox") {
		flags |= 0x00100000u;
	}
	if (on("720p")) {
		flags |= 0x00020000u;
	}
	if (on("1080i")) {
		flags |= 0x00040000u;
	}
	if (on("480p")) {
		flags |= 0x00080000u;
	}
	if (on("pal60")) {
		flags |= 0x00400000u;
	}
	char hex[16];
	std::snprintf(hex, sizeof(hex), "%x", flags);
	a.push_back(std::string("video=") + hex);
	a.push_back("avpack=" + value("av_pack"));
	static const char *const kLanguages[] = { "en", "ja", "de", "fr", "es", "it", "ko", "zh", "pt" };
	int lang = 1;
	const std::string l = value("language");
	if (l == "auto") {
		lang = Settings::systemLanguage();
	}
	for (int i = 0; i < 9; i++) {
		if (l == kLanguages[i]) {
			lang = i + 1;
		}
	}
	a.push_back("lang=" + std::to_string(lang));
	// the console's clock: its distance from the PS5's, and the PS5's time zone
	const long long offset = static_cast<long long>(number("clock_days")) * 86400000LL +
		static_cast<long long>(number("clock_hours")) * 3600000LL;
	if (offset != 0) {
		a.push_back("clock=" + std::to_string(offset));
	}
	const time_t now = std::time(nullptr);
	struct tm local {};
	if (localtime_r(&now, &local)) {
		a.push_back("tz=" + std::to_string(local.tm_gmtoff / 60));
	}
	a.push_back(std::string("pace=") + (on("frame_pacing") ? "1" : "0"));
	if (speedLimit() != 100) {   // 1.0.4: the speed limit (hakuX-native's native/kernel/speed.h)
		a.push_back("NC_SPEED=" + std::to_string(speedLimit()));
	}
	a.push_back(std::string("asyncpipe=") + (on("async_shaders") ? "1" : "0"));
	a.push_back(std::string("prebuild=") + (on("prebuild_shaders") ? "1" : "0"));
	a.push_back(std::string("devtime=") + (on("fast_drive") ? "0" : "1"));
	if (value("hdd_size") != "auto" && !value("hdd_size").empty()) {   // OGBox: the hard disk's size
		a.push_back("NC_HDD_SIZE_GB=" + value("hdd_size"));
	}
	// 0.1.47: the RAM; Auto: 128 MB when a patch on for the game needs it (ogbox_patches.c)
	const std::string ram = value("console_ram");
	// 1.0.4: not with Insignia on: its patches are left out, so nothing needs the memory
	const bool patch128 = !gameKey.empty() && !online() && ogbox_patches_need_128(gameKey.c_str());
	if (ram == "128" || (ram == "auto" && patch128)) {
		a.push_back("NC_RAM_MB=128");
		/* 0.0.3: a game whose XBE limits it to 64 MB gets 64 MB, as on a 128 MB console; a patch that
		 * needs 128 MB has it anyway (Cerbios's DisableLimitMem) */
		if (patch128) {
			a.push_back("NC_RAM_NOLIMIT=1");
		}
	}
	// 0.1.59: the APU (native/dev/apu/apu.c config_init)
	// 0.0.4: said either way: hakuX's own default is full DSP wherever its DSP JIT is built in (it is
	// now), so leaving it out for Fast ran full DSP all the same
	// 1.0.2: Sound mixing: the game's own (its GP program's output; its EP program is not waited for:
	// some games' never finish a frame, xemu issue #2901) or Fast. boot.txt's env NC_APU_DSP still
	// wins, for testing. (The older "audio_dsp" setting is gone: nothing read it.)
	if (!std::getenv("NC_APU_DSP")) {
		if (value("audio_mixing") == "fast") {
			a.push_back("NC_APU_DSP=0");
		} else {
			a.push_back("NC_APU_DSP=1");
			a.push_back("NC_APU_MON=gp");
		}
	}
	if (value("audio_resampler") == "linear" || value("audio_resampler") == "sinc") {
		a.push_back("NC_APU_RESAMPLER=" + value("audio_resampler"));   // (the core's own default: mcpx)
	}
	/* boot.txt's env NC_APU_HRTF wins: asked before the first game's own words are set there (1.1.5: these
	 * words are asked for again while it runs) */
	static const bool hrtfSet = std::getenv("NC_APU_HRTF") != nullptr;
	if (value("audio_hrtf") == "0" && !hrtfSet) {
		a.push_back("NC_APU_HRTF=0");   // (the core's own default: on)
	}
	if (value("exact_depth") == "0") {   // 0.0.1
		a.push_back("NC_HLE_EXACT_DEPTH=0");
	}
	if (value("dither") == "fine" || value("dither") == "off") {   // 0.0.3
		a.push_back("NC_HLE_DITHER=" + value("dither"));
	}
	if (value("dither") == "force32") {   // 0.0.6: Force 32-bit colour, one of the dithering's choices
		a.push_back("NC_HLE_FORCE32=1");
	}
	// 0.0.4: anisotropic filtering, 32-bit colour, sharpening
	if (value("aniso") == "2" || value("aniso") == "4" || value("aniso") == "8" || value("aniso") == "16") {
		a.push_back("NC_HLE_ANISO=" + value("aniso"));
	}
	if (value("sharpen") == "30" || value("sharpen") == "60" || value("sharpen") == "90") {
		a.push_back("NC_HLE_SHARPEN=" + value("sharpen"));
	}
	if (value("lod_bias") == "-0.5" || value("lod_bias") == "-1") {   // 0.0.9: Texture sharpness
		a.push_back("NC_HLE_LODBIAS=" + value("lod_bias"));
	}
	/* 1.0.4: the core's texture, lighting and shadow options (hakuX-native; read at the game's start, and
	 * 1.1.5: the ones of kLiveWords when they change); the ones on in the core by default are said only when off */
	if (value("tex_role") == "0") {
		a.push_back("NC_HLE_TEXROLE=0");
	}
	/* 1.1.5: whatever the filter now: the GPU device is made with it or without it, and FSRCNN may be
	 * chosen while the game runs */
	if (value("tex_upscale_fp16") == "1") {
		a.push_back("NC_HLE_RTE_FP16=1");
	}
	const std::string pix = value("tex_pixelart");
	const bool pixelart = pix == "1" || pix == "2" || pix == "4" || pix == "6";
	if (value("tex_upscale") == "2" || value("tex_upscale") == "4" || value("tex_upscale") == "6") {
		a.push_back("NC_HLE_TEXUP=" + value("tex_upscale"));
		if (value("tex_upscale_bc") == "0") {
			a.push_back("NC_HLE_TEXUP_BC=0");
		}
		if (value("tex_upscale_work") == "1") {
			a.push_back("NC_HLE_TEXUP_SIDE=1");
		}
		/* RTE makes the images unless Built-in is chosen (an unknown value: RTE's default filter) */
		const std::string filter = value("tex_upscale_filter");
		if (filter != "builtin") {
			a.push_back("NC_HLE_RTE=1");
			if (filter == "lanczos3" || filter == "easu" || filter == "easu-rcas" || filter == "fsrcnn" ||
				filter == "esr") {
				a.push_back("NC_HLE_RTE_ALGO=" + filter);
			}
			if (filter == "fsrcnn" && value("tex_upscale_spread") == "1") {
				a.push_back("NC_HLE_RTE_SPREAD=1");
			}
			if (pixelart) {
				a.push_back("NC_HLE_RTE_PIXELART=" + value("tex_pixelart"));
			}
			if (filter == "easu-rcas") {
				const std::string s = value("tex_upscale_sharp");
				a.push_back(std::string("NC_HLE_RTE_SHARPNESS=") + (s == "low" ? "2" : s == "high" ? "0.5" : "1"));
			}
		}
	} else if (pixelart && pix != "1") {
		/* pixel art alone, by RTE's xBRZ whatever filter is chosen for the other textures */
		a.push_back("NC_HLE_RTE=1");
		a.push_back("NC_HLE_RTE_PIXELART=" + pix);
		if (value("tex_upscale_bc") == "0") {
			a.push_back("NC_HLE_TEXUP_BC=0");
		}
		if (value("tex_upscale_work") == "1") {
			a.push_back("NC_HLE_TEXUP_SIDE=1");
		}
	}
	if (const int samples = aaSamples(value("fxaa"))) {
		a.push_back("NC_HLE_MSAA=" + std::to_string(samples));
	}
	if (value("alpha_aa") == "1" || value("alpha_aa") == "2") {
		a.push_back("NC_HLE_ALPHA_AA=" + value("alpha_aa"));
	}
	if (value("smallrt_filter") == "0") {
		a.push_back("NC_HLE_SMALLRT_FILTER=0");
	}
	if (value("glow_rule") == "0") {
		a.push_back("NC_HLE_GLOWRULE=0");
	}
	if (value("shadow_pcf") == "3" || value("shadow_pcf") == "4" || value("shadow_pcf") == "5") {
		a.push_back("NC_HLE_SHADOW_PCF=" + value("shadow_pcf"));
	}
	if (value("ff_pixel_light") == "1") {
		a.push_back("NC_HLE_FF_PIXEL_LIGHT=1");
	}
	if (value("ao") == "1") {
		a.push_back("NC_HLE_AO=1");
		for (const char *k : { "ao_strength", "ao_radius", "ao_near", "ao_far", "ao_fov" }) {
			const Option *o = option(k);
			const std::string v = value(k);
			if (o && v != o->def && std::any_of(o->choices.begin(), o->choices.end(),
					[&](const Choice &c) { return v == c.value; })) {
				std::string w = "NC_HLE_" + std::string(k) + "=" + v;
				std::transform(w.begin(), w.begin() + w.find('='), w.begin(), ::toupper);
				a.push_back(w);
			}
		}
	}
	/* 1.0.4: One GPU device and Guest RAM imported (Settings > Advanced > Diagnostics), read by the core at its
	 * start (hakux_core.c sets NC_, HAKUX_HLE_ and HLE_ words as environment switches) */
	if (value("one_gpu_device") == "1") {
		a.push_back("NC_HLE_ONE_DEVICE=1");
	}
	if (value("guest_ram_import") == "1") {
		a.push_back("NC_HLE_GUEST_RAM_IMPORT=1");
	}
	if (value("xbe_switch") == "1") {   // 1.0.9: the game's XBE switch in process
		a.push_back("NC_XBE_INPLACE=1");
	}
	// the network (NativeCoreActivity.kt's)
	const std::string net = value("network");
	if (online()) {   // FQ: Insignia (0.0.6 greyed it out): NAT, Insignia's DNS; 1.0.4: a game's choice
		const std::string dns = trim(value("insignia_dns"));
		a.push_back("net=nat");
		a.push_back("dns=" + (dns.empty() ? std::string("46.101.64.175") : dns));
	} else if (net == "lan") {
		a.push_back("net=lan");
		std::string peers = value("lan_peers");
		peers.erase(std::remove(peers.begin(), peers.end(), ' '), peers.end());
		if (!peers.empty()) {
			a.push_back("lanpeers=" + peers);
		}
	} else if (net == "kai") {
		const std::string kai = trim(value("kai_engine"));
		if (!kai.empty()) {
			a.push_back("net=kai");
			a.push_back("kai=" + kai);
		}
	}
	return a;
}

} // namespace ogbox
