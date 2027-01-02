// OGBox - game fixes from GitHub at start, and the cheats at the user's asking (ogbox_fixes_fetch.h).
// SPDX-FileCopyrightText: 2026 Press5elect
// SPDX-License-Identifier: GPL-3.0-or-later
// Additional terms (GPL-3.0 section 7(b)): keep the attribution "OGBox by Press5elect"; see NOTICE.

#include "ogbox_fixes_fetch.h"

#include "platform/ps5_update.h"

#include <algorithm>
#include <cerrno>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <dirent.h>
#include <fcntl.h>
#include <map>
#include <atomic>
#include <mutex>
#include <set>
#include <sys/stat.h>
#include <thread>
#include <unistd.h>

#if defined(OGBOX_FIXES_TEST)
static void fixes_log(const char* format, ...) __attribute__((format(printf, 1, 2)));
static void fixes_log(const char* format, ...)
{
	va_list ap;
	va_start(ap, format);
	vfprintf(stderr, format, ap);
	va_end(ap);
	fputc('\n', stderr);
}
#else
#include "platform/ps5_bootlog.h"
#include "platform/ps5_update_net.h"
#include <thread>
#define fixes_log pshakux_log
#endif

namespace ogbox::fixes
{
namespace
{
constexpr size_t kMostFiles = 4000;
constexpr uint64_t kMostBytes = 8u << 20;      // a file
constexpr size_t kMostList = 2u << 20;         // the list

struct Entry
{
	std::string sha, path;
	uint64_t bytes = 0;
};

bool IsHex64(const std::string& s)
{
	if (s.size() != 64)
		return false;
	for (char c : s)
		if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f')))
			return false;
	return true;
}

/// Only mods/<key>/<mod>/... and gamedata/...: plain names (letters, digits, . _ -), none starting
/// with '.', 2 to 6 parts. Anything else in the list is refused, so a list can't reach outside them.
bool SafePath(const std::string& path)
{
	if (path.empty() || path.size() > 200)
		return false;
	std::vector<std::string> parts;
	size_t at = 0;
	while (at <= path.size())
	{
		const size_t slash = path.find('/', at);
		const std::string part = path.substr(at, slash == std::string::npos ? std::string::npos : slash - at);
		if (part.empty() || part[0] == '.')
			return false;
		for (char c : part)
			if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' || c == '_' ||
				    c == '-'))
				return false;
		parts.push_back(part);
		if (slash == std::string::npos)
			break;
		at = slash + 1;
	}
	if (parts.size() < 2 || parts.size() > 6)
		return false;
	if (parts[0] == "mods")
		return parts.size() >= 4;     // mods/<key>/<mod>/<file>
	return parts[0] == "gamedata";
}

bool ReadAll(const std::string& path, std::string& out, uint64_t most)
{
	out.clear();
	const int fd = open(path.c_str(), O_RDONLY);
	if (fd < 0)
		return false;
	char buf[65536];
	for (;;)
	{
		const ssize_t n = read(fd, buf, sizeof(buf));
		if (n < 0 && errno == EINTR)
			continue;
		if (n < 0 || out.size() + static_cast<size_t>(n) > most)
		{
			close(fd);
			return false;
		}
		if (n == 0)
			break;
		out.append(buf, static_cast<size_t>(n));
	}
	close(fd);
	return true;
}

void MakeDirs(const std::string& dir)
{
	for (size_t at = 1; at <= dir.size(); at++)
		if (at == dir.size() || dir[at] == '/')
			mkdir(dir.substr(0, at).c_str(), 0777);
}

/// Written beside its place, synced and renamed over it.
bool WriteOver(const std::string& path, const void* data, size_t bytes)
{
	const size_t slash = path.rfind('/');
	if (slash != std::string::npos)
		MakeDirs(path.substr(0, slash));
	const std::string part = path + ".part";
	const int fd = open(part.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0666);
	if (fd < 0)
		return false;
	const char* p = static_cast<const char*>(data);
	size_t left = bytes;
	while (left > 0)
	{
		const ssize_t n = write(fd, p, left);
		if (n < 0 && errno == EINTR)
			continue;
		if (n <= 0)
		{
			close(fd);
			unlink(part.c_str());
			return false;
		}
		p += n;
		left -= static_cast<size_t>(n);
	}
	fsync(fd);
	close(fd);
	if (rename(part.c_str(), path.c_str()) != 0)
	{
		unlink(part.c_str());
		return false;
	}
	return true;
}

