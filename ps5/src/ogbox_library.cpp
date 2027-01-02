/*
 * OGBox - hakuX for PS5
 * Copyright (C) 2026 Press5elect
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Additional terms (GPL-3.0 section 7(b)): keep the attribution "OGBox by Press5elect"; see NOTICE.
 *
 * The game list's database, covers and history (ogbox_library.h). The covers are libretro's
 * thumbnails (github.com/libretro-thumbnails/Microsoft_-_Xbox, served at thumbnails.libretro.com),
 * fetched over plain HTTP with the title's own small client: one request at a time, each kept in
 * /data/ogbox/covers as <name>.png, or <name>.none when libretro has none (asked again after a week).
 * 0.0.3: first MobCat's scans of the boxes (github.com/MobCat/MobCats-original-xbox-game-list, over
 * HTTPS with curl: the front cut from the scan, scaled and kept as mc-<stem>.jpg), and last the
 * disc's own title image (its default.xbe's, kept as xbe-<title ID>.png).
 * 0.0.4: as PSFlyCast and PSSwanStation keep them, a game's cover is covers/<its file's name>.png
 * (or .jpg, .jpeg): a picture of your own put there wins over every source, and a downloaded one is
 * moved there once it has come (its source's name was the folder's until then: a cover from
 * libretro had the Redump name, not the file's). Covers kept under a source's name by 0.0.3 are
 * moved the same way the first time they are shown.
 * 1.0.3: MobCat's picture found by the disc's title ID and version in MobCat's database (the index
 * gamedata/covers-mobcat.txt), and its thumbnail (the front alone) where it has no scan; either is
 * kept as mc-<name>.jpg, as before.
 */
#include "ogbox_library.h"
#include "ogbox_storage.h"

#include "platform/ps5_bootlog.h"
#include "platform/ps5_update_net.h"
#include "core/ogbox_xpr.h"

#include "json.hpp"      // (tinygltf's copy of nlohmann's JSON)
#include "stb_image.h"   // (its implementation is the base class's: base/VulkanglTFModel.cpp)
#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STB_IMAGE_WRITE_STATIC
#include "stb_image_write.h"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <chrono>
#include <cerrno>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <deque>
#include <map>
#include <mutex>
#include <set>
#include <thread>
#include <unordered_map>

#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <unistd.h>

#ifndef OGBOX_PLAYED_FILE
#define OGBOX_PLAYED_FILE "/data/ogbox/played.txt"
#endif

namespace ogbox {

namespace {

std::string lower(std::string s)
{
	for (char &c : s) {
		c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	}
	return s;
}

constexpr const char *kPlayedFile = OGBOX_PLAYED_FILE;
/* 0.1.48: in the data folder (ogbox_storage.h); OGBOX_COVERS_DIR for the tests */
std::string coversDir()
{
#ifdef OGBOX_COVERS_DIR
	return OGBOX_COVERS_DIR;
#else
	return storagePath("covers");
#endif
}
constexpr const char *kHost = "thumbnails.libretro.com";
constexpr const char *kSystem = "/Microsoft%20-%20Xbox/Named_Boxarts/";

/* libretro's file names: these characters become underscores. */
std::string libretroName(const std::string &name)
{
	std::string out = name;
	for (char &c : out) {
		if (std::strchr("&*/:`<>?\\|\"", c)) {
			c = '_';
		}
	}
	return out;
}

std::string urlEncode(const std::string &s)
{
	static const char hex[] = "0123456789ABCDEF";
	std::string out;
	for (unsigned char c : s) {
		if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
			out += static_cast<char>(c);
		} else {
			out += '%';
			out += hex[c >> 4];
			out += hex[c & 15];
		}
	}
	return out;
}

/* GET http://host/path: the status (0 when the network failed) and the body. */
int httpGet(const std::string &host, const std::string &path, std::string &body, std::string &location)
{
	body.clear();
	location.clear();
	addrinfo hints{};
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	addrinfo *res = nullptr;
	if (getaddrinfo(host.c_str(), "80", &hints, &res) != 0 || !res) {
		return 0;
	}
	const int fd = socket(AF_INET, SOCK_STREAM, 0);
	if (fd < 0) {
		freeaddrinfo(res);
		return 0;
	}
	const int flags = fcntl(fd, F_GETFL, 0);
	fcntl(fd, F_SETFL, flags | O_NONBLOCK);
	int rc = connect(fd, res->ai_addr, res->ai_addrlen);
	freeaddrinfo(res);
	if (rc != 0 && errno == EINPROGRESS) {
		pollfd p{ fd, POLLOUT, 0 };
		rc = poll(&p, 1, 10000) == 1 ? 0 : -1;
		int err = 0;
		socklen_t len = sizeof(err);
		if (rc == 0 && (getsockopt(fd, SOL_SOCKET, SO_ERROR, &err, &len) != 0 || err != 0)) {
			rc = -1;
		}
	}
	if (rc != 0) {
		close(fd);
		return 0;
	}
	fcntl(fd, F_SETFL, flags);
	timeval tv{ 20, 0 };
	setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
	setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
	const std::string request = "GET " + path + " HTTP/1.1\r\nHost: " + host +
		"\r\nUser-Agent: OGBox (PlayStation 5 homebrew)\r\nAccept: image/png\r\nConnection: close\r\n\r\n";
	if (send(fd, request.data(), request.size(), 0) != static_cast<ssize_t>(request.size())) {
		close(fd);
		return 0;
	}
	std::string data;
	char chunk[16384];
	for (;;) {
		const ssize_t n = recv(fd, chunk, sizeof(chunk), 0);
		if (n <= 0) {
			break;
		}
		data.append(chunk, static_cast<size_t>(n));
		if (data.size() > (16u << 20)) {
			break;
		}
	}
	close(fd);
	const size_t end = data.find("\r\n\r\n");
	if (end == std::string::npos || data.compare(0, 5, "HTTP/") != 0) {
		return 0;
	}
	const size_t sp = data.find(' ');
	const int status = sp != std::string::npos ? std::atoi(data.c_str() + sp + 1) : 0;
	const std::string head = lower(data.substr(0, end));
	const size_t loc = head.find("\r\nlocation:");
	if (loc != std::string::npos) {
		size_t a = loc + 11;
		while (a < end && data[a] == ' ') {
			a++;
		}
		location = data.substr(a, data.find("\r\n", a) - a);
	}
	body = data.substr(end + 4);
	bool whole = true;   // (the body came to its end: a cover cut off midway is not a cover)
	if (head.find("transfer-encoding: chunked") != std::string::npos) {
		std::string plain;
		size_t at = 0;
		whole = false;
		while (at < body.size()) {
			const size_t le = body.find("\r\n", at);
			if (le == std::string::npos) {
				break;
			}
			const size_t len = std::strtoul(body.c_str() + at, nullptr, 16);
			if (!len) {
				whole = true;
				break;
			}
			if (len > body.size() - (le + 2)) {
				break;   // (a length past the bytes there are: cut short, or it would wrap)
			}
			plain.append(body, le + 2, len);
			at = le + 2 + len + 2;
		}
		body.swap(plain);
	} else {
		const size_t cl = head.find("\r\ncontent-length:");
		if (cl != std::string::npos) {
			const unsigned long long want = std::strtoull(head.c_str() + cl + 17, nullptr, 10);
			whole = body.size() >= want;
			if (body.size() > want) {
				body.resize(static_cast<size_t>(want));
			}
		}
	}
	if (!whole || data.size() > (16u << 20)) {
		body.clear();
		return 0;
	}
	return status;
}

bool writeFile(const std::string &path, const std::string &data)
{
	const std::string tmp = path + ".part";
	FILE *f = std::fopen(tmp.c_str(), "wb");
	if (!f) {
		return false;
	}
	bool ok = std::fwrite(data.data(), 1, data.size(), f) == data.size();
	ok = std::fflush(f) == 0 && ok;
	if (ok && fsync(fileno(f)) != 0 && errno != EINVAL && errno != ENOSYS && errno != EOPNOTSUPP) {
		ok = false;   // 1.0.4: on the disk before it replaces the old (a power cut left played.txt empty)
	}
	if (std::fclose(f) != 0 || !ok) {
		std::remove(tmp.c_str());
		return false;
	}
	return std::rename(tmp.c_str(), path.c_str()) == 0;
}

bool exists(const std::string &path, double *mtime = nullptr)
{
	struct stat st;
	if (stat(path.c_str(), &st) != 0) {
		return false;
	}
	if (mtime) {
		*mtime = static_cast<double>(st.st_mtime);
	}
	return true;
}

} // namespace

