// OGBox - the PC test of the game fixes fetched at start and the cheats fetched at the user's asking (src/ogbox_fixes_fetch.cpp).
// SPDX-FileCopyrightText: 2026 Press5elect
// SPDX-License-Identifier: GPL-3.0-or-later
// Additional terms (GPL-3.0 section 7(b)): keep the attribution "OGBox by Press5elect"; see NOTICE.
#include "ogbox_fixes_fetch.h"
#include "platform/ps5_update.h"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <mutex>
#include <cstdlib>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <sys/stat.h>

using namespace ogbox::fixes;

static int g_fail = 0;
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #x); g_fail++; } } while (0)

static std::map<std::string, std::string> server;   // url -> body
static std::atomic<int> requests{ 0 };
static int Get(const std::string& url, std::vector<uint8_t>& out)
{
	requests++;
	const auto it = server.find(url);
	if (it == server.end())
		return 404;
	out.assign(it->second.begin(), it->second.end());
	return 200;
}
static std::string Line(const std::string& path, const std::string& body)
{
	return PS5Update::Sha256Hex(body.data(), body.size()) + " " + std::to_string(body.size()) + " " + path + "\n";
}
static std::string Read(const std::string& path)
{
	std::ifstream f(path, std::ios::binary);
	if (!f)
		return "<none>";
	std::stringstream s;
	s << f.rdbuf();
	return s.str();
}
static bool Exists(const std::string& path)
{
	struct stat st;
	return stat(path.c_str(), &st) == 0;
}