std::vector<std::string> Lines(const std::string& text)
{
	std::vector<std::string> out;
	size_t at = 0;
	while (at < text.size())
	{
		size_t end = text.find('\n', at);
		if (end == std::string::npos)
			end = text.size();
		std::string line = text.substr(at, end - at);
		if (!line.empty() && line.back() == '\r')
			line.pop_back();
		out.push_back(line);
		at = end + 1;
	}
	return out;
}

/// "name:" of a mod.txt, else the folder's name.
std::string ModName(const std::string& modTxt, const std::string& folder)
{
	for (const std::string& line : Lines(modTxt))
		if (line.compare(0, 5, "name:") == 0)
		{
			std::string v = line.substr(5);
			v.erase(0, v.find_first_not_of(" \t"));
			if (!v.empty())
				return v;
		}
	return folder;
}

uint32_t TitleOf(const std::string& key)
{
	if (key.size() < 8)
		return 0;
	uint32_t v = 0;
	for (size_t i = 0; i < 8; i++)
	{
		const char c = key[i];
		const int d = c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
		if (d < 0)
			return 0;
		v = v << 4 | static_cast<uint32_t>(d);
	}
	return v;
}

/// patches.db's patches: id -> (title ID, name, the block's text)
struct Patch
{
	std::string title, name, text;
};
std::map<std::string, Patch> Patches(const std::string& db)
{
	std::map<std::string, Patch> out;
	std::string id;
	for (const std::string& line : Lines(db))
	{
		if (line.compare(0, 2, "P\t") == 0)
		{
			std::vector<std::string> f;
			size_t at = 0;
			for (;;)
			{
				const size_t tab = line.find('\t', at);
				f.push_back(line.substr(at, tab == std::string::npos ? std::string::npos : tab - at));
				if (tab == std::string::npos)
					break;
				at = tab + 1;
			}
			id = f.size() > 3 ? f[1] + "/" + f[3] : std::string();
			if (!id.empty())
				out[id] = { f[1], f.size() > 4 ? f[4] : f[3], std::string() };
		}
		if (!id.empty())
			out[id].text += line + "\n";
	}
	return out;
}

Fixed& FixedFor(std::vector<Fixed>& list, const std::string& key)
{
	for (Fixed& f : list)
		if (f.key == key)
			return f;
	list.push_back({ TitleOf(key), key, {} });
	return list.back();
}

/// Each mod and patch once: a mod with one file there before and one new is an updated one.
void AddWhat(Fixed& f, const std::string& what, Change::Kind kind)
{
	for (Change& c : f.what)
		if (c.name == what)
		{
			if (c.kind != kind)
				c.kind = Change::Kind::Updated;
			return;
		}
	f.what.push_back({ kind, what });
}

void RemoveEmptyParents(const std::string& titleDir, std::string path)
{
	for (;;)
	{
		const size_t slash = path.rfind('/');
		if (slash == std::string::npos)
			return;
		path.resize(slash);
		if (path.find('/') == std::string::npos)   // "mods" itself stays
			return;
		if (rmdir((titleDir + "/" + path).c_str()) != 0)
			return;
	}
}
} // namespace