std::mutex &discMutex()
{
	static std::mutex m;
	return m;
}

// ---- the database ------------------------------------------------------------------------------

GameDb &GameDb::get()
{
	static GameDb db;
	return db;
}

GameDb::GameDb()
{
	const std::string path = std::string(pshakux_title_dir()) + "/gamedata/games.db";
	FILE *f = std::fopen(path.c_str(), "r");
	if (!f) {
		pshakux_log("library: %s cannot be read: no disc database", path.c_str());
		return;
	}
	char line[1024];
	while (std::fgets(line, sizeof(line), f)) {
		if (line[0] == '#') {
			continue;
		}
		std::string l(line);
		while (!l.empty() && (l.back() == '\n' || l.back() == '\r')) {
			l.pop_back();
		}
		std::vector<std::string> f5;
		size_t a = 0;
		for (int i = 0; i < 5; i++) {
			const size_t b = i < 4 ? l.find('\t', a) : std::string::npos;
			f5.push_back(l.substr(a, b == std::string::npos ? std::string::npos : b - a));
			if (b == std::string::npos) {
				break;
			}
			a = b + 1;
		}
		if (f5.size() < 5) {
			continue;
		}
		DiscRecord r;
		r.titleId = static_cast<uint32_t>(std::strtoul(f5[0].c_str(), nullptr, 16));
		r.region = f5[1];
		r.languages = f5[2];
		r.serial = f5[3];
		r.name = f5[4];
		records.push_back(std::move(r));
	}
	std::fclose(f);
	byName.reserve(records.size());
	for (size_t i = 0; i < records.size(); i++) {
		byName.emplace(lower(records[i].name), i);   // (the first of a name, as the walk found)
	}
	pshakux_log("library: %zu discs in the Redump database (%s)", records.size(), path.c_str());
}

const DiscRecord *GameDb::byFileName(const std::string &fileName) const
{
	const auto it = byName.find(lower(stemOf(fileName)));
	return it == byName.end() ? nullptr : &records[it->second];
}

const DiscRecord *GameDb::byTitle(uint32_t titleId, const std::string &fileName, uint32_t regions) const
{
	if (const DiscRecord *r = byFileName(fileName)) {
		if (r->titleId == titleId) {
			return r;
		}
	}
	const DiscRecord *first = nullptr, *region = nullptr;
	for (const DiscRecord &r : records) {
		if (r.titleId != titleId) {
			continue;
		}
		if (!first) {
			first = &r;
		}
		const bool na = r.region.find("USA") != std::string::npos || r.region == "World";
		const bool jp = r.region.find("Japan") != std::string::npos || r.region.find("Asia") != std::string::npos;
		const bool eu = !na && !jp;
		const bool extra = r.name.find("Demo") != std::string::npos || r.name.find("Beta") != std::string::npos ||
			r.name.find("Proto") != std::string::npos || r.name.find("Kiosk") != std::string::npos;
		if (!region && !extra && (((regions & 1) && na) || ((regions & 2) && jp) || ((regions & 4) && eu))) {
			region = &r;
		}
	}
	return region ? region : first;
}

std::vector<const DiscRecord *> GameDb::allByTitle(uint32_t titleId, const std::string &fileName, uint32_t regions) const
{
	std::vector<const DiscRecord *> out;
	if (const DiscRecord *best = byTitle(titleId, fileName, regions)) {
		out.push_back(best);
	}
	for (const DiscRecord &r : records) {
		if (r.titleId == titleId && (out.empty() || &r != out.front())) {
			out.push_back(&r);
		}
	}
	return out;
}

std::vector<std::string> coverNames(const std::string &fileName, uint32_t titleId, uint32_t regions)
{
	std::vector<std::string> names;
	const auto add = [&](const std::string &n) {
		if (!n.empty() && std::find(names.begin(), names.end(), n) == names.end()) {
			names.push_back(n);
		}
	};
	const GameDb &db = GameDb::get();
	if (!fileName.empty()) {
		if (const DiscRecord *r = db.byFileName(fileName)) {
			add(r->name);                   // the database's spelling (libretro's case)
		}
		add(stemOf(fileName));
	}
	if (titleId) {
		for (const DiscRecord *r : db.allByTitle(titleId, fileName, regions)) {
			add(r->name);
		}
	}
	return names;
}