int main(int argc, char** argv)
{
	if (argc < 2)
		return 2;
	const std::string dir = argv[1], title = dir + "/title", record = dir + "/fetched.txt";
	const std::string B = "https://example/ps5/";
	if (system(("rm -rf '" + dir + "' && mkdir -p '" + title + "/mods/4D530039.1/old' '" + title + "/gamedata'").c_str()) != 0)
		return 2;   // the test's folders could not be made
	{ std::ofstream(title + "/gamedata/patches.db") << "# db\nP\t4D530039\t1\tpa\tFix A\tMisc\n"; }
	{ std::ofstream(title + "/mods/4D530039.1/old/mod.txt") << "name: Shipped\n"; }

	const std::string modA = "name: Steady trees\ngamefix: true\n", modB = "name: 60 FPS\n";
	const std::string db = "# db\nP\t4D530039\t1\tpa\tFix A\tMisc\nP\t45410049\t1\tpb\tFix B\tMisc\n";
	std::string list = "# OGBox game fixes 1\n" + Line("mods/4D530039.1/trees/mod.txt", modA) +
		Line("mods/45410049.1/60fps/mod.txt", modB) + Line("gamedata/patches.db", db) +
		Line("mods/../../escape.txt", "x") + Line("eboot.bin", "x") + Line("mods/.hidden/a/b", "x");
	server[B + "game-fixes.txt"] = list;
	server[B + "mods/4D530039.1/trees/mod.txt"] = modA;
	server[B + "mods/45410049.1/60fps/mod.txt"] = modB;
	server[B + "gamedata/patches.db"] = db;
	server[B + "eboot.bin"] = "x";

	// 1: everything new is fetched, the unsafe lines are refused, the notice names the games
	Report r;
	CHECK(Sync(B, title, record, Get, r));
	CHECK(r.fetched == 3 && r.removed == 0 && r.failed == 0);
	CHECK(Read(title + "/mods/4D530039.1/trees/mod.txt") == modA);
	CHECK(Read(title + "/gamedata/patches.db") == db);
	CHECK(!Exists(title + "/eboot.bin") && !Exists(dir + "/escape.txt"));
	CHECK(Read(title + "/mods/4D530039.1/old/mod.txt") == "name: Shipped\n");
	bool trees = false, b = false;
	for (const Fixed& f : r.fixed)
	{
		for (const Change& w : f.what)
			fprintf(stderr, "  notice: %s (%08X): %s (%d)\n", f.key.c_str(), f.titleId, w.name.c_str(), static_cast<int>(w.kind));
		if (f.key == "4D530039.1" && f.titleId == 0x4D530039 && f.what.size() == 1 && f.what[0].name == "Steady trees" &&
			f.what[0].kind == Change::Kind::New)
			trees = true;
		if (f.key == "45410049" && f.what.size() == 1 && f.what[0].name == "Fix B patch" && f.what[0].kind == Change::Kind::New)
			b = true;   // only the patch that changed
	}
	CHECK(trees && b);

	// 2: nothing changed: only the list is asked for
	requests = 0;
	CHECK(Sync(B, title, record, Get, r));
	CHECK(r.fetched == 0 && r.fixed.empty() && requests == 1);

	// 3: a file whose bytes don't match the list is not written; the 60fps mod, fetched before and no
	//    longer listed (withdrawn), is removed with its empty folders; the shipped mod, never fetched, stays
	const std::string modA2 = "name: Steady trees\ngamefix: true\n# v2\n";
	server[B + "game-fixes.txt"] = "# OGBox game fixes 1\n" + Line("mods/4D530039.1/trees/mod.txt", modA2) +
		Line("gamedata/patches.db", db);
	server[B + "mods/4D530039.1/trees/mod.txt"] = modA2 + "tampered";
	CHECK(!Sync(B, title, record, Get, r));
	CHECK(r.failed == 1 && r.removed == 1 && Read(title + "/mods/4D530039.1/trees/mod.txt") == modA);
	CHECK(r.fixed.size() == 1 && r.fixed[0].key == "45410049.1" && r.fixed[0].what.size() == 1 &&
		r.fixed[0].what[0].name == "60 FPS" && r.fixed[0].what[0].kind == Change::Kind::Withdrawn);   // (by its name)
	CHECK(!Exists(title + "/mods/4D530039.1/trees/mod.txt.part"));
	CHECK(!Exists(title + "/mods/45410049.1"));

	// 4: corrected: fetched
	server[B + "mods/4D530039.1/trees/mod.txt"] = modA2;
	CHECK(Sync(B, title, record, Get, r));
	CHECK(r.fetched == 1 && r.removed == 0);
	CHECK(r.fixed.size() == 1 && r.fixed[0].what.size() == 1 && r.fixed[0].what[0].kind == Change::Kind::Updated);
	CHECK(Read(title + "/mods/4D530039.1/trees/mod.txt") == modA2);
	CHECK(Exists(title + "/mods/4D530039.1/old/mod.txt"));
	CHECK(Read(record).find("45410049") == std::string::npos);

	// 4b (1.1.10): the notice: the games by name, the versions of one game on one line, what is new first
	{
		using K = Change::Kind;
		const auto nameOf = [](uint32_t id) { return std::string(id == 0x4D530039 ? "Game B" : id == 0x45410049 ? "Game A" : ""); };
		const auto has = [](const Notice& n, const std::string& s) { return n.text.find(s) != std::string::npos; };
		Notice n = MakeNotice({ { 0x4D530039, "4D530039.1", { { K::New, "60 fps" }, { K::New, "No blur" } } },
			{ 0x4D530039, "4D530039.2", { { K::New, "60 fps" } } }, { 0x45410049, "45410049.1", { { K::New, "Wide" } } },
			{ 0x11111111, "11111111.3", { { K::New, "Fix" } } } }, nameOf);
		CHECK(n.games == 3 && n.title == "New mods and patches");
		CHECK(n.text.rfind("\xE2\x80\xA2 11111111.3: Fix\n\xE2\x80\xA2 Game A: Wide\n\xE2\x80\xA2 Game B: 60 fps, No blur\n", 0) == 0);
		CHECK(!has(n, "New\n") && has(n, "under Game Patches"));
		n = MakeNotice({ { 0x4D530039, "4D530039.1", { { K::Updated, "60 fps" }, { K::New, "No blur" } } },
			{ 0x45410049, "45410049.1", { { K::Withdrawn, "Wide" } } } }, nameOf);
		CHECK(n.games == 2 && n.title == "New mods and patches");
		CHECK(n.text.rfind("New\n\xE2\x80\xA2 Game B: No blur\n\xC2\xA0\nUpdated\n\xE2\x80\xA2 Game B: 60 fps\n\xC2\xA0\nTaken out\n\xE2\x80\xA2 Game A: Wide\n", 0) == 0);
		n = MakeNotice({ { 0x4D530039, "4D530039.1", { { K::Updated, "60 fps" } } } }, nameOf);
		CHECK(n.title == "Mods and patches updated" && !has(n, "under Game Patches"));
		n = MakeNotice({}, nameOf);
		CHECK(n.games == 0 && n.text.empty());
		std::vector<Fixed> many;
		for (uint32_t i = 1; i <= 130; i++)
			many.push_back({ i, "key" + std::to_string(i), { { K::New, "60 fps" } } });
		n = MakeNotice(many, nameOf);
		CHECK(n.games == 130 && has(n, "and 30 more\n") && n.text.rfind("The right stick scrolls.", 0) == 0);
	}

	// 5: a list of another kind, or no network, changes nothing
	server[B + "game-fixes.txt"] = "# OGBox game fixes 2\n";
	CHECK(!Sync(B, title, record, Get, r) && r.fetched == 0);
	server.erase(B + "game-fixes.txt");
	CHECK(!Sync(B, title, record, Get, r) && !r.error.empty());
	CHECK(Read(title + "/mods/4D530039.1/trees/mod.txt") == modA2);

	// 5b (1.0.4): a developer build keeps a file it came with and this never fetched; one fetched before
	//   is updated as ever
	{ std::ofstream(title + "/mods/4D530039.1/old/mod.txt") << "name: Shipped, newer\n"; }
	server[B + "game-fixes.txt"] = "# OGBox game fixes 1\n" + Line("mods/4D530039.1/trees/mod.txt", modA) +
		Line("mods/4D530039.1/old/mod.txt", "name: Main's\n") + Line("gamedata/patches.db", db);
	server[B + "mods/4D530039.1/trees/mod.txt"] = modA;
	server[B + "mods/4D530039.1/old/mod.txt"] = "name: Main's\n";
	CHECK(Sync(B, title, record, Get, r, true));
	CHECK(Read(title + "/mods/4D530039.1/old/mod.txt") == "name: Shipped, newer\n");
	CHECK(Read(title + "/mods/4D530039.1/trees/mod.txt") == modA && r.fetched == 1);
	CHECK(Sync(B, title, record, Get, r));   // a release: main's
	CHECK(Read(title + "/mods/4D530039.1/old/mod.txt") == "name: Main's\n");
	// 5c (1.0.8): the record has what was fetched ("<sha256> <path>"); a build installed over a file this
	//   fetched brings its own copy, kept in a developer build (before, main's replaced it at every start
	//   from then on); the copy this fetched is still updated; a release takes main's
	CHECK(Read(record).find(" mods/4D530039.1/old/mod.txt\n") != std::string::npos);
	{ std::ofstream(title + "/mods/4D530039.1/old/mod.txt") << "name: Test build's\n"; }
	server[B + "game-fixes.txt"] = "# OGBox game fixes 1\n" + Line("mods/4D530039.1/trees/mod.txt", modA2) +
		Line("mods/4D530039.1/old/mod.txt", "name: Main's\n") + Line("gamedata/patches.db", db);
	server[B + "mods/4D530039.1/trees/mod.txt"] = modA2;
	CHECK(Sync(B, title, record, Get, r, true));
	CHECK(Read(title + "/mods/4D530039.1/old/mod.txt") == "name: Test build's\n");
	CHECK(Read(title + "/mods/4D530039.1/trees/mod.txt") == modA2 && r.fetched == 1);
	CHECK(Sync(B, title, record, Get, r));
	CHECK(Read(title + "/mods/4D530039.1/old/mod.txt") == "name: Main's\n");
	//   a record from before 1.0.8 (paths alone): a developer build keeps its files; a release fetches
	//   and writes the checksums
	{
		std::string old;
		for (const std::string& l : {std::string("mods/4D530039.1/trees/mod.txt"), std::string("mods/4D530039.1/old/mod.txt"),
				std::string("gamedata/patches.db")})
			old += l + "\n";
		std::ofstream(record) << old;
	}
	{ std::ofstream(title + "/mods/4D530039.1/old/mod.txt") << "name: Test build's\n"; }
	CHECK(Sync(B, title, record, Get, r, true));
	CHECK(Read(title + "/mods/4D530039.1/old/mod.txt") == "name: Test build's\n" && r.fetched == 0);
	CHECK(Sync(B, title, record, Get, r));
	CHECK(Read(title + "/mods/4D530039.1/old/mod.txt") == "name: Main's\n");
	CHECK(Read(record).find(" mods/4D530039.1/old/mod.txt\n") != std::string::npos);

	// 6 (1.0.3): the cheats, at the user's asking: the index's files fetched into the trainers folder
	//   by their URL-encoded names, each checked; a file already there kept as it is
	{
		const std::string R = "https://raw.example/xbased/", C = "0123456789abcdef0123456789abcdef01234567";
		const std::string tr = dir + "/trainers", index = dir + "/cheats-xbased.txt";
		const std::string a = "ETM a", b = "ETM b", c = "ETM c", d = "ETM d", mine = "the user's own";
		if (system(("mkdir -p '" + tr + "/4D530039'").c_str()) != 0)
			return 2;
		{ std::ofstream(tr + "/4D530039/Mine [plus3].etm") << mine; }
		{ std::ofstream(tr + "/4D530039/Same.ETM") << d; }
		{
			std::ofstream(index) << "# OGBox cheats 1 crazyriddler/xbased " << C << "\n# a comment\n" <<
				Line("cheats/4D530039/Name [plus5] (v1).etm", a) + Line("cheats/45410049/b.xbtf", b) +
				Line("cheats/45410049/tampered.etm", c) + Line("cheats/4D530039/Mine [plus3].etm", "xbased's") +
				Line("cheats/4D530039/Same.ETM", d) + Line("cheats/4D530039/../../escape.etm", "x") +
				Line("cheats/4D530039/v0..etm", "x") + Line("cheats/4d530039/lower.etm", "x") +
				Line("cheats/4D530039/a:b.etm", "x") + Line("cheats/4D530039/readme.txt", "x") +
				Line("cheats/4D530039/.hidden.etm", "x") + Line("cheats/4D530039/tab\t.etm", "x") +
				Line("mods/4D530039.1/x/mod.txt", "x");
		}
		server.clear();
		server[R + C + "/cheats/4D530039/Name%20%5Bplus5%5D%20%28v1%29.etm"] = a;
		server[R + C + "/cheats/45410049/b.xbtf"] = b;
		server[R + C + "/cheats/45410049/tampered.etm"] = c + "!";
		server[R + C + "/cheats/4D530039/Mine%20%5Bplus3%5D.etm"] = "xbased's";
		server[R + C + "/cheats/4D530039/v0..etm"] = "x";
		requests = 0;
		unsigned lastDone = 0, lastTotal = 0;
		CheatsReport cr;
		CHECK(!Cheats(index, R, tr, Get, cr, [&](unsigned dn, unsigned tot) { lastDone = dn; lastTotal = tot; }));
		fprintf(stderr, "  cheats: %u listed, %u fetched, %u there, %u kept, %u failed: %s\n", cr.listed, cr.fetched, cr.present,
			cr.kept, cr.failed, cr.error.c_str());
		CHECK(cr.listed == 5 && cr.fetched == 2 && cr.present == 1 && cr.kept == 1 && cr.failed == 1);
		CHECK(lastDone == 5 && lastTotal == 5 && requests == 3);
		CHECK(Read(tr + "/4D530039/Name [plus5] (v1).etm") == a && Read(tr + "/45410049/b.xbtf") == b);
		CHECK(!Exists(tr + "/45410049/tampered.etm") && !Exists(tr + "/45410049/tampered.etm.part"));
		CHECK(Read(tr + "/4D530039/Mine [plus3].etm") == mine && Read(tr + "/4D530039/Same.ETM") == d);
		CHECK(!Exists(dir + "/escape.etm") && !Exists(tr + "/4D530039/v0..etm") && !Exists(tr + "/mods"));

		// 1.0.4: the same over 8 connections at once (a fresh folder): the same files, the same counts
		{
			const std::string tr8 = dir + "/trainers8";
			if (system(("rm -rf '" + tr8 + "' && mkdir -p '" + tr8 + "/4D530039'").c_str()) != 0)
				return 2;
			{ std::ofstream(tr8 + "/4D530039/Mine [plus3].etm") << mine; }
			{ std::ofstream(tr8 + "/4D530039/Same.ETM") << d; }
			std::mutex gl;
			const Getter locked = [&](const std::string& u, std::vector<uint8_t>& o) { std::lock_guard<std::mutex> g(gl); return Get(u, o); };
			requests = 0;
			unsigned d8 = 0, t8 = 0;
			CheatsReport c8;
			CHECK(!Cheats(index, R, tr8, locked, c8, [&](unsigned dn, unsigned tot) { d8 = std::max(d8, dn); t8 = tot; }, 8));
			CHECK(c8.listed == 5 && c8.fetched == 2 && c8.present == 1 && c8.kept == 1 && c8.failed == 1);
			CHECK(d8 == 5 && t8 == 5 && requests == 3);
			CHECK(Read(tr8 + "/4D530039/Name [plus5] (v1).etm") == a && Read(tr8 + "/45410049/b.xbtf") == b);
			CHECK(!Exists(tr8 + "/45410049/tampered.etm"));
		}

		// 1.0.4: only the player's games: the files under their title IDs fetched and counted, no other's
		{
			const std::string trF = dir + "/trainersF";
			if (system(("rm -rf '" + trF + "'").c_str()) != 0)
				return 2;
			requests = 0;
			unsigned dF = 0, tF = 0;
			CheatsReport cf;
			CHECK(!Cheats(index, R, trF, Get, cf, [&](unsigned dn, unsigned tot) { dF = dn; tF = tot; }, 8, { "45410049" }));
			CHECK(cf.listed == 2 && cf.fetched == 1 && cf.failed == 1 && cf.present == 0 && cf.kept == 0);
			CHECK(cf.games == 1 && cf.gamesListed == 1 && dF == 2 && tF == 2 && requests == 2);
			CHECK(Read(trF + "/45410049/b.xbtf") == b && !Exists(trF + "/4D530039"));
			// a title ID the index hasn't: nothing asked, nothing to do
			requests = 0;
			CHECK(Cheats(index, R, trF, Get, cf, nullptr, 8, { "DEADBEEF" }));
			CHECK(cf.listed == 0 && cf.fetched == 0 && cf.games == 1 && cf.gamesListed == 0 && requests == 0);
			// several, one of them not in the index: both games' files
			requests = 0;
			CHECK(!Cheats(index, R, trF, Get, cf, nullptr, 8, { "4D530039", "45410049", "DEADBEEF" }));
			CHECK(cf.listed == 5 && cf.games == 3 && cf.gamesListed == 2 && cf.fetched == 2 && cf.present == 1 && cf.failed == 2 &&
				requests == 4);
			// an empty set: every game's, as before
			const Getter none = [](const std::string&, std::vector<uint8_t>&) { requests++; return 404; };
			requests = 0;
			CHECK(!Cheats(index, R, dir + "/trainersE", none, cf, nullptr, 8, std::set<std::string>()));
			CHECK(cf.listed == 5 && cf.games == 0 && cf.gamesListed == 0 && cf.failed == 5 && requests == 5);
		}

		// again, corrected: only the missing one is asked for
		server[R + C + "/cheats/45410049/tampered.etm"] = c;
		requests = 0;
		CHECK(Cheats(index, R, tr, Get, cr, nullptr));
		CHECK(cr.fetched == 1 && cr.present == 3 && cr.kept == 1 && cr.failed == 0 && requests == 1);

		// no network: each missing one failed, with a sentence why; an index of another kind or none: nothing asked
		if (system(("rm -rf '" + tr + "/45410049'").c_str()) != 0)
			return 2;
		requests = 0;
		const Getter offline = [](const std::string&, std::vector<uint8_t>&) { requests++; return -1; };
		CHECK(!Cheats(index, R, tr, offline, cr, nullptr) && cr.failed == 2 && !cr.error.empty() && requests == 2);
		{ std::ofstream(index) << "# OGBox cheats 2 crazyriddler/xbased " << C << "\n" << Line("cheats/45410049/b.xbtf", b); }
		requests = 0;
		CHECK(!Cheats(index, R, tr, Get, cr, nullptr) && !cr.error.empty() && requests == 0);
		CHECK(!Cheats(dir + "/none.txt", R, tr, Get, cr, nullptr) && !cr.error.empty() && requests == 0);

		// the names: as the import tool allows them
		CHECK(SafeCheatPath("cheats/4D530039/Name [plus4] (USA)(v1).etm") && SafeCheatPath("cheats/4D530039/X.XBTF"));
		CHECK(!SafeCheatPath("cheats/4D530039/") && !SafeCheatPath("cheats/4D530039/a/b.etm") && !SafeCheatPath("cheats/4D53003/a.etm"));
		CHECK(!SafeCheatPath("cheats/4D530039/a.etm ") && !SafeCheatPath("cheats/4D530039/ a.etm") && !SafeCheatPath("cheats/4D530039/a\\b.etm"));
		// the shipped index (the run script passes it): every line of it read
		if (argc > 2)
		{
			std::ifstream f(argv[2]);
			unsigned lines = 0;
			for (std::string l; std::getline(f, l);)
				lines += !l.empty() && l[0] != '#';
			const Getter none = [](const std::string&, std::vector<uint8_t>&) { return 404; };
			CHECK(!Cheats(argv[2], R, dir + "/shipped", none, cr, nullptr) && cr.listed == lines && lines > 0);
			fprintf(stderr, "  cheats: the shipped index lists %u files, %u read\n", lines, cr.listed);
		}
		CHECK(!SafeCheatPath("cheats/4D530039/a\x7f.etm") && !SafeCheatPath("cheats/4D530039/\xc3\xa9.etm") && !SafeCheatPath("cheats/4D530039/a.etm.part"));
	}

	fprintf(stderr, g_fail ? "fixes: %d failed\n" : "fixes: all passed\n", g_fail);
	printf(g_fail ? "fixes: FAILED\n" : "fixes: passed\n");
	return g_fail ? 1 : 0;
}