Notice MakeNotice(const std::vector<Fixed>& fixed, const std::function<std::string(uint32_t titleId)>& nameOf)
{
	/* each kind's games by name; the versions of one game are one line, each mod once */
	std::map<std::string, std::vector<std::string>> kinds[3];
	std::set<std::string> names;
	for (const Fixed& f : fixed)
	{
		std::string name = f.titleId ? nameOf(f.titleId) : std::string();
		if (name.empty())
			name = f.key;
		for (const Change& c : f.what)
		{
			std::vector<std::string>& list = kinds[static_cast<int>(c.kind)][name];
			if (std::find(list.begin(), list.end(), c.name) == list.end())
				list.push_back(c.name);
			names.insert(name);
		}
	}
	Notice n;
	n.games = names.size();
	if (!n.games)
		return n;
	static const char* const kHeads[3] = { "New", "Updated", "Taken out" };
	static const char* const kTitles[3] = { "New mods and patches", "Mods and patches updated", "Mods taken out" };
	static const char kBlank[] = "\xC2\xA0\n";   // (the popup's text drops an empty line: this one has a space that stays)
	constexpr size_t kMostGames = 100;   // (a first fetch of everything; the text scrolls)
	const int used = !kinds[0].empty() + !kinds[1].empty() + !kinds[2].empty();
	size_t shown = 0, left = 0;
	for (int k = 0; k < 3; k++)
	{
		if (kinds[k].empty())
			continue;
		if (n.title.empty())
			n.title = kTitles[k];
		if (used > 1)
			n.text += std::string(n.text.empty() ? "" : kBlank) + kHeads[k] + "\n";
		for (const auto& [name, what] : kinds[k])
		{
			if (shown == kMostGames)
			{
				left++;
				continue;
			}
			shown++;
			n.text += "\xE2\x80\xA2 " + name + ": ";
			for (size_t i = 0; i < what.size(); i++)
				n.text += (i ? ", " : "") + what[i];
			n.text += "\n";
		}
	}
	if (left)
		n.text += "and " + std::to_string(left) + " more\n";
	if (shown > 10)
		n.text = "The right stick scrolls.\n" + std::string(kBlank) + n.text;
	n.text += kBlank;
	n.text += !kinds[0].empty() ? "Turn mods on at the game's page, under Game Patches; game fixes are always on. " : "";
	n.text += "Changes apply the next time a game starts.";
	return n;
}

