/*
 * OGBox by Press5elect, GPL-3.0-or-later. The settings screen's layout (ps5/src/ogbox_settings.cpp
 * layout()) against the options: every option has exactly one place on the screen, or is one of the
 * unlisted; every key the layout names is an option; a game's page has no group of only app-wide
 * options under a heading of its own by mistake (reported, not failed). Run: tests/settings/run-settings-tests.sh
 */
#include "ogbox_settings.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <set>
#include <string>

extern "C" {
void pshakux_log(const char *, ...) {}
int sceSystemServiceParamGetInt(int, int *) { return -1; }
int ogbox_patches_need_128(const char *) { return 0; }
}

/* A change in a running game: restartNeeded against what the core is told. Every option, from each of its
 * choices to each other one, among a few sets of the others: with no restart, only words the running core
 * takes may differ; with one, another word does, or the option is read by OGBox at the start. */
static int liveTest()
{
	int failed = 0;
	using Values = std::vector<std::pair<const char *, const char *>>;
	const std::vector<Values> sets = { {}, { { "tex_upscale", "4" }, { "tex_upscale_filter", "esr" }, { "ao", "1" }, { "aniso", "8" } },
		{ { "tex_upscale", "2" }, { "tex_upscale_filter", "fsrcnn" }, { "tex_pixelart", "4" }, { "output_refresh", "120" } },
		{ { "tex_upscale", "6" }, { "tex_upscale_filter", "easu-rcas" }, { "network", "lan" }, { "tex_save", "orig" } },
		{ { "tex_upscale", "0" }, { "tex_pixelart", "6" }, { "network", "kai" }, { "kai_engine", "192.168.1.9" }, { "render_scale", "7" }, { "high_res", "1" } },
		{ { "tex_upscale", "4" }, { "tex_upscale_filter", "esr" }, { "tex_save", "improved" },
			{ "kai_engine", "192.168.1.9" } } };
	/* read by OGBox, the driver or the display as a game or OGBox starts: no word of the core's */
	const std::set<std::string> atStart = { "output_refresh", "vrr", "tex_replace", "tex_save", "tex_save_place", "gpu_cores",
		"fast_writes", "log_mode", "stream_zero", "fxaa",
		/* a game's own (none here); Auto is 64 MB without a patch that needs more, and English here; XLink Kai with
		 * no engine's address; above 6x without high_res (no menu offers it) */
		"insignia", "console_ram", "language", "network", "render_scale" };
	const auto name = [](const std::string &w) { return w.substr(0, w.find('=')); };
	const auto differ = [&](const std::vector<std::string> &a, const std::vector<std::string> &b) {
		std::set<std::string> d;
		for (const std::string &w : a) {
			if (std::find(b.begin(), b.end(), w) == b.end()) {
				d.insert(name(w));
			}
		}
		for (const std::string &w : b) {
			if (std::find(a.begin(), a.end(), w) == a.end()) {
				d.insert(name(w));
			}
		}
		return d;
	};
	const ogbox::Option *scale = ogbox::option("render_scale");
	if (!ogbox::restartNeeded(*scale, [](const char *) { return "1"; }, [](const char *) { return "4"; }, true, false)) {
		std::printf("FAIL: the internal resolution needs a restart\n");
		failed++;
	}
	std::set<std::string> took, waited;
	for (const ogbox::Option &o : ogbox::options()) {
		const std::string key = o.key;
		if (o.section > ogbox::Section::Network) {
			/* the menus' and the controller's: at once, always */
			if (ogbox::restartNeeded(o, [](const char *) { return "0"; }, [](const char *) { return "1"; }, true, true)) {
				std::printf("FAIL: %s needs a restart\n", o.key);
				failed++;
			}
			continue;
		}
		std::vector<std::string> choices;
		for (const ogbox::Choice &c : o.choices) {
			choices.push_back(c.value);
		}
		if (o.text) {
			choices = { "", "192.168.1.20" };
		} else if (choices.empty()) {
			choices = { std::to_string(o.minimum), std::to_string(o.maximum) };
		}
		for (size_t n = 0; n < sets.size(); n++) {
			std::vector<ogbox::Settings> as(choices.size());
			std::vector<std::vector<std::string>> words;
			for (size_t i = 0; i < choices.size(); i++) {
				for (const auto &v : sets[n]) {
					as[i].setGlobal(v.first, v.second);
				}
				as[i].setGlobal(key, choices[i]);
				words.push_back(as[i].coreArgs());
			}
			for (size_t i = 0; i < choices.size(); i++) {
				for (size_t j = 0; j < choices.size(); j++) {
					const std::string &a = choices[i], &b = choices[j];
					const ogbox::Settings &was = as[i], &now = as[j];
					const auto wasOf = [&](const char *k) { return was.value(k); };
					const auto nowOf = [&](const char *k) { return now.value(k); };
					const bool saving = ogbox::savesImproved(wasOf);
					const bool need = ogbox::restartNeeded(o, wasOf, nowOf, true, saving);
					const std::vector<std::string> &wa = words[i], &wb = words[j];
					const std::vector<std::string> sent = ogbox::coreWordChanges(wa, wb);
					std::set<std::string> live, rest = differ(wa, wb);
					for (const std::string &w : sent) {
						live.insert(name(w));
						rest.erase(name(w));
						/* "NAME=" for a word that is gone, else the word as it is now */
						const bool there = std::find(wb.begin(), wb.end(), w) != wb.end();
						if (!there && (w.empty() || w.back() != '=' || std::any_of(wb.begin(), wb.end(),
								[&](const std::string &x) { return name(x) == name(w); }))) {
							std::printf("FAIL: %s from %s to %s: \"%s\" is not what the core should have\n", o.key, a.c_str(),
								b.c_str(), w.c_str());
							failed++;
						}
					}
					rest.erase("NC_SPEED");     // (pshx_core_set_speed)
					rest.erase("prebuild");     // (nothing to a game that runs)
					rest.erase("tz");           // (the clock, between the two calls)
					const bool wordless = atStart.count(key) || (saving || ogbox::savesImproved(nowOf));
					/* half precision without FSRCNN: nothing uses it until the filter is chosen, and then it is said */
					if (key == "tex_upscale_fp16" && !ogbox::applies(key, nowOf)) {
						rest.erase("NC_HLE_RTE_FP16");
					}
					if (!need && !rest.empty()) {
						std::printf("FAIL: %s from %s to %s (set %zu): no restart offered, but %s is read at the start\n", o.key,
							a.c_str(), b.c_str(), n, rest.begin()->c_str());
						failed++;
					}
					if (need && rest.empty() && !wordless) {
						std::printf("FAIL: %s from %s to %s (set %zu): a restart offered for nothing\n", o.key, a.c_str(), b.c_str(), n);
						failed++;
					}
					if (need && !live.empty() && !saving && !ogbox::savesImproved(nowOf) &&
						key != "dither" && key != "fxaa") {   // (MSAA at once, SSAA's resolution at the start)
						std::printf("FAIL: %s from %s to %s (set %zu): a restart offered, though the core takes %s\n", o.key,
							a.c_str(), b.c_str(), n, live.begin()->c_str());
						failed++;
					}
					if (a == b && need) {
						std::printf("FAIL: %s unchanged needs a restart\n", o.key);
						failed++;
					}
					/* a core without live settings: whatever changes a word waits, as before */
					if (!live.empty() && !ogbox::restartNeeded(o, wasOf, nowOf, false, saving)) {
						/* (one that does nothing with the others aside) */
						if (ogbox::applies(key, nowOf)) {
							std::printf("FAIL: %s from %s to %s: an older core takes it only at the start\n", o.key, a.c_str(), b.c_str());
							failed++;
						}
					}
					if (!live.empty() && !need) {
						took.insert(key);
					}
					if (need) {
						waited.insert(key);
					}
				}
			}
		}
		if (ogbox::coreLive(key) && !took.count(key)) {
			std::printf("FAIL: %s is said to be live, but changes no word the core takes\n", o.key);
			failed++;
		}
	}
	std::string s;
	for (const std::string &k : waited) {
		s += " " + k;
	}
	std::printf("live: %zu options taken by the running core; a restart for:%s\n", took.size(), s.c_str());
	return failed;
}

