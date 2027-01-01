/* OGBox by Press5elect, GPL-3.0-or-later.
 * "What's new": the changelog beside eboot.bin (CHANGELOG.md, docs/releases/CHANGELOG.md as the
 * build copies it) read into lines to draw, as Crux2 and PSSwanStation show theirs: every version up
 * to the running one, or only those after the version the console had before an update. */
#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace ogbox {

struct News {
	enum class Kind { Version, Section, Bullet, Note };
	struct Line {
		Kind kind;
		std::string text;
		int section{ 0 };   // 1 added, 2 changed, 3 fixed (a Section's own, a Bullet's it is under)
	};
	std::vector<Line> lines;
	std::vector<std::string> versions;   // the versions in them, newest first ("1.1.1")
	int added{ 0 }, changed{ 0 }, fixed{ 0 }, other{ 0 };
};

/* "v1.0.18", "1.0.18" or "1.1.1 developer build" as numbers to compare; empty when it is no version. */
std::vector<int> versionParts(const std::string &text);

/* The changelog's versions after `after` ("" every one) up to `running` ("" no upper end), newest first
 * as the file has them. A "## " heading without a version (Unreleased) and everything under it is left out. */
News readNews(const std::string &changelog, const std::string &running, const std::string &after);

/* "3 added  ·  2 changed  ·  4 fixed" */
std::string newsSummary(const News &news);

/* 1.1.10: the changelog and a release's notes name a game by its title ID ("4D530039", "4D530039.1");
 * shown in OGBox, the ID becomes the game's name ("" from nameOf: it stays an ID). "title ID" before one
 * goes with it. An ID given as an example ("as in 4D530039.1") and one in a path or an address stay. */
using NameOf = std::function<std::string(uint32_t titleId)>;
std::string withGameNames(const std::string &text, const NameOf &nameOf);
void nameGames(News &news, const NameOf &nameOf);

} // namespace ogbox
