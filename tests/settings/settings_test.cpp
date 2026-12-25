/*
 * OGBox by Press5elect, GPL-3.0-or-later. The settings screen's layout (ps5/src/ogbox_settings.cpp
 * layout()) against the options: every option has exactly one place on the screen, or is one of the
 * unlisted; every key the layout names is an option; a game's page has no group of only app-wide
 * options under a heading of its own by mistake (reported, not failed). Run: tests/settings/run-settings-tests.sh
 */
#include "ogbox_settings.h"

#include <cstdio>
#include <map>
#include <set>
#include <string>

extern "C" {
void pshakux_log(const char *, ...) {}
int sceSystemServiceParamGetInt(int, int *) { return -1; }
int ogbox_patches_need_128(const char *) { return 0; }
}

int main()
{
	int failed = 0;
	std::map<std::string, int> placed;
	std::set<std::pair<int, std::string>> groups;
	for (const ogbox::Group &g : ogbox::layout()) {
		if (!groups.insert({ static_cast<int>(g.page), g.name }).second) {
			std::printf("FAIL: page %d has two groups named \"%s\"\n", static_cast<int>(g.page), g.name);
			failed++;
		}
		if (g.keys.empty()) {
			std::printf("FAIL: page %d's group \"%s\" is empty\n", static_cast<int>(g.page), g.name);
			failed++;
		}
		for (const char *k : g.keys) {
			if (!ogbox::option(k)) {
				std::printf("FAIL: the layout names \"%s\", which is not an option\n", k);
				failed++;
			}
			if (ogbox::unlisted(k)) {
				std::printf("FAIL: \"%s\" is on the screen and among the unlisted\n", k);
				failed++;
			}
			placed[k]++;
		}
	}
	for (const auto &p : placed) {
		if (p.second != 1) {
			std::printf("FAIL: \"%s\" is on the screen %d times\n", p.first.c_str(), p.second);
			failed++;
		}
	}
	std::set<std::string> keys;
	for (const ogbox::Option &o : ogbox::options()) {
		if (!keys.insert(o.key).second) {
			std::printf("FAIL: two options have the key \"%s\"\n", o.key);
			failed++;
		}
		if (!placed.count(o.key) && !ogbox::unlisted(o.key)) {
			std::printf("FAIL: \"%s\" (%s) has no place on the settings screen: add it to layout()\n", o.key, o.label);
			failed++;
		}
		bool defOk = o.choices.empty();
		for (const ogbox::Choice &c : o.choices) {
			defOk = defOk || std::string(c.value) == o.def;
		}
		if (!defOk) {
			std::printf("FAIL: \"%s\": its default \"%s\" is not one of its choices\n", o.key, o.def);
			failed++;
		}
	}
	/* Upscale pixel art and text: its own size, texture upscaling on or off */
	const struct { const char *up, *filter, *pix, *want; } px[] = {
		{ "0", "esr", "0", "" }, { "0", "esr", "1", "" },
		{ "0", "esr", "6", "NC_HLE_RTE=1 NC_HLE_RTE_PIXELART=6" },
		{ "0", "builtin", "2", "NC_HLE_RTE=1 NC_HLE_RTE_PIXELART=2" },
		{ "4", "esr", "1", "NC_HLE_TEXUP=4 NC_HLE_RTE=1 NC_HLE_RTE_PIXELART=1" },
		{ "4", "esr", "2", "NC_HLE_TEXUP=4 NC_HLE_RTE=1 NC_HLE_RTE_PIXELART=2" },
		{ "4", "esr", "0", "NC_HLE_TEXUP=4 NC_HLE_RTE=1" }, { "4", "builtin", "6", "NC_HLE_TEXUP=4" },
	};
	for (const auto &c : px) {
		ogbox::Settings st;
		st.setGlobal("tex_upscale", c.up);
		st.setGlobal("tex_upscale_filter", c.filter);
		st.setGlobal("tex_pixelart", c.pix);
		std::string got;
		for (const std::string &w : st.coreArgs()) {
			if (w.rfind("NC_HLE_TEXUP=", 0) == 0 || w.rfind("NC_HLE_RTE=", 0) == 0 || w.rfind("NC_HLE_RTE_PIXELART=", 0) == 0) {
				got += (got.empty() ? "" : " ") + w;
			}
		}
		if (got != c.want) {
			std::printf("FAIL: upscaling %s, filter %s, pixel art %s: \"%s\", not \"%s\"\n", c.up, c.filter, c.pix,
				got.c_str(), c.want);
			failed++;
		}
	}
	/* Quick setup: the same keys in each preset, every value one of its option's; Original how OGBox comes */
	const std::vector<ogbox::Preset> &ps = ogbox::presets();
	for (size_t i = 0; i < ps.size(); i++) {
		bool same = ps[i].values.size() == ps[0].values.size();
		for (size_t k = 0; same && k < ps[i].values.size(); k++) {
			const auto &v = ps[i].values[k];
			same = std::string(v.first) == ps[0].values[k].first;
			const ogbox::Option *o = ogbox::option(v.first);
			bool ok = o && o->perGame && (i || std::string(v.second) == o->def);
			bool choice = false;
			for (size_t c = 0; o && c < o->choices.size(); c++) {
				choice = choice || std::string(o->choices[c].value) == v.second;
			}
			if (!ok || !choice) {
				std::printf("FAIL: preset %s: %s=%s\n", ps[i].name, v.first, v.second);
				failed++;
			}
		}
		if (!same) {
			std::printf("FAIL: preset %s has other keys than %s\n", ps[i].name, ps[0].name);
			failed++;
		}
		ogbox::Settings st;
		for (const auto &v : ps[i].values) {
			st.setGlobal(v.first, v.second);
		}
		if (ogbox::presetOf([&](const char *k) { return st.global(k); }) != static_cast<int>(i)) {
			std::printf("FAIL: preset %s isn't recognised\n", ps[i].name);
			failed++;
		}
		st.setGlobal("render_scale", "3");
		if (ogbox::presetOf([&](const char *k) { return st.global(k); }) != -1) {
			std::printf("FAIL: preset %s changed isn't Custom\n", ps[i].name);
			failed++;
		}
	}
	/* how many rows a new player sees on the pages with folded settings, and how many are folded */
	for (const ogbox::Page pg : { ogbox::Page::Picture, ogbox::Page::Effects, ogbox::Page::Performance }) {
		int shown = 0, folded = 0;
		for (const ogbox::Group &g : ogbox::layout()) {
			for (const char *k : g.keys) {
				if (g.page == pg && ogbox::applies(k, [](const char *q) { return std::string(ogbox::option(q)->def); })) {
					(ogbox::detail(k) ? folded : shown)++;
				}
			}
		}
		std::printf("settings: page %d as OGBox comes: %d shown, %d folded\n", static_cast<int>(pg), shown, folded);
	}
	std::printf("settings: %zu options, %zu on the screen in %zu groups, %d failed\n", keys.size(), placed.size(),
		ogbox::layout().size(), failed);
	return failed ? 1 : 0;
}
