/* OGBox by Press5elect, GPL-3.0-or-later. The PC test of "What's new" (ps5/src/ogbox_news.cpp): the
 * changelog as the build ships it, and made-up ones for the edges. */
#include "ogbox_news.h"

#include <cstdio>
#include <fstream>
#include <sstream>

static int g_checks, g_failed;
static void expect(bool ok, const char *what)
{
	g_checks++;
	if (!ok) {
		g_failed++;
		std::printf("FAILED: %s\n", what);
	}
}

int main(int argc, char **argv)
{
	using ogbox::News;
	expect(ogbox::versionParts("v1.0.18") == std::vector<int>({ 1, 0, 18 }), "v1.0.18");
	expect(ogbox::versionParts("1.1.1 developer build") == std::vector<int>({ 1, 1, 1 }), "a developer build's label");
	expect(ogbox::versionParts("Unreleased").empty(), "no version");
	expect(ogbox::versionParts("1.0.10") > ogbox::versionParts("1.0.9"), "1.0.10 is newer than 1.0.9");

	const std::string made =
		"# changelog\n\nwords before any version\n\n"
		"## Unreleased\n\nAdded\n- not out yet\n\n"
		"## 1.2.0\n\nAdded\n- **Bold** and `code`, see [the notes](v1.2.0.md).\r\n- A point\n  on two lines.\n\n"
		"Changed\n- One change.\n\nFixed\n- A fix.\n- Another.\n\n"
		"## 1.1.0\n\nAdded\n- Older.\n\n"
		"## 1.0.0 (initial release)\n\nThe first release,\nafter the bring-up builds.\n\nAdded\n- First.\n";
	News all = ogbox::readNews(made, "1.2.0", "");
	expect(all.versions == std::vector<std::string>({ "1.2.0", "1.1.0", "1.0.0" }), "every version, newest first, Unreleased left out");
	expect(all.added == 4 && all.changed == 1 && all.fixed == 2 && all.other == 0, "counts");
	expect(all.lines.size() > 3 && all.lines[0].kind == News::Kind::Version && all.lines[0].text == "OGBox 1.2.0", "a version's heading");
	expect(all.lines[1].kind == News::Kind::Section && all.lines[1].section == 1, "a section");
	expect(all.lines[2].text == "Bold and code, see the notes.", "marks taken out");
	expect(all.lines[3].text == "A point on two lines.", "a point's next line joined");
	bool note = false;
	for (const News::Line &l : all.lines) {
		note |= l.kind == News::Kind::Note && l.text == "The first release, after the bring-up builds.";
	}
	expect(note, "a paragraph kept as one note");
	expect(ogbox::newsSummary(all) == "4 added  \xC2\xB7  1 changed  \xC2\xB7  2 fixed", "the summary");

	News since = ogbox::readNews(made, "1.2.0", "1.1.0");
	expect(since.versions == std::vector<std::string>({ "1.2.0" }), "since 1.1.0: 1.2.0 only");
	News older = ogbox::readNews(made, "1.1.0", "");
	expect(older.versions == std::vector<std::string>({ "1.1.0", "1.0.0" }), "running 1.1.0: nothing newer shown");
	expect(ogbox::readNews(made, "1.2.0", "1.2.0").lines.empty(), "since the running version: nothing");
	expect(ogbox::readNews("", "1.2.0", "").lines.empty(), "an empty file");
	expect(ogbox::readNews("## 1.0.0\n- [broken link(\n- `odd", "1.0.0", "").lines.size() == 3, "odd marks don't stop it");
	{
		const ogbox::News n = ogbox::readNews("## 1.0.0\n- The [ button, see [the notes](a.md) and [more](b.md).", "1.0.0", "");
		expect(n.lines.size() == 2 && n.lines[1].text == "The [ button, see the notes and more.", "a bracket of the text's own before links");
	}

	/* 1.1.10: the games by name */
	{
		const auto nameOf = [](uint32_t id) {
			return std::string(id == 0x4D530039 ? "Game A" : id == 0x45410049 ? "Game B" : "");
		};
		const auto is = [&](const char *in, const char *out) { expect(ogbox::withGameNames(in, nameOf) == out, in); };
		is("Mods for 4D530039.1 and 45410049 (USA): 60 fps.", "Mods for Game A and Game B (USA): 60 fps.");
		is("4D530039: fixed in 45410049.", "Game A: fixed in Game B.");
		is("45410049's menu, 4D530039.12", "Game B's menu, Game A");
		is("A mod for the game with title ID 4D530039 (version 3).", "A mod for the game Game A (version 3).");
		is("For title IDs 4D530039, 45410049.", "For Game A, Game B.");
		is("11111111 and 20270101 stay, 4D53 too", "11111111 and 20270101 stay, 4D53 too");
		is("its Title ID (as in 4D530039.1; as in\n  4D530039.1)", "its Title ID (as in 4D530039.1; as in\n  4D530039.1)");
		is("0x4D530039, mods/4D530039.1/60fps, a4D530039, 4D5300391, 4D530039.1x", "0x4D530039, mods/4D530039.1/60fps, a4D530039, 4D5300391, 4D530039.1x");
		is("", "");
		News n = ogbox::readNews("## 1.0.0\n\nAdded\n- `4D530039.1`: 60 fps.\n", "1.0.0", "");
		ogbox::nameGames(n, nameOf);
		expect(n.lines.size() == 3 && n.lines[2].text == "Game A: 60 fps.", "a point names its game");
	}

	/* the real one: its newest version has points under each heading it has, none empty */
	if (argc > 1) {
		std::ifstream in(argv[1]);
		std::stringstream ss;
		ss << in.rdbuf();
		const News real = ogbox::readNews(ss.str(), "", "");
		expect(real.versions.size() >= 20, "the shipped changelog: its versions");
		expect(real.added > 0 && real.changed > 0 && real.fixed > 0, "the shipped changelog: its points");
		bool empty = false, marks = false;
		for (const News::Line &l : real.lines) {
			empty |= l.text.empty();
			marks |= l.text.find("**") != std::string::npos || l.text.find('`') != std::string::npos || l.text.find("](") != std::string::npos;
		}
		expect(!empty, "the shipped changelog: no empty line");
		expect(!marks, "the shipped changelog: no Markdown marks left");
		std::printf("news: the shipped changelog: %zu versions, %s\n", real.versions.size(), ogbox::newsSummary(real).c_str());
	}
	std::printf("news: %d checks, %d failed\n", g_checks, g_failed);
	return g_failed ? 1 : 0;
}