bool Sync(const std::string& base, const std::string& titleDir, const std::string& record, const Getter& get,
	Report& report, bool keepShipped)
{
	report = Report();
	std::vector<uint8_t> body;
	const int status = get(base + "game-fixes.txt", body);
	if (status != 200)
	{
		report.error = status == PS5Update::NO_CERTIFICATES ? PS5Update::NO_CERTIFICATES_TEXT :
			status < 0 ? "The network could not be reached." : "GitHub did not give the list of game fixes.";
		fixes_log("fixes: the list: HTTP %d", status);
		return false;
	}
	if (body.size() > kMostList)
	{
		report.error = "The list of game fixes is too large.";
		return false;
	}
	const std::vector<std::string> lines = Lines(std::string(body.begin(), body.end()));
	if (lines.empty() || lines[0] != "# OGBox game fixes 1")
	{
		report.error = "The list of game fixes is of a kind this OGBox doesn't know.";
		fixes_log("fixes: the list's first line isn't \"# OGBox game fixes 1\": left alone");
		return false;
	}
	std::vector<Entry> entries;
	std::set<std::string> listed;
	for (size_t i = 1; i < lines.size(); i++)
	{
		const std::string& line = lines[i];
		if (line.empty() || line[0] == '#')
			continue;
		Entry e;
		const size_t a = line.find(' '), b = a == std::string::npos ? a : line.find(' ', a + 1);
		if (b == std::string::npos)
			continue;
		e.sha = line.substr(0, a);
		e.bytes = strtoull(line.substr(a + 1, b - a - 1).c_str(), nullptr, 10);
		e.path = line.substr(b + 1);
		if (!IsHex64(e.sha) || e.bytes > kMostBytes || !SafePath(e.path) || !listed.insert(e.path).second)
		{
			fixes_log("fixes: line %zu of the list refused: %s", i + 1, line.c_str());
			continue;
		}
		entries.push_back(e);
		if (entries.size() > kMostFiles)
		{
			report.error = "The list of game fixes is too long.";
			return false;
		}
	}

	/* The record: each file this fetched, "<sha256> <path>" (1.0.8; a line of the path alone, from
	 * before, has no checksum): what was fetched, so a developer build can tell its own file from it */
	std::string recorded;
	std::map<std::string, std::string> fetchedBefore;
	if (ReadAll(record, recorded, kMostList))
		for (const std::string& l : Lines(recorded))
		{
			const bool withSha = l.size() > 65 && l[64] == ' ' && IsHex64(l.substr(0, 64));
			const std::string path = withSha ? l.substr(65) : l;
			if (SafePath(path))
				fetchedBefore[path] = withSha ? l.substr(0, 64) : std::string();
		}
	std::map<std::string, std::string> fetchedNow = fetchedBefore;

	for (const Entry& e : entries)
	{
		const std::string place = titleDir + "/" + e.path;
		std::string have;
		const bool had = ReadAll(place, have, kMostBytes);
		if (had && have.size() == e.bytes && PS5Update::Sha256Hex(have.data(), have.size()) == e.sha)
			continue;
		/* A developer build keeps a file of its own: one this never fetched, or one that is not the
		 * copy this fetched last (a build installed over it; 1.0.8: before, a file fetched once was
		 * replaced by main's for good, so a test build's patch database never ran) */
		const auto before = fetchedBefore.find(e.path);
		if (had && keepShipped &&
			(before == fetchedBefore.end() || before->second.empty() ||
				before->second != PS5Update::Sha256Hex(have.data(), have.size())))
		{
			fixes_log("fixes: %s: the build's own kept (a developer build)", e.path.c_str());
			continue;
		}
		body.clear();
		const int st = get(base + e.path, body);
		if (st != 200 || body.size() != e.bytes || PS5Update::Sha256Hex(body.data(), body.size()) != e.sha)
		{
			fixes_log("fixes: %s: not fetched (HTTP %d, %zu bytes, the list says %llu)", e.path.c_str(), st, body.size(),
				static_cast<unsigned long long>(e.bytes));
			report.failed++;
			continue;
		}
		if (!WriteOver(place, body.data(), body.size()))
		{
			fixes_log("fixes: %s: cannot be written (%s)", e.path.c_str(), strerror(errno));
			report.failed++;
			continue;
		}
		report.fetched++;
		fetchedNow[e.path] = e.sha;
		fixes_log("fixes: %s %s", had ? "updated" : "added", e.path.c_str());

		/* the notice: a mod by its game and name; a patch database by the patches that changed */
		if (e.path.compare(0, 5, "mods/") == 0)
		{
			const size_t s1 = e.path.find('/', 5), s2 = e.path.find('/', s1 + 1);
			const std::string key = e.path.substr(5, s1 - 5), mod = e.path.substr(s1 + 1, s2 - s1 - 1);
			std::string modTxt;
			ReadAll(titleDir + "/mods/" + key + "/" + mod + "/mod.txt", modTxt, kMostBytes);
			AddWhat(FixedFor(report.fixed, key), ModName(modTxt, mod), had ? Change::Kind::Updated : Change::Kind::New);
		}
		else if (e.path == "gamedata/patches.db")
		{
			const std::map<std::string, Patch> before = Patches(have), after = Patches(std::string(body.begin(), body.end()));
			for (const auto& [id, p] : after)
			{
				const auto old = before.find(id);
				if (old == before.end() || old->second.text != p.text)
					AddWhat(FixedFor(report.fixed, p.title), p.name + " patch",
						old == before.end() ? Change::Kind::New : Change::Kind::Updated);
			}
		}
	}

	/* a mod file this fetched before and the list no longer has: its fix was withdrawn */
	for (const auto& [path, sha] : fetchedBefore)
	{
		if (listed.count(path) || path.compare(0, 5, "mods/") != 0)
			continue;
		const std::string place = titleDir + "/" + path;
		/* only the copy this fetched: a file put there since (a build installed over it) stays, as a
		 * developer build's own does above, and is this one's no more */
		std::string have;
		const bool read = ReadAll(place, have, kMostBytes);
		if (!sha.empty() && read && PS5Update::Sha256Hex(have.data(), have.size()) != sha)
		{
			fetchedNow.erase(path);
			fixes_log("fixes: %s is no longer on GitHub; the file there is not the one fetched: kept", path.c_str());
			continue;
		}
		if (unlink(place.c_str()) != 0)
		{
			if (errno == ENOENT)
				fetchedNow.erase(path);   // (already gone; any other failure: asked again at the next fetch)
			continue;
		}
		fetchedNow.erase(path);
		report.removed++;
		fixes_log("fixes: removed %s (no longer on GitHub)", path.c_str());
		/* a mod is withdrawn with its mod.txt; a file of one that stays is no news */
		const size_t s1 = path.find('/', 5), s2 = path.find('/', s1 + 1);
		if (path.compare(s2, std::string::npos, "/mod.txt") == 0)
			AddWhat(FixedFor(report.fixed, path.substr(5, s1 - 5)), ModName(have, path.substr(s1 + 1, s2 - s1 - 1)),
				Change::Kind::Withdrawn);
		RemoveEmptyParents(titleDir, path);
	}

	if (fetchedNow != fetchedBefore)
	{
		std::string text;
		for (const auto& [p, sha] : fetchedNow)
			text += (sha.empty() ? p : sha + " " + p) + "\n";
		if (!WriteOver(record, text.data(), text.size()))
			fixes_log("fixes: the record %s cannot be written", record.c_str());
	}
	report.ok = report.failed == 0;
	if (!report.ok)
		report.error = std::to_string(report.failed) + " game fix files could not be fetched.";
	fixes_log("fixes: %zu files listed; %u fetched, %u removed, %u failed", entries.size(), report.fetched,
		report.removed, report.failed);
	return report.ok;
}