/* The files of a version with MSAA apart ("msaa"): every pair of the app's two settings with every pair of a
 * game's ("" none of its own) means the same as one value, read twice (the first reading writes the files). */
static int aaTest(const std::string &data)
{
	int failed = 0, cases = 0;
	const char *const filters[] = { "", "0", "1", "smaa", "ssaa", "ssaa_smaa", "quincunx" };
	const char *const samples[] = { "", "0", "2", "4" };
	const auto put = [](const std::string &path, const std::string &filter, const std::string &ms, const char *more) {
		FILE *f = std::fopen(path.c_str(), "w");
		if (!f) {
			return false;
		}
		std::fprintf(f, "# of before\n%s%s%s%s%s%s%s", filter.empty() ? "" : "fxaa=", filter.c_str(), filter.empty() ? "" : "\n",
			ms.empty() ? "" : "msaa=", ms.c_str(), ms.empty() ? "" : "\n", more);
		std::fclose(f);
		return true;
	};
	/* what the two were: the one value of today */
	const auto want = [](std::string f, std::string n) {
		f = f.empty() ? "0" : f;
		if (n.empty() || n == "0" || f == "ssaa" || f == "ssaa_smaa" || f == "quincunx") {
			return f;
		}
		return "msaa" + n + (f == "0" ? "" : "_smaa");
	};
	const std::string app = data + "/settings.txt", gameA = data + "/games/A.1.txt", gameB = data + "/games/B.1.txt";
	for (const std::string af : filters) {
		for (const std::string as : samples) {
			for (const std::string gf : filters) {
				for (const std::string gs : samples) {
					const std::string appWant = want(af, as), gameWant = want(gf.empty() ? af : gf, gs.empty() ? as : gs);
					if (!put(app, af, as, "render_scale=3\n") || !put(gameA, gf, gs, "aniso=8\n") || !put(gameB, gf, gs, "")) {
						std::printf("FAIL: the test's files can't be written in %s\n", data.c_str());
						return failed + 1;
					}
					cases++;
					for (int run = 0; run < 2; run++) {
						/* A is played first; B's file is read later, and the app's MSAA is known no more */
						ogbox::Settings a, b;
						a.load("A.1");
						a.flush();
						b.load("B.1");
						b.flush();
						if (a.global("fxaa") != appWant || a.value("fxaa") != gameWant || b.value("fxaa") != gameWant ||
							a.value("render_scale") != "3" || a.value("aniso") != "8" ||
							a.override_("fxaa").empty() != (gf.empty() && gs.empty())) {
							std::printf("FAIL: app %s msaa %s, game %s msaa %s, run %d: app %s (not %s), game %s and %s (not %s)\n",
								af.c_str(), as.c_str(), gf.c_str(), gs.c_str(), run, a.global("fxaa").c_str(), appWant.c_str(),
								a.value("fxaa").c_str(), b.value("fxaa").c_str(), gameWant.c_str());
							failed++;
						}
						const ogbox::Option *o = ogbox::option("fxaa");
						if (ogbox::Settings::label(*o, a.value("fxaa")) == a.value("fxaa")) {
							std::printf("FAIL: Anti-aliasing has no choice %s\n", a.value("fxaa").c_str());
							failed++;
						}
					}
				}
			}
		}
	}
	/* the quick menu's row, and Dump textures from before */
	put(app, "", "4", "tex_dump=1\nquick_layout=resume,opt:msaa,quit\n");
	std::remove(gameA.c_str());
	std::remove(gameB.c_str());
	ogbox::Settings s;
	s.load();
	s.flush();
	s.load();
	if (s.global("quick_layout") != "resume,opt:fxaa,quit" || s.global("tex_save") != "orig" || s.global("fxaa") != "msaa4") {
		std::printf("FAIL: quick_layout %s, tex_save %s, fxaa %s\n", s.global("quick_layout").c_str(), s.global("tex_save").c_str(),
			s.global("fxaa").c_str());
		failed++;
	}
	/* each choice: OGBox's filter and the core's word */
	const struct { const char *aa, *filter, *word; } parts[] = { { "0", "0", "" }, { "1", "1", "" }, { "smaa", "smaa", "" },
		{ "msaa2", "0", "NC_HLE_MSAA=2" }, { "msaa4", "0", "NC_HLE_MSAA=4" }, { "msaa2_smaa", "smaa", "NC_HLE_MSAA=2" },
		{ "msaa4_smaa", "smaa", "NC_HLE_MSAA=4" }, { "ssaa", "ssaa", "" }, { "ssaa_smaa", "ssaa_smaa", "" },
		{ "quincunx", "quincunx", "" } };
	size_t n = 0;
	for (const auto &p : parts) {
		ogbox::Settings t;
		t.setGlobal("fxaa", p.aa);
		std::string word;
		for (const std::string &w : t.coreArgs()) {
			word = w.rfind("NC_HLE_MSAA", 0) == 0 ? w : word;
		}
		if (ogbox::aaFilter(p.aa) != p.filter || word != p.word) {
			std::printf("FAIL: %s: filter %s, word \"%s\"\n", p.aa, ogbox::aaFilter(p.aa).c_str(), word.c_str());
			failed++;
		}
		n++;
	}
	if (n != ogbox::option("fxaa")->choices.size()) {
		std::printf("FAIL: Anti-aliasing has %zu choices, %zu tested\n", ogbox::option("fxaa")->choices.size(), n);
		failed++;
	}
	std::printf("anti-aliasing: %d settings of before read, %d failed\n", cases, failed);
	return failed;
}

int main(int argc, char **argv)
{
	if (argc < 2) {
		std::printf("settings_test <empty folder for the settings' files>\n");
		return 2;
	}
	int failed = aaTest(argv[1]);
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
	failed += liveTest();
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