namespace {
std::mutex g_mcMutex;
/* 1.0.3: gamedata/covers-mobcat.txt (ps5/tools/import-mobcat-covers.py): MobCat's releases by title
 * ID and version, each with its pictures' names in the database's order, and every name with
 * whether the repository has its scan (cover/) or only its front (thumbnail/) */
struct McRelease {
	uint32_t titleId, version;
	std::vector<std::string> names;
};
struct McPicture {
	bool scan;           // the repository has its scan, else its thumbnail alone
	std::string label;   // the box it is ("NTSC-U", "PAL-GBR-Classics"; "" not known)
};
std::vector<McRelease> g_mcReleases;   // in the file's order: by title ID
std::map<std::string, McPicture> g_mc;
bool g_mcRead = false;

void readMobcatIndex()
{
	std::lock_guard<std::mutex> lock(g_mcMutex);
	if (g_mcRead) {
		return;
	}
	g_mcRead = true;
	FILE *f = std::fopen((std::string(pshakux_title_dir()) + "/gamedata/covers-mobcat.txt").c_str(), "r");
	const int openError = f ? 0 : errno;
	if (f) {
		char line[1024];
		while (std::fgets(line, sizeof(line), f)) {
			char tid[9], xmid[9], region;
			unsigned ver = 0;
			int at = 0;
			if (line[0] == '#' || std::sscanf(line, "%8s %x %c %8s%n", tid, &ver, &region, xmid, &at) != 4 ||
				std::strlen(tid) != 8 || std::strlen(xmid) != 8) {
				continue;   // (a comment, an icon's line: "i <title ID>")
			}
			McRelease r{ static_cast<uint32_t>(std::strtoul(tid, nullptr, 16)), ver, {} };
			for (const char *p = line + at; *p;) {
				while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') {
					p++;
				}
				const char *e = p;
				while (*e && *e != ' ' && *e != '\t' && *e != '\n' && *e != '\r') {
					e++;
				}
				if (e == p) {
					break;
				}
				/* "ct=NTSC-U", "t-PAL-DEU": where it is (c the scan, t the thumbnail), then the label of
				 * <XMID>.jpg after "=", or <XMID>-<label>.jpg's */
				const char *q = p;
				bool scan = false, thumb = false;
				for (; q < e && (*q == 'c' || *q == 't'); q++) {
					(*q == 'c' ? scan : thumb) = true;
				}
				if ((scan || thumb) && (q == e || *q == '-' || *q == '=')) {
					const std::string name = std::string(xmid) + (*q == '-' ? std::string(q, e) : std::string());
					r.names.push_back(name);
					g_mc[name] = McPicture{ scan, q == e ? std::string() : std::string(q + 1, e) };
				}
				p = e;
			}
			if (!r.names.empty()) {
				g_mcReleases.push_back(std::move(r));
			}
		}
		std::fclose(f);
	}
	/* 1.1.9: a title folder copied in part, or as text, had 0 releases and nothing to say why */
	const std::string why = !f ? std::string(": gamedata/covers-mobcat.txt cannot be opened: ") + std::strerror(openError) :
		g_mcReleases.empty() ? ": gamedata/covers-mobcat.txt is damaged (copied as text?)" : "";
	pshakux_log("covers: MobCat's index: %zu releases, %zu pictures%s", g_mcReleases.size(), g_mc.size(), why.c_str());
}

/* a region letter of MobCat's (the certificate's bits: A 1, J 2, K 3, E 4, L 5, W 7) */
uint32_t regionBits(char c)
{
	switch (c) {
	case 'A': return 1;
	case 'J': return 2;
	case 'K': return 3;
	case 'E': return 4;
	case 'L': return 5;
	case 'W': return 7;
	default: return 0;
	}
}

/* a picture's score for the regions wanted: st is <serial><2 digits><region letter>[-<label>], its
 * serial sn characters long (the release's version not counted: the caller's) */
int mobcatScore(const std::string &st, size_t sn, uint32_t regions)
{
	const unsigned ver = static_cast<unsigned>(std::atoi(st.substr(sn, 2).c_str()));
	const uint32_t rb = regionBits(st[sn + 2]);
	int score = static_cast<int>(ver);                              // the later release
	score += st.size() == sn + 3 ? 40 : 0;                        // a plain scan, not a variant's
	/* a scan whose box is the market wanted ("-NTSC-U-Platinum", "-PAL-GBR"; 1.0.3: the plain scan's
	 * too, the database's label for it): that box's, the plain one before its variants */
	const auto pic = g_mc.find(st);
	const std::string var = pic != g_mc.end() ? pic->second.label : st.size() > sn + 3 ? st.substr(sn + 3) : std::string();
	if (!var.empty() && (((regions & 1) && var.find("NTSC-U") != std::string::npos) ||
			((regions & 2) && var.find("NTSC-J") != std::string::npos) ||
			((regions & 4) && var.find("PAL") != std::string::npos))) {
		score += 60;
	}
	score += regions && (rb & regions) ? 200 : 0;                 // the regions'
	score += regions && rb == regions ? 50 : 0;
	return score;
}
} // namespace

std::string mobcatCover(uint32_t titleId, const std::string &serial, uint32_t version, uint32_t regions)
{
	readMobcatIndex();
	/* 1.0.3: the disc's own release first, by its title ID and version (any version when it isn't
	 * known): of its pictures (and those of its other regions' releases of that version), the one
	 * for the regions wanted */
	if (titleId) {
		std::string best;
		int bestScore = -1;
		auto it = std::lower_bound(g_mcReleases.begin(), g_mcReleases.end(), titleId,
			[](const McRelease &r, uint32_t t) { return r.titleId < t; });
		for (; it != g_mcReleases.end() && it->titleId == titleId; ++it) {
			if (version && it->version != version) {
				continue;
			}
			for (const std::string &st : it->names) {
				const int score = mobcatScore(st, 5, regions);   // (an XMID: <2 letters><3 digits><2><region>)
				if (score > bestScore) {
					bestScore = score;
					best = st;
				}
			}
		}
		if (!best.empty()) {
			return best;
		}
	}
	/* else a guess: the serial without its dash: the record's, else the title ID's (two letters, the
	 * number), and of the pictures under it, the release's version and regions' */
	std::string sn;
	for (char c : serial) {
		if (c != '-' && c != ' ') {
			sn += static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
		}
	}
	if (sn.size() < 5 && titleId) {
		char b[16];
		std::snprintf(b, sizeof(b), "%c%c%03u", static_cast<char>(titleId >> 24), static_cast<char>(titleId >> 16),
			static_cast<unsigned>(titleId & 0xFFFF));
		sn = b;
	}
	if (sn.size() < 5) {
		return std::string();
	}
	std::string best;
	int bestScore = -1;
	for (auto it = g_mc.lower_bound(sn); it != g_mc.end() && !it->first.compare(0, sn.size(), sn); ++it) {
		const std::string &st = it->first;
		if (st.size() < sn.size() + 3 || !std::isdigit(static_cast<unsigned char>(st[sn.size()])) ||
			!std::isdigit(static_cast<unsigned char>(st[sn.size() + 1]))) {
			continue;   // (another serial that starts the same: MS01 and MS013)
		}
		const unsigned ver = static_cast<unsigned>(std::atoi(st.substr(sn.size(), 2).c_str()));
		int score = mobcatScore(st, sn.size(), regions);
		score += version && ver == (version & 0xFF) ? 400 : 0;        // this very release
		if (score > bestScore) {
			bestScore = score;
			best = st;
		}
	}
	return best;
}

