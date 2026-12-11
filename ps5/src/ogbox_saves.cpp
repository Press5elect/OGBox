/*
 * OGBox - hakuX for PS5
 * Copyright (C) 2026 Press5elect
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Additional terms (GPL-3.0 section 7(b)): keep the attribution "OGBox by Press5elect"; see NOTICE.
 *
 * OGBox 0.1.53: the hard disk's saves and the save states (ogbox_saves.h).
 */
#include "ogbox_saves.h"

#include "ogbox_library.h"
#include "ogbox_save_sync.h"
#include "ogbox_storage.h"
#include "platform/ps5_bootlog.h"
#include "platform/vfs/ps5_vfs.h"

#include <random>
#include <algorithm>
#include <atomic>
#include <cctype>
#include <condition_variable>
#include <mutex>
#include <system_error>
#include <thread>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <dirent.h>
#include <fcntl.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

namespace ogbox {

namespace {

bool isDir(const std::string &p)
{
	struct stat st;
	return stat(p.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}

/* A child of dir by its name, case aside (the hard disk's names are the games' own spelling). */
std::string child(const std::string &dir, const char *name)
{
	if (DIR *d = opendir(dir.c_str())) {
		while (struct dirent *e = readdir(d)) {
			if (!strcasecmp(e->d_name, name)) {
				const std::string found = dir + "/" + e->d_name;
				closedir(d);
				return found;
			}
		}
		closedir(d);
	}
	return dir + "/" + name;
}

std::vector<std::string> listDir(const std::string &dir, bool dirs)
{
	std::vector<std::string> out;
	if (DIR *d = opendir(dir.c_str())) {
		while (struct dirent *e = readdir(d)) {
			if (e->d_name[0] == '.') {
				continue;
			}
			if (isDir(dir + "/" + e->d_name) == dirs) {
				out.push_back(e->d_name);
			}
		}
		closedir(d);
	}
	return out;
}

void treeInfo(const std::string &path, uint64_t &bytes, int64_t &mtime)
{
	struct stat st;
	if (lstat(path.c_str(), &st) != 0) {
		return;
	}
	mtime = std::max<int64_t>(mtime, static_cast<int64_t>(st.st_mtime));
	if (!S_ISDIR(st.st_mode)) {
		bytes += static_cast<uint64_t>(st.st_size);
		return;
	}
	if (DIR *d = opendir(path.c_str())) {
		while (struct dirent *e = readdir(d)) {
			if (!std::strcmp(e->d_name, ".") || !std::strcmp(e->d_name, "..")) {
				continue;
			}
			treeInfo(path + "/" + e->d_name, bytes, mtime);
		}
		closedir(d);
	}
}

bool removeTree(const std::string &path)
{
	struct stat st;
	if (lstat(path.c_str(), &st) != 0) {
		return errno == ENOENT;
	}
	if (!S_ISDIR(st.st_mode)) {
		return unlink(path.c_str()) == 0;
	}
	bool ok = true;
	if (DIR *d = opendir(path.c_str())) {
		while (struct dirent *e = readdir(d)) {
			if (!std::strcmp(e->d_name, ".") || !std::strcmp(e->d_name, "..")) {
				continue;
			}
			ok = removeTree(path + "/" + e->d_name) && ok;
		}
		closedir(d);
	}
	return rmdir(path.c_str()) == 0 && ok;
}

bool makeFolders(const std::string &path)
{
	for (size_t at = 1; at <= path.size(); at++) {
		if (at == path.size() || path[at] == '/') {
			const std::string part = path.substr(0, at);
			if (!isDir(part) && mkdir(part.c_str(), 0777) != 0 && errno != EEXIST) {
				return false;
			}
		}
	}
	return isDir(path);
}

bool copyFile(const std::string &from, const std::string &to, std::string &why)
{
	const int in = open(from.c_str(), O_RDONLY);
	if (in < 0) {
		why = from + ": " + std::strerror(errno);
		return false;
	}
	const int out = open(to.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0666);
	if (out < 0) {
		why = to + ": " + std::strerror(errno);
		close(in);
		return false;
	}
	char buf[1 << 16];
	bool ok = true;
	for (;;) {
		const ssize_t n = read(in, buf, sizeof(buf));
		if (n <= 0) {
			ok = n == 0;
			if (!ok) {
				why = from + ": " + std::strerror(errno);
			}
			break;
		}
		if (write(out, buf, static_cast<size_t>(n)) != n) {
			why = to + ": " + std::strerror(errno ? errno : ENOSPC);
			ok = false;
			break;
		}
	}
	close(in);
	/* on the drive before its place is taken and the copy it replaces deleted (as the data folder's move,
	 * ogbox_storage.cpp: a drive pulled just after had the only copy still in the console's memory) */
	if (ok && fsync(out) != 0 && errno != EINVAL && errno != ENOSYS && errno != EOPNOTSUPP) {
		why = to + ": " + std::strerror(errno);
		ok = false;
	}
	if (close(out) != 0 && ok) {
		why = to + ": " + std::strerror(errno);
		ok = false;
	}
	return ok;
}

bool copyTree(const std::string &from, const std::string &to, std::string &why)
{
	struct stat st;
	if (lstat(from.c_str(), &st) != 0) {
		why = from + ": " + std::strerror(errno);
		return false;
	}
	if (!S_ISDIR(st.st_mode)) {
		return copyFile(from, to, why);
	}
	if (!isDir(to) && mkdir(to.c_str(), 0777) != 0) {
		why = to + ": " + std::strerror(errno);
		return false;
	}
	bool ok = true;
	if (DIR *d = opendir(from.c_str())) {
		while (struct dirent *e = readdir(d)) {
			if (!std::strcmp(e->d_name, ".") || !std::strcmp(e->d_name, "..")) {
				continue;
			}
			if (!copyTree(from + "/" + e->d_name, to + "/" + e->d_name, why)) {
				ok = false;
				break;
			}
		}
		closedir(d);
	} else {
		/* a folder that can't be read is not an empty one (its copy took the save's place) */
		why = from + ": " + std::strerror(errno);
		ok = false;
	}
	return ok;
}

/* A value of an Xbox .xbx text file's bytes (UTF-16LE with its BOM, "Key=value" lines), as ASCII
 * (other characters '?'). */
std::string xbxValueOf(const std::string &raw, const char *key)
{
	std::string text;
	size_t i = raw.size() >= 2 && uint8_t(raw[0]) == 0xFF && uint8_t(raw[1]) == 0xFE ? 2 : 0;
	for (; i + 1 < raw.size(); i += 2) {
		const unsigned c = uint8_t(raw[i]) | uint8_t(raw[i + 1]) << 8;
		if (!c) {
			break;
		}
		text += c == '\r' || c == '\n' ? '\n' : c >= 0x20 && c < 0x7F ? static_cast<char>(c) : '?';
	}
	const size_t klen = std::strlen(key);
	size_t at = 0;
	while (at < text.size()) {
		size_t end = text.find('\n', at);
		if (end == std::string::npos) {
			end = text.size();
		}
		if (end - at > klen && !strncasecmp(text.c_str() + at, key, klen) && text[at + klen] == '=') {
			std::string v = text.substr(at + klen + 1, end - at - klen - 1);
			while (!v.empty() && (v.back() == ' ' || v.back() == '\t')) {
				v.pop_back();
			}
			return v;
		}
		at = end + 1;
	}
	return std::string();
}

/* The same of a file on the console (its first 4 KB). */
std::string xbxValue(const std::string &file, const char *key)
{
	FILE *f = std::fopen(file.c_str(), "rb");
	if (!f) {
		return std::string();
	}
	std::string raw(4096, '\0');
	raw.resize(std::fread(&raw[0], 1, raw.size(), f));
	std::fclose(f);
	return xbxValueOf(raw, key);
}

bool hexId(const std::string &s, uint32_t &id)
{
	if (s.size() != 8) {
		return false;
	}
	for (char c : s) {
		if (!std::isxdigit(static_cast<unsigned char>(c))) {
			return false;
		}
	}
	id = static_cast<uint32_t>(std::strtoul(s.c_str(), nullptr, 16));
	return true;
}

std::string gameName(uint32_t id, const std::string &meta)
{
	/* the game database's name first: TitleMeta.xbx holds what the game wrote there, its certificate's
	 * short label ("...-CT vs"), not the name the game list shows */
	if (const DiscRecord *r = GameDb::get().byTitle(id, std::string(), 1)) {
		return shortName(r->name);
	}
	if (!meta.empty()) {
		return meta;
	}
	char t[16];
	std::snprintf(t, sizeof(t), "%08X", id);
	return t;
}

HddSave readSave(const std::string &dir, const std::string &folder)
{
	HddSave s;
	s.folder = folder;
	s.path = dir + "/" + folder;
	s.name = xbxValue(child(s.path, "SaveMeta.xbx"), "Name");
	if (s.name.empty()) {
		s.name = folder;
	}
	treeInfo(s.path, s.bytes, s.mtime);
	return s;
}

std::string usersPartition(const std::string &hddRoot)
{
	return child(hddRoot, "Partition1");
}

} // namespace

std::vector<HddTitle> hddScan(const std::string &hddRoot)
{
	std::vector<HddTitle> titles;
	const std::string e = usersPartition(hddRoot);
	const std::string udata = child(e, "UDATA"), tdata = child(e, "TDATA");
	for (const std::string &idText : listDir(udata, true)) {
		HddTitle t;
		if (!hexId(idText, t.titleId)) {
			continue;
		}
		t.idText = idText;
		t.path = udata + "/" + idText;
		for (const std::string &folder : listDir(t.path, true)) {
			t.saves.push_back(readSave(t.path, folder));
			t.bytes += t.saves.back().bytes;
			t.mtime = std::max(t.mtime, t.saves.back().mtime);
		}
		std::sort(t.saves.begin(), t.saves.end(), [](const HddSave &a, const HddSave &b) { return a.mtime > b.mtime; });
		t.name = gameName(t.titleId, xbxValue(child(t.path, "TitleMeta.xbx"), "TitleName"));
		titles.push_back(t);
	}
	/* the games with data of their own but no save */
	for (const std::string &idText : listDir(tdata, true)) {
		uint32_t id = 0;
		if (!hexId(idText, id)) {
			continue;
		}
		auto it = std::find_if(titles.begin(), titles.end(), [&](const HddTitle &t) { return t.titleId == id; });
		uint64_t bytes = 0;
		int64_t mtime = 0;
		treeInfo(tdata + "/" + idText, bytes, mtime);
		if (it == titles.end()) {
			HddTitle t;
			t.titleId = id;
			t.idText = idText;
			t.path = udata + "/" + idText;
			t.name = gameName(id, std::string());
			t.mtime = mtime;
			t.dataBytes = bytes;
			titles.push_back(t);
		} else {
			it->dataBytes = bytes;
		}
	}
	/* no save and no data: the empty folders the Xbox's kernel makes for every XBE it starts (U: and
	 * T:), such as a disc's start program that only starts the game's own XBE; shown, they read as a
	 * second game beside the one with the saves */
	titles.erase(std::remove_if(titles.begin(), titles.end(),
		[](const HddTitle &t) { return t.saves.empty() && t.dataBytes == 0; }), titles.end());
	std::sort(titles.begin(), titles.end(), [](const HddTitle &a, const HddTitle &b) {
		return a.mtime != b.mtime ? a.mtime > b.mtime : strcasecmp(a.name.c_str(), b.name.c_str()) < 0;
	});
	return titles;
}

uint64_t hddCacheBytes(const std::string &hddRoot)
{
	uint64_t bytes = 0;
	int64_t mtime = 0;
	for (int p = 3; p <= 5; p++) {
		treeInfo(child(hddRoot, ("Partition" + std::to_string(p)).c_str()), bytes, mtime);
	}
	return bytes;
}

uint64_t hddUsedBytes(const std::string &hddRoot)
{
	uint64_t bytes = 0;
	int64_t mtime = 0;
	treeInfo(usersPartition(hddRoot), bytes, mtime);
	return bytes;
}

std::vector<SavePlace> savePlaces()
{
	std::vector<SavePlace> out;
	out.push_back({ "This console (" + storageRoot() + "/backups)", storagePath("backups") + "/saves" });
	for (int i = 0; i < 8; i++) {
		const std::string usb = "/mnt/usb" + std::to_string(i);
		struct stat st, up;
		if (stat(usb.c_str(), &st) == 0 && S_ISDIR(st.st_mode) && stat("/mnt", &up) == 0 && st.st_dev != up.st_dev) {
			out.push_back({ "USB drive " + std::to_string(i), usb + "/OGBox/saves" });
		}
	}
	return out;
}

std::vector<SaveCopy> saveCopiesIn(const std::string &placePath, const std::string &hddRoot)
{
	std::vector<SaveCopy> out;
	std::vector<std::string> roots = { placePath };
	const std::string udata = child(placePath, "UDATA");
	if (isDir(udata)) {
		roots.push_back(udata);   // UDATA/<title ID>/<save>, as other tools copy saves out
	}
	const std::string hddUdata = child(usersPartition(hddRoot), "UDATA");
	for (const std::string &root : roots) {
		for (const std::string &idText : listDir(root, true)) {
			uint32_t id = 0;
			if (!hexId(idText, id)) {
				continue;
			}
			const std::string dir = root + "/" + idText;
			for (const std::string &folder : listDir(dir, true)) {
				const HddSave s = readSave(dir, folder);
				SaveCopy c;
				c.titleId = id;
				c.idText = idText;
				c.folder = folder;
				c.name = gameName(id, xbxValue(child(dir, "TitleMeta.xbx"), "TitleName")) + ": " + s.name;
				c.path = s.path;
				c.bytes = s.bytes;
				c.mtime = s.mtime;
				c.onDisk = isDir(child(child(hddUdata, idText.c_str()), folder.c_str()));
				out.push_back(c);
			}
		}
	}
	std::sort(out.begin(), out.end(), [](const SaveCopy &a, const SaveCopy &b) { return a.mtime > b.mtime; });
	return out;
}

bool hddDeleteSave(const HddSave &save, std::string &why)
{
	if (!removeTree(save.path)) {
		why = save.path + ": " + std::strerror(errno);
		return false;
	}
	return true;
}

bool hddDeleteTitle(const HddTitle &title, bool saves, bool data, const std::string &hddRoot, std::string &why)
{
	bool ok = true;
	if (saves && !removeTree(title.path)) {
		why = title.path + ": " + std::strerror(errno);
		ok = false;
	}
	if (data) {
		const std::string tdata = child(child(usersPartition(hddRoot), "TDATA"), title.idText.c_str());
		if (!removeTree(tdata)) {
			why = tdata + ": " + std::strerror(errno);
			ok = false;
		}
	}
	return ok;
}

bool hddClearCaches(const std::string &hddRoot, std::string &why)
{
	bool ok = true;
	for (int p = 3; p <= 5; p++) {
		const std::string part = child(hddRoot, ("Partition" + std::to_string(p)).c_str());
		for (const std::string &name : listDir(part, true)) {
			ok = removeTree(part + "/" + name) && ok;
		}
		for (const std::string &name : listDir(part, false)) {
			ok = removeTree(part + "/" + name) && ok;
		}
	}
	if (!ok) {
		why = std::string("not everything could be deleted: ") + std::strerror(errno);
	}
	return ok;
}

bool hddExportSave(const HddTitle &title, const HddSave &save, const std::string &placePath, std::string &why)
{
	const std::string dir = placePath + "/" + title.idText;
	if (!makeFolders(dir)) {
		why = dir + ": " + std::strerror(errno);
		return false;
	}
	/* the game's name with it (TitleMeta.xbx), for whoever brings it in */
	const std::string meta = child(title.path, "TitleMeta.xbx");
	struct stat st;
	if (stat(meta.c_str(), &st) == 0) {
		std::string ignored;
		copyFile(meta, dir + "/TitleMeta.xbx", ignored);
	}
	/* 1.0.4: copied beside its place first, as an import is (1.0.3): the drive filling half-way took the
	 * backup made before and left half a save in its place */
	/* The new copy and the backup it replaces wait under names starting with a dot (the list of backups
	 * passes them over: "<save>.new" showed as a save of its own); the old backup is put aside, not deleted,
	 * until the new one is in its place, and put back when an export stopped between the two. */
	const std::string to = dir + "/" + save.folder, fresh = dir + "/." + save.folder + ".new", old = dir + "/." + save.folder + ".old";
	if (!isDir(to) && isDir(old) && std::rename(old.c_str(), to.c_str()) == 0) {
		pshakux_log("saves: %s put back from where an export that stopped put it aside", to.c_str());
	}
	removeTree(fresh);
	if (!copyTree(save.path, fresh, why)) {
		removeTree(fresh);
		return false;
	}
	removeTree(old);
	const bool had = isDir(to);
	if (had && std::rename(to.c_str(), old.c_str()) != 0) {
		why = to + ": " + std::strerror(errno);
		removeTree(fresh);
		return false;
	}
	if (std::rename(fresh.c_str(), to.c_str()) != 0) {
		why = to + ": " + std::strerror(errno);
		if (had) {
			std::rename(old.c_str(), to.c_str());   // the backup that was there, back
		}
		removeTree(fresh);
		return false;
	}
	removeTree(old);
	return true;
}

bool hddImportSave(const SaveCopy &copy, const std::string &hddRoot, bool overwrite, std::string &why)
{
	const std::string udata = child(usersPartition(hddRoot), "UDATA");
	const std::string dir = child(udata, copy.idText.c_str());
	if (!makeFolders(dir)) {
		why = dir + ": " + std::strerror(errno);
		return false;
	}
	const std::string to = child(dir, copy.folder.c_str());
	/* 1.0.3: the save that was there is put aside beside the hard disk's drives under its own names (a
	 * fixed name for every save was deleted by the next import of any save, with the only copy in it
	 * when an import was cut between its renames): one an import left there is put back when the save
	 * isn't in its place, deleted only when that import put its copy in place (<save>.placed), and
	 * otherwise kept (a game may have made the save again meanwhile) */
	const std::string asideDir = hddRoot + "/.ogbox-import-aside/" + dir.substr(dir.find_last_of('/') + 1);
	const std::string old = asideDir + "/" + to.substr(to.find_last_of('/') + 1), placed = old + ".placed";
	struct stat st;
	if (isDir(old)) {
		if (!isDir(to)) {
			if (rename(old.c_str(), to.c_str()) != 0) {
				why = to + ": what an earlier import put aside can't be put back: " + std::strerror(errno);
				return false;
			}
			pshakux_log("saves: %s put back from where an import that stopped put it aside", to.c_str());
		} else if (stat(placed.c_str(), &st) == 0) {
			removeTree(old);   // (what replaced it is there whole; the mark stays till it is gone)
		} else {
			const std::string kept = old + ".kept-" + std::to_string(static_cast<long long>(time(nullptr)));
			if (rename(old.c_str(), kept.c_str()) != 0) {
				why = old + ": " + std::strerror(errno);
				return false;
			}
			pshakux_log("saves: what an import that stopped put aside is kept in %s", kept.c_str());
		}
	}
	if (!isDir(old)) {
		unlink(placed.c_str());
	}
	const bool had = isDir(to);
	if (had && !overwrite) {
		why = "the hard disk has that save already";
		return false;
	}
	/* the game's name file, when the hard disk has none for the game yet */
	const std::string meta = child(dir, "TitleMeta.xbx");
	const std::string from = copy.path.substr(0, copy.path.find_last_of('/'));
	if (stat(meta.c_str(), &st) != 0 && stat((from + "/TitleMeta.xbx").c_str(), &st) == 0) {
		std::string ignored;
		copyFile(from + "/TitleMeta.xbx", meta, ignored);
	}
	/* 1.0.3: copied beside the hard disk's drives first (no Xbox drive: no game sees it half made),
	 * then put in the save's place; the save that was there is deleted only once the copy is in it
	 * (it was deleted first, and a copy that failed lost it) */
	const std::string fresh = hddRoot + "/.ogbox-import";
	removeTree(fresh);
	if (!copyTree(copy.path, fresh, why)) {
		removeTree(fresh);
		return false;
	}
	if (had && !makeFolders(asideDir)) {
		why = asideDir + ": " + std::strerror(errno);
		removeTree(fresh);
		return false;
	}
	if (had && rename(to.c_str(), old.c_str()) != 0) {
		why = to + ": " + std::strerror(errno);
		removeTree(fresh);
		return false;
	}
	if (rename(fresh.c_str(), to.c_str()) != 0) {
		why = to + ": " + std::strerror(errno);
		if (had) {
			rename(old.c_str(), to.c_str());
		}
		removeTree(fresh);
		return false;
	}
	if (had) {
		const int fd = open(placed.c_str(), O_WRONLY | O_CREAT, 0666);   // (what is aside: safe to delete)
		if (fd >= 0) {
			close(fd);
			if (removeTree(old)) {
				unlink(placed.c_str());
			}
		}
	}
	return true;
}

/* ---- 0.0.8: the save sync's file access and its job ---- */

namespace {

bool remotePath(const std::string &p)
{
	return ps5vfs_is_virtual(p.c_str()) != 0;
}

bool syncList(const std::string &folder, std::vector<savesync::Entry> *out)
{
	if (remotePath(folder)) {
		ps5vfs_dir *d = ps5vfs_opendir(folder.c_str());
		if (!d) {
			return false;
		}
		ps5vfs_dirent e;
		int got = 0;
		while ((got = ps5vfs_readdir(d, &e)) == 1) {
			if (std::strcmp(e.name, ".") && std::strcmp(e.name, "..")) {
				out->push_back({ e.name, e.is_directory != 0, e.size > 0 ? static_cast<uint64_t>(e.size) : 0, e.mtime });
			}
		}
		ps5vfs_closedir(d);
		if (got < 0) {   // (1.0.3: cut short)
			out->clear();
			return false;
		}
		return true;
	}
	DIR *d = opendir(folder.c_str());
	if (!d) {
		return false;
	}
	/* 1.0.3: a file a write stopped between its renames left aside (.<name>.old, with no <name>) is put
	 * back before it is listed (the sync skips hidden names: it took the save for deleted here, and
	 * deleted it on the other side) */
	std::vector<std::string> aside;
	while (struct dirent *e = readdir(d)) {
		const size_t n = std::strlen(e->d_name);
		if (n > 5 && e->d_name[0] == '.' && !std::strcmp(e->d_name + n - 4, ".old")) {
			aside.emplace_back(e->d_name);
		}
	}
	for (const std::string &name : aside) {
		const std::string was = folder + "/" + name.substr(1, name.size() - 5);
		struct stat st;
		if (lstat(was.c_str(), &st) != 0 && errno == ENOENT && stat((folder + "/" + name).c_str(), &st) == 0 && S_ISREG(st.st_mode)) {
			rename((folder + "/" + name).c_str(), was.c_str());
		}
	}
	rewinddir(d);
	/* 1.0.3 (after Crux2's backup listing): a listing cut short by a read error is no listing (the
	 * sync takes what isn't listed for not there) */
	int error = 0;
	for (;;) {
		errno = 0;
		struct dirent *e = readdir(d);
		if (!e) {
			error = errno;
			break;
		}
		if (!std::strcmp(e->d_name, ".") || !std::strcmp(e->d_name, "..")) {
			continue;
		}
		struct stat st;
		if (stat((folder + "/" + e->d_name).c_str(), &st) == 0) {
			out->push_back({ e->d_name, S_ISDIR(st.st_mode), S_ISREG(st.st_mode) ? static_cast<uint64_t>(st.st_size) : 0,
				static_cast<int64_t>(st.st_mtime) });
		} else if (errno != ENOENT) {   // (one gone meanwhile is no failure)
			error = errno;
			break;
		}
	}
	closedir(d);
	if (error) {
		out->clear();
		return false;
	}
	return true;
}

bool syncRead(const std::string &path, std::string *data)
{
	const bool remote = remotePath(path);
	FILE *f = remote ? ps5vfs_fopen(path.c_str(), "rb") : std::fopen(path.c_str(), "rb");
	if (!f) {
		return false;
	}
	data->clear();
	char buf[1 << 16];
	for (;;) {
		const size_t n = remote ? ps5vfs_fread(buf, 1, sizeof(buf), f) : std::fread(buf, 1, sizeof(buf), f);
		if (!n) {
			break;
		}
		data->append(buf, n);
	}
	const bool ok = remote ? !ps5vfs_ferror(f) : !std::ferror(f);
	remote ? ps5vfs_fclose(f) : std::fclose(f);
	return ok;
}

/* whole: a share's beside its place first (ps5vfs_store); the console's in a hidden file beside it,
 * then moved there (a save is never half written on the hard disk). 1.0.3 (after Crux2's WriteFile):
 * never renamed onto the old file (on an exFAT drive, a USB drive's, a rename onto a file can report
 * success and keep the old one): the old one is put aside, the new one in its place and checked
 * there, and only then the old one deleted; one a stop left aside is put back by the next write. */
bool syncWrite(const std::string &path, const std::string &data)
{
	if (remotePath(path)) {
		return ps5vfs_store(path.c_str(), data.data(), data.size()) == 0;
	}
	const size_t slash = path.find_last_of('/');
	const std::string base = slash == std::string::npos ? "." + path : path.substr(0, slash + 1) + "." + path.substr(slash + 1);
	const std::string tmp = base + ".part", old = base + ".old";
	const auto sizeOf = [](const std::string &file, off_t *size) {
		struct stat st;
		if (stat(file.c_str(), &st) != 0 || !S_ISREG(st.st_mode)) {
			return false;
		}
		*size = st.st_size;
		return true;
	};
	off_t size = 0;
	if (!sizeOf(path, &size) && sizeOf(old, &size)) {
		rename(old.c_str(), path.c_str());   // what a write stopped between its renames left
	}
	FILE *f = std::fopen(tmp.c_str(), "wb");
	if (!f) {
		return false;
	}
	bool ok = std::fwrite(data.data(), 1, data.size(), f) == data.size();
	ok = std::fflush(f) == 0 && ok;
	ok = fsync(fileno(f)) == 0 && ok;
	ok = std::fclose(f) == 0 && ok;
	ok = ok && sizeOf(tmp, &size) && static_cast<uint64_t>(size) == data.size();
	if (!ok) {
		unlink(tmp.c_str());
		return false;
	}
	off_t was = 0, moved = 0;
	const bool had = sizeOf(path, &was);
	if (had && ((unlink(old.c_str()) != 0 && errno != ENOENT) || rename(path.c_str(), old.c_str()) != 0 || sizeOf(path, &moved) ||
				   !sizeOf(old, &moved) || moved != was)) {
		if (!sizeOf(path, &moved)) {
			rename(old.c_str(), path.c_str());
		}
		unlink(tmp.c_str());
		return false;
	}
	off_t placed = 0;
	const bool renamed = std::rename(tmp.c_str(), path.c_str()) == 0;
	if (!renamed || sizeOf(tmp, &placed) || !sizeOf(path, &placed) || static_cast<uint64_t>(placed) != data.size()) {
		if (had) {
			if (renamed) {
				unlink(path.c_str());
			}
			rename(old.c_str(), path.c_str());
		}
		unlink(tmp.c_str());
		return false;
	}
	if (had) {
		unlink(old.c_str());
	}
	return true;
}

bool syncMakeFolder(const std::string &folder)
{
	return remotePath(folder) ? ps5vfs_make_folders(folder.c_str()) == 0 : makeFolders(folder);
}

bool syncRemove(const std::string &path)
{
	return remotePath(path) ? ps5vfs_remove(path.c_str(), 0) == 0 : unlink(path.c_str()) == 0;
}

std::atomic<bool> g_syncStop{ false };
std::mutex g_syncMutex;
std::condition_variable g_syncEnded;
bool g_syncRunning = false;   // (g_syncMutex)

bool usbPlugged(const std::string &usb)
{
	struct stat st, up;
	return stat(usb.c_str(), &st) == 0 && S_ISDIR(st.st_mode) && stat("/mnt", &up) == 0 && st.st_dev != up.st_dev;
}

} // namespace

std::vector<SyncPlace> syncPlaces()
{
	std::vector<SyncPlace> out;
	for (unsigned i = 0; const char *mp = ps5vfs_mount_point(i); i++) {
		const std::string m = mp;
		const size_t slash = m.find_last_of('/');
		if (m.rfind("/smb/", 0) == 0 || m.rfind("/nfs/", 0) == 0) {
			out.push_back({ m.substr(slash + 1), m });
		} else if (m.rfind("/mnt/usb", 0) == 0) {
			out.push_back({ "USB drive " + m.substr(8), m });   // (a drive served through the console's FTP)
		}
	}
	for (int i = 0; i < 8; i++) {
		const std::string usb = "/mnt/usb" + std::to_string(i);
		const bool listed = std::any_of(out.begin(), out.end(), [&](const SyncPlace &p) { return p.path == usb; });
		if (!listed && usbPlugged(usb)) {
			out.push_back({ "USB drive " + std::to_string(i), usb });
		}
	}
	return out;
}

std::string syncPlaceName(const std::string &path)
{
	for (const SyncPlace &p : syncPlaces()) {
		if (p.path == path) {
			return p.name;
		}
	}
	return std::string();
}

bool saveSyncRunning()
{
	std::lock_guard<std::mutex> lock(g_syncMutex);
	return g_syncRunning;
}

void saveSyncAskStop()
{
	std::lock_guard<std::mutex> lock(g_syncMutex);
	if (g_syncRunning && !g_syncStop) {
		g_syncStop = true;
		pshakux_log("save sync: asked to stop (OGBox closes or starts again): it stops after the save it is copying");
	}
}

void saveSyncFinish()
{
	std::unique_lock<std::mutex> lock(g_syncMutex);
	if (!g_syncRunning) {
		return;
	}
	g_syncStop = true;
	pshakux_log("save sync: a game starts: the sync stops after the save it is copying");
	g_syncEnded.wait(lock, [] { return !g_syncRunning; });
}

namespace {

/* The two sides of a sync with a place, and the list of what each had at its last sync. */
savesync::Folders syncFolders(const std::string &hddRoot, const SyncPlace &place)
{
	savesync::Folders folders;
	folders.here = child(usersPartition(hddRoot), "UDATA");
	folders.there = place.path + "/OGBox/Saves/UDATA";
	folders.olderHere = storagePath("backups") + "/older saves";
	folders.olderThere = place.path + "/OGBox/Saves/.older";
	return folders;
}

/* what each side was after the last sync with this place, in a list of the console's own */
std::string recordsPath(const SyncPlace &place)
{
	uint32_t hash = 2166136261u;
	for (const unsigned char c : place.path) {
		hash = (hash ^ c) * 16777619u;
	}
	char name[48];
	std::snprintf(name, sizeof(name), "/save-sync-%08x.txt", hash);
	const std::string cache = storagePath("cache");
	makeFolders(cache);
	return cache + name;
}

bool syncRemoveFolder(const std::string &folder)
{
	return remotePath(folder) ? ps5vfs_remove(folder.c_str(), 1) == 0 : rmdir(folder.c_str()) == 0;
}

savesync::Io syncIo(const std::string &list)
{
	savesync::Io io;
	io.list = syncList;
	io.read = syncRead;
	io.write = syncWrite;
	io.makeFolder = syncMakeFolder;
	io.remove = syncRemove;
	io.removeFolder = syncRemoveFolder;
	io.stop = [] { return g_syncStop.load(); };
	io.persist = [list](const std::string &records) { syncWrite(list, records); };
	return io;
}

/* A job with the place (a sync, a listing, a deletion) on a thread of its own, one at a time; what
 * it returns is called once the next one can start (its done: the menu may start another then). */
bool startSyncJob(std::function<std::function<void()>()> job)
{
	if (StorageMove::get().progress().running) {   // 1.0.3: the hard disk and the sync's list are being moved
		pshakux_log("save sync: not started: the data folder is being moved");
		return false;
	}
	{
		std::lock_guard<std::mutex> lock(g_syncMutex);
		if (g_syncRunning) {
			return false;
		}
		g_syncRunning = true;
		g_syncStop = false;
	}
	try {
		std::thread([job] {
			const std::function<void()> then = job();
			{
				std::lock_guard<std::mutex> lock(g_syncMutex);
				g_syncRunning = false;
			}
			g_syncEnded.notify_all();
			if (then) {
				then();
			}
		}).detach();
	} catch (const std::system_error &) {   // 1.0.3: no thread: not running (it showed running for good)
		{
			std::lock_guard<std::mutex> lock(g_syncMutex);
			g_syncRunning = false;
		}
		g_syncEnded.notify_all();
		pshakux_log("save sync: not started: no thread for it");
		return false;
	}
	return true;
}

} // namespace

bool startSaveSync(const std::string &hddRoot, const SyncPlace &place, std::function<void(const SyncOutcome &)> done)
{
	return startSyncJob([hddRoot, place, done] {
		const savesync::Folders folders = syncFolders(hddRoot, place);
		const std::string list = recordsPath(place);
		std::string text;
		syncRead(list, &text);
		savesync::Records records = savesync::parseRecords(text);
		/* 1.0.4: the place known by a mark of its own, not by its path: another USB drive in the same
		 * port, or shares mounted in another order, had this list taken for theirs, and their saves
		 * brought over the console's. A place that isn't the list's: synced as one never synced
		 * (the same files remembered, different ones: the newer kept, the other put away). */
		{
			const std::string markThere = place.path + "/OGBox/Saves/.place", markHere = list + ".place";
			std::string there, here;
			syncRead(markThere, &there);
			syncRead(markHere, &here);
			const auto word = [](std::string v) {
				while (!v.empty() && (v.back() == '\n' || v.back() == '\r' || v.back() == ' ')) {
					v.pop_back();
				}
				return v;
			};
			there = word(there);
			here = word(here);
			if (!here.empty() && there != here) {
				pshakux_log("save sync: %s is not the place this list was made with (%s, not %s): synced as a new place",
					place.name.c_str(), there.empty() ? "no mark" : there.c_str(), here.c_str());
				records.clear();
			}
			if (there.empty()) {
				char id[40];
				std::random_device rd;
				std::snprintf(id, sizeof(id), "%08lx%08x", static_cast<unsigned long>(std::time(nullptr)), static_cast<unsigned>(rd()));
				there = id;
				syncMakeFolder(place.path + "/OGBox");
				syncMakeFolder(place.path + "/OGBox/Saves");
				if (!syncWrite(markThere, there + "\n")) {
					there.clear();   // (it can't be marked: its path alone, as before)
				}
			}
			if (there != here) {
				if (there.empty()) {
					syncRemove(markHere);
				} else {
					syncWrite(markHere, there + "\n");
				}
			}
		}
		const savesync::Io io = syncIo(list);
		pshakux_log("save sync: %s with %s", folders.here.c_str(), folders.there.c_str());
		const savesync::Result r = savesync::sync(io, folders, &records, std::time(nullptr));
		for (const std::string &line : r.lines) {
			pshakux_log("save sync: %s", line.c_str());
		}
		const std::string summary = savesync::summary(r, place.name);
		pshakux_log("save sync: %s (%d unchanged)", summary.c_str(), r.unchanged);
		const SyncOutcome o{ summary, r.listed && !r.hereFailed, r.sent, r.brought, r.failed };
		return std::function<void()>([done, o] {
			if (done) {
				done(o);
			}
		});
	});
}

bool startPlaceScan(const std::string &hddRoot, const SyncPlace &place, std::function<void(const PlaceSaves &)> done)
{
	return startSyncJob([hddRoot, place, done] {
		const savesync::Folders folders = syncFolders(hddRoot, place);
		const savesync::Io io = syncIo(recordsPath(place));
		PlaceSaves out;
		std::vector<savesync::ThereTitle> there;
		out.listed = savesync::listThere(io, folders, &there);
		const auto metaValue = [](const std::string &path, const char *key) {
			std::string raw;
			if (path.empty() || !syncRead(path, &raw)) {
				return std::string();
			}
			raw.resize(std::min<size_t>(raw.size(), 4096));
			return xbxValueOf(raw, key);
		};
		for (const savesync::ThereTitle &tt : there) {
			HddTitle t;
			if (!hexId(tt.folder, t.titleId)) {
				continue;
			}
			t.idText = tt.folder;
			t.path = folders.there + "/" + tt.folder;
			t.alsoHere = tt.here;
			t.name = gameName(t.titleId, metaValue(tt.meta, "TitleName"));
			for (const savesync::ThereSave &ts : tt.saves) {
				HddSave s;
				s.folder = ts.name;
				s.path = t.path + "/" + ts.name;
				s.name = metaValue(ts.meta, "Name");
				if (s.name.empty()) {
					s.name = ts.name;
				}
				s.bytes = ts.sig.bytes;
				s.mtime = ts.sig.mtime;
				s.alsoHere = ts.here;
				t.bytes += s.bytes;
				t.mtime = std::max(t.mtime, s.mtime);
				t.saves.push_back(s);
			}
			out.titles.push_back(t);
		}
		std::sort(out.titles.begin(), out.titles.end(), [](const HddTitle &a, const HddTitle &b) {
			return a.mtime != b.mtime ? a.mtime > b.mtime : strcasecmp(a.name.c_str(), b.name.c_str()) < 0;
		});
		pshakux_log("save sync: %s's saves: %s, %zu games", place.name.c_str(), out.listed ? "listed" : "it did not answer",
			out.titles.size());
		return std::function<void()>([done, out] {
			if (done) {
				done(out);
			}
		});
	});
}

bool startSaveDeletion(const std::string &hddRoot, const SyncPlace &place, const SaveDeletion &what,
	std::function<void(const DeletionOutcome &)> done)
{
	return startSyncJob([hddRoot, place, what, done] {
		const savesync::Folders folders = syncFolders(hddRoot, place);
		const std::string list = recordsPath(place);
		std::string text;
		syncRead(list, &text);
		savesync::Records records = savesync::parseRecords(text);
		const savesync::Io io = syncIo(list);
		const savesync::Removal r = savesync::remove(io, folders, &records, what.idText, what.folder, what.here, what.there);
		const std::string where = what.here && what.there ? "here and on " + place.name : what.there ? "on " + place.name : "here";
		DeletionOutcome o;
		o.ok = r.listed && r.ok;
		if (!r.listed) {
			o.message = "Not deleted: " + (r.why == "the place did not answer" ? place.name + " did not answer" : r.why) + ".";
		} else if (!r.ok) {
			o.message = "Not all deleted: " + r.why + ".";
		} else {
			o.message = (what.folder.empty() ? "Its saves are deleted " : "The save is deleted ") + where + ".";
		}
		pshakux_log("save sync: delete %s/%s (%s) %s: %s%s%s", what.idText.c_str(), what.folder.empty() ? "*" : what.folder.c_str(),
			what.label.c_str(), where.c_str(), o.ok ? "done" : "failed", r.why.empty() ? "" : ": ", r.why.c_str());
		return std::function<void()>([done, o] {
			if (done) {
				done(o);
			}
		});
	});
}

std::string bytesText(uint64_t bytes)
{
	char t[32];
	if (bytes >= (uint64_t(1) << 30)) {
		std::snprintf(t, sizeof(t), "%.2f GB", double(bytes) / double(uint64_t(1) << 30));
	} else if (bytes >= (uint64_t(1) << 20)) {
		std::snprintf(t, sizeof(t), "%.1f MB", double(bytes) / double(1 << 20));
	} else if (bytes >= 10240) {
		std::snprintf(t, sizeof(t), "%.0f KB", double(bytes) / 1024.0);
	} else {
		std::snprintf(t, sizeof(t), "%.1f KB", double(bytes) / 1024.0);
	}
	return t;
}

std::string dateText(int64_t mtime)
{
	if (mtime <= 0) {
		return std::string();
	}
	const time_t t = static_cast<time_t>(mtime);
	struct tm lt {};
	localtime_r(&t, &lt);
	char text[32];
	std::strftime(text, sizeof(text), "%d %b %Y %H:%M", &lt);
	return text;
}

std::string stateFolder(const std::string &gameKey)
{
	return storagePath("states") + "/" + gameKey;
}

StateSlot stateSlot(const std::string &gameKey, int slot)
{
	StateSlot s;
	s.slot = slot;
	const std::string base = stateFolder(gameKey) + (slot == kQuitSlot ? std::string("/quit") : "/slot" + std::to_string(slot));
	s.path = base + ".state";
	s.thumb = base + ".bmp";
	struct stat st;
	if (stat(s.path.c_str(), &st) == 0 && st.st_size > 0) {
		s.used = true;
		s.mtime = static_cast<int64_t>(st.st_mtime);
	}
	return s;
}

} // namespace ogbox