/* ---- 1.0.3: the cheats xbased keeps, at the user's asking ---------------------------------------- */

bool SafeCheatPath(const std::string& path)
{
	if (path.size() < 18 || path.compare(0, 7, "cheats/") != 0 || path[15] != '/')
		return false;
	for (size_t i = 7; i < 15; i++)
		if (!((path[i] >= '0' && path[i] <= '9') || (path[i] >= 'A' && path[i] <= 'F')))
			return false;
	const std::string name = path.substr(16);
	if (name.empty() || name.size() > 200 || name.find("..") != std::string::npos || name[0] == '.' || name[0] == ' ' ||
		name.back() == '.' || name.back() == ' ')
		return false;
	for (char c : name)
		if (c < 0x20 || c > 0x7e || std::strchr("/\\\"*:<>?|", c))
			return false;
	const size_t dot = name.rfind('.');
	std::string ext = dot == std::string::npos ? std::string() : name.substr(dot);
	for (char& c : ext)
		c = static_cast<char>(c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c);
	return ext == ".etm" || ext == ".xbtf";
}

namespace
{
/// A path in an address: everything but letters, digits, - _ . ~ and / as %XX.
std::string UrlPath(const std::string& path)
{
	static const char hex[] = "0123456789ABCDEF";
	std::string out;
	for (unsigned char c : path)
	{
		if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' ||
			c == '~' || c == '/')
			out += static_cast<char>(c);
		else
		{
			out += '%';
			out += hex[c >> 4];
			out += hex[c & 15];
		}
	}
	return out;
}
} // namespace