bool mobcatScan(const std::string &name)
{
	readMobcatIndex();
	const auto it = g_mc.find(name);
	return it == g_mc.end() || it->second.scan;
}

std::vector<std::string> coverSources(const std::string &fileName, const std::string &path, uint32_t titleId,
	uint32_t regions, uint32_t version)
{
	const GameDb &db = GameDb::get();
	const DiscRecord *rec = titleId ? db.byTitle(titleId, fileName, regions) : db.byFileName(fileName);
	const uint32_t given = titleId, givenRegions = regions;   // libretro's names as before (the disc's once read)
	if (!titleId && rec) {
		titleId = rec->titleId;
	}
	if (!regions && rec) {
		const std::string r = lower(rec->region);
		regions = r.find("usa") != std::string::npos || r.find("canada") != std::string::npos ? 1
			: r.find("japan") != std::string::npos || r.find("asia") != std::string::npos || r.find("korea") != std::string::npos ? 2
			: r.empty() ? 0 : 4;
	}
	/* libretro's fronts first (a PNG of ~250 KB), MobCat's scans of the whole box for what libretro
	 * hasn't (1 to 2 MB each: the home's covers came in at one every two seconds; 1.0.3: or its
	 * thumbnail of the front, where it has no scan) */
	std::vector<std::string> out = coverNames(fileName, given, givenRegions);
	/* 0.0.4: the game's own cover, covers/<file name> (Covers::findAny), before every source */
	if (!fileName.empty()) {
		out.insert(out.begin(), "@own:" + stemOf(fileName));
	}
	const std::string mc = mobcatCover(titleId, rec ? rec->serial : std::string(), version, regions);
	if (!mc.empty()) {
		out.push_back("@mc:" + mc);
	}
	if (titleId && !path.empty()) {
		char b[16];
		std::snprintf(b, sizeof(b), "%08X", titleId);
		out.push_back(std::string("@xbe:") + b + "|" + path);
	}
	return out;
}

std::string stemOf(const std::string &fileName)
{
	const size_t slash = fileName.find_last_of('/');
	std::string s = slash == std::string::npos ? fileName : fileName.substr(slash + 1);
	/* 0.0.8: an extracted game goes by its folder's name ("Halo 2 (USA)/default.xbe") */
	if (slash != std::string::npos && slash > 0 && lower(s) == "default.xbe") {
		const size_t up = fileName.find_last_of('/', slash - 1);
		return fileName.substr(up == std::string::npos ? 0 : up + 1, slash - (up == std::string::npos ? 0 : up + 1));
	}
	const size_t dot = s.rfind('.');
	if (dot != std::string::npos) {
		const std::string ext = lower(s.substr(dot + 1));
		if (ext == "iso" || ext == "xiso" || ext == "chd" || ext == "cci" || ext == "cso" || ext == "xbe" || ext == "png" || ext == "cue" || ext == "gdi") {
			s.erase(dot);
			/* 0.0.3: a split image's first part: "Halo 2 (USA).1" is "Halo 2 (USA)" */
			if (s.size() > 2 && s[s.size() - 2] == '.' && s.back() == '1') {
				s.erase(s.size() - 2);
			}
		}
	}
	return s;
}

std::string shortName(const std::string &fileName)
{
	std::string s = stemOf(fileName), out;
	int depth = 0;
	for (char c : s) {
		if (c == '(' || c == '[') {
			depth++;
		} else if ((c == ')' || c == ']') && depth > 0) {
			depth--;
		} else if (!depth) {
			out += c;
		}
	}
	while (!out.empty() && out.back() == ' ') {
		out.pop_back();
	}
	return out.empty() ? s : out;
}

std::string titleName(uint32_t titleId)
{
	if (!titleId) {
		return std::string();
	}
	if (const DiscRecord *r = GameDb::get().byTitle(titleId, std::string(), 1)) {
		std::string name = shortName(r->name);
		const size_t the = name.find(", The");
		if (the != std::string::npos && (the + 5 == name.size() || name.compare(the + 5, 3, " - ") == 0)) {
			name = "The " + name.substr(0, the) + name.substr(the + 5);
		}
		return name;
	}
	/* read each time: few ask for an ID games.db hasn't, and the download may just have put it there */
	std::string name;
	if (FILE *f = std::fopen((std::string(pshakux_title_dir()) + "/gamedata/game-names.txt").c_str(), "r")) {
		char line[512];
		while (name.empty() && std::fgets(line, sizeof(line), f)) {
			if (std::strchr(line, '\t') == line + 8 && std::strtoul(line, nullptr, 16) == titleId) {
				name = line + 9;
				name.erase(name.find_last_not_of(" \r\n") + 1);
			}
		}
		std::fclose(f);
	}
	return name;
}

// ---- the covers --------------------------------------------------------------------------------

struct Covers::Impl {
	std::mutex mutex;
	std::condition_variable cv;
	std::deque<std::string> queue;
	std::set<std::string> asked;
	std::atomic<bool> on{ false };
	bool started{ false };
	unsigned downloaded{ 0 }, missing{ 0 }, failed{ 0 }, scans{ 0 }, images{ 0 };
	unsigned batchDone{ 0 }, batchTotal{ 0 };
	unsigned inflight{ 0 };               // downloads under way (kWorkers at most)
	unsigned gen{ 0 };                    // a change the workers look at: a list wanted, one done
	static constexpr unsigned kWorkers = 3;
	static constexpr size_t kAhead = 8;   // the folder's games whose next source is asked at once
	/* 0.0.3: a folder's games, fetched in order (Covers::want): the next one not yet settled */
	std::vector<std::vector<std::string>> wanted;
	size_t wantPos{ 0 };
	Covers *owner{ nullptr };
	double offlineUntil{ 0.0 };

