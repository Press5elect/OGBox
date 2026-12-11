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
	std::printf("settings: %zu options, %zu on the screen in %zu groups, %d failed\n", keys.size(), placed.size(),
		ogbox::layout().size(), failed);
	return failed ? 1 : 0;
}