bool Cheats(const std::string& index, const std::string& raw, const std::string& trainers, const Getter& get,
	CheatsReport& report, const std::function<void(unsigned done, unsigned total)>& progress, unsigned connections,
	const std::set<std::string>& titles)
{
	report = CheatsReport();
	report.games = static_cast<unsigned>(titles.size());
	std::string text;
	if (!ReadAll(index, text, kMostList))
	{
		report.error = "OGBox's list of cheats (gamedata/cheats-xbased.txt) is missing.";
		fixes_log("cheats: %s cannot be read", index.c_str());
		return false;
	}
	const std::vector<std::string> lines = Lines(text);
	static const std::string kHead = "# OGBox cheats 1 crazyriddler/xbased ";
	std::string commit = !lines.empty() && lines[0].compare(0, kHead.size(), kHead) == 0 ? lines[0].substr(kHead.size()) : "";
	bool hex = commit.size() == 40;
	for (char c : commit)
		hex = hex && ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'));
	if (!hex)
	{
		report.error = "OGBox's list of cheats is of a kind this OGBox doesn't know.";
		fixes_log("cheats: the index's first line isn't \"%s<commit>\"", kHead.c_str());
		return false;
	}
	std::vector<Entry> entries;
	std::set<std::string> listed, games;   // (games: the asked-for title IDs the index has)
	size_t all = 0;
	for (size_t i = 1; i < lines.size(); i++)
	{
		const std::string& line = lines[i];
		if (line.empty() || line[0] == '#')
			continue;
		Entry e;
		const size_t a = line.find(' '), b = a == std::string::npos ? a : line.find(' ', a + 1);
		if (b == std::string::npos)
			continue;
		e.sha = line.substr(0, a);
		e.bytes = strtoull(line.substr(a + 1, b - a - 1).c_str(), nullptr, 10);
		e.path = line.substr(b + 1);
		if (!IsHex64(e.sha) || e.bytes == 0 || e.bytes > kMostBytes || !SafeCheatPath(e.path) || !listed.insert(e.path).second)
		{
			fixes_log("cheats: line %zu of the index refused: %s", i + 1, line.c_str());
			continue;
		}
		/* 1.0.4: only the asked-for games' (their folder's title ID), when some are */
		if (!titles.empty())
		{
			const std::string id = e.path.substr(7, 8);
			if (!titles.count(id))
			{
				if (++all > kMostFiles)
				{
					report.error = "OGBox's list of cheats is too long.";
					return false;
				}
				continue;
			}
			games.insert(id);
		}
		entries.push_back(e);
		if (++all > kMostFiles)
		{
			report.error = "OGBox's list of cheats is too long.";
			return false;
		}
	}
	report.listed = static_cast<unsigned>(entries.size());
	report.gamesListed = static_cast<unsigned>(games.size());
	if (!titles.empty())
		fixes_log("cheats: %u games asked for, %u of them with cheats in the index: %u files", report.games, report.gamesListed,
			report.listed);

	/* 1.0.4: fetched over several connections at once (connections, 1 to 16), as Crux2 fetches a
	 * texture pack's pieces: each file is its own HTTPS request, and one after another most of
	 * their time is the connection's setup (958 small files) */
	const unsigned workers = std::max(1u, std::min(16u, connections));
	std::mutex lock;   // the report, the counts, progress
	std::atomic<size_t> next{ 0 };
	unsigned done = 0, offline = 0;
	bool stop = false;
	auto work = [&]() {
		std::vector<uint8_t> body;
		for (;;)
		{
			const size_t i = next.fetch_add(1);
			if (i >= entries.size())
				return;
			const Entry& e = entries[i];
			{
				std::lock_guard<std::mutex> g(lock);
				if (stop)
				{
					report.failed++;
					done++;
					continue;
				}
			}
			const std::string place = trainers + "/" + e.path.substr(7);   // <title ID>/<file>
			struct stat st;
			if (stat(place.c_str(), &st) == 0)
			{
				/* there already: the same file, or the user's own of the same name (kept as it is) */
				std::string have;
				const bool same = S_ISREG(st.st_mode) && ReadAll(place, have, kMostBytes) && have.size() == e.bytes &&
					PS5Update::Sha256Hex(have.data(), have.size()) == e.sha;
				std::lock_guard<std::mutex> g(lock);
				if (same)
					report.present++;
				else
				{
					report.kept++;
					fixes_log("cheats: %s: a different file of that name is there: kept", place.c_str());
				}
				done++;
				if (progress)
					progress(done, report.listed);
				continue;
			}
			body.clear();
			const int status = get(raw + commit + "/" + UrlPath(e.path), body);
			const bool good = status == 200 && body.size() == e.bytes && PS5Update::Sha256Hex(body.data(), body.size()) == e.sha;
			bool written = false;
			int werr = 0;
			if (good)
			{
				written = stat(place.c_str(), &st) != 0 && WriteOver(place, body.data(), body.size());
				werr = errno;
			}
			std::lock_guard<std::mutex> g(lock);
			done++;
			if (status < 0)
			{
				if (++offline >= 3 && !stop)   // (three in a row: the rest is not tried)
				{
					stop = true;
					report.error = status == PS5Update::NO_CERTIFICATES ? std::string(PS5Update::NO_CERTIFICATES_TEXT) :
						report.fetched ? "The network was lost: " + std::to_string(report.fetched) + " files were downloaded."
												  : std::string("The network could not be reached: nothing was downloaded.");
					fixes_log(status == PS5Update::NO_CERTIFICATES ? "cheats: cacert.pem is missing or damaged; stopped" :
						"cheats: the network could not be reached; stopped");
				}
				report.failed++;
			}
			else if (!good)
			{
				offline = 0;
				fixes_log("cheats: %s: not fetched (HTTP %d, %zu bytes, the index says %llu)", e.path.c_str(), status, body.size(),
					static_cast<unsigned long long>(e.bytes));
				report.failed++;
			}
			else if (!written)
			{
				offline = 0;
				fixes_log("cheats: %s: cannot be written (%s)", place.c_str(), strerror(werr));
				report.failed++;
			}
			else
			{
				offline = 0;
				report.fetched++;
			}
			if (progress)
				progress(done, report.listed);
		}
	};
	if (progress)
		progress(0, report.listed);
	std::vector<std::thread> pool;
	for (unsigned w = 1; w < workers && w < entries.size(); w++)
		pool.emplace_back(work);
	work();
	for (std::thread& t : pool)
		t.join();
	if (progress)
		progress(report.listed, report.listed);
	report.ok = report.failed == 0;
	if (!report.ok && report.error.empty())
		report.error = std::to_string(report.failed) + (report.failed == 1 ? " file" : " files") +
			" could not be downloaded (GitHub did not give it, or it was not the one listed).";
	fixes_log("cheats: %u listed; %u fetched, %u there already, %u kept (another file of the name), %u failed", report.listed,
		report.fetched, report.present, report.kept, report.failed);
	return report.ok;
}