	static bool mobcat(const std::string &name) { return !name.compare(0, 4, "@mc:"); }
	static bool own(const std::string &name) { return !name.compare(0, 5, "@own:"); }

	/* 0.0.4: the game's own cover, covers/<file name>.png, .jpg or .jpeg ("" none) */
	static std::string ownFile(const std::string &stem)
	{
		for (const char *ext : { ".png", ".jpg", ".jpeg", ".PNG", ".JPG" }) {
			const std::string p = coversDir() + "/" + stem + ext;
			if (exists(p)) {
				return p;
			}
		}
		return std::string();
	}

	/* 0.0.4: a source's cover moved to the game's own name (covers/<stem> and the file's
	 * extension); the path it has now */
	static std::string adopt(const std::string &stem, const std::string &kept)
	{
		if (stem.empty()) {
			return kept;
		}
		const size_t dot = kept.rfind('.');
		const std::string dst = coversDir() + "/" + stem + (dot == std::string::npos ? std::string(".png") : kept.substr(dot));
		if (dst == kept) {
			return kept;
		}
		if (std::rename(kept.c_str(), dst.c_str()) != 0) {
			return kept;
		}
		pshakux_log("covers: %s kept as %s (the game's own name)", kept.c_str(), dst.c_str());
		return dst;
	}
	static bool xbe(const std::string &name) { return !name.compare(0, 5, "@xbe:"); }

	static std::string pathOf(const std::string &name, const char *ext)
	{
		if (mobcat(name)) {
			return coversDir() + "/mc-" + name.substr(4) + (std::strcmp(ext, ".png") ? ext : ".jpg");
		}
		if (xbe(name)) {
			return coversDir() + "/xbe-" + name.substr(5, 8) + ext;
		}
		return coversDir() + "/" + libretroName(name) + ext;
	}

	/* MobCat's scan: the box's front (the right of the scan: back, spine, front), at most 720 high, as
	 * a JPEG. 1.0.3: where the repository has no scan, its thumbnail (the front already, 300 x 427),
	 * kept the same way. The status (-1 the network). */
	int fetchMobcat(const std::string &name, size_t &bytes)
	{
		const std::string stem = name.substr(4);
		const bool scan = mobcatScan(stem);
		const std::string url = std::string("https://raw.githubusercontent.com/MobCat/MobCats-original-xbox-game-list/main/") +
			(scan ? "cover/" : "thumbnail/") + stem.substr(0, 2) + "/" + stem + ".jpg";
		std::vector<uint8_t> body;
		const int status = OGBoxNet::Get(url, body, 60);
		if (status != 200) {
			return status;
		}
		int w = 0, h = 0, n = 0;
		stbi_uc *px = stbi_load_from_memory(body.data(), static_cast<int>(body.size()), &w, &h, &n, 3);
		if (!px || w < 16 || h < 16) {
			if (px) {
				stbi_image_free(px);
			}
			return 415;   // (not a picture: kept as none)
		}
		/* a wrap-around scan is wider than high: its front is the right 47.4% (Xbox cases: two
		 * 129 mm covers and a 14 mm spine) */
		const int fx = scan && w > h ? w - static_cast<int>(w * 0.474f + 0.5f) : 0, fw = w - fx;
		const int oh = std::min(h, 720), ow = std::max(1, static_cast<int>(static_cast<int64_t>(fw) * oh / h));
		std::vector<uint8_t> out(static_cast<size_t>(ow) * oh * 3);
		for (int y = 0; y < oh; y++) {
			const int y0 = static_cast<int>(static_cast<int64_t>(y) * h / oh), y1 = std::max(y0 + 1,
				static_cast<int>(static_cast<int64_t>(y + 1) * h / oh));
			for (int x = 0; x < ow; x++) {
				const int x0 = fx + static_cast<int>(static_cast<int64_t>(x) * fw / ow);
				const int x1 = std::max(x0 + 1, fx + static_cast<int>(static_cast<int64_t>(x + 1) * fw / ow));
				unsigned sum[3] = { 0, 0, 0 }, cnt = 0;
				for (int yy = y0; yy < y1; yy += (y1 - y0 > 4 ? 2 : 1)) {
					for (int xx = x0; xx < x1; xx += (x1 - x0 > 4 ? 2 : 1)) {
						const stbi_uc *p = px + (static_cast<size_t>(yy) * w + xx) * 3;
						sum[0] += p[0];
						sum[1] += p[1];
						sum[2] += p[2];
						cnt++;
					}
				}
				uint8_t *o = &out[(static_cast<size_t>(y) * ow + x) * 3];
				for (int k = 0; k < 3; k++) {
					o[k] = static_cast<uint8_t>(sum[k] / cnt);
				}
			}
		}
		stbi_image_free(px);
		const std::string dst = pathOf(name, ".jpg"), tmp = dst + ".part";
		if (!stbi_write_jpg(tmp.c_str(), ow, oh, 3, out.data(), 88) || std::rename(tmp.c_str(), dst.c_str()) != 0) {
			std::remove(tmp.c_str());
			return 500;
		}
		bytes = body.size();
		return 200;
	}

	/* the disc's default.xbe's title image, as a PNG: 200, or 404 when it has none */
	int fetchXbe(const std::string &name, size_t &bytes)
	{
		const size_t bar = name.find('|');
		if (bar == std::string::npos) {
			return 404;
		}
		uint8_t *rgba = nullptr;
		int w = 0, h = 0;
		bool ok;
		{
			std::lock_guard<std::mutex> disc(discMutex());   // (one reader of a share's discs at a time)
			ok = ogbox_game_title_image(name.substr(bar + 1).c_str(), &rgba, &w, &h);
		}
		if (!ok) {
			return 404;
		}
		const std::string dst = pathOf(name, ".png"), tmp = dst + ".part";
		const bool written = stbi_write_png(tmp.c_str(), w, h, 4, rgba, w * 4) && std::rename(tmp.c_str(), dst.c_str()) == 0;
		std::free(rgba);
		if (!written) {
			std::remove(tmp.c_str());
		}
		if (written) {
			struct stat st;
			bytes = stat(dst.c_str(), &st) == 0 ? static_cast<size_t>(st.st_size) : 0;
		}
		return written ? 200 : 500;
	}

