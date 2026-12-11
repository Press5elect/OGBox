/*
 * OGBox - hakuX for PS5
 * Copyright (C) 2026 Press5elect
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Additional terms (GPL-3.0 section 7(b)): keep the attribution "OGBox by Press5elect"; see NOTICE.
 *
 * OGBox 0.1.48: the data folder (ogbox_storage.h).
 */
#include "ogbox_storage.h"

#include <cerrno>
#include <climits>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <dirent.h>
#include <fcntl.h>
#include <set>
#include <sys/stat.h>
#include <sys/time.h>
#include <thread>
#include <unistd.h>
#if defined(__PROSPERO__)
#include <sys/param.h>
#include <sys/mount.h>
#else
#include <sys/statvfs.h>
#endif

#include "platform/ps5_bootlog.h"
#include "platform/ps5_broker.h"

namespace ogbox {

namespace {

#ifndef OGBOX_STORAGE_FILE
#define OGBOX_STORAGE_FILE "/data/ogbox/storage.txt"
#endif
constexpr const char *kStorageFile = OGBOX_STORAGE_FILE;

std::mutex g_rootMutex;
std::string g_root;          // read once, then as set
bool g_rootRead{ false };

/* 1.1.1: the move's journal, beside the note: "from", "to", then a line for each step taken that only
 * a rename did ("rename <part>"; "aside <part> <path>": the new folder's own copy put aside first).
 * Written and flushed before the step. */
std::string journalPath()
{
	return std::string(kStorageFile) + ".moving";
}

bool journalAdd(const std::string &line, bool fresh)
{
	const int fd = open(journalPath().c_str(), O_WRONLY | O_CREAT | (fresh ? O_TRUNC : O_APPEND), 0666);
	if (fd < 0) {
		return false;
	}
	const std::string text = line + "\n";
	const bool ok = write(fd, text.data(), text.size()) == static_cast<ssize_t>(text.size()) && fsync(fd) == 0;
	close(fd);
	return ok;
}

std::string trim(const std::string &s)
{
	const size_t a = s.find_first_not_of(" \t\r\n");
	const size_t b = s.find_last_not_of(" \t\r\n");
	return a == std::string::npos ? std::string() : s.substr(a, b - a + 1);
}

bool isDir(const std::string &path)
{
	struct stat st;
	return stat(path.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}

/* A drive plugged in at a mount folder: another device than the folder above it. */
bool mounted(const std::string &path)
{
	struct stat st, up;
	return stat(path.c_str(), &st) == 0 && S_ISDIR(st.st_mode) && stat((path + "/..").c_str(), &up) == 0 &&
		st.st_dev != up.st_dev;
}

bool makeFolders(const std::string &path)
{
	if (path.empty()) {
		return false;
	}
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

uint64_t treeBytes(const std::string &path)
{
	struct stat st;
	if (lstat(path.c_str(), &st) != 0) {
		return 0;
	}
	if (!S_ISDIR(st.st_mode)) {
		return S_ISREG(st.st_mode) ? static_cast<uint64_t>(st.st_size) : 0;   // (what the move copies)
	}
	uint64_t total = 0;
	if (DIR *dir = opendir(path.c_str())) {
		while (struct dirent *e = readdir(dir)) {
			if (!std::strcmp(e->d_name, ".") || !std::strcmp(e->d_name, "..")) {
				continue;
			}
			total += treeBytes(path + "/" + e->d_name);
		}
		closedir(dir);
	}
	return total;
}

/* The folder the note's path names, from its text (its first line that is a path). */
std::string noteRoot(FILE *f)
{
	std::string root;
	char line[1024];
	while (std::fgets(line, sizeof(line), f)) {
		const std::string t = trim(line);
		if (!t.empty() && t[0] == '/') {
			root = t;
			break;
		}
	}
	while (root.size() > 1 && root.back() == '/') {
		root.pop_back();
	}
	return root;
}

/* 1.0.3: a path the note can't give back as it is (spaces around it, a line break in it): refused
 * before anything is written or moved */
bool notedBadly(const std::string &path, std::string &why)
{
	if (trim(path) != path || path.find_first_of("\r\n") != std::string::npos) {
		why = "its name begins or ends with a space or holds a line break";
		return true;
	}
	return false;
}

} // namespace

std::string storageRoot()
{
	std::lock_guard<std::mutex> lock(g_rootMutex);
	if (!g_rootRead) {
		g_rootRead = true;
		finishStorageMove();   // (before the note is read: it may put a part back)
		g_root = kConfigRoot;
		if (FILE *f = std::fopen(kStorageFile, "r")) {
			const std::string noted = noteRoot(f);
			std::fclose(f);
			if (!noted.empty()) {
				g_root = noted;
			}
		}
	}
	return g_root;
}

bool storageChosen()
{
	struct stat st;
	return stat(kStorageFile, &st) == 0;
}

bool setStorageRoot(const std::string &path, std::string &why)
{
	if (notedBadly(path, why) || !writableFolder(path, why)) {
		return false;
	}
	const std::string note = kStorageFile;
	mkdir(note.substr(0, note.find_last_of('/')).c_str(), 0777);   // (kConfigRoot)
	/* the note as it was, put back if the new one doesn't read back */
	std::string before;
	bool hadNote = false;
	if (FILE *f = std::fopen(note.c_str(), "rb")) {
		char buf[4096];
		size_t n;
		while ((n = std::fread(buf, 1, sizeof(buf), f)) > 0) {
			before.append(buf, n);
		}
		hadNote = !std::ferror(f);
		std::fclose(f);
		if (!hadNote) {
			why = std::string("its note can't be read: ") + std::strerror(errno ? errno : EIO);
			return false;
		}
	} else if (errno != ENOENT) {
		why = std::string("its note can't be read: ") + std::strerror(errno);
		return false;
	}
	/* 1.0.3: written beside it, flushed, put in its place and read back: a move deletes the old copy
	 * only once the note names the new folder (a note left half written named no folder, and the
	 * next start used /data/ogbox with the data deleted from where it was) */
	const std::string text = "# OGBox's data folder: the Xbox hard disk, the caches, the covers, the screenshots.\n"
		"# Chosen at OGBox's first start; change it in Settings > Storage, which moves the data too.\n" + path + "\n";
	const std::string tmp = note + ".new";
	const auto place = [&](const std::string &body) {
		const int fd = open(tmp.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0666);
		if (fd < 0) {
			return false;
		}
		size_t at = 0;
		while (at < body.size()) {
			const ssize_t w = write(fd, body.data() + at, body.size() - at);
			if (w <= 0) {
				break;
			}
			at += static_cast<size_t>(w);
		}
		bool ok = at == body.size();
		ok = fsync(fd) == 0 && ok;
		ok = close(fd) == 0 && ok;
		if (!ok || std::rename(tmp.c_str(), note.c_str()) != 0) {
			const int e = errno;
			unlink(tmp.c_str());
			errno = e;
			return false;
		}
		return true;
	};
	errno = 0;
	if (!place(text)) {
		why = std::string("its note can't be written: ") + std::strerror(errno ? errno : EIO);
		return false;
	}
	std::string noted;
	if (FILE *f = std::fopen(note.c_str(), "r")) {
		noted = noteRoot(f);
		std::fclose(f);
	}
	std::string want = path;
	while (want.size() > 1 && want.back() == '/') {
		want.pop_back();
	}
	if (noted != want) {
		/* the note as it was put back (the move puts the data back: the next start uses it where it was) */
		why = "its note can't be written: it doesn't read back";
		if (hadNote ? !place(before) : unlink(note.c_str()) != 0) {
			pshakux_log("storage: the note as it was can't be put back: %s", std::strerror(errno));
		}
		return false;
	}
	chmod(kStorageFile, 0666);
	{
		std::lock_guard<std::mutex> lock(g_rootMutex);
		g_root = want;
		g_rootRead = true;
	}
	pshakux_log("storage: the data folder is %s", path.c_str());
	return true;
}

std::string storagePath(const char *part)
{
	return storageRoot() + "/" + part;
}

const std::vector<const char *> &storageParts()
{
	/* 0.1.54: the save states, the saves copied out (0.1.53) and the trainers move with it too;
	 * 1.0.2: the texture packs and dumps, and the console dumps saves are re-signed with (ogbox_resign.h);
	 * 1.0.4: the player's own patches (core/ogbox_patches.h) */
	static const std::vector<const char *> parts = { "hdd", "cache", "covers", "shots", "states", "backups", "trainers", "textures",
		"console", "patches" };
	return parts;
}

std::string freeSpaceText(const std::string &path)
{
	uint64_t free = 0;
#if defined(__PROSPERO__)
	struct statfs s;
	if (statfs(path.c_str(), &s) != 0) {
		return std::string();
	}
	free = static_cast<uint64_t>(s.f_bavail) * static_cast<uint64_t>(s.f_bsize);
#else
	struct statvfs s;
	if (statvfs(path.c_str(), &s) != 0) {
		return std::string();
	}
	free = static_cast<uint64_t>(s.f_bavail) * static_cast<uint64_t>(s.f_frsize);
#endif
	char text[32];
	if (free >= (uint64_t(1) << 30)) {
		std::snprintf(text, sizeof(text), "%.0f GB free", double(free) / double(uint64_t(1) << 30));
	} else {
		std::snprintf(text, sizeof(text), "%.0f MB free", double(free) / double(1 << 20));
	}
	return text;
}

uint64_t storageBytes(const std::string &root)
{
	uint64_t total = 0;
	for (const char *part : storageParts()) {
		total += treeBytes(root + "/" + part);
	}
	return total;
}

bool writableFolder(const std::string &path, std::string &why)
{
	if (path.empty() || path[0] != '/') {
		why = "not a folder on the console";
		return false;
	}
	if (!makeFolders(path)) {
		why = std::string("it can't be made: ") + std::strerror(errno);
		return false;
	}
	const std::string probe = path + "/.ogbox-write-test";
	const int fd = open(probe.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0666);
	if (fd < 0) {
		why = std::string("OGBox can't write there: ") + std::strerror(errno);
		return false;
	}
	const bool wrote = write(fd, "ok", 2) == 2;
	close(fd);
	unlink(probe.c_str());
	if (!wrote) {
		why = "OGBox can't write there";
		return false;
	}
	return true;
}

std::vector<StoragePlace> storagePlaces()
{
	std::vector<StoragePlace> out;
	const auto add = [&](const std::string &name, const std::string &where, const std::string &probe, bool rec) {
		StoragePlace p;
		p.name = name;
		p.path = where;
		p.recommended = rec;
		p.note = freeSpaceText(probe);
		out.push_back(p);
	};
	/* 0.0.8: a USB drive first and recommended when one is plugged in: the Xbox hard disk and the caches
	 * are written to as games play, and the console holds a title's writes to its own storage to about
	 * 2 MiB/s after a burst of a few GiB (PS5_PayloadSDK platform/docs/PROBE.md, "Sustained writes"),
	 * which stalls the game; on a USB drive it doesn't (tested against the internal drive) */
	bool usbThere = false;
	for (int i = 0; i < 8; i++) {
		const std::string usb = "/mnt/usb" + std::to_string(i);
		if (mounted(usb)) {
			add("USB drive " + std::to_string(i), usb + "/OGBox", usb, !usbThere);
			usbThere = true;
		}
	}
	add("This console", std::string(kConfigRoot), "/data", !usbThere);
	add("This console, a folder of its own", "/data/OGBox", "/data", false);
	for (int i = 0; i < 2; i++) {
		const std::string ext = "/mnt/ext" + std::to_string(i);
		if (mounted(ext)) {
			add("Extended storage " + std::to_string(i), ext + "/OGBox", ext, false);
		}
	}
	return out;
}

// ---- the move ----------------------------------------------------------------------------------

namespace {

uint64_t nowNs()
{
	struct timespec t {};
	clock_gettime(CLOCK_MONOTONIC, &t);
	return static_cast<uint64_t>(t.tv_sec) * 1000000000ull + static_cast<uint64_t>(t.tv_nsec);
}

double mibPerSecond(uint64_t bytes, uint64_t ns)
{
	return ns ? double(bytes) / double(1 << 20) / (double(ns) / 1e9) : 0.0;
}

/* 1.0.4: the write broker (platform/ps5_broker.h), for a move onto the console's storage: the title's
 * own writes to /data are held back after a burst of about 1.3 GiB (the owner's console: 190 MiB/s,
 * then 32, 27, 12 MiB/s and less), the broker's, a process of its own, were not (about 200 MiB/s past
 * 2 GiB). It reads each file and writes its copy itself (COPY), so the bytes don't cross the
 * connection; started at the first file to copy, one for the move, told to quit at its end. */
struct MoveHelper {
	static constexpr int kHelloMs = 8000;      // the loader starts the payload: its first answer
	static constexpr int kReplyMs = 120000;    // a request's answer (a piece of 32 MiB from a slow drive)
	static constexpr int kSyncMs = 300000;     // a file's fsync
	static constexpr int kFinishMs = 60000;    // given up: its end (what it was sent carried out first)
	static constexpr uint64_t kPiece = 32ull << 20;   // a COPY: the progress moves a piece at a time

	StorageMove::HelperConnect connect;   // none: OGBox copies every file itself
	std::string root;                     // the PC test's: off the paths the broker is given
	bool wanted{ false };                 // the new folder is on the console's storage
	bool tried{ false };
	std::unique_ptr<ogbox::broker::Client> client;
	uint64_t bytes{ 0 }, ns{ 0 };         // what it copied, in how long (opening to closing)
	unsigned files{ 0 }, fellBack{ 0 };   // files it copied; files OGBox copied itself after all

	/* the path as the broker sees it; false: not one it takes */
	bool path(const std::string &local, std::string &out) const
	{
		out = !root.empty() && local.compare(0, root.size(), root) == 0 ? local.substr(root.size()) : local;
		return ::broker::path_allowed(out.data(), out.size());
	}

	/* started at the first file (a move that only renames needs none); false: OGBox copies */
	bool up()
	{
		if (!wanted) {
			if (!tried) {
				tried = true;
				pshakux_log("storage: not moving through the helper: %s; OGBox copies the files itself", connect ?
					"the new folder isn't on the console's storage (/data/)" : "none was given");
			}
			return false;
		}
		if (!tried) {
			tried = true;
			std::string launched, text;
			const int fd = connect(launched);
			if (fd < 0) {
				pshakux_log("storage: not moving through the helper: it could not be started: %s; OGBox copies the files itself",
					launched.c_str());
				return false;
			}
			client = std::make_unique<ogbox::broker::Client>(fd);
			client->timeout_ms = kReplyMs;
			uint32_t version = 0;
			const int e = client->Hello(text, version, kHelloMs);
			if (e != 0 || version != ::broker::kVersion) {
				pshakux_log("storage: not moving through the helper: %s; OGBox copies the files itself", e != 0 ?
					("it didn't answer (" + (e < 0 ? client->Error() : std::string(std::strerror(e))) + ")").c_str() :
					("it is of another version (" + std::to_string(version) + ")").c_str());
				client.reset();
				return false;
			}
			pshakux_log("storage: moving through the helper (%s; %s)", launched.c_str(), text.c_str());
		}
		return client != nullptr;
	}

	/* a request failed: the rest copied by OGBox; the broker ended first (what it was sent carried
	 * out), so nothing of it writes into a file OGBox copies again */
	void drop(const std::string &why)
	{
		pshakux_log("storage: the helper stops: %s; OGBox copies this file again and the rest itself", why.c_str());
		if (client && !client->Finish(kFinishMs)) {
			pshakux_log("storage: the helper didn't end within %d s", kFinishMs / 1000);
		}
		client.reset();
	}

	/* the move's end: told to quit */
	void end()
	{
		if (client) {
			const int e = client->Quit();
			if (e != 0) {
				pshakux_log("storage: the helper's quit: %s", e < 0 ? client->Error().c_str() : std::strerror(e));
			}
			client->Finish(kFinishMs);
			client.reset();
		}
	}

	std::string said(int e) const
	{
		if (e < 0) {
			return client ? client->Error() : std::string("no connection");
		}
		return e == ENOSYS ? std::string("this helper can't copy (ENOSYS: one from before)") : std::string(std::strerror(e));
	}
};

struct Copier {
	StorageMove::Progress *state{ nullptr };
	std::mutex *mutex{ nullptr };
	std::string error;
	uint64_t copied{ 0 };          // the bytes of the parts copied (what the old copy's deletion goes through)
	std::set<std::string> stayed;  // 1.0.4: files not at the new place, left in the old (removeTree)
	unsigned notCopied = 0;
	std::string notCopiedFirst;
	std::set<std::string> kept;    // 1.0.3: what isn't a file or a folder (a link made by hand): not copied, left where it was
	uint64_t left{ 0 };            // what of the old copy could not be deleted
	std::string leftFirst;
	MoveHelper *helper{ nullptr }; // 1.0.4
	uint64_t localBytes{ 0 }, localNs{ 0 };   // what OGBox copied itself, in how long
	unsigned localFiles{ 0 };

	void say(const std::string &file, uint64_t add)
	{
		std::lock_guard<std::mutex> lock(*mutex);
		state->bytes += add;
		if (!file.empty()) {
			state->current = file;
		}
	}

	/* what say() counted for a file taken back (it is copied again) */
	void unsay(uint64_t sub)
	{
		std::lock_guard<std::mutex> lock(*mutex);
		state->bytes -= sub;
	}

	/* 1.0.4: the file copied by the broker: opened there (the copy created or truncated), copied a
	 * piece at a time, synced and closed, its size checked here and its date set as copyFile's.
	 * false: not copied (counted back), with why; *dropped when the helper is to be given up. */
	bool helperFile(const std::string &from, const std::string &to, const std::string &shown, const struct stat &src,
		std::string &why, bool &dropped)
	{
		MoveHelper &h = *helper;
		ogbox::broker::Client &c = *h.client;
		std::string f, t;
		dropped = false;
		if (!h.path(from, f) || !h.path(to, t)) {
			why = "the helper doesn't take its path";
			return false;
		}
		dropped = true;
		const uint64_t began = nowNs(), size = static_cast<uint64_t>(src.st_size);
		uint32_t in = 0, out = 0;
		bool direct = false;
		int e = c.Open(f, ::broker::open_read, in, direct);
		if (e != 0) {
			why = "opening " + from + ": " + h.said(e);
			return false;
		}
		e = c.Open(t, ::broker::open_write | ::broker::open_create | ::broker::open_truncate | ::broker::open_direct, out, direct);
		if (e != 0) {
			why = "opening " + to + ": " + h.said(e);
			c.Close(in);
			return false;
		}
		say(shown, 0);
		uint64_t at = 0;
		while (e == 0 && at < size) {
			const uint64_t n = size - at < MoveHelper::kPiece ? size - at : MoveHelper::kPiece;
			uint64_t got = 0;
			e = c.Copy(in, at, out, at, n, got, MoveHelper::kReplyMs);
			if (e != 0) {
				why = "copying " + from + " at " + std::to_string(at) + ": " + h.said(e);
			} else if (got != n) {
				why = "copying " + from + ": it ended at " + std::to_string(at + got) + " of " + std::to_string(size) + " bytes";
				e = EIO;
			} else {
				at += got;
				say(std::string(), got);
				copied += got;
			}
		}
		if (e == 0 && (e = c.Sync(out, MoveHelper::kSyncMs)) != 0) {
			why = "syncing " + to + ": " + h.said(e);
		}
		const int closedIn = c.Close(in), closedOut = c.Close(out);
		if (e == 0 && (closedOut != 0 || closedIn != 0)) {
			e = closedOut != 0 ? closedOut : closedIn;
			why = "closing " + std::string(closedOut != 0 ? to : from) + ": " + h.said(e);
		}
		struct stat there;
		if (e == 0 && (lstat(to.c_str(), &there) != 0 || !S_ISREG(there.st_mode) || static_cast<uint64_t>(there.st_size) != size)) {
			why = to + ": not the size it was copied at (" + std::to_string(size) + " bytes)";
			e = EIO;
		}
		if (e != 0) {
			unsay(at);
			copied -= at;
			return false;
		}
		h.bytes += size;
		h.ns += nowNs() - began;
		h.files++;
		struct timeval times[2] = { { src.st_atime, 0 }, { src.st_mtime, 0 } };
		utimes(to.c_str(), times);   // (a failure: the next move copies it again)
		return true;
	}

	bool copyFile(const std::string &from, const std::string &to, const std::string &shown, const struct stat &src)
	{
		/* 1.0.3: a move begun again (one stopped, or cut off by the console turned off) goes on: a file
		 * the earlier one copied whole (its size and date as here; the date is set once it is whole)
		 * is not copied again */
		struct stat there;
		if (lstat(to.c_str(), &there) == 0 && S_ISREG(there.st_mode) && there.st_size == src.st_size &&
			there.st_mtime == src.st_mtime) {
			say(shown, static_cast<uint64_t>(src.st_size));
			copied += static_cast<uint64_t>(src.st_size);
			return true;
		}
		/* 1.0.4: by the helper when there is one; a file it fails is copied here from its start */
		if (helper && helper->up()) {
			std::string why;
			bool dropped = false;
			if (helperFile(from, to, shown, src, why, dropped)) {
				return true;
			}
			helper->fellBack++;
			if (dropped) {
				helper->drop(why);
			} else {
				pshakux_log("storage: %s: %s; OGBox copies it itself", from.c_str(), why.c_str());
			}
		}
		const uint64_t began = nowNs();
		const int in = open(from.c_str(), O_RDONLY);
		if (in < 0) {
			error = from + ": " + std::strerror(errno);
			return false;
		}
		const int out = open(to.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0666);
		if (out < 0) {
			error = to + ": " + std::strerror(errno);
			close(in);
			return false;
		}
		say(shown, 0);
		static thread_local std::vector<char> buffer(4 << 20);
		bool ok = true;
		for (;;) {
			const ssize_t n = read(in, buffer.data(), buffer.size());
			if (n < 0) {
				error = from + ": " + std::strerror(errno);
				ok = false;
				break;
			}
			if (n == 0) {
				break;
			}
			ssize_t done = 0;
			while (done < n) {
				const ssize_t w = write(out, buffer.data() + done, static_cast<size_t>(n - done));
				if (w <= 0) {
					error = to + ": " + std::strerror(w < 0 ? errno : ENOSPC);
					ok = false;
					break;
				}
				done += w;
			}
			if (!ok) {
				break;
			}
			say(std::string(), static_cast<uint64_t>(n));
			copied += static_cast<uint64_t>(n);
		}
		close(in);
		/* 1.0.4: on the drive before its source is deleted, as the helper's copies are (a drive pulled
		 * after a move had the only copy still in the console's memory) */
		if (ok && fsync(out) != 0 && errno != EINVAL && errno != ENOSYS && errno != EOPNOTSUPP) {
			error = to + ": " + std::strerror(errno);
			ok = false;
		}
		if (close(out) != 0 && ok) {
			error = to + ": " + std::strerror(errno);
			ok = false;
		}
		if (ok) {
			struct timeval times[2] = { { src.st_atime, 0 }, { src.st_mtime, 0 } };
			utimes(to.c_str(), times);   // (a failure: the next move copies it again)
			localBytes += static_cast<uint64_t>(src.st_size);
			localNs += nowNs() - began;
			localFiles++;
		}
		return ok;
	}

	bool copyTree(const std::string &from, const std::string &to, const std::string &shown)
	{
		struct stat st;
		if (lstat(from.c_str(), &st) != 0) {
			return errno == ENOENT;
		}
		if (!S_ISDIR(st.st_mode)) {
			if (S_ISREG(st.st_mode)) {
				return copyFile(from, to, shown, st);
			}
			kept.insert(from);   // (deleted with the old copy, it was lost)
			return true;
		}
		if (!isDir(to) && mkdir(to.c_str(), 0777) != 0) {
			error = to + ": " + std::strerror(errno);
			return false;
		}
		DIR *dir = opendir(from.c_str());
		if (!dir) {
			error = from + ": " + std::strerror(errno);
			return false;
		}
		bool ok = true;
		while (struct dirent *e = readdir(dir)) {
			if (!std::strcmp(e->d_name, ".") || !std::strcmp(e->d_name, "..")) {
				continue;
			}
			if (!copyTree(from + "/" + e->d_name, to + "/" + e->d_name, shown + "/" + e->d_name)) {
				ok = false;
				break;
			}
		}
		closedir(dir);
		return ok;
	}

	/* 1.0.3: the old copy deleted, file by file, with its progress (it stood at the last file copied
	 * till it was done); what wasn't copied stays, and what can't be deleted is counted */
	/* 1.0.4: copy, the new place's: a file is deleted only when it is there, as large (one written into the
	 * old folder after its part was copied, a save sync's or a cover's, was deleted with the rest) */
	void removeTree(const std::string &path, const std::string &shown, const std::string &copy)
	{
		struct stat st;
		if (kept.count(path) || lstat(path.c_str(), &st) != 0) {
			return;
		}
		if (!S_ISDIR(st.st_mode)) {
			struct stat there;
			if (S_ISREG(st.st_mode) && (lstat(copy.c_str(), &there) != 0 || !S_ISREG(there.st_mode) || there.st_size != st.st_size)) {
				stayed.insert(path);
				notCopied++;
				if (notCopiedFirst.empty()) {
					notCopiedFirst = path;
				}
				return;
			}
			if (unlink(path.c_str()) == 0) {
				say(shown, static_cast<uint64_t>(S_ISREG(st.st_mode) ? st.st_size : 0));
			} else {
				noteLeft(path);
			}
			return;
		}
		if (DIR *dir = opendir(path.c_str())) {
			while (struct dirent *e = readdir(dir)) {
				if (!std::strcmp(e->d_name, ".") || !std::strcmp(e->d_name, "..")) {
					continue;
				}
				removeTree(path + "/" + e->d_name, shown + "/" + e->d_name, copy + "/" + e->d_name);
			}
			closedir(dir);
		}
		if (rmdir(path.c_str()) != 0 && !keptBelow(path)) {
			noteLeft(path);
		}
	}

	bool keptBelow(const std::string &dir) const
	{
		for (const std::set<std::string> *set : { &kept, &stayed }) {
			const auto it = set->lower_bound(dir + "/");
			if (it != set->end() && it->compare(0, dir.size() + 1, dir + "/") == 0) {
				return true;
			}
		}
		return false;
	}

	void noteLeft(const std::string &path)
	{
		if (!left++) {
			leftFirst = path + " (" + std::strerror(errno) + ")";
		}
	}

	/* 1.0.3: a copy gone on with (begun again) made like the data folder's: what it holds that the data
	 * folder no longer has (a save deleted since the earlier move) is deleted from it (it came back) */
	bool prune(const std::string &from, const std::string &to)
	{
		struct stat st;
		if (lstat(to.c_str(), &st) != 0 || !S_ISDIR(st.st_mode)) {
			return true;
		}
		DIR *dir = opendir(to.c_str());
		if (!dir) {
			error = to + ": " + std::strerror(errno);
			return false;
		}
		std::vector<std::string> names;
		while (struct dirent *e = readdir(dir)) {
			if (std::strcmp(e->d_name, ".") && std::strcmp(e->d_name, "..")) {
				names.push_back(e->d_name);
			}
		}
		closedir(dir);
		bool ok = true;
		for (const std::string &name : names) {
			struct stat src;
			const std::string f = from + "/" + name, t = to + "/" + name;
			if (lstat(f.c_str(), &src) == 0) {
				ok = (!S_ISDIR(src.st_mode) || prune(f, t)) && ok;
			} else if (errno != ENOENT) {
				error = f + ": " + std::strerror(errno);
				ok = false;
			} else if (!removeAll(t)) {
				error = t + ": " + std::strerror(errno);
				ok = false;
			}
		}
		return ok;
	}

	static bool removeAll(const std::string &path)
	{
		struct stat st;
		if (lstat(path.c_str(), &st) != 0) {
			return errno == ENOENT;
		}
		if (S_ISDIR(st.st_mode)) {
			if (DIR *dir = opendir(path.c_str())) {
				while (struct dirent *e = readdir(dir)) {
					if (std::strcmp(e->d_name, ".") && std::strcmp(e->d_name, "..")) {
						removeAll(path + "/" + e->d_name);
					}
				}
				closedir(dir);
			}
			return rmdir(path.c_str()) == 0;
		}
		return unlink(path.c_str()) == 0;
	}
};

/* 1.0.3: a folder inside another (or the same), by their resolved paths */
std::string resolved(const std::string &path)
{
	char buf[PATH_MAX];
	return realpath(path.c_str(), buf) ? std::string(buf) : path;
}

bool within(const std::string &path, const std::string &folder)
{
	return path == folder || (path.size() > folder.size() && path.compare(0, folder.size(), folder) == 0 && path[folder.size()] == '/');
}

/* A move that can't be made: into the data folder itself, into one of its parts (the copy went on into
 * itself), or onto a folder whose parts hold the data folder. */
bool refusedMove(const std::string &from, const std::string &to, std::string &why)
{
	const std::string f = resolved(from), t = resolved(to);
	if (f == t) {
		why = "it is the data folder already";
		return true;
	}
	for (const char *part : storageParts()) {
		if (within(t, resolved(from + "/" + part))) {
			why = "it is inside the data folder's own \"" + std::string(part) + "\" folder";
			return true;
		}
		if (within(f, t + "/" + part)) {
			why = "the data folder is inside its \"" + std::string(part) + "\" folder";
			return true;
		}
	}
	return false;
}

/* 1.0.3: a part copied into the new folder is marked there (<part>.copying) until the move is done: a
 * move begun again goes on with it rather than setting it aside as data from before */
std::string copyingMark(const std::string &dst)
{
	return dst + ".copying";
}

} // namespace

StorageMove &StorageMove::get()
{
	static StorageMove *move = new StorageMove();   // (never destroyed: its thread may outlive main)
	return *move;
}

StorageMove::Progress StorageMove::progress()
{
	std::lock_guard<std::mutex> lock(mutex);
	return state;
}

bool StorageMove::start(const std::string &from, const std::string &to, HelperConnect helper, const std::string &helperRoot)
{
	{
		std::lock_guard<std::mutex> lock(mutex);
		if (state.running) {
			return false;
		}
		state = Progress{};
		state.running = true;
		state.from = from;
	}
	try {
		std::thread([this, from, to, helper, helperRoot]() {
			std::string why, note;
			bool ok = false;
			try {
				ok = run(from, to, why, note, helper, helperRoot);
			} catch (...) {   // (1.0.3: it ends with a reason, never with the screen left at "Moving")
				ok = false;
				why = "the move stopped unexpectedly";
				pshakux_log("storage: the move stopped unexpectedly");
			}
			std::lock_guard<std::mutex> lock(mutex);
			state.running = false;
			state.done = true;
			state.ok = ok;
			state.error = why;
			state.note = note;
		}).detach();
	} catch (...) {
		std::lock_guard<std::mutex> lock(mutex);
		state.running = false;
		state.done = true;
		state.error = "the move could not be started";
		return true;   // (started, and ended: the screen says why)
	}
	return true;
}

bool StorageMove::run(const std::string &from, const std::string &to, std::string &why, std::string &note, const HelperConnect &helper,
	const std::string &helperRoot)
{
	bool ok = !notedBadly(to, why) && writableFolder(to, why);
	if (ok && refusedMove(from, to, why)) {
		ok = false;
	}
	uint64_t total = 0;
	if (ok) {
		total = storageBytes(from);
		std::lock_guard<std::mutex> lock(mutex);
		state.total = total;
	}
	pshakux_log("storage: moving the data folder's %llu MB from %s to %s", static_cast<unsigned long long>(total >> 20),
		from.c_str(), to.c_str());
	std::vector<std::pair<std::string, std::string>> copied;   // (from, the part): deleted from `from` once everything is there
	std::vector<std::pair<std::string, std::string>> renamed;   // (to, from): put back if the move stops
	Copier c;
	c.state = &state;
	c.mutex = &mutex;
	/* 1.0.4: onto the console's storage (/data/), and only there, the files copied by the helper */
	MoveHelper h;
	h.connect = helper;
	h.root = helperRoot;
	{
		std::string seen;
		h.path(to, seen);
		h.wanted = helper && seen.compare(0, 6, "/data/") == 0;
	}
	c.helper = &h;
	if (ok) {
		const std::string j = journalPath();
		mkdir(j.substr(0, j.find_last_of('/')).c_str(), 0777);   // (the note's folder)
	}
	if (ok && !journalAdd(from + "\n" + to, true)) {
		why = journalPath() + " can't be written: " + std::strerror(errno);
		ok = false;
	}
	std::vector<std::pair<std::string, std::string>> asides;   // (the new folder's copy put aside, where it was)
	const uint64_t copyBegan = nowNs();
	for (const char *part : storageParts()) {
		if (!ok) {
			break;
		}
		const std::string src = from + "/" + part, dst = to + "/" + part, mark = copyingMark(dst);
		struct stat st;
		if (lstat(src.c_str(), &st) != 0) {
			continue;   // nothing of that part yet
		}
		const bool resuming = lstat(mark.c_str(), &st) == 0;
		if (resuming) {
			pshakux_log("storage: %s: the copy an earlier move began goes on", part);
		} else if (lstat(dst.c_str(), &st) == 0) {
			/* the new folder had one already (OGBox's data from before): the moved one wins, the
			 * old one kept beside it */
			const std::string aside = dst + ".old-" + std::to_string(static_cast<long long>(time(nullptr)));
			journalAdd(std::string("aside ") + part + " " + aside, false);
			if (rename(dst.c_str(), aside.c_str()) != 0) {
				/* 1.0.4: not copied into it then (the two were mixed, the old one's files among the moved) */
				why = dst + " is there already and can't be put aside (" + std::strerror(errno) + ")";
				ok = false;
				break;
			}
			asides.emplace_back(aside, dst);
		}
		if (!resuming) {
			journalAdd(std::string("rename ") + part, false);
		}
		if (!resuming && rename(src.c_str(), dst.c_str()) == 0) {
			const uint64_t b = treeBytes(dst);
			c.say(part, b);
			renamed.emplace_back(dst, src);
			pshakux_log("storage: %s renamed into place", part);
			continue;
		}
		if (!resuming && errno != EXDEV) {
			pshakux_log("storage: %s can't be renamed (%s): copied", part, std::strerror(errno));
		}
		const int fd = open(mark.c_str(), O_WRONLY | O_CREAT, 0666);
		if (fd < 0) {
			why = mark + ": " + std::strerror(errno);
			ok = false;
			break;
		}
		close(fd);
		ok = c.copyTree(src, dst, part) && (!resuming || c.prune(src, dst));
		if (ok) {
			copied.emplace_back(src, part);
		} else {
			why = c.error;
		}
	}
	h.end();
	if (c.localFiles || h.tried) {
		const uint64_t took = nowNs() - copyBegan;
		pshakux_log("storage: copied %llu MB in %.1f s (%.1f MiB/s): the helper %u files, %llu MB in %.1f s (%.1f MiB/s); OGBox "
			"itself %u files, %llu MB in %.1f s (%.1f MiB/s); %u files fell back from the helper",
			static_cast<unsigned long long>((h.bytes + c.localBytes) >> 20), double(took) / 1e9, mibPerSecond(h.bytes + c.localBytes, took),
			h.files, static_cast<unsigned long long>(h.bytes >> 20), double(h.ns) / 1e9, mibPerSecond(h.bytes, h.ns), c.localFiles,
			static_cast<unsigned long long>(c.localBytes >> 20), double(c.localNs) / 1e9, mibPerSecond(c.localBytes, c.localNs),
			h.fellBack);
	}
	if (ok) {
		ok = setStorageRoot(to, why);
	}
	if (!ok) {
		for (const auto &r : renamed) {
			rename(r.first.c_str(), r.second.c_str());   // what was renamed, back where it was
		}
		for (const auto &a : asides) {
			struct stat st;
			if (lstat(a.second.c_str(), &st) != 0) {
				rename(a.first.c_str(), a.second.c_str());   // (1.1.1: the new folder's own copy, back in its place)
			}
		}
		unlink(journalPath().c_str());
		pshakux_log("storage: the move stopped: %s; the data folder stays %s (what was copied is left in %s)", why.c_str(),
			from.c_str(), to.c_str());
		return false;
	}
	unlink(journalPath().c_str());   // (the note names the new folder: nothing to put back)
	for (const auto &p : copied) {
		unlink(copyingMark(to + "/" + p.second).c_str());
	}
	if (!copied.empty()) {
		{
			std::lock_guard<std::mutex> lock(mutex);
			state.removing = true;
			state.bytes = 0;
			state.total = c.copied;
			state.current.clear();
		}
		pshakux_log("storage: deleting the old copy in %s (%llu MB)", from.c_str(), static_cast<unsigned long long>(c.copied >> 20));
		for (const auto &p : copied) {
			c.removeTree(p.first, p.second, to + "/" + p.second);
		}
	}
	if (c.left) {
		note = "Not all of the old copy in " + from + " could be deleted (" + c.leftFirst + "); you can delete it yourself.";
		pshakux_log("storage: %llu things of the old copy could not be deleted, the first %s", static_cast<unsigned long long>(c.left),
			c.leftFirst.c_str());
	}
	if (c.notCopied) {
		note += std::string(note.empty() ? "" : " ") + std::to_string(c.notCopied) + (c.notCopied == 1 ? " file" : " files") +
			" written in " + from + " after the copy stayed there (" + c.notCopiedFirst + "): copy " +
			(c.notCopied == 1 ? "it" : "them") + " over if you need " + (c.notCopied == 1 ? "it." : "them.");
		pshakux_log("storage: %u files not at the new place (written after the copy) kept in the old one, the first %s",
			c.notCopied, c.notCopiedFirst.c_str());
	}
	if (!c.kept.empty()) {
		note += std::string(note.empty() ? "" : " ") + std::to_string(c.kept.size()) +
			(c.kept.size() == 1 ? " link (not a file) was" : " links (not files) were") + " left in " + from + ": " + *c.kept.begin() +
			(c.kept.size() > 1 ? " and others." : ".");
		pshakux_log("storage: %zu links or other entries that aren't files were not moved, the first %s", c.kept.size(),
			c.kept.begin()->c_str());
	}
	pshakux_log("storage: the data folder is now %s", to.c_str());
	return true;
}

void finishStorageMove()
{
	FILE *f = std::fopen(journalPath().c_str(), "r");
	if (!f) {
		return;
	}
	std::vector<std::string> lines;
	char line[2048];
	while (std::fgets(line, sizeof(line), f)) {
		lines.push_back(trim(line));
	}
	std::fclose(f);
	std::string noted = kConfigRoot;
	if (FILE *n = std::fopen(kStorageFile, "r")) {
		const std::string r = noteRoot(n);
		std::fclose(n);
		if (!r.empty()) {
			noted = r;
		}
	}
	if (lines.size() >= 2 && !lines[0].empty() && !lines[1].empty() && noted == lines[0]) {
		/* the note still names the old folder: what was renamed goes back, then what was put aside */
		const std::string &from = lines[0], &to = lines[1];
		pshakux_log("storage: a move from %s to %s stopped before its end: what it renamed is put back", from.c_str(), to.c_str());
		for (size_t i = 2; i < lines.size(); i++) {
			if (lines[i].compare(0, 7, "rename ") != 0) {
				continue;
			}
			const std::string part = lines[i].substr(7), src = from + "/" + part, dst = to + "/" + part;
			struct stat st;
			if (part.empty() || part.find('/') != std::string::npos || lstat(src.c_str(), &st) == 0 || lstat(dst.c_str(), &st) != 0 ||
				lstat(copyingMark(dst).c_str(), &st) == 0) {
				continue;   // (not renamed, or a copy: the copy's own mark goes on with it)
			}
			if (rename(dst.c_str(), src.c_str()) == 0) {
				pshakux_log("storage: %s put back in %s", part.c_str(), from.c_str());
			} else {
				pshakux_log("storage: %s can't be put back in %s (%s): it is in %s", part.c_str(), from.c_str(), std::strerror(errno),
					to.c_str());
			}
		}
		for (size_t i = 2; i < lines.size(); i++) {
			if (lines[i].compare(0, 6, "aside ") != 0) {
				continue;
			}
			const size_t sp = lines[i].find(' ', 6);
			if (sp == std::string::npos) {
				continue;
			}
			const std::string part = lines[i].substr(6, sp - 6), aside = lines[i].substr(sp + 1), dst = to + "/" + part;
			struct stat st;
			if (aside.compare(0, dst.size() + 5, dst + ".old-") == 0 && lstat(dst.c_str(), &st) != 0 && lstat(aside.c_str(), &st) == 0 &&
				rename(aside.c_str(), dst.c_str()) == 0) {
				pshakux_log("storage: %s's copy that was in %s put back", part.c_str(), to.c_str());
			}
		}
	}
	unlink(journalPath().c_str());
}

} // namespace ogbox