#if !defined(OGBOX_FIXES_TEST)
namespace
{
std::mutex g_mutex;
bool g_started = false, g_done = false, g_taken = false;
Report g_report;
} // namespace

void Start(const std::string& titleDir)
{
	{
		std::lock_guard<std::mutex> lock(g_mutex);
		if (g_started)
			return;
		g_started = true;
	}
	std::thread([titleDir]() {
		Report r;
		Sync("https://raw.githubusercontent.com/Press5elect/OGBox/main/ps5/", titleDir, "/data/ogbox/fixes-fetched.txt",
			[](const std::string& url, std::vector<uint8_t>& out) { return OGBoxNet::Get(url, out, 60); }, r,
			!pshakux_build_release());   // 1.0.4: a test build's own fixes are what it is testing
		std::lock_guard<std::mutex> lock(g_mutex);
		g_report = std::move(r);
		g_done = true;
	}).detach();
}

bool Poll(Report& report)
{
	std::lock_guard<std::mutex> lock(g_mutex);
	if (!g_done || g_taken)
		return false;
	g_taken = true;
	report = g_report;
	return true;
}

namespace
{
std::mutex g_cheatsMutex;
bool g_cheatsRunning = false, g_cheatsDone = false;
unsigned g_cheatsAt = 0, g_cheatsOf = 0;
CheatsReport g_cheatsReport;
/* 1.0.4: one download of them at a time (the user's and a game page's), so two never write one file */
std::mutex g_cheatsWork;
std::atomic<unsigned> g_gameCheatsFetched{ 0 };
} // namespace

bool StartCheats(const std::string& index, const std::string& trainers, const std::set<std::string>& titles)
{
	{
		std::lock_guard<std::mutex> lock(g_cheatsMutex);
		if (g_cheatsRunning)
			return false;
		g_cheatsRunning = true;
		g_cheatsDone = false;
		g_cheatsAt = g_cheatsOf = 0;
	}
	std::thread([index, trainers, titles]() {
		CheatsReport r;
		std::unique_lock<std::mutex> work(g_cheatsWork);
		Cheats(index, "https://raw.githubusercontent.com/crazyriddler/xbased/", trainers,
			[](const std::string& url, std::vector<uint8_t>& out) { return OGBoxNet::Get(url, out, 60); }, r,
			[](unsigned done, unsigned total) {
				std::lock_guard<std::mutex> lock(g_cheatsMutex);
				g_cheatsAt = done;
				g_cheatsOf = total;
			},
			8, titles);   // 1.0.4: eight files at once
		work.unlock();
		std::lock_guard<std::mutex> lock(g_cheatsMutex);
		g_cheatsReport = std::move(r);
		g_cheatsRunning = false;
		g_cheatsDone = true;
	}).detach();
	return true;
}

void StartGameCheats(const std::string& index, const std::string& trainers, const std::string& titleId)
{
	std::thread([index, trainers, titleId]() {
		CheatsReport r;
		std::lock_guard<std::mutex> work(g_cheatsWork);
		Cheats(index, "https://raw.githubusercontent.com/crazyriddler/xbased/", trainers,
			[](const std::string& url, std::vector<uint8_t>& out) { return OGBoxNet::Get(url, out, 30); }, r, nullptr, 4,
			std::set<std::string>{ titleId });
		fixes_log("cheats: %s's (its page): %u listed, %u fetched%s%s", titleId.c_str(), r.listed, r.fetched,
			r.error.empty() ? "" : ": ", r.error.c_str());
		if (r.fetched)
			g_gameCheatsFetched++;
	}).detach();
}

unsigned GameCheatsFetched()
{
	return g_gameCheatsFetched.load();
}

bool CheatsRunning(unsigned& done, unsigned& total)
{
	std::lock_guard<std::mutex> lock(g_cheatsMutex);
	done = g_cheatsAt;
	total = g_cheatsOf;
	return g_cheatsRunning;
}

bool PollCheats(CheatsReport& report)
{
	std::lock_guard<std::mutex> lock(g_cheatsMutex);
	if (!g_cheatsDone)
		return false;
	g_cheatsDone = false;
	report = g_cheatsReport;
	return true;
}
#endif
} // namespace ogbox::fixes
