/*
 * OGBox - hakuX for PS5
 * Copyright (C) 2026 Press5elect
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Additional terms (GPL-3.0 section 7(b)): keep the attribution "OGBox by Press5elect"; see NOTICE.
 *
 * OGBox 0.1.26: the settings, hakuX's every one (its Android app's AppPrefs.kt and GameSettings.kt:
 * the same keys, choices, defaults and words) and OGBox's own, kept in /data/ogbox/settings.txt
 * (key=value lines) with a game's overrides in /data/ogbox/games/<title ID>.<version>.txt, as
 * hakuX keeps a game's (GameOverrides: the disc's title ID and certificate version). What the core
 * takes becomes its arguments (coreArgs: hakuX's NativeCoreActivity.kt, the same words); the
 * picture's shape, FXAA, the upscaling and the FPS counter are OGBox's presenter's.
 */
#ifndef OGBOX_SETTINGS_H
#define OGBOX_SETTINGS_H

#include <map>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace ogbox {

/* What kind of setting an option is: the core's (Graphics to Network: restartNeeded says which of them a
 * running game takes at once; the first five may go into the quick menu), the game list's, the menus' or
 * the controller's. Where the settings screen shows an option is layout()'s, below. */
enum class Section { Graphics, Performance, Audio, Console, Video, Network, Library, Interface, Controller, Count };

struct Choice {
	const char *value;
	const char *label;
	bool off{ false };   // 0.0.6: shown greyed out, not chosen (work in progress)
};

struct Option {
	const char *key;
	Section section;
	const char *label;
	const char *description;
	std::vector<Choice> choices;  // empty: a number (minimum..maximum) or text
	const char *def;
	bool perGame;                 // a game can have its own (hakuX's GameSetting)
	int minimum{ 0 }, maximum{ 0 }; // a number's range
	bool text{ false };           // free text (an address), set in settings.txt
	const char *unit{ "" };
	bool now{ false };            // 0.1.43: takes effect at once (OGBox's own), not at a game's start
};

const std::vector<Option> &options();
/* 0.0.9: HDR's white levels and peaks ("0": Off), the settings' choices */
std::vector<Choice> hdrWhiteChoices();
std::vector<Choice> hdrPeakChoices();
const Option *option(const std::string &key);

/* The settings screen's pages and, on each, its options in groups in the order shown (a group named ""
 * has no heading). The one table of where an option is: the screen draws from it (ogbox_main.cpp
 * settingsModel) and tests/settings checks that every option has exactly one place. */
enum class Page { Picture, Effects, Performance, Controller, Xbox, Advanced, Network, List, Interface, Updates };
struct Group {
	Page page;
	const char *name;
	std::vector<const char *> keys;
};
const std::vector<Group> &layout();
/* An option no page lists: set from another screen (the quick menu's layout), or hidden. */
bool unlisted(const std::string &key);
/* Whether an option does something with the page's other values (value: a key's): SSAA's filter only with
 * SSAA, and so on. One that doesn't isn't shown. */
bool applies(const std::string &key, const std::function<std::string(const char *)> &value);
/* 1.1.5: an option most players never need: its page keeps it behind "Show more settings" (show_advanced)
 * while it is at its default. */
bool detail(const std::string &key);

/* 1.1.5: what a changed option does in a running game. pictureLive: OGBox draws with it, at once.
 * coreLive: the core takes it at the next frame (its words given again: coreWordChanges).
 * restartNeeded: this change (was: the values the game started with, now: the values it has) waits for the
 * game's next start: the core, the driver or the display reads it only then. live: the core has live
 * settings (pshx_core_takes_live); saving: upscaled textures are being saved in this run, in a folder of
 * the start's filter and size. */