	/* The folder's games (Covers::want) whose cover isn't settled: the next source of the first
	 * kAhead of them asked for (findAny queues it), so several are fetched at once; the games
	 * settled at the front are passed. Again while that moves on. */
	void pump()
	{
		for (int round = 0; round < 64; round++) {
			size_t base;
			std::vector<std::vector<std::string>> look;
			{
				std::lock_guard<std::mutex> lock(mutex);
				if (!on.load() || wantPos >= wanted.size() || static_cast<double>(std::time(nullptr)) < offlineUntil ||
					queue.size() >= kWorkers) {
					return;
				}
				base = wantPos;
				const size_t end = std::min(wanted.size(), base + kAhead);
				look.assign(wanted.begin() + static_cast<std::ptrdiff_t>(base), wanted.begin() + static_cast<std::ptrdiff_t>(end));
			}
			size_t settled = 0;
			bool front = true;
			for (const auto &names : look) {
				std::string path;
				const State st = owner->findAny(names, path);
				if (st == State::None) {
					return;   // covers off
				}
				if (st != State::Queued && front) {
					settled++;
				} else {
					front = false;
				}
			}
			std::lock_guard<std::mutex> lock(mutex);
			if (wantPos != base || settled == 0) {
				return;
			}
			wantPos += settled;
		}
	}

	void run()
	{
		pshakux_thread_named("ogbox-covers");
		unsigned seen = ~0u;
		for (;;) {
			pump();
			std::string name;
			double restUntil = 0.0;
			{
				std::unique_lock<std::mutex> lock(mutex);
				if (queue.empty() && inflight == 0) {
					batchDone = batchTotal = 0;   // the bar's next batch from nothing
				}
				/* a source to fetch, or a change that may have made one (a list wanted, a download
				 * done: the folder's next games); at worst every 30 s (the network's rest over) */
				cv.wait_for(lock, std::chrono::seconds(30), [&] { return on.load() && (!queue.empty() || gen != seen); });
				seen = gen;
				if (queue.empty()) {
					continue;
				}
				name = queue.front();
				queue.pop_front();
				inflight++;
				restUntil = offlineUntil;   // (another worker's to set: read with the lock held)
			}
			const double now = static_cast<double>(std::time(nullptr));
			if (!xbe(name) && now < restUntil) {
				std::lock_guard<std::mutex> lock(mutex);
				asked.erase(name);      // asked again later
				batchDone++;
				inflight--;
				continue;
			}
			int status = 0;
			size_t bytes = 0;
			std::string body;
			if (mobcat(name)) {
				status = fetchMobcat(name, bytes);
				if (status < 0) {
					status = 0;
				}
			} else if (xbe(name)) {
				status = fetchXbe(name, bytes);
			} else {
				std::string location, host = kHost;
				std::string path = kSystem + urlEncode(libretroName(name)) + ".png";
				for (int hop = 0; hop < 3; hop++) {
					status = httpGet(host, path, body, location);
					if ((status == 301 || status == 302 || status == 307 || status == 308) &&
						location.compare(0, 7, "http://") == 0) {
						const size_t slash = location.find('/', 7);
						host = location.substr(7, slash == std::string::npos ? std::string::npos : slash - 7);
						path = slash == std::string::npos ? "/" : location.substr(slash);
						continue;
					}
					break;
				}
				if (status == 200 && !(body.size() > 8 && !body.compare(0, 8, "\x89PNG\r\n\x1a\n", 8))) {
					status = 415;
				} else if (status == 200 && body.compare(body.size() - 8, 8, "IEND\xAE\x42\x60\x82", 8) != 0) {
					status = 0;   // (a PNG cut off before its end chunk: asked again, not kept)
				}
				if (status == 200 && writeFile(pathOf(name, ".png"), body)) {
					bytes = body.size();
				} else if (status == 200) {
					status = 500;
				}
			}
			std::lock_guard<std::mutex> lock(mutex);
			batchDone++;
			inflight--;
			gen++;
			cv.notify_all();          // the others: the folder's next games
			const char *from = mobcat(name) ? "MobCat" : xbe(name) ? "the disc's title image" : "libretro";
			if (status == 200) {
				(mobcat(name) ? scans : xbe(name) ? images : downloaded)++;
				pshakux_log("covers: %s from %s (%zu bytes), kept in %s", xbe(name) ? name.substr(0, 13).c_str() : name.c_str(),
					from, bytes, coversDir().c_str());
			} else if (status == 404 || status == 415) {
				if (writeFile(pathOf(name, ".none"), std::string())) {
					asked.erase(name);   // (asked again once the mark is a week old; not when it could not be kept)
				}
				missing++;
				pshakux_log("covers: %s: %s has none", name.c_str(), from);
			} else if (status >= 300 && status < 400) {
				/* a redirect not followed (to https, or too many hops) is this cover's: it is passed over, the
				 * network's rest is not for it (every cover would wait a minute for one) */
				if (writeFile(pathOf(name, ".none"), std::string())) {
					asked.erase(name);
				}
				missing++;
				pshakux_log("covers: %s: %s: HTTP %d, a redirect not followed: passed over", name.c_str(), from, status);
			} else {
				failed++;
				asked.erase(name);
				/* 0.0.3: a minute's rest after any failure (a server's error was asked for again each frame) */
				offlineUntil = now + (status == 429 ? 300.0 : 60.0);
				if (status == 0) {
					pshakux_log("covers: %s: no answer from %s (the network?): asking again in a minute", name.c_str(), from);
				} else {
					pshakux_log("covers: %s: %s: HTTP %d: asking again in a minute", name.c_str(), from, status);
				}
			}
		}
	}
};

Covers &Covers::get()
{
	static Covers covers;
	return covers;
}

Covers::Covers() : impl(new Impl)
{
	impl->owner = this;
}

void Covers::want(std::vector<std::vector<std::string>> games)
{
	std::lock_guard<std::mutex> lock(impl->mutex);
	impl->wanted = std::move(games);
	impl->wantPos = 0;
	impl->gen++;
	impl->cv.notify_all();
}

void Covers::enable(bool on)
{
	std::lock_guard<std::mutex> lock(impl->mutex);
	impl->on = on;
	if (on && !impl->started) {
		impl->started = true;
		mkdir(coversDir().c_str(), 0777);
		/* 0.0.5: three at a time (one by one, a folder of 140 games took minutes: each cover is a
		 * round trip or two, MobCat's scans a megabyte or two) */
		for (unsigned i = 0; i < Impl::kWorkers; i++) {
			std::thread([this] { impl->run(); }).detach();
		}
	}
	impl->gen++;
	impl->cv.notify_all();
}