using ValueOf = std::function<std::string(const char *)>;
bool pictureLive(const std::string &key);
bool coreLive(const std::string &key);
bool restartNeeded(const Option &o, const ValueOf &was, const ValueOf &now, bool live, bool saving);
/* The words (coreArgs) the running core takes that differ: as they are now, "NAME=" for one that is gone. */
std::vector<std::string> coreWordChanges(const std::vector<std::string> &was, const std::vector<std::string> &now);
/* 1.1.5: Anti-aliasing's value ("fxaa": "msaa4_smaa") taken apart: the core's MSAA samples (0, 2, 4) and the
 * filter OGBox draws with ("0", "1" FXAA, "smaa", "ssaa", "ssaa_smaa", "quincunx"). */
int aaSamples(const std::string &aa);
std::string aaFilter(const std::string &aa);
/* Settings from before, with "msaa" apart, into the one value; filter, samples: what the file followed where it
 * has none of its own. True when something changed. */
bool aaMerge(std::map<std::string, std::string> &values, const std::string &filter, const std::string &samples);
/* Save textures: Improved, with what it needs (the Real-ESRGAN filter at a size) */
bool savesImproved(const ValueOf &now);

/* 1.1.5: the picture's presets (Quick setup): the same keys in each, so choosing one leaves nothing of
 * another. What belongs to the TV or to taste (aspect, HDR, refresh rate, frame generation, brightness)
 * is in none. */
struct Preset {
	const char *name;
	const char *text;   // what it is, for the player
	std::vector<std::pair<const char *, const char *>> values;
};
const std::vector<Preset> &presets();
/* The preset these values are, -1 none of them. */
int presetOf(const std::function<std::string(const char *)> &value);

class Settings {
public:
	/* /data/ogbox/settings.txt; with a key, that game's overrides too ("" none). */
	void load(const std::string &gameKey = std::string());
	const std::string &game() const { return gameKey; }

	/* The app's value (its default when not set). */
	std::string global(const std::string &key) const;
	/* The game's own value, "" when it follows the app's. */
	std::string override_(const std::string &key) const;
	/* What a run uses. */
	std::string value(const std::string &key) const;
	bool on(const std::string &key) const { return value(key) == "1"; }
	int number(const std::string &key) const;

	void setGlobal(const std::string &key, const std::string &v);
	/* "" back to the app's */
	void setOverride(const std::string &key, const std::string &v);
	void clearOverrides();
	/* 0.0.7: the changes into the files: set, set for a game and clear only change memory (no writing to the
	 * drive at each step); the menus call this as they close, and load() does it first */
	void flush();
	int overrides() const { return static_cast<int>(gameValues.size()); }

	/* The label of a value ("4:3", "On", "2x"). */
	static std::string label(const Option &o, const std::string &v);
	/* The next or the previous choice (a number: a step). */
	static std::string step(const Option &o, const std::string &v, int by);

	/* hakuX's core's arguments for this run (native/core/options.h). */
	std::vector<std::string> coreArgs() const;
	/* The Xbox language (1 English .. 9 Portuguese, "language"'s order) the PS5's system language
	 * is, English where the Xbox has no such language: Language's Auto. Asked once. */
	static int systemLanguage();
	/* 1.0.4: "speed_limit" as a percentage, 0 Unlimited (100 with Insignia) */
	unsigned speedLimit() const;
	/* 1.0.4: Xbox Live through Insignia for this run: the game's "insignia", or with no game (the Xbox
	 * dashboard) "dash_insignia": no patch, mod, cheat or trainer, the Xbox's speed */
	bool online() const;
	/* this run is a game whose key can't be read (not the dashboard): the dashboard's Insignia isn't its */
	void markDiscWithoutKey() { discWithoutKey = true; }

private:
	std::string gameKey;
	bool discWithoutKey{ false };
	std::map<std::string, std::string> globalValues, gameValues;
	bool dirtyGlobal{ false }, dirtyGame{ false };
	void saveGlobal() const;
	void saveGame() const;
};

std::string gameSettingsPath(const std::string &key);

} // namespace ogbox

#endif