Covers::State Covers::find(const std::string &name, std::string &path)
{
	if (name.empty()) {
		return State::None;
	}
	if (Impl::own(name)) {            // 0.0.4: never downloaded: there, or not
		path = Impl::ownFile(name.substr(5));
		return path.empty() ? State::Missing : State::Ready;
	}
	const std::string png = Impl::pathOf(name, ".png");
	if (exists(png)) {
		path = png;
		return State::Ready;
	}
	double when = 0.0;
	if (exists(Impl::pathOf(name, ".none"), &when) && static_cast<double>(std::time(nullptr)) - when < 7 * 86400.0) {
		return State::Missing;
	}
	std::lock_guard<std::mutex> lock(impl->mutex);
	if (!impl->on) {
		return State::None;
	}
	/* 0.0.3: no network: the network's sources passed over for now, so the disc's own picture shows */
	if (!Impl::xbe(name) && impl->offlineUntil > static_cast<double>(std::time(nullptr))) {
		return State::Missing;
	}
	if (impl->asked.insert(name).second) {
		impl->queue.push_back(name);
		impl->batchTotal++;
		impl->cv.notify_all();
	}
	return State::Queued;
}

Covers::State Covers::findAny(const std::vector<std::string> &names, std::string &path)
{
	/* 0.0.4: the game's own cover first (covers/<file name>: yours, or one moved there) */
	std::string stem;
	if (!names.empty() && Impl::own(names.front())) {
		stem = names.front().substr(5);
		path = Impl::ownFile(stem);
		if (!path.empty()) {
			return State::Ready;
		}
	}
	/* 0.0.3: one already kept, whichever source it came from (the order of the sources changed: a
	 * cover kept stays), before any is asked for; 0.0.4: moved to the game's own name */
	for (const std::string &n : names) {
		if (Impl::own(n)) {
			continue;
		}
		const std::string kept = Impl::pathOf(n, ".png");
		if (exists(kept)) {
			path = Impl::adopt(stem, kept);
			return State::Ready;
		}
	}
	State last = State::None;
	for (const std::string &n : names) {
		if (Impl::own(n)) {
			continue;
		}
		last = find(n, path);
		if (last == State::Ready) {
			path = Impl::adopt(stem, path);
		}
		if (last != State::Missing) {
			return last;                    // Ready, Queued (its answer first), or None (covers off)
		}
	}
	return last;
}

std::string Covers::status() const
{
	std::lock_guard<std::mutex> lock(impl->mutex);
	char text[200];
	std::snprintf(text, sizeof(text), "%u scans from MobCat, %u from libretro, %u title images, %u without one, %zu waiting%s",
		impl->scans, impl->downloaded, impl->images, impl->missing, impl->queue.size(),
		impl->offlineUntil > static_cast<double>(std::time(nullptr)) ? " (no network)" : "");
	return text;
}

void Covers::progress(unsigned &done, unsigned &total) const
{
	std::lock_guard<std::mutex> lock(impl->mutex);
	if (impl->wantPos < impl->wanted.size()) {
		done = static_cast<unsigned>(impl->wantPos);
		total = static_cast<unsigned>(impl->wanted.size());
		return;
	}
	done = impl->batchDone;
	total = impl->inflight || !impl->queue.empty() ? impl->batchTotal : 0;
}

// ---- 0.0.3: the descriptions -------------------------------------------------------------------

struct About::Impl {
	std::mutex mutex;
	std::condition_variable cv;
	std::deque<std::string> queue;
	std::set<std::string> asked;
	std::atomic<bool> on{ false };
	bool started{ false };
	double offlineUntil{ 0.0 };
	std::vector<std::string> wanted;      // 0.0.5: a folder's games, fetched after what find asks
	size_t wantPos{ 0 };
	/* 0.0.5: the descriptions read, by name (the home asks for the chosen one's every frame) */
	std::map<std::string, std::pair<std::string, std::string>> read;

	static std::string pathOf(const std::string &name, const char *ext)
	{
		return coversDir() + "/about-" + libretroName(name) + ext;
	}

	/* kept: its description, or that it has none (asked again after 30 days) */
	static bool settled(const std::string &name)
	{
		double when = 0.0;
		return exists(pathOf(name, ".txt")) ||
			(exists(pathOf(name, ".none"), &when) && static_cast<double>(std::time(nullptr)) - when < 30 * 86400.0);
	}

	/* the article: "", or its key and title; status -1 the network */
	static int search(const std::string &name, std::string &key)
	{
		std::vector<uint8_t> body;
		const std::string q = urlEncode(name + " video game");
		const int status = OGBoxNet::Get("https://en.wikipedia.org/w/rest.php/v1/search/page?q=" + q + "&limit=5", body, 30);
		if (status != 200) {
			return status;
		}
		const nlohmann::json j = nlohmann::json::parse(body.begin(), body.end(), nullptr, false);
		if (j.is_discarded() || !j.count("pages") || !j["pages"].is_array()) {
			return 404;
		}
		for (const auto &pg : j["pages"]) {
			const std::string d = pg.count("description") && pg["description"].is_string()
				? lower(pg["description"].get<std::string>()) : std::string();
			if (d.find("video game") != std::string::npos && pg.count("key") && pg["key"].is_string()) {
				key = pg["key"].get<std::string>();
				return 200;
			}
		}
		return 404;
	}

	void run()
	{
		pshakux_thread_named("ogbox-about");
		for (;;) {
			std::string name;
			bool prefetch = false;
			{
				std::unique_lock<std::mutex> lock(mutex);
				cv.wait(lock, [&] { return on.load() && (!queue.empty() || wantPos < wanted.size()); });
				if (!queue.empty()) {
					name = queue.front();
					queue.pop_front();
				} else {
					name = wanted[wantPos++];
					prefetch = true;
					if (!asked.insert(name).second) {
						continue;   // (asked already)
					}
				}
			}
			if (prefetch && settled(name)) {
				continue;
			}
			if (prefetch) {
				/* the folder's: one every half second at most, Wikipedia's API asked politely */
				std::this_thread::sleep_for(std::chrono::milliseconds(500));
			}
			const double now = static_cast<double>(std::time(nullptr));
			if (now < offlineUntil) {
				std::lock_guard<std::mutex> lock(mutex);
				asked.erase(name);
				continue;
			}
			std::string key, text, title;
			int status = search(name, key);
			if (status == 200) {
				std::vector<uint8_t> body;
				status = OGBoxNet::Get("https://en.wikipedia.org/api/rest_v1/page/summary/" + urlEncode(key), body, 30);
				if (status == 200) {
					const nlohmann::json j = nlohmann::json::parse(body.begin(), body.end(), nullptr, false);
					if (!j.is_discarded() && j.count("extract") && j["extract"].is_string()) {
						text = j["extract"].get<std::string>();
						title = j.count("title") && j["title"].is_string() ? j["title"].get<std::string>() : key;
					}
					status = text.empty() ? 404 : 200;
				}
			}
			std::lock_guard<std::mutex> lock(mutex);
			if (status == 200) {
				writeFile(pathOf(name, ".txt"), title + "\n" + text);
				pshakux_log("about: %s: Wikipedia's \"%s\" (%zu characters)", name.c_str(), title.c_str(), text.size());
			} else if (status == 404) {
				if (writeFile(pathOf(name, ".none"), std::string())) {
					asked.erase(name);   // (asked again once the mark is a month old; not when it could not be kept)
				}
				pshakux_log("about: %s: no Wikipedia article about the game", name.c_str());
			} else {
				asked.erase(name);
				/* no network, or Wikipedia busy (429: its rate limit): a rest before the next */
				offlineUntil = now + (status == 429 ? 300.0 : 60.0);
				pshakux_log("about: %s: Wikipedia: %s", name.c_str(), status <= 0 ? "no answer (the network?)" :
					("HTTP " + std::to_string(status)).c_str());
			}
		}
	}
};

About &About::get()
{
	static About about;
	return about;
}

About::About() : impl(new Impl) {}

void About::enable(bool on)
{
	std::lock_guard<std::mutex> lock(impl->mutex);
	impl->on = on;
	if (on && !impl->started) {
		impl->started = true;
		mkdir(coversDir().c_str(), 0777);
		std::thread([this] { impl->run(); }).detach();
	}
	impl->cv.notify_all();
}

void About::want(std::vector<std::string> names)
{
	std::lock_guard<std::mutex> lock(impl->mutex);
	impl->wanted = std::move(names);
	impl->wantPos = 0;
	impl->cv.notify_all();
}

bool About::find(const std::string &name, std::string &text, std::string &article)
{
	if (name.empty()) {
		return false;
	}
	{
		std::lock_guard<std::mutex> lock(impl->mutex);
		const auto it = impl->read.find(name);
		if (it != impl->read.end()) {
			article = it->second.first;
			text = it->second.second;
			return true;
		}
	}
	const std::string path = Impl::pathOf(name, ".txt");
	if (FILE *f = std::fopen(path.c_str(), "r")) {
		std::string all;
		char buf[4096];
		size_t n;
		while ((n = std::fread(buf, 1, sizeof(buf), f)) > 0) {
			all.append(buf, n);
		}
		std::fclose(f);
		const size_t nl = all.find('\n');
		article = nl == std::string::npos ? std::string() : all.substr(0, nl);
		text = nl == std::string::npos ? all : all.substr(nl + 1);
		if (!text.empty()) {
			std::lock_guard<std::mutex> lock(impl->mutex);
			if (impl->read.size() > 256) {
				impl->read.clear();
			}
			impl->read[name] = { article, text };
		}
		return !text.empty();
	}
	double when = 0.0;
	if (exists(Impl::pathOf(name, ".none"), &when) && static_cast<double>(std::time(nullptr)) - when < 30 * 86400.0) {
		return false;
	}
	std::lock_guard<std::mutex> lock(impl->mutex);
	if (impl->on && impl->asked.insert(name).second) {
		impl->queue.push_back(name);
		impl->cv.notify_all();
	}
	return false;
}

// ---- the history -------------------------------------------------------------------------------

namespace {
std::mutex g_playedMutex;
std::unordered_map<std::string, double> g_played;
bool g_playedRead = false;

void readPlayed()
{
	if (g_playedRead) {
		return;
	}
	g_playedRead = true;
	FILE *f = std::fopen(kPlayedFile, "r");
	if (!f) {
		return;
	}
	char line[1200];
	while (std::fgets(line, sizeof(line), f)) {
		char *tab = std::strchr(line, '\t');
		if (!tab) {
			continue;
		}
		*tab = 0;
		std::string path(tab + 1);
		while (!path.empty() && (path.back() == '\n' || path.back() == '\r')) {
			path.pop_back();
		}
		g_played[path] = std::atof(line);
	}
	std::fclose(f);
}
} // namespace

void notePlayed(const std::string &path)
{
	std::lock_guard<std::mutex> lock(g_playedMutex);
	readPlayed();
	g_played[path] = static_cast<double>(std::time(nullptr));
	std::vector<std::pair<double, std::string>> all;
	for (const auto &kv : g_played) {
		all.emplace_back(kv.second, kv.first);
	}
	std::sort(all.rbegin(), all.rend());
	if (all.size() > 500) {
		all.resize(500);
	}
	std::string text;
	for (const auto &e : all) {
		char when[32];
		std::snprintf(when, sizeof(when), "%.0f\t", e.first);
		text += when + e.second + "\n";
	}
	writeFile(kPlayedFile, text);
}

double playedAt(const std::string &path)
{
	std::lock_guard<std::mutex> lock(g_playedMutex);
	readPlayed();
	const auto it = g_played.find(path);
	return it == g_played.end() ? 0.0 : it->second;
}

std::vector<std::pair<double, std::string>> recentlyPlayed(size_t n)
{
	std::lock_guard<std::mutex> lock(g_playedMutex);
	readPlayed();
	std::vector<std::pair<double, std::string>> all;
	for (const auto &kv : g_played) {
		all.emplace_back(kv.second, kv.first);
	}
	std::sort(all.rbegin(), all.rend());
	if (all.size() > n) {
		all.resize(n);
	}
	return all;
}

} // namespace ogbox

/* OGBox 1.0.2: hakuX's texture dumps and replacements (hw/xbox/hle/tex/texpack.h) read and write
 * PNG through stb_image and stb_image_write, built in here; registered before main() runs (the core
 * reads the codec at a game's first texture) */
extern "C" {
typedef unsigned char *(*HleTexpackLoadFn)(const char *path, int *w, int *h);
typedef void (*HleTexpackFreeFn)(void *p);
typedef bool (*HleTexpackSaveFn)(const char *path, int w, int h, const unsigned char *rgba);
void hle_texpack_set_codec(HleTexpackLoadFn load, HleTexpackFreeFn free_fn, HleTexpackSaveFn save);
}

namespace {

unsigned char *texpackLoad(const char *path, int *w, int *h)
{
	int n = 0;
	return stbi_load(path, w, h, &n, 4);
}

void texpackFree(void *p)
{
	stbi_image_free(p);
}

bool texpackSave(const char *path, int w, int h, const unsigned char *rgba)
{
	return stbi_write_png(path, w, h, 4, rgba, w * 4) != 0;
}

const bool kTexpackCodec = (hle_texpack_set_codec(texpackLoad, texpackFree, texpackSave), true);

} // namespace
