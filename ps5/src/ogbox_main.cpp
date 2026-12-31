/*
 * OGBox - hakuX for PS5
 * Copyright (C) 2026 Press5elect
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Additional terms (GPL-3.0 section 7(b)): keep the attribution "OGBox by Press5elect"; see NOTICE.
 *
 * The front end: a game list to pick from, then the game. It talks to the emulator only through
 * the Core (src/core/ogbox_core.h).
 *
 *  - The game list (0.1.14): what shows when the title starts without a game named in its
 *    arguments. It browses the console's internal storage (/data), USB drives (/mnt/usb0-7),
 *    extended storage (/mnt/ext0-1) and network shares (SMB or NFS, from
 *    /data/ogbox/network.cfg, Crux2's format: src/platform/vfs/ps5_vfs.h), showing folders and
 *    Xbox disc images (.iso, .xiso, .chd, .cci, .cso), Sega Chihiro GD-ROMs (.gdi, .cue, .chd) and extracted games (a folder with its default.xbe). D-pad to move, CROSS to open a folder or start a game,
 *    CIRCLE for the folder above. The folder last opened is remembered (/data/ogbox/library.txt).
 *    Starting a game relaunches the title with --boot <image> (src/platform/ps5_relaunch.h): the
 *    game boots in a fresh instance, the one way hakuX's core is known to start.
 *    Images on a share are read through the virtual file layer (ps5vfs_disc_open).
 *
 *  - The launch: the template's main (src/main.cpp) has opened the boot log (ogbox-boot.log in
 *    the title folder, the previous run's kept as ogbox-boot.previous.log, a crash report, an
 *    "alive:" heartbeat with the Core's status line), dismissed the splash and set up Vulkan on
 *    RADV; this class is its one program.
 *  - boot.txt: /data/homebrew/PPSA99251/boot.txt (or the title folder's): its options are read
 *    every run; its first line (a disc image) boots straight away only with an "autoboot" line
 *    (0.1.14; the game list otherwise). A path that does not start with '/' is in the title folder (0.1.3), one that
 *    does may be anywhere the title sees: out of its sandbox (src/platform/ps5_sandbox.cpp),
 *    /data/..., USB drives (/mnt/usb0/...) and extended storage (/mnt/ext0/...):
 *
 *        # comments
 *        /data/xbox/My Game.iso          the disc image (an XISO), or "none" for the dashboard
 *        scale=2 uncap                   hakuX's options (native/core/options.h), any number a line
 *        hdd=/data/ogbox/hdd           the hard disk's folder (default /data/ogbox/hdd)
 *        prop debug.hakux.NAME=VALUE     one of hakuX's debug properties
 *        env NAME=VALUE                  one of hakuX's environment switches (0.1.5: diagnostics)
 *        autoboot                        boot the first line's image without the game list
 *
 *    with /data/ogbox/props.txt for more properties (NAME=VALUE lines). The title's arguments come
 *    before boot.txt (a relaunch gives them, src/platform/ps5_relaunch.h; on the console argv[0] is
 *    the first argument, so all are read):
 *
 *        --boot <image>        what boots (then boot.txt is not read)
 *        --hdd <folder>        the hard disk's folder
 *        --loadstate <file>    into that savestate (hakuX's loadstate=)
 *        --relaunch            the guest's reboot into another XBE (hakuX's relaunch)
 *        --option <opt>, or a word with '='   one of hakuX's options
 *
 *    The emulator's own files
 *    (shader and pipeline caches) go to /data/ogbox/cache: outside the title folder, so an update
 *    is replacing the title folder.
 *  - The picture: the HLE GPU's front frame, handed over by the Core as RGBA8 rows (the
 *    host-owned image presenter, ps5/hakux/hle/present_host.c), uploaded into one sampled image
 *    and drawn on the template's display (VK_KHR_display) as Kelvin's presenter does: letterboxed
 *    at the frame's shape (4:3 for the SD modes; 16:9 for a 4:3-sized frame when the console is set
 *    to widescreen, which games render anamorphic; HD frames as they are), bilinear, nothing else.
 *  - The controllers: each signed-in user's DualSense is an Xbox controller (players 1-4), its
 *    raw readings, with no dead zone added (the game has its own): cross A, circle B, square X,
 *    triangle Y, R1 black, L1 white, L2/R2 the triggers, OPTIONS start, the touch pad back, the
 *    sticks and their clicks. The rumble the game asks for goes to the controller's motors.
 *  - Quitting: in a game, the quick menu's quit row goes back to the game list (a relaunch,
 *    0.1.14); in the list, CIRCLE asks and the title ends through the shell, as every title
 *    does (the template's exit). hakuX's core has no teardown yet, so a
 *    new boot is a relaunch of the title: the guest's reboot into another XBE relaunches it with
 *    --boot <same disc> --relaunch, and the full front end will do the same for "back to the
 *    library" (no arguments) and "load a savestate" (--boot <disc> --loadstate <file>).
 *  - Thread priorities: the vCPU at 700, the core's helpers at 690, background jobs at 730
 *    (src/platform/ps5_priority.h), on from the start.
 *
 * Made from Kelvin's examples/kelvin/kelvin.cpp (Press5elect) on the PS5 Vulkan Template
 * foundation (Mihawk; Sascha Willems' Vulkan example base class, MIT).
 */

#include "vulkanexamplebase.h"

#include <algorithm>
#include <cctype>
#include <cfloat>
#include <cmath>
#include <random>
#include <atomic>
#include <cerrno>
#include <memory>
#include <mutex>
#include <thread>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <condition_variable>   // (0.0.4; prelude.h has them: this file is in a namespace)
#include <deque>
#include <set>
#include <map>
#include <string>
#include <vector>

#include <dirent.h>
#include <strings.h>
#include <sys/stat.h>

#include "platform.h"
#include "platform/ps5_bootlog.h"
#include "platform/ps5_drive.h"
#include "platform/ps5_priority.h"
#include "platform/ps5_relaunch.h"
#include <unistd.h>
#include "platform/ps5_sandbox.h"
#include "platform/ps5_update.h"
#include "platform/ps5_update_net.h"
#include "ogbox_fixes_fetch.h"
#include "platform/ps5_broker.h"
#include "platform/vfs/ps5_vfs.h"
#include "core/ogbox_core.h"
#include "core/ogbox_mods.h"
#include "core/ogbox_patches.h"
#include "core/ogbox_trainers.h"
#include "ogbox_news.h"
#include "ogbox_settings.h"
#include "ogbox_framegen.h"
#include "ogbox_take.h"
#include "framegen/ps5_framegen_pacer.h"
#include "ogbox_library.h"
#include "ogbox_storage.h"
#include "ogbox_saves.h"
#include "ogbox_resign.h"
#include "ogbox_ui.h"
#include "ogbox_pad.h"
#include "VulkanTexture.h"
#include "third_party/smaa/AreaTex.h"     // SMAA (MIT): its area and search textures
#include "third_party/smaa/SearchTex.h"

#include "stb_image.h"   // (its implementation is the base class's: base/VulkanglTFModel.cpp)

extern "C" int pshakux_props_load(const char *path);
extern "C" int pshakux_prop_set(const char *name, const char *value);
/* 0.0.9: HDR output: the graphics driver's (ps5/patches/mesa-27/0019); weak, so a driver without them
 * links and reads as no HDR */
extern "C" int wsi_videoout_set_hdr10(int enable) __attribute__((weak));
extern "C" int wsi_videoout_hdr10(void) __attribute__((weak));
extern "C" int wsi_videoout_take_wait_stats(uint64_t *values, int count) __attribute__((weak));   // 1.0.5: Mesa patch 0022
extern "C" int wsi_videoout_output_range(void) __attribute__((weak));

namespace {

constexpr const char *kBootFile = "/data/homebrew/PPSA99251/boot.txt";
constexpr const char *kNoticeSeenFile = "/data/ogbox/notice-seen.txt";   // 0.0.6: the version whose notice was read
constexpr const char *kNewsSeenFile = "/data/ogbox/news-seen.txt";       // the version whose What's new was shown

/* The version whose start notice was read ("" none). */
std::string noticeSeenFor()
{
	std::string v;
	if (FILE *f = std::fopen(kNoticeSeenFile, "r")) {
		char line[128] = "";
		if (std::fgets(line, sizeof(line), f)) {
			v = line;
		}
		std::fclose(f);
	}
	while (!v.empty() && (v.back() == '\n' || v.back() == '\r' || v.back() == ' ')) {
		v.pop_back();
	}
	return v;
}
constexpr const char *kDataRoot = "/data/ogbox";
constexpr const char *kLibraryFile = "/data/ogbox/library.txt";
constexpr const char *kLastGameFile = "/data/ogbox/last-game.txt";   // 0.1.43: the disc last started
constexpr const char *kNetworkFile = "/data/ogbox/network.cfg";

struct BootConfig {
	std::string image;
	std::string hdd = std::string(kDataRoot) + "/hdd";
	std::vector<std::string> options;
	std::string source;
	std::string bootTxtImage;   // boot.txt's first line (0.1.14: boots only with "autoboot")
	bool autoboot{ false };
	std::string gameKey;        // 0.1.26: --game <title ID>.<version> (the game list read it)
	bool back{ false };         // 0.1.43: --back, from a game to the game list (no boot screen)
	size_t bootTxtOptions{ 0 }; // the first options, boot.txt's (each run reads them again)
};

std::string trim(const std::string &s)
{
	const size_t a = s.find_first_not_of(" \t\r\n");
	const size_t b = s.find_last_not_of(" \t\r\n");
	return a == std::string::npos ? std::string() : s.substr(a, b - a + 1);
}

/* The title folder's boot.txt, under the name the folder has now (/app0 inside the sandbox, its
 * install path out of it: src/platform/ps5_sandbox.cpp). */
std::string titleBootFile()
{
	return std::string(pshakux_title_dir()) + "/boot.txt";
}

/* A path from boot.txt or the arguments: as it is when it starts with '/' (anywhere the title can
 * see: /data/..., /mnt/usb0/..., /mnt/ext0/... out of the sandbox), else relative to the title
 * folder ("games/My Game.iso" is <title folder>/games/My Game.iso); "none" stays "none". */
std::string resolvePath(const std::string &path)
{
	if (path.empty() || path[0] == '/' || path == "none") {
		return path;
	}
	std::string rest = path;
	while (rest.rfind("./", 0) == 0) {
		rest = rest.substr(2);
	}
	return std::string(pshakux_title_dir()) + "/" + rest;
}

/* boot.txt: the first line that is not a comment is the disc image (it may hold spaces); then
 * hakuX's options, separated by spaces, and the hdd= and prop lines. */
bool readBootConfig(BootConfig &config)
{
	const std::string titleFile = titleBootFile();
	for (const char *path : { kBootFile, titleFile.c_str() }) {
		FILE *file = std::fopen(path, "r");
		if (!file) {
			continue;
		}
		config.source = path;
		char buffer[1024];
		bool haveImage = false;
		while (std::fgets(buffer, sizeof(buffer), file)) {
			const std::string line = trim(buffer);
			if (line.empty() || line[0] == '#') {
				continue;
			}
			/* 0.0.4: an env, prop or hdd= line, or autoboot, is never the disc image, even first (a
			 * boot.txt of two env lines lost the first as "the image") */
			const bool keyword = line.rfind("env ", 0) == 0 || line.rfind("prop ", 0) == 0 ||
			                     line.rfind("hdd=", 0) == 0 || line == "autoboot";
			/* 1.0.4: a line of options first (its first word "name=value", and no such file or folder): a
			 * boot.txt of options alone lost that line as "the image" */
			const std::string firstWord = line.substr(0, line.find_first_of(" \t"));
			struct stat lineSt {};
			const bool options = firstWord.find('=') != std::string::npos && line != "none" &&
			                     stat(resolvePath(line).c_str(), &lineSt) != 0;
			if (!haveImage && !keyword && !options) {
				config.bootTxtImage = resolvePath(line);
				haveImage = true;
				continue;
			}
			if (line == "autoboot") {
				config.autoboot = true;
				continue;
			}
			if (line.rfind("env ", 0) == 0) {
				/* 0.1.5: one of hakuX's environment switches (diagnostics: NC_TRACE_APU=1,
				 * HAKUX_APU_STATS=1, NC_TRACE_MMIO=lo-hi, NC_THREAD_DUMPS=n...), before the core starts */
				const std::string assignment = trim(line.substr(4));
				const size_t eq = assignment.find('=');
				if (eq != std::string::npos && eq > 0) {
					setenv(assignment.substr(0, eq).c_str(), assignment.substr(eq + 1).c_str(), 1);
					pshakux_log("boot.txt: environment %s", assignment.c_str());
				}
				continue;
			}
			if (line.rfind("prop ", 0) == 0) {
				const std::string assignment = trim(line.substr(5));
				const size_t eq = assignment.find('=');
				if (eq != std::string::npos) {
					pshakux_prop_set(assignment.substr(0, eq).c_str(), assignment.substr(eq + 1).c_str());
					pshakux_log("boot.txt: property %s", assignment.c_str());
				}
				continue;
			}
			size_t at = 0;
			while (at < line.size()) {
				const size_t end = line.find_first_of(" \t", at);
				const std::string word = line.substr(at, end == std::string::npos ? std::string::npos : end - at);
				if (word.rfind("hdd=", 0) == 0) {
					config.hdd = resolvePath(word.substr(4));
				} else if (!word.empty()) {
					config.options.push_back(word);
				}
				if (end == std::string::npos) {
					break;
				}
				at = line.find_first_not_of(" \t", end);
				if (at == std::string::npos) {
					break;
				}
			}
		}
		std::fclose(file);
		config.bootTxtOptions = config.options.size();
		return true;
	}
	return false;
}

/* The title's arguments (all of them: argv[0] is the first). true when they name what boots. */
bool readArguments(BootConfig &config)
{
	bool boot = false;
	for (int i = 0; i < pshakux_argc(); i++) {
		const std::string arg = pshakux_argv(i);
		const char *next = pshakux_argv(i + 1);
		if (arg == PSHAKUX_RELAUNCHED) {
			continue;
		} else if (arg == "--boot" && next) {
			config.image = resolvePath(next);
			boot = true;
			i++;
		} else if (arg == "--hdd" && next) {
			config.hdd = resolvePath(next);
			i++;
		} else if (arg == "--loadstate" && next) {
			config.options.push_back(std::string("loadstate=") + next);
			i++;
		} else if (arg == "--game" && next) {
			config.gameKey = next;
			i++;
		} else if (arg == "--placed" && next) {
			i++;   // 1.1.8: started again for other addresses (ps5_takeover.cpp counts them)
		} else if (arg == "--relaunch") {
			config.options.push_back("relaunch");
		} else if (arg == "--back") {
			config.back = true;
		} else if (arg == "--option" && next) {
			config.options.push_back(next);
			i++;
		} else if (arg.rfind("--", 0) != 0 && !arg.empty()) {
			config.options.push_back(arg);
		} else {
			pshakux_log("arguments: %s is not one of OGBox's: left out", arg.c_str());
		}
	}
	if (boot) {
		config.source = "the title's arguments";
	}
	return boot;
}

const char *stateName(int state)
{
	switch (state) {
	case PSHX_CORE_IDLE: return "not started";
	case PSHX_CORE_BOOTING: return "booting";
	case PSHX_CORE_RUNNING: return "running";
	case PSHX_CORE_STOPPED: return "stopped";
	case PSHX_CORE_FAILED: return "failed";
	}
	return "?";
}

// ---- the game list (0.1.14) ------------------------------------------------------------------

struct LibraryEntry {
	enum Kind { Place, Folder, Image, Up, Quit, Settings, Dashboard, Hdd, AddShare, Drive } kind;   // 1.1.9: Drive: a disc drive with a disc in it   // 0.0.3: Hdd, AddShare (the home's cards)
	std::string name;   // as shown
	std::string path;   // what it opens
	int64_t size{ 0 };
	std::string note;   // a dim line under it
};

bool isDiscImage(const std::string &name)
{
	const size_t dot = name.rfind('.');
	if (dot == std::string::npos) {
		return false;
	}
	const char *ext = name.c_str() + dot + 1;
	if (!strcasecmp(ext, "iso") || !strcasecmp(ext, "xiso") || !strcasecmp(ext, "chd") || !strcasecmp(ext, "cci") ||
	    !strcasecmp(ext, "cso")) {
		/* 0.0.3: CCI (Cerbios's compressed images); an image split in parts shows as its first,
		 * game.1.iso (its .2, .3 ... are read with it). 0.0.8: CSO (Stellar's, the original
		 * console's; ciso.py writes game.1.cso and, past 4 GiB, game.2.cso) */
		/* 1.0.4: whether a .2 to .9 is a later part is the folder's to say (laterPartOf: its .1 is
		 * there): a single image named "Name.2.iso" was never listed */
		return true;
	}
	/* a Sega Chihiro game's GD-ROM (its track files listed in the .cue or .gdi; a .chd above), its key
	 * from the MAME zip beside it (core/ogbox_mods.c, native/arcade) */
	if (!strcasecmp(ext, "cue") || !strcasecmp(ext, "gdi")) {
		return true;
	}
	/* 0.0.8: an XBE: the folder it is in booted as the disc (an extracted game, homebrew) */
	return !strcasecmp(ext, "xbe");   // 0.1.59: CHD (chdman createdvd)
}

/* 1.0.4: for "game.2.iso" (.2 to .9 before a disc image's extension), its first part's name,
 * "game.1.iso": with that file in the same folder this one is read with it and not listed. */
std::string laterPartOf(const std::string &name)
{
	const size_t dot = name.rfind('.');
	if (dot == std::string::npos || dot < 2 || name[dot - 2] != '.' || name[dot - 1] < '2' || name[dot - 1] > '9' ||
		!strcasecmp(name.c_str() + dot + 1, "xbe") || !isDiscImage(name)) {
		return std::string();
	}
	std::string first = name;
	first[dot - 1] = '1';
	return first;
}

std::string sizeText(int64_t bytes)
{
	char text[32];
	if (bytes >= (int64_t(1) << 30)) {
		std::snprintf(text, sizeof(text), "%.2f GB", double(bytes) / double(int64_t(1) << 30));
	} else {
		std::snprintf(text, sizeof(text), "%.0f MB", double(bytes) / double(1 << 20));
	}
	return text;
}

std::string parentOf(const std::string &path)
{
	const size_t slash = path.find_last_of('/');
	return slash == std::string::npos || slash == 0 ? std::string("/") : path.substr(0, slash);
}

std::string baseName(const std::string &path)
{
	const size_t slash = path.find_last_of('/');
	return slash == std::string::npos ? path : path.substr(slash + 1);
}

/* OGBox 1.0.4: the player's own patches (core/ogbox_patches.h): the data folder's patches/, where they
 * are attached by hand, and the game's name as its page shows it (the name rule). Under g_discInfoMutex. */
void setUserPatches(const std::string &key, const std::string &name)
{
	ogbox_patches_set_user_dir(ogbox::storagePath("patches").c_str(), "/data/ogbox/user-patches.txt");
	ogbox_patches_set_game_name(key.c_str(), name.c_str());
}

bool isFolder(const std::string &path)
{
	struct stat st;
	const int r = ps5vfs_is_virtual(path.c_str()) ? ps5vfs_stat(path.c_str(), &st) : stat(path.c_str(), &st);
	return r == 0 && S_ISDIR(st.st_mode);
}

/* OGBox 0.1.43: which places the game list shows (the settings' Game list section). */
struct PlaceFilter {
	bool games{ true }, internal{ true }, ext{ true }, network{ true };
	int usb{ 2 };   // 0 hidden, 1 the connected ones, 2 all eight
};

/* A drive plugged in: its folder is a mount, on another device than the folder above. */
bool isMountPoint(const std::string &path)
{
	struct stat st, up;
	return stat(path.c_str(), &st) == 0 && S_ISDIR(st.st_mode) && stat(parentOf(path).c_str(), &up) == 0 &&
		st.st_dev != up.st_dev;
}

/* The places the list starts from: internal storage, the drives that are there, the shares; the
 * filter's only (none: every one, as going up from a place's folder needs). */
std::vector<LibraryEntry> listPlaces(const PlaceFilter *filter = nullptr)
{
	const PlaceFilter all;
	const PlaceFilter &f = filter ? *filter : all;
	std::vector<LibraryEntry> places;
	const std::string titleGames = std::string(pshakux_title_dir()) + "/games";
	if (f.games && isFolder(titleGames)) {
		places.push_back({ LibraryEntry::Place, "OGBox's games folder", titleGames, 0, titleGames });
	}
	if (f.internal) {
		places.push_back({ LibraryEntry::Place, "Internal storage", "/data", 0, "/data" });
	}
	for (int i = 0; i < 8 && f.usb > 0; i++) {
		const std::string usb = "/mnt/usb" + std::to_string(i);
		if (f.usb == 1 ? isMountPoint(usb) : isFolder(usb)) {
			places.push_back({ LibraryEntry::Place, "USB drive " + std::to_string(i), usb, 0, usb });
		}
	}
	for (int i = 0; i < 2 && f.ext; i++) {
		const std::string ext = "/mnt/ext" + std::to_string(i);
		if (isFolder(ext)) {
			places.push_back({ LibraryEntry::Place, "Extended storage " + std::to_string(i), ext, 0, ext });
		}
	}
	for (unsigned i = 0; f.network; i++) {
		const char *mount = ps5vfs_mount_point(i);
		if (!mount) {
			break;
		}
		if (std::strncmp(mount, "/smb/", 5) == 0) {
			places.push_back({ LibraryEntry::Place, std::string("Network: ") + (mount + 5), mount, 0, mount });
		}
	}
	return places;
}

/* OGBox 0.0.2: the game list's tabs, as Crux2's: the console's own storage, USB drives, network
 * shares. Each place is under one. */
enum LibraryTab { TabInternal = 0, TabUsb = 1, TabNetwork = 2, TabCount = 3 };

int tabOfPath(const std::string &path)
{
	if (path.rfind("/mnt/usb", 0) == 0) {
		return TabUsb;
	}
	if (path.rfind("/smb", 0) == 0 || path.rfind("/nfs", 0) == 0) {
		return TabNetwork;
	}
	return TabInternal;
}

const char *tabName(int tab)
{
	return tab == TabUsb ? "USB" : tab == TabNetwork ? "Network" : "Internal";
}

/* OGBox 0.0.2: the Xbox dashboard is there when the hard disk's C: drive (its Partition2) holds
 * xboxdash.xbe, whatever the case of its name. */
bool dashboardPresent(const std::string &hdd)
{
	bool found = false;
	if (DIR *d = opendir((hdd + "/Partition2").c_str())) {
		while (struct dirent *e = readdir(d)) {
			if (strcasecmp(e->d_name, "xboxdash.xbe") == 0) {
				found = true;
				break;
			}
		}
		closedir(d);
	}
	return found;
}

/* OGBox 0.1.43: the letter a list entry files under, for L2 / R2 ('#' digits and the rest). */
char letterOf(const std::string &name)
{
	for (const char c : name) {
		const unsigned char u = static_cast<unsigned char>(c);
		if (std::isalpha(u)) {
			return static_cast<char>(std::toupper(u));
		}
		if (std::isdigit(u)) {
			return '#';
		}
	}
	return '#';
}

/* 0.0.8: an extracted game's folder: the path of the default.xbe in it ("" when it has none). */
std::string folderGameXbe(const std::string &folder)
{
	const bool remote = ps5vfs_is_virtual(folder.c_str()) != 0;
	for (const char *name : { "default.xbe", "DEFAULT.XBE", "Default.xbe" }) {
		const std::string xbe = folder + "/" + name;
		struct stat st;
		if ((remote ? ps5vfs_stat(xbe.c_str(), &st) : stat(xbe.c_str(), &st)) == 0 && S_ISREG(st.st_mode)) {
			return xbe;
		}
		if (remote) {
			break;              /* a share's names: any case */
		}
	}
	return std::string();
}

/* A folder's subfolders and disc images, folders first, by name. false with the reason. 0.0.8: a
 * subfolder with a default.xbe (an extracted game) is a game, its default.xbe its path. */
bool listFolder(const std::string &folder, std::vector<LibraryEntry> &out, std::string &error)
{
	std::vector<LibraryEntry> folders, images;
	const auto add = [&](const std::string &name, bool dir, int64_t size) {
		if (name.empty() || name[0] == '.' || name == "$RECYCLE.BIN" || name == "System Volume Information") {
			return;
		}
		const std::string path = (folder == "/" ? std::string() : folder) + "/" + name;
		if (dir) {
			/* (not the mounts' own folders: a share that doesn't answer would hold the listing up) */
			const bool mounts = folder == "/" || folder == "/smb" || folder == "/nfs" || folder == "/mnt";
			const std::string xbe = mounts ? std::string() : folderGameXbe(path);
			if (!xbe.empty()) {
				images.push_back({ LibraryEntry::Image, name, xbe, 0, "Extracted game (a folder)" });
				return;
			}
			folders.push_back({ LibraryEntry::Folder, name, path, 0, std::string() });
		} else if (isDiscImage(name)) {
			images.push_back({ LibraryEntry::Image, name, path, size, sizeText(size) });
		}
	};
	if (ps5vfs_is_virtual(folder.c_str())) {
		ps5vfs_dir *dir = ps5vfs_opendir(folder.c_str());
		if (!dir) {
			error = std::strerror(errno ? errno : ENOENT);
			return false;
		}
		ps5vfs_dirent entry;
		while (ps5vfs_readdir(dir, &entry) == 1) {
			add(entry.name, entry.is_directory != 0, entry.size);
		}
		ps5vfs_closedir(dir);
	} else {
		DIR *dir = opendir(folder.c_str());
		if (!dir) {
			error = std::strerror(errno);
			return false;
		}
		while (struct dirent *entry = readdir(dir)) {
			const std::string name = entry->d_name;
			if (name == "." || name == "..") {
				continue;
			}
			const std::string path = (folder == "/" ? std::string() : folder) + "/" + name;
			struct stat st;
			if (stat(path.c_str(), &st) != 0) {
				continue;
			}
			add(name, S_ISDIR(st.st_mode), static_cast<int64_t>(st.st_size));
		}
		closedir(dir);
	}
	const auto byName = [](const LibraryEntry &a, const LibraryEntry &b) {
		return strcasecmp(a.name.c_str(), b.name.c_str()) < 0;
	};
	/* 1.0.4: an image's later parts left out, where its first part is here */
	{
		std::vector<std::string> names;   // (as they are before any is moved)
		for (const LibraryEntry &e : images) {
			names.push_back(e.name);
		}
		images.erase(std::remove_if(images.begin(), images.end(), [&names](const LibraryEntry &e) {
			const std::string first = laterPartOf(e.name);
			return !first.empty() && std::any_of(names.begin(), names.end(), [&first](const std::string &o) {
				return !strcasecmp(o.c_str(), first.c_str());
			});
		}), images.end());
	}
	std::sort(folders.begin(), folders.end(), byName);
	std::sort(images.begin(), images.end(), byName);
	out = std::move(folders);
	out.insert(out.end(), images.begin(), images.end());
	return true;
}

/* A listing on a thread of its own: a share's server may take seconds to answer, and the list
 * keeps drawing meanwhile. */
struct Listing {
	std::mutex mutex;
	bool done{ false }, ok{ false };
	std::vector<LibraryEntry> entries;
	std::string error;
};

std::string g_networkStatus;   // at the foot of the game list

/* 0.1.16: a screenshot (L3 + R3 held in a game) as a 24-bit BMP: RGBA rows in, no library. */
bool writeBmp(const std::string &path, const uint8_t *rgba, uint32_t w, uint32_t h, uint32_t stride)
{
	FILE *f = std::fopen(path.c_str(), "wb");
	if (!f) {
		return false;
	}
	const uint32_t row = (w * 3 + 3) & ~3u;
	const uint32_t size = 54 + row * h;
	uint8_t header[54] = { 'B', 'M' };
	const auto put32 = [&](int at, uint32_t v) {
		for (int i = 0; i < 4; i++) header[at + i] = static_cast<uint8_t>(v >> (8 * i));
	};
	put32(2, size);
	put32(10, 54);
	put32(14, 40);
	put32(18, w);
	put32(22, h);
	header[26] = 1;
	header[28] = 24;
	put32(34, row * h);
	bool ok = std::fwrite(header, 1, sizeof(header), f) == sizeof(header);
	std::vector<uint8_t> line(row, 0);
	for (uint32_t y = 0; ok && y < h; y++) {
		const uint8_t *src = rgba + size_t(h - 1 - y) * stride;
		for (uint32_t x = 0; x < w; x++) {
			line[x * 3 + 0] = src[x * 4 + 2];
			line[x * 3 + 1] = src[x * 4 + 1];
			line[x * 3 + 2] = src[x * 4 + 0];
		}
		ok = std::fwrite(line.data(), 1, row, f) == row;
	}
	ok = std::fclose(f) == 0 && ok;
	if (!ok) {
		const int error = errno;   // (the caller logs the write's reason)
		std::remove(path.c_str());   // (a full drive: no truncated picture left, and the caller says it failed)
		errno = error;
	}
	return ok;
}

/* 0.1.17: the share layer's last failure ("connecting to smb://... failed: <the server's reason>"),
 * shown under the list when a share cannot be listed (it was only in a log a game's start replaced) */
std::mutex g_vfsErrorMutex;
std::string g_vfsError;

void vfsLog(const char *line)
{
	if (std::strstr(line, "failed") || std::strstr(line, "cannot") || std::strstr(line, "refused")) {
		std::lock_guard<std::mutex> lock(g_vfsErrorMutex);
		g_vfsError = line;
	}
	pshakux_log("%s", line);   // the layer's lines begin with "vfs: "
}

std::string readLastGame();

/* 0.0.9: a file on the share of at least 8 MB (a disc image), within depth folders down; "" for none. */
std::string firstLargeFile(const std::string &folder, int depth)
{
	ps5vfs_dir *dir = ps5vfs_opendir(folder.c_str());
	if (!dir) {
		return std::string();
	}
	std::vector<std::string> subs;
	std::string found;
	struct ps5vfs_dirent e;
	for (unsigned n = 0; found.empty() && n < 400 && ps5vfs_readdir(dir, &e) == 1; n++) {
		if (!e.name || e.name[0] == '.') {
			continue;
		}
		if (e.is_directory) {
			subs.push_back(folder + "/" + e.name);
		} else if (e.size >= (8 << 20)) {
			found = folder + "/" + e.name;
		}
	}
	ps5vfs_closedir(dir);
	for (size_t i = 0; found.empty() && depth > 0 && i < subs.size() && i < 16; i++) {
		found = firstLargeFile(subs[i], depth - 1);
	}
	return found;
}

/* 0.0.9: a NAS whose disks have spun down takes seconds to answer the first read of a game (the
 * game's start waited for its share, "waiting for the share"): when OGBox starts (not when it
 * starts again for a game or back from one), each share mounted is read a little in the
 * background, the last game's image where it is on that share, else the first large file found,
 * at its start and somewhere inside (what the NAS keeps in its memory doesn't wake its disks), so
 * the disks are turning by the time a game is started. */
void wakeShares(const std::vector<std::string> &mounts)
{
	const std::string last = readLastGame();
	std::thread([mounts, last]() {
		for (const std::string &m : mounts) {
			const double t0 = now_seconds();
			std::string file = last.rfind(m + "/", 0) == 0 ? last : std::string();
			if (file.empty()) {
				file = firstLargeFile(m, 2);
			}
			if (file.empty()) {
				pshakux_log("ogbox: share %s: no large file on it to read (to wake its disks)", m.c_str());
				continue;
			}
			size_t got = 0;
			if (FILE *f = ps5vfs_fopen(file.c_str(), "rb")) {
				std::vector<char> buf(64 * 1024);
				got = ps5vfs_fread(buf.data(), 1, buf.size(), f);
				struct stat st;
				if (ps5vfs_fstat(f, &st) == 1 && st.st_size > static_cast<off_t>(4 * buf.size())) {
					std::mt19937_64 rng(static_cast<uint64_t>(t0 * 1e6));
					const off_t at = static_cast<off_t>(rng() % static_cast<uint64_t>(st.st_size - static_cast<off_t>(buf.size())));
					if (ps5vfs_fseeko(f, at & ~static_cast<off_t>(4095), SEEK_SET) == 0) {
						got += ps5vfs_fread(buf.data(), 1, buf.size(), f);
					}
				}
				ps5vfs_fclose(f);
			}
			pshakux_log("ogbox: share %s woken: %zu KiB of %s read in %.1f s", m.c_str(), got / 1024, file.c_str(),
				now_seconds() - t0);
		}
	}).detach();
}

/* The virtual file layer: its stand-in file, its log, the shares of network.cfg (a commented
 * example is written the first time). */
void startFileLayer()
{
	static std::string shadow;
	shadow = std::string(pshakux_title_dir()) + "/sce_sys/param.json";
	ps5vfs_set_shadow_path(shadow.c_str());
	ps5vfs_set_log(vfsLog);
	struct stat st;
	if (stat(kNetworkFile, &st) != 0) {
		if (FILE *f = std::fopen(kNetworkFile, "w")) {
			std::fputs("# OGBox's network shares: one \"path =\" line per share, shown in the game list.\n"
				"# SMB: server/share/folder (the server by its IP address); NFS: nfs://server/export/folder\n"
				"#\n"
				"# path = 192.168.1.10/Games/Xbox\n"
				"# path = nfs://192.168.1.20/volume1/games/xbox\n"
				"# user = guest\n"
				"# password =\n", f);
			std::fclose(f);
			pshakux_log("ogbox: wrote an example %s", kNetworkFile);
		}
	}
	chmod(kNetworkFile, 0666);
	/* 0.1.15: /data/ogbox/network.cfg, else the title folder's. A file that cannot be opened is
	 * said, with the reason, in the log and at the foot of the game list (0.1.14 counted it as
	 * no shares and said nothing: a network.cfg copied in over FTP was not read). One the title
	 * may not read is made readable when it can be (chmod 0666), then tried again. */
	/* 0.1.16: every place a network.cfg may be is read, and the shares come from the first that
	 * has path lines (0.1.15 stopped at /data/ogbox's, OGBox's own example with every line a
	 * comment, while the user's edited file was elsewhere). */
	const std::string titleDir = pshakux_title_dir();
	g_networkStatus = std::string("no shares set up (") + kNetworkFile + ")";
	std::string chosen;
	for (const std::string &path : { std::string(kNetworkFile), titleDir + "/network.cfg", std::string("/data/network.cfg"),
			titleDir + "/netfork.cfg" }) {
		if (stat(path.c_str(), &st) != 0) {
			continue;
		}
		FILE *probe = std::fopen(path.c_str(), "r");
		int error = probe ? 0 : errno;
		if (!probe) {
			const int changed = chmod(path.c_str(), 0666);
			pshakux_log("ogbox: %s cannot be opened (%s; mode %o, owner %d): chmod 0666 %s", path.c_str(),
				std::strerror(error), static_cast<unsigned>(st.st_mode & 07777), static_cast<int>(st.st_uid),
				changed == 0 ? "done" : std::strerror(errno));
			probe = std::fopen(path.c_str(), "r");
			error = probe ? 0 : errno;
		}
		if (!probe) {
			g_networkStatus = path + " cannot be read: " + std::strerror(error);
			pshakux_log("ogbox: %s", g_networkStatus.c_str());
			continue;
		}
		char line[512];
		unsigned lines = 0, paths = 0;
		while (std::fgets(line, sizeof(line), probe)) {
			lines++;
			std::string text = trim(line);
			if (text.compare(0, 3, "\xef\xbb\xbf") == 0) {
				text = trim(text.substr(3));
			}
			if (strncasecmp(text.c_str(), "path", 4) == 0 && text.find('=') != std::string::npos) {
				paths++;
			}
		}
		std::fclose(probe);
		pshakux_log("ogbox: %s: %u lines, %u path lines", path.c_str(), lines, paths);
		if (paths == 0) {
			g_networkStatus = path + " has no \"path =\" line (lines starting with # are notes)";
			continue;
		}
		chosen = path;
		break;
	}
	if (!chosen.empty()) {
		/* 0.0.3: mounted as the settings edit them (ogbox_shares): each at /smb/<its name> */
		ogbox::ShareFile file;
		int mounted = 0;
		std::vector<std::string> taken;
		if (ogbox::readShares(chosen, file)) {
			for (ogbox::Share &share : file.shares) {
				std::string why;
				if (ogbox::mountShare(share, file, taken, &why)) {
					taken.push_back(share.mount);
					mounted++;
				} else {
					pshakux_log("ogbox: share %s: %s", share.name.c_str(), why.c_str());
				}
			}
		}
		g_networkStatus = std::to_string(mounted) + " share(s) from " + chosen;
		pshakux_log("ogbox: %s", g_networkStatus.c_str());
		if (!taken.empty() && !pshakux_relaunched()) {
			wakeShares(taken);   // 0.0.9: a NAS's disks spun up while the game list is shown
		}
	}
}

std::string readLastFolder()
{
	std::string folder;
	if (FILE *f = std::fopen(kLibraryFile, "r")) {
		char line[1024];
		if (std::fgets(line, sizeof(line), f)) {
			folder = trim(line);
		}
		std::fclose(f);
	}
	return folder;
}

void writeLastFolder(const std::string &folder)
{
	if (FILE *f = std::fopen(kLibraryFile, "w")) {
		std::fprintf(f, "%s\n", folder.c_str());
		std::fclose(f);
	}
}

/* OGBox 0.1.43: the disc last started from the game list, selected when the list opens again. */
std::string readLastGame()
{
	std::string path;
	if (FILE *f = std::fopen(kLastGameFile, "r")) {
		char line[1024];
		if (std::fgets(line, sizeof(line), f)) {
			path = trim(line);
		}
		std::fclose(f);
	}
	return path;
}

void writeLastGame(const std::string &path)
{
	if (FILE *f = std::fopen(kLastGameFile, "w")) {
		std::fprintf(f, "%s\n", path.c_str());
		std::fclose(f);
	}
}

/* OGBox 0.1.26: one disc read at a time for the game list's details (the share's disc layer has
 * one disc descriptor; the mods' catalog is the core's one table). */
std::mutex &g_discInfoMutex = ogbox::discMutex();   // 0.0.3: the covers' title images take it too

/* One device (NC_HLE_ONE_DEVICE=1): the title's queue is the HLE GPU's too (the console's graphics
 * family has one queue), and Vulkan wants every use of a queue, and vkDeviceWaitIdle, from one
 * thread at a time. volk's entry points for them are replaced by ones under this lock, which the
 * HLE GPU takes around its own (pshx_core_gpu_share): every submit of the title's (the frame, the
 * template's uploads, frame generation's) goes through them. */
std::mutex g_queueMutex;
PFN_vkQueueSubmit g_queueSubmit;
PFN_vkQueueSubmit2 g_queueSubmit2;
PFN_vkQueueSubmit2KHR g_queueSubmit2KHR;
PFN_vkQueueWaitIdle g_queueWaitIdle;
PFN_vkDeviceWaitIdle g_deviceWaitIdle;
PFN_vkQueuePresentKHR g_queuePresent;

void queueLock()
{
	g_queueMutex.lock();
}

void queueUnlock()
{
	g_queueMutex.unlock();
}

VKAPI_ATTR VkResult VKAPI_CALL lockedQueueSubmit(VkQueue q, uint32_t n, const VkSubmitInfo *si, VkFence fence)
{
	std::lock_guard<std::mutex> hold(g_queueMutex);
	return g_queueSubmit(q, n, si, fence);
}

VKAPI_ATTR VkResult VKAPI_CALL lockedQueueSubmit2(VkQueue q, uint32_t n, const VkSubmitInfo2 *si, VkFence fence)
{
	std::lock_guard<std::mutex> hold(g_queueMutex);
	return g_queueSubmit2(q, n, si, fence);
}

VKAPI_ATTR VkResult VKAPI_CALL lockedQueueSubmit2KHR(VkQueue q, uint32_t n, const VkSubmitInfo2 *si, VkFence fence)
{
	std::lock_guard<std::mutex> hold(g_queueMutex);
	return g_queueSubmit2KHR(q, n, si, fence);
}

VKAPI_ATTR VkResult VKAPI_CALL lockedQueueWaitIdle(VkQueue q)
{
	std::lock_guard<std::mutex> hold(g_queueMutex);
	return g_queueWaitIdle(q);
}

VKAPI_ATTR VkResult VKAPI_CALL lockedDeviceWaitIdle(VkDevice d)
{
	std::lock_guard<std::mutex> hold(g_queueMutex);
	return g_deviceWaitIdle(d);
}

VKAPI_ATTR VkResult VKAPI_CALL lockedQueuePresent(VkQueue q, const VkPresentInfoKHR *pi)
{
	std::lock_guard<std::mutex> hold(g_queueMutex);
	return g_queuePresent(q, pi);
}

/* volk's device-level entry points for the queue, each under g_queueMutex (once) */
void lockQueueEntryPoints()
{
	if (g_queueSubmit) {
		return;
	}
	g_queueSubmit = vkQueueSubmit;
	vkQueueSubmit = lockedQueueSubmit;
	if ((g_queueSubmit2 = vkQueueSubmit2)) {
		vkQueueSubmit2 = lockedQueueSubmit2;
	}
	if ((g_queueSubmit2KHR = vkQueueSubmit2KHR)) {
		vkQueueSubmit2KHR = lockedQueueSubmit2KHR;
	}
	g_queueWaitIdle = vkQueueWaitIdle;
	vkQueueWaitIdle = lockedQueueWaitIdle;
	g_deviceWaitIdle = vkDeviceWaitIdle;
	vkDeviceWaitIdle = lockedDeviceWaitIdle;
	if ((g_queuePresent = vkQueuePresentKHR)) {
		vkQueuePresentKHR = lockedQueuePresent;
	}
}

} // namespace

/* The overlay's colours and typeface: src/ogbox_theme.cpp (at file scope, where the base class
 * looks for them; this file is compiled inside a namespace, src/wrap.cpp.in). */

class VulkanExample : public VulkanExampleBase
{
public:
	BootConfig boot;
	bool configured{ false };
	/* 0.0.6: the disc image is on a share that didn't answer at the start: tried again each second
	 * (on a thread of its own: a share that doesn't answer can take a while to say so) */
	struct ShareWait {
		bool active{ false };
		double since{ 0.0 }, nextTry{ 0.0 };
		std::shared_ptr<std::atomic<int>> result;   // 0 trying, 1 there, 2 not yet
	} shareWait;
	std::string problem;

	// The picture: one sampled image, a staging buffer per frame in flight
	struct {
		VkImage image{ VK_NULL_HANDLE };
		VkDeviceMemory memory{ VK_NULL_HANDLE };
		VkImageView view{ VK_NULL_HANDLE };
		uint32_t width{ 0 }, height{ 0 };
		VkImageLayout layout{ VK_IMAGE_LAYOUT_UNDEFINED };
		VkFormat format{ VK_FORMAT_R8G8B8A8_UNORM };
	} picture;
	struct Staging {
		VkBuffer buffer{ VK_NULL_HANDLE };
		VkDeviceMemory memory{ VK_NULL_HANDLE };
		void *mapped{ nullptr };
		VkDeviceSize size{ 0 };
	};
	/* 1.0.4: more than the frame slots (ogbox_take.h kTakeStaging); with one device, staging i is slot i's */
	std::array<Staging, ogbox::kTakeStaging> staging{};
	static_assert(ogbox::kTakeStaging > maxConcurrentFrames, "a staging buffer free whatever the other slot reads");
	VkSampler sampler{ VK_NULL_HANDLE };
	VkDescriptorPool descriptorPool{ VK_NULL_HANDLE };
	VkDescriptorSetLayout descriptorSetLayout{ VK_NULL_HANDLE };
	VkDescriptorSet descriptorSet{ VK_NULL_HANDLE };
	VkPipelineLayout pipelineLayout{ VK_NULL_HANDLE };
	VkPipeline pipeline{ VK_NULL_HANDLE };

	uint64_t frameSeen{ 0 };
	/* One device (NC_HLE_ONE_DEVICE=1, pshx_core_gpu_share): the title's device made with what the HLE
	 * GPU needs and offered to it; the frame then is its display image (slot), copied on the GPU into
	 * this frame's staging buffer in the frame's own command buffer */
	bool oneDeviceOffer{ false };
	VkPhysicalDeviceFeatures titleFeatures{};          // the title's own (the template reads them)
	std::vector<const char *> oneDeviceExtensions;     // what the device was made with
	VkPhysicalDeviceFeatures2 oneDeviceFeatures{ VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 };
	PshxSlotFrame slotFrame{};
	bool slotHeld{ false };                            // slotFrame taken, its copy in this frame's commands
	std::array<bool, maxConcurrentFrames> stagingOnGpu{};   // a staging buffer's copy submitted, its fence not waited
	int shotBuffer{ -1 };                              // a screenshot of this staging buffer once its copy is done
	/* 1.0.4: two devices: the HLE GPU's copy into a staging buffer submitted, picked up by a later pass
	 * once its fence reads done (ogbox_take.h); env NC_PRESENT_WAIT=1: each copy waited for, as before */
	ogbox::TakeAsync<ogbox::kTakeStaging> take;
	int presentWait{ -1 };                             // NC_PRESENT_WAIT read (-1: not yet)
	struct TakeSize { uint32_t rowW, w, h; };          // the width a copy was started with (its rows' pitch), its frame's size
	std::array<TakeSize, ogbox::kTakeStaging> takeSize{};
	uint64_t takePass{ 0 };
	int uploadFrom{ -1 };                              // the staging buffer this pass uploads (-1: this frame's)
	bool upload{ false };       // this frame copies a new picture in
	bool havePicture{ false };  // a picture has been shown: it stays until a newer one
	// OGBox 0.0.7: frame generation (ogbox_framegen.h): the game's frames go into its ring, and the
	// picture is the newest of them or one made between the last two, as the pacer says
	ogbox::FrameGen frameGen;
	ogbox::FgMethod fgWanted{ ogbox::FgMethod::Off };
	uint32_t fgQuality{ 1 };
	uint32_t fgHold{ 1 };          // 1.0.4: refreshes each picture stays (2: up to 60 fps on a 120 Hz screen)
	bool display120{ false };      // 1.0.4: the display was asked for its 120 Hz mode at the start
	PS5FrameGen::Pacer fgPacer;
	bool fgFailed{ false };      // it could not be made (or failed): the frames go straight to the picture
	bool fgFresh{ false };       // a new game frame was taken this refresh
	bool fgPush{ false };        // ... and this frame's staging buffer is copied into the ring
	bool fgShow{ false };        // the picture is replaced by the ring's (generated, or the newest)
	bool fgMade{ false };        // the picture now is a generated one
	uint64_t fgShownCount{ 0 }, fgMadeCount{ 0 };   // pictures put on the screen / of them made, since the start
	uint64_t fgShownMark{ 0 }, fgShownMark2{ 0 }, fgMadeMark{ 0 }, fgPicMark{ 0 };
	double fgLogAt{ 0.0 }, fgRateAt{ 0.0 };
	float fgShownFps{ 0.0f };    // the pictures a second the screen was given (0: frame generation is not running)
	float fgTime{ 1.0f };
	bool pictureChanged{ false };   // upload or fgShow: the picture has new content this frame
	// OGBox 0.1.6: until the game's first frame the screen shows OGBox's logo (assets/ogbox-logo.png,
	// ps5/art/ogbox-logo.png as it is), letterboxed on black at its own shape.
	std::vector<uint8_t> logoPixels;
	uint32_t logoWidth{ 0 }, logoHeight{ 0 };
	bool showingLogo{ false };  // the picture is the logo, not a game's frame
	// OGBox 0.0.9: the startup video (ogbox_intro.h) in the boot screen's place, when OGBox starts
	ogbox::IntroPlayer intro;
	bool introTried{ false }, introOn{ false }, introStarted{ false }, showingIntro{ false };
	uint64_t introSerial{ ~0ull };
	uint64_t framesDrawn{ 0 }, picturesTaken{ 0 };
	uint32_t players{ 0 };
	int lastState{ -1 };
	bool relaunchAsked{ false };
	bool applyStateSwept{ false };   // the run's first picture came: "Apply changes now"'s state deleted (sweepApplyState)
	bool guestRelaunchRefused{ false };   // the console refused the game's next XBE: not asked again

	// The game list (0.1.14): shown when no game was named
	bool library{ false };
	std::string folder;                       // "" for the places
	std::vector<LibraryEntry> entries;
	std::shared_ptr<Listing> listing;         // the listing under way, if any
	std::string listError;
	int selected{ 0 };
	std::string startPath;                    // chosen: started on the next frame
	int startDelay{ 0 };
	double startSyncWait{ -1.0 };             // since when the start waits for a save sync to end
	std::string selectName;                   // to select once the listing comes (going up)
	std::string startState;                   // 0.1.53: the game starts with this save state
	double shotHeldSince{ -1.0 };             // L3 + R3 held since (a screenshot)
	bool shotWanted{ false };
	unsigned shotsTaken{ 0 };

	// ---- OGBox 0.1.26: the menus (the boot screen, the game list, the settings, the mods) ----
	enum class Screen { Notice, Boot, Library, Settings, Mods, Storage, Hdd, News };
	/* What's new (Crux2's and PSSwanStation's): the changelog beside eboot.bin as a page that scrolls, from
	 * Settings > Updates (every version) and by itself once after an update (the versions since the one the
	 * console had) */
	struct NewsPage {
		ogbox::News news;
		std::string title, subtitle;
		Screen back{ Screen::Library };
		bool fresh{ false };
		bool looked{ false };                 // this start: whether an update came was looked at
		bool hadBefore{ false };              // OGBox's settings were on the console as this start began (not a first start)
	} newsPage;
	Screen screen{ Screen::Library };
	Screen afterNotice{ Screen::Boot };       // 0.0.1: where the experimental build's notice goes on CROSS
	/* 0.0.1: the updater (Crux2's): the state last answered, whether the user asked (a check by
	 * hand says "the newest" too) and whether an install was chosen */
	PS5Update::State updateSeen{ PS5Update::State::Idle };
	bool updateByHand{ false }, updateWanted{ false };
	bool rollbackWanted{ false };             // 1.0.4: Settings > Updates > Go back was chosen
	std::string crashNotice;                  // 1.0.4: the last run crashed: said once on the game list
	double screenSince{ 0.0 };
	struct pad menuPad{};                     // player 0's, `pressed` against the last frame's
	ogbox::Settings prefs;                    // the app's; in a run, with the game's own on top
	std::vector<LibraryEntry> places;         // the left column
	double placesRead{ -100.0 };
	// 0.0.2: the tabs (Internal, USB, Network: L1 / R1) and the folder each was left at; whether
	// the hard disk has the Xbox dashboard (its row shows only then)
	int tab{ TabInternal };
	std::string tabFolder[TabCount];
	bool haveDash{ false };
	// 0.0.2: a game that started another XBE: its last frame, shown until the new XBE's first
	std::vector<uint8_t> frozenPixels;
	uint32_t frozenWidth{ 0 }, frozenHeight{ 0 };
	float frozenAspect{ 0.0f };
	bool showingFrozen{ false };
	// 0.1.43: back from a game, the list fades in (no boot screen); L2 / R2 a letter on
	double fadeSince{ -1.0 };
	char jumpLetter{ 0 };
	double jumpSince{ -1.0 };
	// 0.1.45: the covers as images ImGui draws (the UI overlay's addTexture), the least used let go
	struct CoverTex {
		vks::Texture2D tex{};
		VkDescriptorSet set{ VK_NULL_HANDLE };
		uint32_t w{ 0 }, h{ 0 };
		uint64_t used{ 0 };
		bool failed{ false };
	};
	std::map<std::string, CoverTex> coverTex;
	std::vector<std::pair<uint64_t, CoverTex>> coverRetired;   // destroyed some frames later
	unsigned coverUploads{ 0 };                                 // this frame's
	/* 0.0.4: the covers decoded on a thread of their own (a JPEG scan took the frame 20-40 ms on the
	 * interface's thread, two a frame: back from a game, the home filled in cover by cover as if they
	 * were downloading again); the frame only uploads what is decoded */
	struct Decoded {
		stbi_uc *px{ nullptr };
		int w{ 0 }, h{ 0 };
		bool failed{ false };
		uint64_t seq{ 0 };                    // the order it was decoded in
	};
	struct Decoder {
		std::mutex mutex;
		std::condition_variable cv;
		std::deque<std::string> queue;          // paths
		std::set<std::string> pending;
		std::map<std::string, Decoded> done;    // by path
		uint64_t decoded{ 0 };
		bool started{ false };

		void request(const std::string &path)
		{
			std::lock_guard<std::mutex> lock(mutex);
			if (done.count(path) || !pending.insert(path).second) {
				return;
			}
			queue.push_back(path);
			if (!started) {
				started = true;
				std::thread([this] { run(); }).detach();
			}
			cv.notify_one();
		}
		/* the decoded picture of path, taken (false: not yet) */
		bool take(const std::string &path, Decoded &out)
		{
			std::lock_guard<std::mutex> lock(mutex);
			auto it = done.find(path);
			if (it == done.end()) {
				return false;
			}
			out = it->second;
			done.erase(it);
			return true;
		}
		void run()
		{
			pshakux_thread_named("ogbox-coverdec");
			for (;;) {
				std::string path;
				{
					std::unique_lock<std::mutex> lock(mutex);
					cv.wait(lock, [&] { return !queue.empty(); });
					path = queue.back();          // the newest asked first: what is on screen now
					queue.pop_back();
				}
				Decoded d;
				int n = 0;
				const std::string file = path.substr(0, path.find('\x01'));   // (a blur's key: path \x01 blur)
				d.px = stbi_load(file.c_str(), &d.w, &d.h, &n, 4);
				d.failed = !d.px || d.w <= 0 || d.h <= 0 || d.w > 2048 || d.h > 2048;
				if (d.failed && d.px) {
					stbi_image_free(d.px);
					d.px = nullptr;
				}
				std::lock_guard<std::mutex> lock(mutex);
				pending.erase(path);
				d.seq = ++decoded;
				done[path] = d;
				while (done.size() > 96) {        // decoded but never drawn (scrolled past): the oldest goes
					/* (not the first by name: that could be the one just decoded, asked for again and
					 * decoded again each frame) */
					auto old = done.begin();
					for (auto c = done.begin(); c != done.end(); ++c) {
						if (c->second.seq < old->second.seq) {
							old = c;
						}
					}
					if (old->second.px) {
						stbi_image_free(old->second.px);
					}
					done.erase(old);
				}
			}
		}
	};
	Decoder coverDecoder;
	// the selected disc's details, read on a thread of their own once the selection rests
	struct Details {
		std::mutex mutex;
		bool done{ false };
		OgboxGameInfo info{};
		int mods{ 0 }, modsOn{ 0 }, cheats{ 0 }, cheatsOn{ 0 }, overrides{ 0 };
		int patches{ 0 }, patchesOn{ 0 };   // 0.1.45: gamedata/patches.db's
		int trainers{ 0 };                  // 0.1.54: the trainers for it, and whether one is chosen
		bool trainerOn{ false };
	};
	std::shared_ptr<Details> details;
	std::string detailsPath, restingPath;
	double restingSince{ 0.0 }, detailsSince{ 0.0 };
	// the settings screen: the app's, or one game's
	int section{ 0 };
	bool forGame{ false };
	std::string forGameKey, forGameTitle;
	int modsSel{ -1 };                        // the Mods screen's chosen row (-1: its first)
	// the mods and cheats screen
	std::vector<OgboxModEntry> modList;
	uint32_t modsCrc{ 0 };                    // 0.0.2: the disc's default.xbe's CRC-32 (0: unread)
	std::string modsKey, modsTitle;
	std::vector<OgboxUserPatchFile> userFiles;   // 1.0.4: the player's patches that can be attached by hand
	bool userPatchesOpen = false;                // their list shown
	// 0.1.54: the game's trainers on the Mods screen (core/ogbox_trainers.h)
	struct TrainerView {
		std::vector<OgboxTrainer> list;
		unsigned generation{ ~0u };
		uint32_t titleId{ 0 }, xbeTime{ 0 };
		std::string chosen, bits, scroller;   // the chosen one's file under its folder, its options ('1' on)
		std::vector<std::string> options;
	} tv;
	bool trainerScanStarted{ false };
	uint32_t runXbeTime{ 0 };                 // the running game's default.xbe date
	OgboxGameInfo runInfo{};                  // 1.0.4: its certificate (the loading screen's name and cover)
	/* 1.0.4: the loading screen (drawLoading): the step of the start under way and since when, the
	 * cached shaders' count as last seen, the cover's names (read once) */
	struct StartView {
		int step{ -1 };
		double since{ 0.0 };
		unsigned shadersDone{ 0 }, shadersTotal{ 0 };
		bool namesRead{ false };
		std::vector<std::string> names;
		/* the cover and its blurred ground: looked up again at most every 0.5 s while not found (each
		 * lookup asks the data folder for files: on a USB drive, every frame of the loading screen) */
		double coverLookAt{ -1.0 };
		ui::Tex cover, blur;
		ImU32 tint{ 0 };
		unsigned drawn{ 0 };
		double drawSum{ 0.0 };
		bool drawLogged{ false };
	} sv;
	unsigned ledSeq{ 0x0F };                  // the console's LED as the trainer last set it
	double ledUntil{ 0.0 };
	std::string ledText;
	// ---- 0.1.53: the in-game quick menu, the game page, the hard disk manager ----
	std::string runKey;                       // the running game's title ID and version
	std::string heroLiveKey;                  // 1.0.4: Home's game shown: its Insignia read once, not each frame
	bool heroLive{ false };
	bool runOnline{ false };                  // 1.0.4: this run on Xbox Live through Insignia (Settings::online)
	int pictureBuffer{ -1 };                  // the staging buffer the shown picture came in
	struct Quick {
		bool open{ false };
		int sel{ 0 };
		int slot{ 1 };
		enum class Sub { None, Settings, Mods } sub{ Sub::None };
		bool optionsDown{ false };            // OPTIONS went down while the menu was open
		double optionsSince{ -1.0 };          // OPTIONS held since (the "held" mode)
		double startPulseUntil{ 0.0 };        // a short OPTIONS press: the Xbox's Start, this long
		bool liveHint{ false };               // 1.0.4: with Insignia, "keep holding" said for this hold
		double openedAt{ 0.0 };
		std::vector<uint8_t> thumb;           // the frozen picture, 320 wide, for a state's card
		uint32_t thumbW{ 0 }, thumbH{ 0 };
		std::string busy;                     // "Saving..." while a save runs
		std::shared_ptr<std::atomic<int>> result;   // 0 running, 1 saved, 2 failed
		std::shared_ptr<std::string> why;
		enum class After { Resume, Library, Apply } after{ After::Resume };
		int busySlot{ 1 };
		std::string pendingLoad;              // a state to start the game with, next frame
		bool pendingRestart{ false };
		bool applyPending{ false };           // 0.0.7: a setting changed that takes the game's next start
		std::string waitingAtOpen;            // the changes that waited as the menu opened (said again as it closes when they differ)
		bool edit{ false };                   // 0.0.7: TRIANGLE: choosing what the menu shows, and its order
		std::vector<std::pair<std::string, bool>> editList;   // every entry, shown or not, in its order
		std::string applyPath;                // the state the game restarts from to apply settings
	} qm;
	std::map<std::string, std::string> runStart;   // each setting's value as this run started
	std::vector<std::string> runWords;             // 1.1.5: the core's words for them, as it has them now (sendCoreChanges)
	bool runSaving{ false };                       // this run saves its upscaled textures (Save textures: Improved)
	bool touchBack[PAD_PLAYERS]{};            // a touch pad click began on its left half (Back)
	bool touchWas[PAD_PLAYERS]{};
	ogbox::PadMap padMap;                     // Settings > Controller, the game's own on top
	int rumblePercent{ 100 };
	bool commOn{ false }, commSaid{ false };   // 1.0.8: Settings > Controller > Xbox Communicator
	std::atomic<int> micPercent{ 100 };
	uint32_t micPlayers{ 0 };
	bool headsetOnPad{ false };     // 1.1.3: Settings > Controller > Headset sound (TV by default)
	uint32_t spkPlayers{ 0 };       // 1.1.3: the players whose controller speaker plays their headset
	float buzzLarge{ 0.0f }, buzzSmall{ 0.0f };   // 0.0.9: the buzz's motors (player 1's, until buzzUntil)
	uint32_t lightBarWas[PAD_PLAYERS]{ 1u << 31, 1u << 31, 1u << 31, 1u << 31 };   // 0.0.9: as last set (bit 31: none)
	uint32_t lightBarPlayers{ 0 };            // the controllers the light bars were set for
	double buzzUntil{ 0.0 };                  // 0.0.6: the settings' test buzz stops then                 // 0.0.6: Settings > Controller > Rumble strength
	ogbox::TapLatch tapLatch[PAD_PLAYERS];    // a tap shorter than a frame still reaches the game
	ogbox::ReleaseGate menuGate[PAD_PLAYERS]; // 1.0.9 (#40): the press that closed the quick menu kept from the game
	std::string toast;
	double toastUntil{ 0.0 };
	/* 0.0.9: an exit (back to the game list, the game's next XBE, a state, a restart, OGBox closing)
	 * waits here for what is still on its way to the disk, its bar along the bottom (leaveAfterWrites) */
	struct Leave {
		bool active{ false };
		std::function<void()> then;
		std::string what;            // "going back to the game list"...
		std::string title;           // the bar's own title ("" for "Saving before " + what)
		double since{ 0.0 }, lastLog{ 0.0 };
		uint64_t cacheFirst{ 0 };    // the cache drives' bytes held when it began (the bar's start)
		bool cacheLeft{ false };     // CIRCLE: the cache drives' unwritten bytes left (the game copies them again)
		double syncAlone{ -1.0 };    // 1.0.4: since when only the save sync is left (30 s: the exit goes on)
		bool saving{ false };        // 1.1.8: the game goes on until its save is whole (10 s at most)
	} leave;
	// a small list of choices over a screen (a confirmation, a place, an action)
	struct Popup {
		bool open{ false };
		std::string title, text;
		std::vector<std::string> items;
		int sel{ 0 };
		std::function<void(int)> pick;        // -1: cancelled
	} pop;
	struct GamePage {
		bool open{ false };
		std::string path, title;
		OgboxGameInfo info{};
		int pill{ 0 };
		bool states{ false };                 // the load-state list is shown
		bool returnTo{ false };               // a screen opened from it comes back to it
		std::string savesKnown;               // 0.0.6: the path whose saves were looked for
		bool hasSaves{ false };
		uint32_t savesTitle{ 0 };             // the title ID they are under: the disc's, or an alternate one
		int stateSel{ 0 };
		double since{ 0.0 };
		int readTries{ 0 };                   // 0.0.3: its details read again after a failed read
		bool insignia{ false };               // 1.0.4: the game on Xbox Live (Insignia): no Game Patches
		std::string insigniaKey{ "-" };       // the key that was read for (read again when it changes)
		std::string langKey{ "-" }, langName, langList;   // its Language row's words, read once per key too
	} gp;
	struct Hdd {
		std::vector<ogbox::HddTitle> titles;
		int pane{ 0 };                        // 0 the games, 1 the saves (or the copies to bring in)
		int selT{ 0 }, selS{ 0 };
		uint32_t onlyTitle{ 0 };              // opened from a game's page: that game first
		bool importing{ false };              // the right pane lists copies to bring in
		std::string importPlace, importName;
		std::vector<ogbox::SaveCopy> copies;
		uint64_t cacheBytes{ 0 }, usedBytes{ 0 };
		Screen back{ Screen::Library };
		// 1.0.3: the right pane lists the saves on the sync place (Saves on <place>)
		bool place{ false };
		bool placeBusy{ false };              // being listed, or a deletion under way
		bool placeListed{ false };            // the place answered
		std::string placeName;
		std::vector<ogbox::HddTitle> placeTitles;
		std::vector<std::pair<int, int>> placeRows;   // the pane's rows: a game (save -1), then its saves
	} hdd;
	// 0.1.48: the data folder's screen (the first start's, and Settings > Data folder)
	enum class StorageStep { Places, Browse, Confirm, Moving, Done };
	StorageStep storageStep{ StorageStep::Places };
	bool storageFirst{ false };
	std::string storageFolder;                // Browse: "" the drives
	std::vector<std::string> storageSubs;     // its folders
	std::string storageTarget, storageMessage;
	uint64_t storageHave{ 0 };                // what the data folder holds now
	std::vector<ogbox::StoragePlace> storageList;
	int storageSel{ -1 };                     // the data folder screen's chosen row (-1: its first)
	// 0.1.52: the theme (Settings > Interface > Theme), applied at the next frame's start (0.0.3: Dark or Code)
	bool themeCode{ false };
	int themeApplied{ -1 };
	vks::Texture2D logoTex{};                 // OGBox's logo, as an image the menus draw
	VkDescriptorSet logoSet{ VK_NULL_HANDLE };
	bool logoTried{ false };
	// the code rain
	struct Drop {
		float x, y, speed;
		int length;
		std::string glyphs;
		float alpha;
	};
	std::vector<Drop> rain;
	float rainWidth{ 0.0f }, rainGlyph{ 0.0f };
	double rainLast{ 0.0 };
	std::minstd_rand rng{ 1987u };
	// a run's picture and overlay (the settings' Graphics and Interface)
	VkPipeline pipelineFxaa{ VK_NULL_HANDLE }, pipelineSgsr{ VK_NULL_HANDLE };   // (0.0.6: FSR1's EASU in SGSR's place)
	VkPipeline pipelineSharp{ VK_NULL_HANDLE };                                  // 0.0.6: Bilinear (Sharp)
	/* FSR1's RCAS (rcas.frag) after EASU: EASU drawn into rcasIn (the swapchain's format, the screen's
	 * size) where the picture goes, then RCAS from it 1:1 into the screen (or HDR's picture layer);
	 * rcasSharp FsrRcasCon's con.x (exp2(-stops)), 0 off */
	VkPipeline pipelineRcas{ VK_NULL_HANDLE };
	float rcasSharp{ 0.0f };
	VkPipeline pipelineLogo{ VK_NULL_HANDLE };                                   // 0.0.7: the start's logo, faded and shining
	std::string aspectMode{ "auto" };
	bool fxaaOn{ false }, sgsrOn{ false }, showFps{ true }, rainOn{ true };
	/* where the game's frame was last drawn (the overscan crop's larger box): a light gun's sight goes over it */
	float gameVpX{ 0.0f }, gameVpY{ 0.0f }, gameVpW{ 0.0f }, gameVpH{ 0.0f };
	std::string fpsCorner{ "1" };   // 0.0.6: Settings' FPS counter: "tl", "1" (top right), "bl", "br"
	bool sharpOn{ false };          // 0.0.6: Bilinear (Sharp)
	/* 0.1.58: the settings' anti-aliasing beside FXAA: SMAA 1x (three passes at the picture's size
	 * into images of its own, then shown as the picture is) and SSAA (the resolution scale raised
	 * above the screen, the picture averaged down over every texel a pixel covers) */
	bool smaaOn{ false }, ssaaOn{ false };
	/* 0.0.9: Quincunx (the Xbox's own anti-aliasing, quincunx.frag, a scaler like SSAA); and Debanding
	 * (deband.frag), a pass at the picture's size before it is scaled, after SMAA, into postA */
	bool quincunxOn{ false }, debandOn{ false };
	float debandStep{ 0.0f };   // a band's step: Low 2 levels of 255 (32-bit colour), High 5 (16-bit)
	VkPipeline pipelineQuincunx{ VK_NULL_HANDLE }, postDeband{ VK_NULL_HANDLE };
	/* 0.0.9: SSAA's Sharp down-sampling (ssaa.frag's Lanczos-2); SSAA + SMAA (the picture averaged down
	 * to the screen's size into ssaaDown first, SMAA over that, shown 1:1); the CRT look (crt.frag, the
	 * last pass, in place of the scaling filters: the game's own lines, picture.height / coreScale) */
	bool ssaaSharp{ false }, ssaaSmaa{ false };
	int crtMode{ 0 };           // 0 off, 1 light, 2 strong
	int coreScale{ 1 };         // the core's resolution scale this run (the CRT's line count)
	VkPipeline pipelineCrt{ VK_NULL_HANDLE }, ssaaToImage{ VK_NULL_HANDLE };
	bool downValid{ false };    // ssaaDown and SMAA's result over it hold the current picture
	VkDescriptorPool postPool{ VK_NULL_HANDLE };
	VkDescriptorSet postFromPicture{ VK_NULL_HANDLE }, postFromSmaa{ VK_NULL_HANDLE }, presentFromA{ VK_NULL_HANDLE };
	VkImageView postPictureView{ VK_NULL_HANDLE }, postSmaaView{ VK_NULL_HANDLE };
	bool postValid{ false };
	bool postFromSmaaNow{ false };   // what the passes last read: SMAA's result, or the picture
	bool cropOn{ false };       // 0.1.59: the overscan cropped (3/80 a side, hakuX-lr's)
	struct AaImage {
		VkImage image{ VK_NULL_HANDLE };
		VkDeviceMemory memory{ VK_NULL_HANDLE };
		VkImageView view{ VK_NULL_HANDLE };
	};
	/* 0.0.9: HDR output (Settings > Picture > HDR). The driver retypes the framebuffers as HDR10
	 * (ps5/patches/mesa-27/0019: BT.2020 and the PQ curve, as VLC-PS5 does; param.json's attribute
	 * 0x20000000 lets VideoOut take it). The frame is drawn as for an SDR screen, the picture into
	 * hdrPicture and the menus into hdrUi; hdr.frag makes HDR10's pixels of both in hdrTen (the menus
	 * at the white's level, the game's highlights raised toward the peak), copied into the framebuffer
	 * (the same 32-bit pixels, as VLC-PS5 copies its own). */
	AaImage hdrPicture{}, hdrUi{}, hdrTen{};
	uint32_t hdrW{ 0 }, hdrH{ 0 };
	VkDescriptorSetLayout hdrSetLayout{ VK_NULL_HANDLE };
	VkPipelineLayout hdrPipelineLayout{ VK_NULL_HANDLE };
	VkDescriptorPool hdrPool{ VK_NULL_HANDLE };
	VkDescriptorSet hdrSet{ VK_NULL_HANDLE };
	VkPipeline hdrPipeline{ VK_NULL_HANDLE };
	bool hdrOn{ false };              // the framebuffers are HDR10: each frame is drawn for them
	bool hdrAskedOnce{ false };
	std::string hdrAsked;             // the setting last acted on ("1" on)
	int hdrRange{ -1 };               // the console's output when last read: 1 SDR, 2 HDR, else unknown
	float hdrWhite{ 203.0f }, hdrPeak{ 1000.0f };
	/* 0.0.9: the presenter's time a pass on the GPU, by stage (timestamps at its stages' ends, read once the
	 * pass's slot is done), and on the CPU between passes; a line every 10 s (collectPassTimes) */
	static constexpr uint32_t kStamps = 7;   // the start, the picture in, its passes, FSR1's EASU before RCAS, scaled, the menus, the end
	VkQueryPool passQueries{ VK_NULL_HANDLE };
	bool passStamped[8]{};
	double stampNs{ 1.0 };
	uint64_t stampMask{ ~0ull };
	struct PassTimes {
		double sum[kStamps]{}, worst[kStamps]{};
		uint64_t passes{ 0 }, over8{ 0 }, over16{ 0 };
		double gapSum{ 0.0 }, gapWorst{ 0.0 }, lastAt{ 0.0 }, logAt{ 0.0 };
		uint64_t gaps{ 0 }, gapsLong{ 0 };
		/* 1.0.2: the frame's copy (pshx_core_take_frame_into: a submit on the HLE GPU's one queue and a
		 * wait for it, so behind whatever the HLE renderer queued before it), on the passes that took one */
		double takeSum{ 0.0 }, takeWorst{ 0.0 };
		uint64_t takes{ 0 }, takesLong{ 0 };
	} passTimes;
	/* 1.0.2: when this pass's acquire let it go (the display's pace): the gaps are counted from it, not
	 * from the command buffer's start, which came after the frame's copy and its wait */
	double passAcquiredAt{ 0.0 };
	/* 0.0.9: Settings > Graphics > Adjust HDR brightness: the highlights' test (step 0: an X in a square
	 * at the brightest, gone where the TV's peak is reached), then the white level's (step 1); the
	 * values as the settings' choices, saved at the end */
	struct HdrCal {
		bool open{ false };
		int step{ 0 };
		std::string peak, white;
	} hdrCal;
	AaImage smaaEdges{}, smaaWeights{}, smaaOut{}, smaaArea{}, smaaSearch{};
	AaImage postA{};
	/* 0.0.9: Brightness, Contrast and Colour (adjust.frag, a game's own): a pass after Debanding's (into
	 * postB when both are on, else postA); adjustParams its vec4 (the power, the contrast, the colour) */
	AaImage postB{};
	VkPipeline postAdjust{ VK_NULL_HANDLE };
	VkDescriptorSet postFromA{ VK_NULL_HANDLE }, presentFromB{ VK_NULL_HANDLE };
	bool adjustOn{ false }, postTwoNow{ false };
	float adjustParams[4]{ 1.0f, 1.0f, 1.0f, 0.0f };
	AaImage ssaaDown{};         // 0.0.9: SSAA + SMAA: the picture at the screen's size
	AaImage rcasIn{};           // FSR1's EASU at the screen's size, RCAS's input (ensureRcas)
	uint32_t rcasW{ 0 }, rcasH{ 0 };
	VkDescriptorSet rcasSet{ VK_NULL_HANDLE };   // the present pipelines' layout, rcasIn
	uint32_t downW{ 0 }, downH{ 0 };
	uint32_t postW{ 0 }, postH{ 0 };
	uint32_t smaaW{ 0 }, smaaH{ 0 };
	VkImageView smaaPictureView{ VK_NULL_HANDLE };   // the picture the sets were written for
	bool smaaValid{ false };                         // smaaOut holds the current picture
	VkSampler pointSampler{ VK_NULL_HANDLE };
	VkDescriptorPool smaaPool{ VK_NULL_HANDLE };
	VkDescriptorSetLayout smaaSetLayout{ VK_NULL_HANDLE };
	VkPipelineLayout smaaPipelineLayout{ VK_NULL_HANDLE };
	VkDescriptorSet smaaEdgeSet{ VK_NULL_HANDLE }, smaaWeightSet{ VK_NULL_HANDLE }, smaaBlendSet{ VK_NULL_HANDLE },
		smaaPresentSet{ VK_NULL_HANDLE };
	VkPipeline smaaEdge{ VK_NULL_HANDLE }, smaaWeight{ VK_NULL_HANDLE }, smaaBlend{ VK_NULL_HANDLE },
		pipelineSsaa{ VK_NULL_HANDLE };
	double fpsSince{ -1.0 };
	double lastPictureAt{ 0.0 };   // when the last game frame was taken (the frame rate's clock)
	bool holdSaid{ false };
	uint64_t fpsPictures{ 0 };
	float fps{ 0.0f };
	// 0.1.28: the stall probe (a game without a new frame for 0.4 s: where its CPU's thread is)
	uint64_t probePictures{ 0 };
	double probeLastFrame{ -1.0 }, probeNext{ 0.0 };
	unsigned probeThisStall{ 0 }, probeTotal{ 0 };
	int probeWanted{ -1 };

	/* 0.0.2: the tabs shown: Internal always, USB while the settings show USB drives, Network while
	 * they show the shares. */
	std::vector<int> tabsShown() const
	{
		const PlaceFilter f = placeFilter();
		std::vector<int> t{ TabInternal };
		if (f.usb > 0) {
			t.push_back(TabUsb);
		}
		if (f.network) {
			t.push_back(TabNetwork);
		}
		return t;
	}

	/* 0.0.2: L1 (-1) or R1 (+1): the tab before or after, round and round, at the folder it was
	 * left at. */
	void switchTab(int dir)
	{
		const std::vector<int> t = tabsShown();
		const int n = static_cast<int>(t.size());
		int at = static_cast<int>(std::find(t.begin(), t.end(), tab) - t.begin());
		at = at >= n ? 0 : (at + dir + n) % n;
		if (t[static_cast<size_t>(at)] == tab) {
			return;
		}
		tab = t[static_cast<size_t>(at)];
		pshakux_log("library: the %s tab", tabName(tab));
		openFolder(tabFolder[tab]);
	}

	/* 0.1.43: the places the settings' Game list section shows. */
	PlaceFilter placeFilter() const
	{
		PlaceFilter f;
		f.games = prefs.global("list_games") != "0";
		f.internal = prefs.global("list_internal") != "0";
		f.ext = prefs.global("list_ext") != "0";
		f.network = prefs.global("list_network") != "0";
		f.usb = std::atoi(prefs.global("list_usb").c_str());
		return f;
	}

	/* 0.1.43: L2 (-1) or R2 (+1): the first entry of the previous or the next letter in the list
	 * (folders, then discs, each by name); L2 inside a letter goes to its first entry first. */
	void jumpByLetter(int dir)
	{
		if (entries.empty() || listing) {
			return;
		}
		const int n = static_cast<int>(entries.size());
		const auto key = [&](int i) -> int {
			const LibraryEntry &e = entries[static_cast<size_t>(i)];
			if (e.kind != LibraryEntry::Folder && e.kind != LibraryEntry::Image) {
				return -1;
			}
			return (e.kind == LibraryEntry::Image ? 256 : 0) + static_cast<unsigned char>(letterOf(e.name));
		};
		int i = selected >= 0 && selected < n ? selected : 0;
		int to = i;
		if (dir > 0) {
			const int k = key(i);
			int j = i + 1;
			while (j < n && key(j) == k) {
				j++;
			}
			to = j < n ? j : n - 1;
		} else {
			if (key(i) < 0) {
				return;
			}
			int s0 = i;
			while (s0 > 0 && key(s0 - 1) == key(i)) {
				s0--;
			}
			if (s0 < i) {
				to = s0;
			} else if (s0 > 0 && key(s0 - 1) >= 0) {
				to = s0 - 1;
				while (to > 0 && key(to - 1) == key(s0 - 1)) {
					to--;
				}
			}
		}
		if (to != i || selected != to) {
			selected = to;
		}
		if (key(to) >= 0) {
			jumpLetter = letterOf(entries[static_cast<size_t>(to)].name);
			jumpSince = now_seconds();
		}
	}

	/* 0.1.45: a cover's image for ImGui (null when not ready: asked for, downloading, or none), its size in
	 * *w, *h. A frame decodes and uploads at most two. */
	ImTextureID coverImage(const std::string &name, float *w, float *h)
	{
		return coverImage(std::vector<std::string>{ name }, w, h);
	}

	/* 0.0.2: the first of names with a cover (ogbox::coverNames) */
	ImTextureID coverImage(const std::vector<std::string> &names, float *w, float *h)
	{
		if (names.empty() || prefs.global("list_covers") == "0") {
			return nullptr;
		}
		std::string path;
		if (ogbox::Covers::get().findAny(names, path) != ogbox::Covers::State::Ready) {
			return nullptr;
		}
		return fileImage(path, path, w, h, true);
	}

	/* 0.1.53: an image file (a cover, a save state's picture) as an image ImGui draws, kept under key
	 * (a state's path and time: a new save is another key); cover: one unreadable is removed. */
	ImTextureID fileImage(const std::string &path, const std::string &key, float *w, float *h, bool cover = false)
	{
		auto it = coverTex.find(key);
		if (it == coverTex.end()) {
			if (coverUploads >= 4) {
				return nullptr;
			}
			/* 0.0.4: decoded on the decoder's thread; here only uploaded */
			Decoded d;
			if (!coverDecoder.take(path, d)) {
				coverDecoder.request(path);
				return nullptr;
			}
			coverUploads++;
			CoverTex t;
			stbi_uc *pixels = d.px;
			const int iw = d.w, ih = d.h;
			if (d.failed) {
				/* 0.0.4: kept (it may be a picture of your own: PSFlyCast never deletes one), not
				 * tried again this run */
				t.failed = true;
				if (cover) {
					pshakux_log("covers: %s cannot be read (a PNG or JPEG up to 2048 x 2048): not shown", path.c_str());
				}
				coverTex.emplace(key, std::move(t));
				return nullptr;
			}
			t.tex.fromBuffer(pixels, static_cast<VkDeviceSize>(iw) * ih * 4, VK_FORMAT_R8G8B8A8_UNORM, static_cast<uint32_t>(iw),
				static_cast<uint32_t>(ih), vulkanDevice, queue);
			stbi_image_free(pixels);
			t.set = ui.addTexture(t.tex.sampler, t.tex.view);
			t.w = static_cast<uint32_t>(iw);
			t.h = static_cast<uint32_t>(ih);
			/* 0.1.50: drawn now (0.1.45 left it 0: the new cover was always the least used one, never
			 * let go, and the cache grew until the overlay's 96 image slots ran out) */
			t.used = framesDrawn;
			if (t.set == VK_NULL_HANDLE) {
				t.tex.destroy();   // (no slot: drawn as a placeholder, tried again later)
				return nullptr;
			}
			it = coverTex.emplace(key, std::move(t)).first;
			while (coverTex.size() > 48) {
				// the least recently drawn one goes (its image destroyed once no frame in flight draws it)
				auto old = coverTex.begin();
				for (auto c = coverTex.begin(); c != coverTex.end(); ++c) {
					if (c->second.used < old->second.used) {
						old = c;
					}
				}
				if (old == it) {
					break;
				}
				coverRetired.emplace_back(framesDrawn + 4, std::move(old->second));
				coverTex.erase(old);
			}
		}
		CoverTex &t = it->second;
		t.used = framesDrawn;   // 1.0.4: a failed one too (it was always the first let go, then read again)
		if (t.failed || t.set == VK_NULL_HANDLE) {
			return nullptr;
		}
		*w = static_cast<float>(t.w);
		*h = static_cast<float>(t.h);
		return reinterpret_cast<ImTextureID>(t.set);
	}

	/* Each frame: the covers no frame in flight draws any more destroyed. */
	void coverHousekeeping()
	{
		coverUploads = 0;
		for (size_t i = 0; i < coverRetired.size();) {
			if (framesDrawn >= coverRetired[i].first) {
				/* 1.0.4: one that never became a texture (a picture that couldn't be read, kept as "failed")
				 * has no device: destroy() read it through null when the cache let it go */
				if (coverRetired[i].second.set != VK_NULL_HANDLE) {
					ui.freeTexture(coverRetired[i].second.set);
				}
				if (coverRetired[i].second.tex.device) {
					coverRetired[i].second.tex.destroy();
				}
				coverRetired.erase(coverRetired.begin() + static_cast<long>(i));
			} else {
				i++;
			}
		}
	}

	/* 0.0.2: the names a disc's cover may go by, best first (ogbox::coverNames): the file's, then its
	 * title ID's records once a disc's certificate was read (info, or one read before: coverTitles,
	 * so the list's tiles fall back as the details do). 0.1.45 to 0.0.1 took the title ID's record
	 * alone once it was known, and a cover libretro has under the file's release went. */
	struct CoverTitle {
		uint32_t titleId, regions, version;
	};
	std::unordered_map<std::string, CoverTitle> coverTitles;   // file name: its certificate's

	/* 0.0.3: with the other sources (ogbox::coverSources): MobCat's scan first, the disc's title
	 * image last (path: the disc's) */
	std::vector<std::string> coverNames(const std::string &fileName, const OgboxGameInfo *info = nullptr,
		const std::string &path = std::string())
	{
		if (info && info->ok && info->title_id) {
			coverTitles[fileName] = { info->title_id, info->regions, info->version };
			return ogbox::coverSources(fileName, path, info->title_id, info->regions, info->version);
		}
		const auto it = coverTitles.find(fileName);
		return it == coverTitles.end() ? ogbox::coverSources(fileName, path)
			: ogbox::coverSources(fileName, path, it->second.titleId, it->second.regions, it->second.version);
	}

	std::vector<std::string> coverNames(const LibraryEntry &e, const OgboxGameInfo *info = nullptr)
	{
		return coverNames(e.name, info, e.kind == LibraryEntry::Image ? e.path : std::string());
	}

	/* Opens a folder ("" for the places), listing it on a thread of its own. */
	/* 1.1.9: the discs in the disc drives (platform/ps5_drive.h), and what was read of each game's */
	struct DriveInfos {
		std::mutex mutex;
		std::map<std::string, OgboxGameInfo> byPath;
	};
	std::shared_ptr<DriveInfos> driveInfos = std::make_shared<DriveInfos>();
	std::vector<ogbox::drive::State> driveStates;
	unsigned driveGeneration{ 0 };
	bool driveWatch{ false };
	/* Not offered in the menus yet: no drive is looked at and no disc is listed. To offer it: true here,
	 * and a setting for it on the Game list's page. */
	static constexpr bool kDiscDrives = false;

	static bool driveGame(const std::shared_ptr<DriveInfos> &infos, const std::string &path, OgboxGameInfo &info)
	{
		std::lock_guard<std::mutex> lock(infos->mutex);
		const auto it = infos->byPath.find(path);
		if (it == infos->byPath.end()) {
			return false;
		}
		info = it->second;
		return true;
	}

	bool discInDrive(const std::string &path) const
	{
		return std::any_of(driveStates.begin(), driveStates.end(), [&](const ogbox::drive::State &s) { return s.path == path; });
	}

	/* The drives' watcher going while the game list is up (never while a game runs), and the list made
	 * again when a disc came or went. */
	void pollDrives()
	{
		if (!kDiscDrives) {
			return;
		}
		const bool want = screen != Screen::Boot && startPath.empty();
		if (want && !driveWatch) {
			driveWatch = true;
			auto infos = driveInfos;
			ogbox::drive::startWatching([infos](const std::string &path) {
				OgboxGameInfo info{};
				{
					std::lock_guard<std::mutex> disc(g_discInfoMutex);
					ogbox_game_info(path.c_str(), &info);
				}
				if (!info.ok) {
					return std::string();
				}
				/* its Redump name when its title ID is known (its cover and description go by it) */
				const ogbox::DiscRecord *rec = info.title_id ? ogbox::GameDb::get().byTitle(info.title_id, std::string(), info.regions) : nullptr;
				const std::string name = rec ? rec->name : info.title[0] ? std::string(info.title) : std::string("Xbox game");
				std::lock_guard<std::mutex> lock(infos->mutex);
				infos->byPath[ogbox::drive::discPath(ogbox::drive::deviceOf(path), name)] = info;
				return name;
			});
		}
		const unsigned g = ogbox::drive::generation();
		if (g == driveGeneration || !startPath.empty()) {
			return;
		}
		driveGeneration = g;
		std::vector<ogbox::drive::State> now = ogbox::drive::drives();
		for (const ogbox::drive::State &s : now) {
			const bool had = std::any_of(driveStates.begin(), driveStates.end(), [&](const ogbox::drive::State &o) {
				return o.device == s.device && o.path == s.path && o.note == s.note;
			});
			if (had) {
				continue;
			}
			if (s.xbox) {
				OgboxGameInfo info{};
				if (driveGame(driveInfos, s.path, info)) {
					coverTitles[baseName(s.path)] = { info.title_id, info.regions, info.version };
				}
				showToast("Disc: " + ogbox::shortName(baseName(s.path)));
			} else if (!s.note.empty()) {
				showToast("The disc in the drive can't be played (see its card).");
			}
		}
		driveStates = std::move(now);
		if (folder.empty() && !listing) {
			const std::string keep = selected >= 0 && selected < static_cast<int>(entries.size())
				? (entries[static_cast<size_t>(selected)].path.empty() ? entries[static_cast<size_t>(selected)].name
					: entries[static_cast<size_t>(selected)].path)
				: std::string();
			openFolder(std::string(), keep);
		}
	}

	/* The card of a drive with a disc in it. */
	void openDriveCard(const std::string &device)
	{
		const auto it = std::find_if(driveStates.begin(), driveStates.end(), [&](const ogbox::drive::State &s) { return s.device == device; });
		if (it == driveStates.end()) {
			return;
		}
		const ogbox::drive::State s = *it;
		const auto eject = [this](const std::string &dev) {
			showToast("Ejecting the disc...");
			auto news = driveNews;
			std::thread([news, dev]() {
				std::string error;
				if (!ogbox::drive::eject(dev, error)) {
					std::lock_guard<std::mutex> lock(news->mutex);
					news->text = error;
				}
			}).detach();
		};
		if (s.xbox) {
			openPopup(ogbox::shortName(baseName(s.path)), std::string("In ") + (s.own ? "the console's drive." : "the USB drive."),
				{ "Open the game's page", "Eject the disc", "Go back" }, [this, s, eject](int i) {
					if (i == 0) {
						openGamePage({ LibraryEntry::Image, baseName(s.path), s.path, 0, std::string() });
					} else if (i == 1) {
						eject(s.device);
					}
				}, 0);
			return;
		}
		openPopup(s.own ? "Disc in the console's drive" : "Disc in the USB drive", s.note, { "Eject the disc", "Go back" }, [s, eject](int i) {
			if (i == 0) {
				eject(s.device);
			}
		}, 1);
	}
	struct DriveNews {
		std::mutex mutex;
		std::string text;
	};
	std::shared_ptr<DriveNews> driveNews = std::make_shared<DriveNews>();

	void openFolder(const std::string &path, const std::string &select = std::string())
	{
		folder = path;
		if (!path.empty()) {
			tab = tabOfPath(path);   // 0.0.2: a folder is in its place's tab
		}
		tabFolder[tab] = path;
		selectName = select;
		entries.clear();
		listError.clear();
		selected = 0;
		listing.reset();
		preferGame = select.empty();   // 0.0.3: a new listing chooses its first game
		lastGame = lastCard = -1;
		if (path.empty()) {
			const PlaceFilter f = placeFilter();
			for (const LibraryEntry &place : listPlaces(&f)) {
				if (tabOfPath(place.path) == tab) {
					entries.push_back(place);
				}
			}
			/* 1.1.9: a disc in a drive: its game first, and a card for the drive (in both tabs: which one a
			 * drive belongs under isn't always plain) */
			if (tab != TabNetwork) {
				for (const ogbox::drive::State &s : driveStates) {
					if (s.xbox) {
						entries.push_back({ LibraryEntry::Image, baseName(s.path), s.path, 0,
							s.own ? std::string("In the console's drive") : std::string("In the USB disc drive") });
					}
					if (s.xbox || !s.note.empty()) {
						entries.push_back({ LibraryEntry::Drive, s.own ? "Disc drive" : "USB disc drive", s.device, 0,
							s.xbox ? ogbox::shortName(baseName(s.path)) : std::string("Can't be played") });
					}
				}
			}
			/* 0.0.3: a tab's home: its places and what OGBox has as cards, the games played last
			 * from its places along the covers' row */
			if (tab == TabInternal) {
				if (dashboardPresent(boot.hdd.empty() ? ogbox::storagePath("hdd") : boot.hdd)) {
					entries.push_back({ LibraryEntry::Dashboard, "Xbox dashboard", "none", 0, std::string() });
				}
				entries.push_back({ LibraryEntry::Hdd, "Xbox hard disk", std::string(), 0, std::string() });
			}   // 0.0.6: no "Add a network share" card: the shares are Settings > Network and shares
			for (const auto &played : ogbox::recentlyPlayed(60)) {
				const std::string &game = played.second;
				if (tabOfPath(game) != tab || !isDiscImage(baseName(game)) || ogbox::drive::isDiscPath(game)) {
					continue;
				}
				struct stat st;
				if (!ps5vfs_is_virtual(game.c_str()) && stat(game.c_str(), &st) != 0) {
					continue;   // (gone, or its drive not plugged in)
				}
				/* 1.0.4: an extracted game by its folder's name, as its folder lists it (every one was
				 * "default.xbe": one name for the covers and the row) */
				std::string shown = baseName(game);
				if (!strcasecmp(shown.c_str(), "default.xbe")) {
					const size_t cut = game.find_last_of('/');
					const std::string parent = cut == std::string::npos ? std::string() : baseName(game.substr(0, cut));
					if (!parent.empty()) {
						shown = parent;
					}
				}
				entries.push_back({ LibraryEntry::Image, shown, game, 0,
					shown == baseName(game) ? std::string() : std::string("Extracted game (a folder)") });
				if (entries.size() > 40) {
					break;
				}
			}
			pickSelection();
			return;
		}
		auto job = std::make_shared<Listing>();
		listing = job;
		std::thread([job, path]() {
			std::vector<LibraryEntry> found;
			std::string error;
			const bool ok = listFolder(path, found, error);
			std::lock_guard<std::mutex> lock(job->mutex);
			job->entries = std::move(found);
			job->error = error;
			job->ok = ok;
			job->done = true;
		}).detach();
	}

	void pickSelection()
	{
		if (selectName.empty()) {
			return;
		}
		for (size_t i = 0; i < entries.size(); i++) {
			if (entries[i].name == selectName || entries[i].path == selectName) {
				selected = static_cast<int>(i);
				break;
			}
		}
		selectName.clear();
	}

	/* The listing's result into the list, when it has come. */
	void collectListing()
	{
		if (!listing) {
			return;
		}
		/* (a copy kept to the end: listing.reset() below would otherwise free the mutex still held) */
		const std::shared_ptr<Listing> job = listing;
		std::lock_guard<std::mutex> lock(job->mutex);
		if (!listing->done) {
			return;
		}
		/* 0.0.6: no Up card in a network share: its folder is the one Settings > Network and shares
		 * names (CIRCLE still goes back) */
		const bool upCard = tab != TabNetwork;
		if (listing->ok) {
			entries.clear();
			if (upCard) {
				entries.push_back({ LibraryEntry::Up, "..", parentOf(folder), 0, std::string() });
			}
			entries.insert(entries.end(), listing->entries.begin(), listing->entries.end());
			for (const LibraryEntry &e : listing->entries) {
				if (e.kind == LibraryEntry::Image) {
					listedGames.insert(e.name);   // 1.0.4: the cheats for your games (yourTitles)
				}
			}
			if (prefs.global("list_sort") == "played") {
				// 0.1.45: the discs played last first (folders stay first, by name)
				std::stable_sort(entries.begin() + (upCard ? 1 : 0), entries.end(), [](const LibraryEntry &a, const LibraryEntry &b) {
					if (a.kind != b.kind) {
						return a.kind == LibraryEntry::Folder;
					}
					return a.kind == LibraryEntry::Image && ogbox::playedAt(a.path) > ogbox::playedAt(b.path);
				});
			}
			writeLastFolder(folder);
			pshakux_log("library: %s: %zu entries", folder.c_str(), entries.size() - (upCard ? 1 : 0));
		} else {
			listError = listing->error;
			{
				std::lock_guard<std::mutex> lock(g_vfsErrorMutex);
				if (!g_vfsError.empty() && ps5vfs_is_virtual(folder.c_str())) {
					listError += " - " + g_vfsError;
				}
			}
			entries.clear();
			if (upCard) {
				entries.push_back({ LibraryEntry::Up, "..", parentOf(folder), 0, std::string() });
			}
			pshakux_log("library: %s cannot be listed: %s", folder.c_str(), listError.c_str());
		}
		listing.reset();
		pickSelection();
	}

	/* The folder above, or the places from a place's own folder. */
	void goUp()
	{
		if (folder.empty()) {
			/* 0.0.2: nothing above a tab's places: CIRCLE asks before closing OGBox (Crux2's way) */
			openPopup("Close OGBox?", "Are you sure?", { "Close OGBox", "Go back" }, [this](int i) {
				if (i == 0) {
					pshakux_log("library: Quit OGBox (CIRCLE, confirmed)");
					leaveAfterWrites("OGBox closes", [this]() {
						prefs.flush();   // 0.0.7: settings not yet written
						quit = true;
					});
				}
			}, 1);
			return;
		}
		for (const LibraryEntry &place : listPlaces()) {
			if (place.path == folder) {
				openFolder(std::string(), place.path);
				return;
			}
		}
		const std::string up = parentOf(folder);
		openFolder(up == "/" || up == "/mnt" || up == "/smb" ? std::string() : up, baseName(folder));
	}

	void activate(const LibraryEntry &entry)
	{
		switch (entry.kind) {
		case LibraryEntry::Place:
		case LibraryEntry::Folder:
			openFolder(entry.path);
			break;
		case LibraryEntry::Up:
			goUp();
			break;
		case LibraryEntry::Image: {
			std::string key;
			if (details && detailsPath == entry.path) {
				std::lock_guard<std::mutex> lock(details->mutex);
				if (details->done && details->info.ok) {
					key = details->info.key;
				}
			}
			startGame(entry.path, key);
			break;
		}
		case LibraryEntry::Quit:
			pshakux_log("library: Quit OGBox");
			leaveAfterWrites("OGBox closes", [this]() {
				prefs.flush();   // 0.0.7: settings not yet written
				quit = true;
			});
			break;
		case LibraryEntry::Settings:
			openSettings(std::string(), std::string());
			break;
		case LibraryEntry::Dashboard:
			startGame("none", std::string(), 2);   // 1.0.4: with a game's checks (the data folder there)
			break;
		case LibraryEntry::Hdd:
			openHdd(0);
			break;
		case LibraryEntry::Drive:
			openDriveCard(entry.path);
			break;
		case LibraryEntry::AddShare:
			openSettings(std::string(), std::string());
			openSettingsPage(SP_NETWORK);
			openShareForm(-1);
			break;
		}
	}

	/* 0.0.2: a game started from the list or its page goes on where it was left when there is a
	 * state of that (Quit, and save where I am promises it: "to go on from there next time"); the
	 * player chooses. Started plainly before, it began again from the start, the state only
	 * reachable through Load state. */
	/* how (0.0.3): 0 asks where to start when there is a state of where it was left, 1 goes on from
	 * there (the home's CROSS: its button says Continue), 2 starts from the beginning. */
	void startGame(const std::string &path, const std::string &key, int how = 0)
	{
		if (!startPath.empty()) {
			return;
		}
		/* 0.0.3: the data folder on a drive that isn't plugged in (a USB stick chosen at the first
		 * start): the game started with no Xbox hard disk, left at once to the dashboard, and the
		 * screen only said "The game left". Not started now: OGBox says what's missing. */
		const std::string root = ogbox::storageRoot();
		if (boot.hdd == ogbox::storagePath("hdd") && !isFolder(root)) {
			pshakux_log("library: the data folder %s isn't there: %s not started", root.c_str(), path.c_str());
			openPopup("Data folder not found",
				"OGBox keeps the Xbox hard disk (your saves), the caches and the covers in " + root +
				", which isn't there: the drive it's on may be unplugged. Plug it in and start the game again, "
				"or choose another data folder (it starts with an empty hard disk; the one on the drive stays as it is).",
				{ "Choose another data folder", "Go back" }, [this](int i) {
					if (i == 0) {
						openStorage(false);
					}
				}, 1);
			return;
		}
		if (ogbox::drive::isDiscPath(path) && !discInDrive(path)) {
			showToast("The game's disc isn't in the drive.");
			return;
		}
		std::string gameKey = key;
		if (gameKey.empty() && path != "none") {
			OgboxGameInfo info{};   // (the list's details not read yet: its disc's title ID now)
			if (driveGame(driveInfos, path, info)) {
				gameKey = info.key;
			} else if (ogbox_game_info(path.c_str(), &info) && info.ok) {
				gameKey = info.key;
			}
		}
		const ogbox::StateSlot left = gameKey.empty() ? ogbox::StateSlot() : ogbox::stateSlot(gameKey, ogbox::kQuitSlot);
		const auto go = [this, path](const std::string &state) {
			startState = state;
			startPath = path;
			startDelay = 2;   // a frame or two to say so before the relaunch
			gp.open = false;
			if (path == "none") {
				pshakux_log("library: starting the Xbox dashboard");
			} else if (state.empty()) {
				pshakux_log("library: starting %s", path.c_str());
			} else {
				pshakux_log("library: starting %s where it was left (%s)", path.c_str(), state.c_str());
			}
		};
		if (!left.used || how == 2 || insigniaOn(gameKey)) {   // 1.0.4: with Insignia no state (it stays for later)
			go(std::string());
			return;
		}
		if (how == 1) {
			go(left.path);
			return;
		}
		const std::string state = left.path;
		openPopup("Where you left off", "Saved " + ogbox::dateText(left.mtime) + ". Go on from there?",
			{ "Go on from there", "Start from the beginning", "Go back" }, [go, state](int i) {
				if (i == 0) {
					go(state);
				} else if (i == 1) {
					go(std::string());
				}
			});
	}

	/* Back to the game list from a game: the title starts again with no game named. */
	/* OGBox 0.1.25: the boot log on the disk now: a console that goes down while a game is left
	 * keeps the lines that say how far the exit got. */
	static void syncLog()
	{
		/* IC: timed: three of these on the way out of a game, and the log showed about 0.7 s unaccounted
		 * for after each of the last two (applying a setting: 2.3 s from the state saved to the relaunch) */
		const double t0 = now_seconds();
		/* 0.0.3: the lines the log's writer still holds; IC's log: the drain's copy to klog was
		 * 0.5-0.8 s of each of these, the file and its fsync a few ms: the file only here,
		 * pshakux_relaunch drains once before the new process */
		pshakux_log_flush();
		const double t1 = now_seconds();
		const int fd = pshakux_log_fd();
		if (fd >= 0) {
			fsync(fd);
		}
		const double t2 = now_seconds();
		if (t2 - t0 >= 0.02) {
			pshakux_log("ogbox: the log synced: its writer flushed in %.0f ms, fsync %.0f ms", (t1 - t0) * 1e3,
				(t2 - t1) * 1e3);
		}
	}

	/* OGBox 0.1.25: before the title is replaced, nothing of the game left running: the guest
	 * paused, the emulated GPU's work and the presenter's finished. Leaving a game crashed the
	 * console most times (0.1.24, Burnout 3: the log stopped before the exit's own lines). */
	void quiesceForExit()
	{
		const double t0 = now_seconds();
		prefs.flush();   // 0.0.7: settings changed and not yet written
		if (now_seconds() - t0 >= 0.02) {
			pshakux_log("ogbox: the settings written in %.0f ms", (now_seconds() - t0) * 1e3);
		}
		syncLog();
		pshx_core_quiesce();
		syncLog();
		const VkResult r = vkDeviceWaitIdle(device);
		pshakux_log("ogbox: the presenter's GPU work done (%d)", static_cast<int>(r));
		syncLog();
	}

	/* 0.0.6: the share's disc image looked for again, once a second; the game started when it answers */
	void pollShareWait()
	{
		const double now = now_seconds();
		if (shareWait.result && shareWait.result->load() == 1) {
			shareWait.active = false;
			shareWait.result.reset();
			pshakux_log("ogbox: the share answered after %.1f s: starting the game", now - shareWait.since);
			struct stat st;
			if (ps5vfs_stat(boot.image.c_str(), &st) == 0) {
				pshakux_log("ogbox: disc image %s, %lld bytes", boot.image.c_str(), static_cast<long long>(st.st_size));
			}
			configureRun();
			if (configured) {
				pshakux_log("ogbox: starting the core");
				pshx_core_start();
			}
			return;
		}
		if ((!shareWait.result || shareWait.result->load() == 2) && now >= shareWait.nextTry) {
			shareWait.nextTry = now + 1.0;
			auto result = std::make_shared<std::atomic<int>>(0);
			shareWait.result = result;
			const std::string image = boot.image;
			std::thread([result, image]() {
				struct stat st;
				result->store(ps5vfs_stat(image.c_str(), &st) == 0 ? 1 : 2);
			}).detach();
		}
	}

	/* 0.0.9: then() once nothing is left on its way to the disk: at once when nothing is, else with
	 * the game paused and a bar along the bottom, a frame at a time (pollLeave): the game's writes
	 * (a save among them) and its files' syncs and closes always, a save sync to a share or USB drive
	 * to the end of the save it is copying, the cache drives' held bytes unless CIRCLE leaves them
	 * (the game finds those files missing and copies them again). */
	/* 1.1.8: a game left in the middle of its save (some of the save's writes not asked for yet: nothing
	 * was on its way to the disk) kept half a save. It goes on, without the controller, until the save is
	 * whole, then stands still for the rest. */
	void leaveAfterWrites(const char *what, std::function<void()> then, const char *title = "")
	{
		if (leave.active) {
			return;
		}
		const bool saving = !library && pshx_core_saving();
		PshxWrites w;
		const bool writing = pshx_core_writes(&w);
		const bool syncing = ogbox::saveSyncRunning();
		if (!writing && !syncing && !saving) {
			then();
			return;
		}
		relaunchAsked = true;   // no second exit meanwhile (the guest's own reboot among them)
		if (saving) {
			const PshxPad none{};
			for (int player = 0; player < PAD_PLAYERS; player++) {
				pshx_core_set_pad(static_cast<unsigned>(player), &none);
			}
			pshx_core_pause(false);
			pshakux_log("ogbox: %s: the game is in the middle of its save: it goes on until that is done", what);
		} else if (pshx_core_state() != PSHX_CORE_IDLE) {
			pshx_core_pause(true);
		}
		if (syncing) {
			ogbox::saveSyncAskStop();
		}
		leave = Leave{};
		leave.active = true;
		leave.then = std::move(then);
		leave.what = what;
		leave.title = title;
		leave.since = leave.lastLog = now_seconds();
		leave.cacheFirst = w.cache_bytes;
		leave.saving = saving;
		pshakux_log("ogbox: %s: waiting for the disk first (the game's writes %u, syncs and closes %u, the cache "
			"drives %.1f MiB held%s)", what, w.writes, w.closes, static_cast<double>(w.cache_bytes) / 1048576.0,
			syncing ? ", a save sync" : "");
	}

	static std::string leafName(const char *path)
	{
		const std::string s = path ? path : "";
		const size_t slash = s.find_last_of("\\/");
		return slash == std::string::npos ? s : s.substr(slash + 1);
	}

	/* What is still being written, for the bar; true when only the cache drives' bytes are left. */
	bool leaveView(ui::WriteBarView *v, const PshxWrites &w, bool syncing)
	{
		std::vector<std::string> parts;
		if (w.writes || w.closes) {
			const unsigned n = w.writes + w.closes;
			std::string part = "The game's files: " + std::to_string(n) + " to finish";
			if (w.closing[0]) {
				part += " (" + leafName(w.closing) + ")";
			}
			parts.push_back(part);
		}
		if (leave.saving && parts.empty()) {
			parts.push_back("The game is finishing its save");
		}
		if (syncing) {
			parts.push_back("Your saves: the copy under way finishing");
		}
		if (w.cache_bytes && !leave.cacheLeft) {
			char mb[32];
			std::snprintf(mb, sizeof(mb), "%.1f MB", static_cast<double>(w.cache_bytes) / 1e6);
			std::string part = std::string("The game's cache drive: ") + mb + " left";
			if (w.cache_file[0]) {
				part += " (" + leafName(w.cache_file) + ")";
			}
			parts.push_back(part);
		}
		const bool cacheOnly = !w.writes && !w.closes && !syncing && !leave.saving && w.cache_bytes;
		v->title = leave.title.empty() ? "Saving before " + leave.what : leave.title;
		v->detail.clear();
		for (size_t i = 0; i < parts.size(); i++) {
			v->detail += (i ? " \xC2\xB7 " : "") + parts[i];
		}
		v->fraction = cacheOnly && leave.cacheFirst
			? 1.0f - static_cast<float>(static_cast<double>(w.cache_bytes) / static_cast<double>(leave.cacheFirst)) : -1.0f;
		v->canSkip = cacheOnly;
		return cacheOnly;
	}

	/* Each frame while an exit waits: its then() once nothing is left. */
	void pollLeave()
	{
		if (!leave.active) {
			return;
		}
		if (leave.saving) {
			const double t = now_seconds() - leave.since;
			const bool still = pshx_core_saving();
			if (still && t < 10.0) {
				return;
			}
			leave.saving = false;
			if (pshx_core_state() != PSHX_CORE_IDLE) {
				pshx_core_pause(true);
			}
			pshakux_log("ogbox: %s: the game's save %s after %.1f s", leave.what.c_str(),
				still ? "still being written: left" : "done", t);
		}
		PshxWrites w;
		pshx_core_writes(&w);
		bool syncing = ogbox::saveSyncRunning();
		const double now = now_seconds();
		/* 1.0.4: a save sync whose place stopped answering held the exit for good (a game's start gives
		 * it 30 s): with only the sync left for 30 s, the exit goes on; the copy it was making is marked
		 * in its list and made again at the next sync */
		if (syncing && !w.writes && !w.closes) {
			if (leave.syncAlone < 0.0) {
				leave.syncAlone = now;
			} else if (now - leave.syncAlone >= 30.0) {
				pshakux_log("ogbox: %s: the save sync still copying after 30 s (its place may not be answering): left",
					leave.what.c_str());
				syncing = false;
			}
		} else {
			leave.syncAlone = -1.0;
		}
		const bool saves = w.writes || w.closes || syncing;
		if (!saves && (!w.cache_bytes || leave.cacheLeft)) {
			pshakux_log("ogbox: %s: the disk's writes done after %.1f s%s", leave.what.c_str(), now - leave.since,
				leave.cacheLeft && w.cache_bytes ? " (the cache drives' last bytes left)" : "");
			std::function<void()> then = std::move(leave.then);
			leave.active = false;
			then();
			return;
		}
		if (now - leave.lastLog >= 5.0) {
			leave.lastLog = now;
			pshakux_log("ogbox: %s: still writing (the game's writes %u, syncs and closes %u, the cache drives %.1f MiB)",
				leave.what.c_str(), w.writes, w.closes, static_cast<double>(w.cache_bytes) / 1048576.0);
		}
	}

	/* The controller while an exit waits: CIRCLE leaves the cache drives' bytes when only they are left. */
	void leaveInput(uint32_t pressed)
	{
		PshxWrites w;
		pshx_core_writes(&w);
		const bool cacheOnly = !w.writes && !w.closes && !leave.saving && !ogbox::saveSyncRunning() && w.cache_bytes;
		if ((pressed & PAD_CIRCLE) && cacheOnly && !leave.cacheLeft) {
			leave.cacheLeft = true;
			pshakux_log("ogbox: %s: the cache drives' last %.1f MiB left (CIRCLE)", leave.what.c_str(),
				static_cast<double>(w.cache_bytes) / 1048576.0);
		}
	}

	void relaunchToLibrary()
	{
		leaveAfterWrites("going back to the game list", [this]() { relaunchToLibraryNow(); });
	}

	void relaunchToLibraryNow()
	{
		relaunchAsked = true;
		const char *args[] = { "--back", nullptr };   // 0.1.43: straight to the list, fading in
		pshakux_log("ogbox: back to the game list");
		quiesceForExit();
		const int r = pshakux_relaunch(args);
		pshakux_log("ogbox: the relaunch was refused (%#x): quitting", static_cast<unsigned>(r));
		prefs.flush();   // 0.0.7: settings not yet written
		quit = true;
	}

	/* The guest rebooted into another XBE: the title starts again with the same disc, hard disk and
	 * options, and hakuX's "relaunch" (it boots the XBE the launch data names). */
	void relaunchForGuest()
	{
		leaveAfterWrites("the game's next part", [this]() { relaunchForGuestNow(); });
	}

	void relaunchForGuestNow()
	{
		relaunchAsked = true;
		std::vector<std::string> words = { "--boot", boot.image, "--hdd", boot.hdd, "--relaunch" };
		for (const std::string &option : boot.options) {
			if (static_cast<size_t>(&option - boot.options.data()) < boot.bootTxtOptions) {
				continue;   // boot.txt's: the next run reads them itself (passed too, they doubled at each switch)
			}
			if (!option.empty() && option != "relaunch" && option.rfind("loadstate=", 0) != 0) {
				words.push_back("--option");
				words.push_back(option);
			}
		}
		std::vector<const char *> args;
		for (const std::string &word : words) {
			args.push_back(word.c_str());
		}
		args.push_back(nullptr);
		saveFrozenFrame();
		quiesceForExit();
		const int r = pshakux_relaunch(args.data());
		/* the title goes on: the quick menu (its way back to the list) open to the player again, the
		 * guest's reboot not asked for again each frame */
		pshakux_log("ogbox: the relaunch for the game's next XBE was refused (%#x)", static_cast<unsigned>(r));
		std::remove(frozenPath().c_str());
		guestRelaunchRefused = true;
		relaunchAsked = false;
		showToast("The console refused to start the game's next part (" + std::to_string(r) + ").");
	}

	/* 0.0.2: a game starting another XBE keeps its picture: the last frame, kept for the title as it
	 * starts again (the frozen frame, shown until the new XBE's first instead of the boot screen). */
	static std::string frozenPath()
	{
		return ogbox::storagePath("cache") + "/xbe-switch-frame.bin";
	}

	void saveFrozenFrame()
	{
		if (!havePicture || showingLogo || pictureBuffer < 0 || !picture.width || !picture.height) {
			return;
		}
		settleStaging(static_cast<size_t>(pictureBuffer));   // one device: its GPU copy done
		const Staging &s = staging[static_cast<size_t>(pictureBuffer)];
		const size_t bytes = size_t(picture.width) * picture.height * 4;
		if (!s.mapped || s.size < bytes) {
			return;
		}
		mkdir(ogbox::storagePath("cache").c_str(), 0777);
		const std::string path = frozenPath();
		FILE *f = std::fopen(path.c_str(), "wb");
		if (!f) {
			return;
		}
		const float aspect = displayAspect();
		const uint32_t head[4] = { 0x4652474fu /* "OGRF" */, picture.width, picture.height, 0 };
		bool ok = std::fwrite(head, sizeof(head), 1, f) == 1 && std::fwrite(&aspect, sizeof(aspect), 1, f) == 1 &&
			std::fwrite(s.mapped, 1, bytes, f) == bytes;
		ok = std::fclose(f) == 0 && ok;
		pshakux_log("presenter: the last frame (%ux%u) kept for the game's next XBE: %s", picture.width, picture.height,
			ok ? "saved" : std::strerror(errno));
		if (!ok) {
			std::remove(path.c_str());
		}
	}

	/* The kept frame, read once and removed (true: it is the picture until the first frame). */
	bool loadFrozenFrame()
	{
		const std::string path = frozenPath();
		FILE *f = std::fopen(path.c_str(), "rb");
		if (!f) {
			return false;
		}
		uint32_t head[4] = {};
		float aspect = 0.0f;
		bool ok = std::fread(head, sizeof(head), 1, f) == 1 && head[0] == 0x4652474fu && head[1] && head[2] &&
			head[1] <= 8192 && head[2] <= 8192 && std::fread(&aspect, sizeof(aspect), 1, f) == 1;
		if (ok) {
			frozenPixels.resize(size_t(head[1]) * head[2] * 4);
			ok = std::fread(frozenPixels.data(), 1, frozenPixels.size(), f) == frozenPixels.size();
		}
		std::fclose(f);
		std::remove(path.c_str());
		if (!ok) {
			std::vector<uint8_t>().swap(frozenPixels);
			pshakux_log("presenter: the kept frame at %s could not be read: the boot screen instead", path.c_str());
			return false;
		}
		frozenWidth = head[1];
		frozenHeight = head[2];
		frozenAspect = aspect > 0.1f && aspect < 10.0f ? aspect : 0.0f;
		pshakux_log("presenter: the game's last frame (%ux%u) shown until this XBE's first", frozenWidth, frozenHeight);
		return true;
	}

	VulkanExample() : VulkanExampleBase()
	{
		title = "OGBox";
		apiVersion = VK_API_VERSION_1_3;
		useDynamicRendering = true;
		requiresStencil = true;
		deviceCreatepNextChain = &baseDynamicRenderingFeatures;
		settings.overlay = true;

		pshakux_priority_enable(1);
		pshakux_priority_set(PSHAKUX_ROLE_INTERFACE);
		/* 0.0.1: an update a power cut stopped is undone before anything of the title is read */
		if (OGBoxUpdate::Recover()) {
			pshakux_log("update: an interrupted install was undone");
		}
		mkdir(kDataRoot, 0777);
		chmod(kDataRoot, 0777);
		const std::string props = std::string(kDataRoot) + "/props.txt";
		const int loaded = pshakux_props_load(props.c_str());
		if (loaded >= 0) {
			pshakux_log("ogbox: %d properties from %s", loaded, props.c_str());
		}
		ps5.ownOverlay = true;   // OGBox lays out its own windows (the game list, the status)
		startFileLayer();
		/* 0.1.48: the hard disk in the data folder the player chose (boot.txt's hdd= and --hdd still win) */
		boot.hdd = ogbox::storagePath("hdd");
		/* boot.txt's options every run (0.1.14: a relaunch's arguments no longer leave them out);
		 * then the arguments, which win */
		readBootConfig(boot);
		const bool named = readArguments(boot);
		if (!named && !boot.back && boot.autoboot && !boot.bootTxtImage.empty()) {   // (0.1.43: back is the list)
			boot.image = boot.bootTxtImage;
			boot.source = boot.source + " (autoboot)";
		}
		/* 1.0.4: a crash the last time: said once on the game list (crashTick); its report copied to where
		 * it stays. Nothing starts OGBox again by itself. */
		{
			char what[256] = "", report[256] = "";
			if (pshakux_crash_previous(what, sizeof(what), report, sizeof(report), boot.image.empty() ? 1 : 0)) {
				const bool copied = std::strstr(report, "ogbox-crash.log") != nullptr;
				crashNotice = std::string("OGBox stopped unexpectedly last time (") + what + "); its report is in " + report +
					(copied ? ". To report the problem, copy that file, and ogbox-boot.previous.log before OGBox starts again."
							: ". To report the problem, copy that file before OGBox starts again.");
			}
		}
		if (boot.image.empty()) {
			library = true;
			prefs.load();
			/* 0.0.1: a newer OGBox on GitHub, asked at each start (not back from a game) unless
			 * Settings > Interface says not to; nothing is downloaded without asking */
			OGBoxUpdate::Start();
			if (!boot.back && prefs.global("update_check") != "0") {
				PS5Update::Check();
			}
			/* 1.0.2: the newest game fixes from GitHub, in the background (ogbox_fixes_fetch.h) */
			if (!boot.back && prefs.global("fixes_fetch") != "0") {
				ogbox::fixes::Start(pshakux_title_dir());
			}
			rainOn = prefs.on("rain");
			themeCode = prefs.global("theme") == "code";   // 0.1.52
			applyAccess();
			/* 0.0.8: the saves in sync with their place, at each start into the game list: when OGBox
			 * starts, and back from a game (a game's start and end start the title again) */
			startSync(true);
			ogbox::Covers::get().enable(prefs.global("list_covers") != "0");
			ogbox::About::get().enable(prefs.global("list_covers") != "0");   // 0.0.3
			screen = Screen::Boot;
			screenSince = now_seconds();
			std::string last = readLastFolder();
			if (last.empty() && !boot.bootTxtImage.empty()) {
				last = parentOf(boot.bootTxtImage);
			}
			/* 0.1.43: the disc last started, selected; back from a game the list itself fades in */
			const std::string lastGame = readLastGame();
			/* 0.0.8: an extracted game is its folder's default.xbe: the list opens the folder it is in */
			const bool folderGame = strcasecmp(baseName(lastGame).c_str(), "default.xbe") == 0;
			const std::string lastPlace = folderGame ? parentOf(parentOf(lastGame)) : parentOf(lastGame);
			/* a folder on a share isn't looked at here (its server may take seconds to answer, the
			 * start waiting on it): the listing's job finds out, and says it, with the list drawing */
			const auto there = [](const std::string &p) { return ps5vfs_is_virtual(p.c_str()) != 0 || isFolder(p); };
			if (!lastGame.empty() && lastGame != "none" && there(lastPlace)) {
				last = lastPlace;
			}
			const std::string select = !lastGame.empty() && lastPlace == last ? (folderGame ? lastGame : baseName(lastGame))
				: std::string();
			if (boot.back) {
				screen = Screen::Library;
				fadeSince = -2.0;   // from the list's first frame
			}
			if (!last.empty() && there(last)) {
				openFolder(last, select);
			} else {
				openFolder(std::string());
			}
			pshakux_log("ogbox: the game list (%s); the data folder %s", folder.empty() ? "the places" : folder.c_str(),
				ogbox::storageRoot().c_str());
			if (!ogbox::storageChosen() && !boot.back) {
				openStorage(true);   // 0.1.48: the first start asks where the data goes
			}
			/* 0.0.1: each start (not back from a game) first says what this build is: CROSS, then the
			 * splash (or the first start's question) */
			/* 0.0.6: only once a version (a fresh install, or after an update): the version it was read
			 * for is kept in /data/ogbox/notice-seen.txt */
			{
				struct stat had;
				newsPage.hadBefore = stat("/data/ogbox/settings.txt", &had) == 0;   // (before anything of this start is written)
			}
			if (false && !boot.back && noticeSeenFor() != pshakux_build_label()) {   // 0.0.7: no notice (Press5elect)
				afterNotice = screen;
				screen = Screen::Notice;
				screenSince = now_seconds();
			}
			return;
		}
		if (ogbox::drive::isDiscPath(boot.image)) {
			/* 1.1.9: a disc in a drive (platform/ps5_drive.h), looked for before anything is set up */
			const int fd = ogbox::drive::openDisc(boot.image);
			if (fd < 0) {
				const int error = errno;
				pshakux_log("ogbox: %s: no disc to play in a drive: %s", boot.image.c_str(), std::strerror(error));
				problem = "The game's disc can't be read: " + std::string(error == ENXIO ? "no disc was found in the drive" :
					error == EINVAL ? "the disc in the drive isn't an Xbox disc this drive can read" : std::strerror(error)) + ".";
				return;
			}
			ogbox::drive::closeDisc(fd);
		} else if (boot.image != "none") {
			struct stat st;
			const bool virtualImage = ps5vfs_is_virtual(boot.image.c_str()) != 0;
			if ((virtualImage ? ps5vfs_stat(boot.image.c_str(), &st) : stat(boot.image.c_str(), &st)) != 0) {
				const int error = errno;
				if (virtualImage) {
					/* 0.0.6: a share that doesn't answer yet (the network still coming up, the server
					 * waking): the game waits for it, the seconds on the screen, instead of failing */
					pshakux_log("ogbox: the disc image %s isn't reachable yet (%s): waiting for the share", boot.image.c_str(),
						std::strerror(error));
					shareWait.active = true;
					shareWait.since = now_seconds();
					return;
				}
				pshakux_log("ogbox: the disc image %s cannot be opened: %s (%s)", boot.image.c_str(), std::strerror(error),
					pshakux_sandbox_elevated() ? "out of the sandbox: the console's own paths are visible"
						: "inside the sandbox: only part of /data is visible; the boot log's \"sandbox:\" lines say why");
				problem = "The disc image " + boot.image + " cannot be opened: " + std::strerror(error) + ".";
				if (!pshakux_sandbox_elevated()) {
					problem += " The title is inside its sandbox (see sandbox: in ogbox-boot.log): put the image in the title folder, or run the payload loader (elfldr) so the title can leave it.";
				}
				return;
			}
			pshakux_log("ogbox: disc image %s, %lld bytes", boot.image.c_str(), static_cast<long long>(st.st_size));
		}
		configureRun();
	}

	/* OGBox 1.0.2: the game's saves on the hard disk that another console signed (an Xbox, xemu, an
	 * Xbox 360's backward compatibility) re-signed for this one before it starts (ogbox_resign.h), with
	 * the keys of the user's own dumps in the data folder's console folder: mcpx.bin and bios.bin, and
	 * that console's eeprom.bin (or hdkey.txt). Nothing without them; a file whose signature isn't that
	 * console's is left as it is. Its title's keys come from the disc's certificate. */
	void resignSavesFor(const std::string &image)
	{
		const std::string dir = ogbox::storagePath("console");
		const ogbox::resign::SourceKeys source = ogbox::resign::readSourceKeys(dir);
		if (!source.cert && !source.hd) {
			return;
		}
		uint8_t cert[0x1D0];
		if (!ogbox_game_certificate(image.c_str(), cert, sizeof(cert))) {
			pshakux_log("saves: %s's certificate cannot be read: its saves aren't re-signed", image.c_str());
			return;
		}
		const std::vector<ogbox::resign::TitleKey> keys = ogbox::resign::certificateKeys(cert, sizeof(cert));
		uint8_t native[16];
		ogbox::resign::nativeHdKey(boot.hdd, native);
		const ogbox::resign::Report r = ogbox::resign::resignTitles(boot.hdd, keys, source, native, dir + "/checked.txt");
		pshakux_log("saves: console dumps (%s): %d files of the game's %zu titles re-signed for this console, %d read, "
			"%d unchanged since read before, %zu without a signature of that console's", source.note.c_str(), r.resigned,
			keys.size(), r.checked, r.skipped, r.unsigned_.size());
		for (size_t i = 0; i < r.unsigned_.size() && i < 12; i++) {
			pshakux_log("saves:   left as it is: %s", r.unsigned_[i].c_str());
		}
	}

	/* The core's arguments for this run (the settings, the game's own, its trainer, boot.txt's), and the
	 * core configured with them. 0.0.6: from the constructor, or once a share being waited for answers. */
	void configureRun()
	{
		pshakux_log("ogbox: %s: disc %s, hard disk %s, %zu options", boot.source.c_str(), boot.image.c_str(),
			boot.hdd.c_str(), boot.options.size());
		std::vector<const char *> argv;
		/* 0.1.26: the settings (src/ogbox_settings.cpp: hakuX's, its defaults as its release app's)
		 * with the game's own on top, as hakuX's NativeCoreActivity.kt passes them; boot.txt's
		 * options and the title's arguments after them, and they win. The game is its disc's
		 * title ID and version: the game list's (--game), else read here. */
		std::string key = boot.gameKey;
		if (boot.image != "none") {
			/* (0.1.54: its default.xbe's date too, the trainers' release check) */
			OgboxGameInfo info{};
			if (ogbox_game_info(boot.image.c_str(), &info)) {
				if (key.empty()) {
					key = info.key;
				}
				runXbeTime = info.xbe_time;
				runInfo = info;
			}
			std::lock_guard<std::mutex> disc(g_discInfoMutex);
			setUserPatches(key, ogbox::shortName(baseName(boot.image)));   // the list's name, not the certificate's label
		}
		if (boot.image != "none") {
			resignSavesFor(boot.image);
		}
		prefs.load(key);
		if (key.empty() && boot.image != "none") {
			prefs.markDiscWithoutKey();   // (not the dashboard: its Xbox Live setting isn't this game's)
		}
		runKey = key;   // 0.1.53: the quick menu's states and settings
		runStart.clear();   // the settings this run started with: what "Apply Changes Now" compares with
		for (const ogbox::Option &o : ogbox::options()) {
			runStart[o.key] = prefs.value(o.key);
		}
		runOnline = prefs.online();
		/* 1.0.4: with Insignia no save state at all: one can hold the game patched, modded or cheated, and a
		 * file beside it saying it doesn't could be made by hand. No quick menu either (it pauses the game,
		 * which an online game can't be): OPTIONS held goes back to the game list (gameMenuControls). */
		if (runOnline) {
			for (size_t i = boot.options.size(); i-- > 0;) {
				if (boot.options[i].rfind("loadstate=", 0) == 0) {
					pshakux_log("ogbox: Xbox Live (Insignia): the state %s not loaded: the game starts afresh",
						boot.options[i].c_str() + 10);
					boot.options.erase(boot.options.begin() + static_cast<std::ptrdiff_t>(i));
					if (i < boot.bootTxtOptions) {
						boot.bootTxtOptions--;
					}
				}
			}
			toast = "Xbox Live (Insignia): no quick menu or save states. Hold OPTIONS to go back to the game list.";
			toastUntil = now_seconds() + 8.0;
		}
		/* 0.0.1: the GPU's threads on cores of their own (on by default), before the core starts them */
		pshakux_priority_gpu_pin(prefs.on("gpu_cores") ? 1 : 0);
		themeCode = prefs.global("theme") == "code";   // 0.1.52: the in-game panels too
		applyAccess();
		readPictureSettings();
		fgWanted = ogbox::fgMethodFromSetting(prefs.value("framegen"));
		fgQuality = static_cast<uint32_t>(std::max(0, std::min(2, prefs.number("framegen_quality"))));
		display120 = prefs.value("output_refresh") == "120";
		fgHold = prefs.value("framegen_rate") == "60" ? 2u : 1u;
		loadPadMap();
		static std::vector<std::string> fromSettings;
		fromSettings = prefs.coreArgs();
		runWords = fromSettings;
		runSaving = false;
		/* 1.0.4: Settings > Advanced > Diagnostics, said first: a test run's log names them */
		pshakux_log("ogbox: one GPU device: %s, guest RAM imported: %s", prefs.on("one_gpu_device") ? "on" : "off",
			prefs.on("guest_ram_import") ? "on" : "off");
		if (ssaaOn || quincunxOn) {
			/* SSAA: the scale that draws a 480-line picture at 1.5 times the screen's height or more
			 * (4x on a 1080p screen, 6x on a 4K one; hakuX keeps a wider picture within 3840 at
			 * scales above 4), or the setting's if higher. 0.0.9: Quincunx: the screen's height at
			 * least, 2x at least (3x on a 1080p screen, 5x on a 4K one) */
			const double over = ssaaOn ? 1.5 : 1.0;
			const int want = std::min(6, std::max(2, static_cast<int>(std::ceil(over * height / 480.0))));
			for (std::string &option : fromSettings) {
				if (option.rfind("scale=", 0) == 0 && std::atoi(option.c_str() + 6) < want) {
					option = "scale=" + std::to_string(want);
				}
			}
		}
		/* OGBox 1.0.2: the game's texture pack and dumps (hakuX's tex/texpack.h), in the data folder's
		 * textures/<title ID> */
		if (!key.empty()) {
			const std::string tex = ogbox::storagePath("textures") + "/" + key.substr(0, key.find('.'));
			if (prefs.on("tex_replace")) {
				fromSettings.push_back("NC_HLE_TEXPACK_DIR=" + tex);
			}
			/* Save textures (build IQ): the originals (hakuX's NC_HLE_TEXDUMP_DIR), or Real-ESRGAN's images
			 * saved and read again as a pack's (NC_HLE_TEXSAVE_DIR), on the place chosen (tex_save_place):
			 * the data folder's textures/<title ID>/dump and saved-textures/<title ID>/esr-<f>x, or the same
			 * under a USB drive's OGBox folder. A USB drive that is not plugged in: nothing saved (never the
			 * console's own storage in its place) */
			const std::string save = prefs.value("tex_save"), place = prefs.global("tex_save_place");
			const std::string up = prefs.value("tex_upscale"), id = key.substr(0, key.find('.'));
			const bool improved = ogbox::savesImproved([this](const char *k) { return prefs.value(k); });
			if (save == "orig" || improved) {
				std::string root;
				if (place.empty()) {
					root = ogbox::storagePath("");
				} else if (isMountPoint(place)) {
					root = place + "/OGBox";
				} else {
					pshakux_log("textures: Save textures: %s is not plugged in: nothing saved this run", place.c_str());
				}
				if (!root.empty()) {
					while (root.size() > 1 && root.back() == '/') {
						root.pop_back();
					}
					if (save == "orig") {
						fromSettings.push_back("NC_HLE_TEXDUMP_DIR=" + (place.empty() ? tex : root + "/textures/" + id) + "/dump");
					} else {
						fromSettings.push_back("NC_HLE_TEXSAVE_DIR=" + root + "/saved-textures/" + id + "/esr-" + up + "x");
						runSaving = true;
					}
				}
			}
		}
		std::string said;
		for (const std::string &option : fromSettings) {
			argv.push_back(option.c_str());
			said += " " + option;
			if (option.rfind("scale=", 0) == 0) {
				coreScale = std::max(1, std::atoi(option.c_str() + 6));   // 0.0.9: the CRT look's line count
			}
		}
		pshakux_log("ogbox: settings%s%s:%s; the picture: aspect %s%s, anti-aliasing %s, upscaling %s, FPS counter %s",
			key.empty() ? "" : " for ", key.c_str(), said.c_str(), aspectMode.c_str(), cropOn ? " (overscan cropped)" : "",
			ogbox::Settings::label(*ogbox::option("fxaa"), prefs.value("fxaa")).c_str(),
			sgsrOn ? (rcasSharp > 0.0f ? ("FSR1, sharpening " + prefs.value("fsr_sharpness")).c_str() : "FSR1, no sharpening") :
			sharpOn ? "sharp bilinear" : "bilinear", showFps ? "on" : "off");
		pshakux_log("ogbox: debanding %s; SSAA down-sampling %s; CRT look %s; brightness %s, contrast %s, colour %s",
			debandOn ? prefs.value("deband").c_str() : "off", ssaaSharp ? "sharp" : "soft",
			crtMode == 2 ? "strong" : crtMode == 1 ? "light" : "off", prefs.value("pic_brightness").c_str(),
			prefs.value("pic_contrast").c_str(), prefs.value("pic_colour").c_str());
		/* 0.1.54: the game's trainer (core/ogbox_trainers.h), run by hakuX before the game */
		static std::vector<std::string> fromTrainer;
		fromTrainer.clear();
		if (!key.empty() && prefs.online()) {
			pshakux_log("ogbox: Xbox Live (Insignia): no trainer, patches, mods or cheats; the Xbox's speed");   // FQ, 1.0.4
		} else if (!key.empty()) {
			char rel[384] = "", bits[128] = "", path[1024] = "";
			if (ogbox_trainers_chosen(key.c_str(), rel, sizeof(rel), bits, sizeof(bits))) {
				setTrainerRoots();
				uint32_t made = 0;
				if (ogbox_trainers_resolve(rel, path, sizeof(path)) && runXbeTime &&
					ogbox_trainers_xbe_time(rel, &made) && made && made != runXbeTime) {
					/* 0.0.2: the release check: made for another release, it doesn't run */
					pshakux_log("ogbox: the trainer chosen for %s (%s) was made for another release (its XBE dated %08X, "
						"this disc's %08X): the game starts without it", key.c_str(), rel, static_cast<unsigned>(made),
						static_cast<unsigned>(runXbeTime));
				} else if (path[0]) {
					fromTrainer.push_back(std::string("trainer=") + path);
					fromTrainer.push_back(std::string("trainer_options=") + bits);
					pshakux_log("ogbox: trainer %s, options %s", path, bits[0] ? bits : "none on");
				} else {
					pshakux_log("ogbox: the trainer chosen for %s (%s) isn't in the trainers folders: the game starts without it",
						key.c_str(), rel);
				}
			}
		}
		for (const std::string &option : fromTrainer) {
			argv.push_back(option.c_str());
		}
		if (prefs.overrides()) {
			pshakux_log("ogbox: %s has %d settings of its own (%s)", key.c_str(), prefs.overrides(),
				ogbox::gameSettingsPath(key).c_str());
		}
		for (const std::string &option : boot.options) {
			argv.push_back(option.c_str());
		}
		/* 1.0.4: Settings > Advanced > Fast writes on the console's storage (helper): the cache drives'
		 * write-back through the write broker (platform/ps5_wbremote.h), handed to the core before it
		 * starts; the boot log says whether it is in use, and why not */
		if (!boot.hdd.empty()) {
			std::string why;
			if (prefs.global("fast_writes") != "1") {
				why = "Settings > Advanced has it off";
			} else {
				const std::string elf = std::string(pshakux_title_dir()) + "/write-broker.elf";
				const ogbox::broker::HelperConnector connect = [elf](std::string &said) {
					return ogbox::broker::Launch(elf, said);
				};
				if (ogbox::broker::StartCacheHelper(boot.hdd, connect, why)) {
					pshakux_log("ogbox: fast writes on the console's storage (helper): in use for the cache drives (%s)",
						why.c_str());
					why.clear();
				}
			}
			if (!why.empty()) {
				pshakux_log("ogbox: fast writes on the console's storage (helper): not in use: %s; OGBox writes the cache "
					"drives itself", why.c_str());
			}
		}
		const std::string cache = ogbox::storagePath("cache");
		/* 1.1.9: the same setting: the shader caches' files (written behind the game by the core) through a
		 * broker of their own, started beside the core: a shader made before it answers is written by OGBox */
		if (prefs.global("fast_writes") == "1") {
			const std::string elf = std::string(pshakux_title_dir()) + "/write-broker.elf";
			std::thread([elf, cache]() {
				std::string why;
				const bool on = ogbox::broker::StartShaderHelper(cache,
					[elf](std::string &said) { return ogbox::broker::Launch(elf, said); }, why);
				pshakux_log("ogbox: fast writes on the console's storage (helper): %s for the shader caches%s%s%s",
					on ? "in use" : "not in use", on ? " (" : ": ", why.c_str(), on ? ")" : "");
			}).detach();
		}
		PshxCoreConfig config{};
		config.image = boot.image.c_str();
		config.hdd_root = boot.hdd.c_str();
		config.data_root = cache.c_str();
		config.argc = static_cast<int>(argv.size());
		config.argv = argv.data();
		configured = pshx_core_configure(&config);
		pshakux_log("ogbox: core %s: %s%s%s", pshx_core_name(), configured ? "configured" : "not configured",
			configured ? "" : ": ", configured ? "" : pshx_core_message());
	}

	~VulkanExample() override
	{
		if (device == VK_NULL_HANDLE) {
			return;
		}
		checkInstanceTable("quit");
		vkDeviceWaitIdle(device);
		deviceKept = pshx_core_gpu_shared();   // one device: the HLE GPU's still (the base class leaves it)
		frameGen.destroy();
		destroyPicture();
		for (auto &s : staging) {
			destroyStaging(s);
		}
		vkDestroySampler(device, sampler, nullptr);
		vkDestroyPipeline(device, pipeline, nullptr);
		vkDestroyPipeline(device, pipelineFxaa, nullptr);
		vkDestroyPipeline(device, pipelineSgsr, nullptr);
		vkDestroyPipeline(device, pipelineRcas, nullptr);
		vkDestroyPipeline(device, pipelineSharp, nullptr);
		vkDestroyPipeline(device, pipelineLogo, nullptr);
		destroySmaa();
		destroyHdr();
		vkDestroyQueryPool(device, passQueries, nullptr);
		vkDestroyPipelineLayout(device, pipelineLayout, nullptr);
		vkDestroyDescriptorSetLayout(device, descriptorSetLayout, nullptr);
		vkDestroyDescriptorPool(device, descriptorPool, nullptr);
		// The base class owns descriptorPool and destroys it again if it is still set: 0.1.1
		// crashed at quit there (RADV freeing the pool twice).
		descriptorPool = VK_NULL_HANDLE;
	}

	/* The instance-level commands the template uses (the base class, the swapchain on
	 * VK_KHR_display, the debug messenger) are volk's globals, one table for the whole title.
	 * hakuX's HLE GPU makes an instance of its own; up to 0.1.4 it loaded volk's instance table
	 * from it, made without VK_KHR_surface or VK_KHR_display, and the quit's swapchain cleanup
	 * called vkDestroySurfaceKHR through 0. hakuX keeps the title's table now (vkdev.c); this
	 * says so in the log (when the core is up, and at quit) and puts the title's table back if
	 * anything changed it. */
	void checkInstanceTable(const char *when)
	{
		if (instance == VK_NULL_HANDLE) {
			return;
		}
		struct Entry {
			const char *name;
			const void *fn;
		};
		const Entry entries[] = {
			{ "vkDestroyInstance", (const void *)vkDestroyInstance },
			{ "vkEnumeratePhysicalDevices", (const void *)vkEnumeratePhysicalDevices },
			{ "vkGetPhysicalDeviceProperties", (const void *)vkGetPhysicalDeviceProperties },
			{ "vkGetPhysicalDeviceFeatures", (const void *)vkGetPhysicalDeviceFeatures },
			{ "vkGetPhysicalDeviceMemoryProperties", (const void *)vkGetPhysicalDeviceMemoryProperties },
			{ "vkGetPhysicalDeviceQueueFamilyProperties", (const void *)vkGetPhysicalDeviceQueueFamilyProperties },
			{ "vkGetPhysicalDeviceFormatProperties", (const void *)vkGetPhysicalDeviceFormatProperties },
			{ "vkCreateDevice", (const void *)vkCreateDevice },
			{ "vkDestroySurfaceKHR", (const void *)vkDestroySurfaceKHR },
			{ "vkGetPhysicalDeviceSurfaceSupportKHR", (const void *)vkGetPhysicalDeviceSurfaceSupportKHR },
			{ "vkGetPhysicalDeviceSurfaceCapabilitiesKHR", (const void *)vkGetPhysicalDeviceSurfaceCapabilitiesKHR },
			{ "vkGetPhysicalDeviceSurfaceFormatsKHR", (const void *)vkGetPhysicalDeviceSurfaceFormatsKHR },
			{ "vkGetPhysicalDeviceSurfacePresentModesKHR", (const void *)vkGetPhysicalDeviceSurfacePresentModesKHR },
			{ "vkGetPhysicalDeviceDisplayPropertiesKHR", (const void *)vkGetPhysicalDeviceDisplayPropertiesKHR },
			{ "vkGetPhysicalDeviceDisplayPlanePropertiesKHR", (const void *)vkGetPhysicalDeviceDisplayPlanePropertiesKHR },
			{ "vkGetDisplayPlaneSupportedDisplaysKHR", (const void *)vkGetDisplayPlaneSupportedDisplaysKHR },
			{ "vkGetDisplayModePropertiesKHR", (const void *)vkGetDisplayModePropertiesKHR },
			{ "vkGetDisplayPlaneCapabilitiesKHR", (const void *)vkGetDisplayPlaneCapabilitiesKHR },
			{ "vkCreateDisplayPlaneSurfaceKHR", (const void *)vkCreateDisplayPlaneSurfaceKHR },
		};
		unsigned missing = 0;
		const char *first = nullptr;
		for (const Entry &e : entries) {
			if (!e.fn) {
				missing++;
				first = first ? first : e.name;
			}
		}
		const bool ours = volkGetLoadedInstance() == instance;
		if (ours && !missing) {
			pshakux_log("vulkan: instance table at %s: the title's, %zu commands checked", when,
				sizeof(entries) / sizeof(entries[0]));
			return;
		}
		pshakux_log("vulkan: instance table at %s: %s, %u of %zu commands null (first %s): loaded again "
			"from the title's instance", when, ours ? "the title's instance" : "ANOTHER instance's",
			missing, sizeof(entries) / sizeof(entries[0]), first ? first : "none");
		volkLoadInstanceOnly(instance);
	}

	// ---- Vulkan resources (as Kelvin's presenter) -----------------------------------------------
	void destroyStaging(Staging &s)
	{
		if (s.mapped) {
			pshx_core_frame_forget(s.mapped);   // 0.0.4: the HLE GPU's device lets go of it first
			vkUnmapMemory(device, s.memory);
		}
		vkDestroyBuffer(device, s.buffer, nullptr);
		vkFreeMemory(device, s.memory, nullptr);
		s = Staging{};
	}

	void destroyPicture()
	{
		vkDestroyImageView(device, picture.view, nullptr);
		vkDestroyImage(device, picture.image, nullptr);
		vkFreeMemory(device, picture.memory, nullptr);
		picture.view = VK_NULL_HANDLE;
		picture.image = VK_NULL_HANDLE;
		picture.memory = VK_NULL_HANDLE;
		picture.width = picture.height = 0;
		picture.layout = VK_IMAGE_LAYOUT_UNDEFINED;
		/* the sets written for it are written again: a new view can come back with the old handle */
		postPictureView = VK_NULL_HANDLE;
		smaaPictureView = VK_NULL_HANDLE;
	}

	void ensureStaging(Staging &s, VkDeviceSize size)
	{
		size = (size + 0xFFFF) & ~VkDeviceSize(0xFFFF);   // 0.0.4: whole 64 KiB pages (the HLE GPU writes them)
		if (s.size >= size) {
			return;
		}
		destroyStaging(s);
		// (one device: the HLE GPU's display image is copied into it on the GPU, TRANSFER_DST)
		VK_CHECK_RESULT(vulkanDevice->createBuffer(VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
			VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, size, &s.buffer, &s.memory));
		VK_CHECK_RESULT(vkMapMemory(device, s.memory, 0, VK_WHOLE_SIZE, 0, &s.mapped));
		s.size = size;
	}

	void ensurePicture(uint32_t w, uint32_t h)
	{
		if (picture.image != VK_NULL_HANDLE && picture.width == w && picture.height == h) {
			return;
		}
		vkDeviceWaitIdle(device);
		destroyPicture();
		VkImageCreateInfo imageCI = vks::initializers::imageCreateInfo();
		imageCI.imageType = VK_IMAGE_TYPE_2D;
		imageCI.format = picture.format;
		imageCI.extent = { w, h, 1 };
		imageCI.mipLevels = 1;
		imageCI.arrayLayers = 1;
		imageCI.samples = VK_SAMPLE_COUNT_1_BIT;
		imageCI.tiling = VK_IMAGE_TILING_OPTIMAL;
		imageCI.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
		imageCI.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		VK_CHECK_RESULT(vkCreateImage(device, &imageCI, nullptr, &picture.image));
		VkMemoryRequirements req;
		vkGetImageMemoryRequirements(device, picture.image, &req);
		VkMemoryAllocateInfo alloc = vks::initializers::memoryAllocateInfo();
		alloc.allocationSize = req.size;
		alloc.memoryTypeIndex = vulkanDevice->getMemoryType(req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
		VK_CHECK_RESULT(vkAllocateMemory(device, &alloc, nullptr, &picture.memory));
		VK_CHECK_RESULT(vkBindImageMemory(device, picture.image, picture.memory, 0));
		VkImageViewCreateInfo viewCI = vks::initializers::imageViewCreateInfo();
		viewCI.image = picture.image;
		viewCI.viewType = VK_IMAGE_VIEW_TYPE_2D;
		viewCI.format = picture.format;
		viewCI.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
		VK_CHECK_RESULT(vkCreateImageView(device, &viewCI, nullptr, &picture.view));
		picture.width = w;
		picture.height = h;
		picture.layout = VK_IMAGE_LAYOUT_UNDEFINED;
		VkDescriptorImageInfo info{ sampler, picture.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
		VkWriteDescriptorSet write = vks::initializers::writeDescriptorSet(descriptorSet,
			VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 0, &info);
		vkUpdateDescriptorSets(device, 1, &write, 0, nullptr);
		pshakux_log("presenter: picture %ux%u", w, h);
	}

	void preparePresenter()
	{
		// The frame's values are display values: shown as they are. With an sRGB swapchain the
		// view decodes them, so the swapchain's encoding gives them back.
		const VkFormat sc = swapChain.colorFormat;
		const bool srgb = sc == VK_FORMAT_B8G8R8A8_SRGB || sc == VK_FORMAT_R8G8B8A8_SRGB || sc == VK_FORMAT_A8B8G8R8_SRGB_PACK32;
		picture.format = srgb ? VK_FORMAT_R8G8B8A8_SRGB : VK_FORMAT_R8G8B8A8_UNORM;

		VkSamplerCreateInfo samplerCI = vks::initializers::samplerCreateInfo();
		samplerCI.magFilter = samplerCI.minFilter = VK_FILTER_LINEAR;
		samplerCI.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
		samplerCI.addressModeU = samplerCI.addressModeV = samplerCI.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
		samplerCI.maxLod = 0.0f;
		samplerCI.maxAnisotropy = 1.0f;
		samplerCI.borderColor = VK_BORDER_COLOR_FLOAT_OPAQUE_BLACK;
		VK_CHECK_RESULT(vkCreateSampler(device, &samplerCI, nullptr, &sampler));

		VkDescriptorPoolSize poolSize = vks::initializers::descriptorPoolSize(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1);
		VkDescriptorPoolCreateInfo poolCI = vks::initializers::descriptorPoolCreateInfo(1, &poolSize, 1);
		VK_CHECK_RESULT(vkCreateDescriptorPool(device, &poolCI, nullptr, &descriptorPool));
		VkDescriptorSetLayoutBinding binding = vks::initializers::descriptorSetLayoutBinding(
			VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT, 0);
		VkDescriptorSetLayoutCreateInfo layoutCI = vks::initializers::descriptorSetLayoutCreateInfo(&binding, 1);
		VK_CHECK_RESULT(vkCreateDescriptorSetLayout(device, &layoutCI, nullptr, &descriptorSetLayout));
		VkDescriptorSetAllocateInfo allocInfo = vks::initializers::descriptorSetAllocateInfo(descriptorPool, &descriptorSetLayout, 1);
		VK_CHECK_RESULT(vkAllocateDescriptorSets(device, &allocInfo, &descriptorSet));

		VkPipelineLayoutCreateInfo pipelineLayoutCI = vks::initializers::pipelineLayoutCreateInfo(&descriptorSetLayout, 1);
		/* 0.1.58: a vec4 for ssaa.frag (the viewport's size) */
		const VkPushConstantRange presentPush{ VK_SHADER_STAGE_FRAGMENT_BIT, 0, 16 };
		pipelineLayoutCI.pushConstantRangeCount = 1;
		pipelineLayoutCI.pPushConstantRanges = &presentPush;
		VK_CHECK_RESULT(vkCreatePipelineLayout(device, &pipelineLayoutCI, nullptr, &pipelineLayout));

		VkPipelineInputAssemblyStateCreateInfo inputAssembly =
			vks::initializers::pipelineInputAssemblyStateCreateInfo(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, 0, VK_FALSE);
		VkPipelineRasterizationStateCreateInfo rasterization =
			vks::initializers::pipelineRasterizationStateCreateInfo(VK_POLYGON_MODE_FILL, VK_CULL_MODE_NONE, VK_FRONT_FACE_COUNTER_CLOCKWISE, 0);
		VkPipelineColorBlendAttachmentState blendAttachment = vks::initializers::pipelineColorBlendAttachmentState(0xF, VK_FALSE);
		VkPipelineColorBlendStateCreateInfo colorBlend = vks::initializers::pipelineColorBlendStateCreateInfo(1, &blendAttachment);
		VkPipelineDepthStencilStateCreateInfo depthStencilState =
			vks::initializers::pipelineDepthStencilStateCreateInfo(VK_FALSE, VK_FALSE, VK_COMPARE_OP_ALWAYS);
		VkPipelineViewportStateCreateInfo viewportState = vks::initializers::pipelineViewportStateCreateInfo(1, 1, 0);
		VkPipelineMultisampleStateCreateInfo multisample = vks::initializers::pipelineMultisampleStateCreateInfo(VK_SAMPLE_COUNT_1_BIT, 0);
		std::vector<VkDynamicState> dynamicStates = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
		VkPipelineDynamicStateCreateInfo dynamicState = vks::initializers::pipelineDynamicStateCreateInfo(dynamicStates);
		VkPipelineVertexInputStateCreateInfo vertexInput = vks::initializers::pipelineVertexInputStateCreateInfo();
		std::array<VkPipelineShaderStageCreateInfo, 2> stages = {
			loadShader(getShadersPath() + "ogbox/present.vert.spv", VK_SHADER_STAGE_VERTEX_BIT),
			loadShader(getShadersPath() + "ogbox/present.frag.spv", VK_SHADER_STAGE_FRAGMENT_BIT),
		};
		VkPipelineRenderingCreateInfoKHR renderingCI{ VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO_KHR };
		renderingCI.colorAttachmentCount = 1;
		renderingCI.pColorAttachmentFormats = &swapChain.colorFormat;
		renderingCI.depthAttachmentFormat = depthFormat;
		renderingCI.stencilAttachmentFormat = depthFormat;
		VkGraphicsPipelineCreateInfo pipelineCI = vks::initializers::pipelineCreateInfo();
		pipelineCI.pNext = &renderingCI;
		pipelineCI.layout = pipelineLayout;
		pipelineCI.pVertexInputState = &vertexInput;
		pipelineCI.pInputAssemblyState = &inputAssembly;
		pipelineCI.pRasterizationState = &rasterization;
		pipelineCI.pColorBlendState = &colorBlend;
		pipelineCI.pMultisampleState = &multisample;
		pipelineCI.pViewportState = &viewportState;
		pipelineCI.pDepthStencilState = &depthStencilState;
		pipelineCI.pDynamicState = &dynamicState;
		pipelineCI.stageCount = static_cast<uint32_t>(stages.size());
		pipelineCI.pStages = stages.data();
		VK_CHECK_RESULT(vkCreateGraphicsPipelines(device, pipelineCache, 1, &pipelineCI, nullptr, &pipeline));
		/* 0.1.26: the settings' FXAA (hakuX's presenter's shader, shaders/glsl/ogbox/fxaa.frag); 0.0.6: FSR1
		 * (AMD's EASU, fsr1.frag) where Snapdragon GSR was, and Bilinear (Sharp) (sharp.frag): the same
		 * pipeline, another fragment stage */
		const struct {
			const char *file;
			VkPipeline *out;
		} variants[] = { { "ogbox/fxaa.frag.spv", &pipelineFxaa }, { "ogbox/fsr1.frag.spv", &pipelineSgsr }, { "ogbox/sharp.frag.spv", &pipelineSharp }, { "ogbox/logo.frag.spv", &pipelineLogo },
			{ "ogbox/ssaa.frag.spv", &pipelineSsaa }, { "ogbox/quincunx.frag.spv", &pipelineQuincunx },
			{ "ogbox/crt.frag.spv", &pipelineCrt }, { "ogbox/rcas.frag.spv", &pipelineRcas } };
		for (const auto &v : variants) {
			stages[1] = loadShader(getShadersPath() + v.file, VK_SHADER_STAGE_FRAGMENT_BIT);
			pipelineCI.pStages = stages.data();
			if (vkCreateGraphicsPipelines(device, pipelineCache, 1, &pipelineCI, nullptr, v.out) != VK_SUCCESS) {
				*v.out = VK_NULL_HANDLE;
				pshakux_log("presenter: %s cannot be made: that filter is off", v.file);
			}
		}
		prepareSmaa(pipelineCI, rasterization);
		preparePost(pipelineCI);
		prepareHdr(pipelineCI, stages[0]);
	}

	// ---- 0.0.9: HDR output -----------------------------------------------------------------------
	/* hdr.frag's pipeline: the presenter's triangle over the whole frame, into hdrTen's format; the
	 * images are made when HDR is first turned on (ensureHdrImages). None (HDR not offered) without
	 * the driver's calls or a 10-bit target. */
	void prepareHdr(VkGraphicsPipelineCreateInfo pipelineCI, VkPipelineShaderStageCreateInfo vertex)
	{
		if (!wsi_videoout_set_hdr10 || !wsi_videoout_output_range) {
			pshakux_log("presenter: HDR output not offered (the graphics driver has no HDR10 framebuffers)");
			return;
		}
		VkFormatProperties props{};
		vkGetPhysicalDeviceFormatProperties(physicalDevice, VK_FORMAT_A2R10G10B10_UNORM_PACK32, &props);
		const VkFormatFeatureFlags need = VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT | VK_FORMAT_FEATURE_TRANSFER_SRC_BIT;
		if ((props.optimalTilingFeatures & need) != need) {
			pshakux_log("presenter: HDR output not offered (no 10-bit target: features %#x)",
				static_cast<unsigned>(props.optimalTilingFeatures));
			return;
		}
		const VkDescriptorSetLayoutBinding bindings[2] = {
			vks::initializers::descriptorSetLayoutBinding(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT, 0),
			vks::initializers::descriptorSetLayoutBinding(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT, 1),
		};
		VkDescriptorSetLayoutCreateInfo layoutCI = vks::initializers::descriptorSetLayoutCreateInfo(bindings, 2);
		VK_CHECK_RESULT(vkCreateDescriptorSetLayout(device, &layoutCI, nullptr, &hdrSetLayout));
		const VkPushConstantRange push{ VK_SHADER_STAGE_FRAGMENT_BIT, 0, 32 };   // hdr.frag's metrics and cal
		VkPipelineLayoutCreateInfo plCI = vks::initializers::pipelineLayoutCreateInfo(&hdrSetLayout, 1);
		plCI.pushConstantRangeCount = 1;
		plCI.pPushConstantRanges = &push;
		VK_CHECK_RESULT(vkCreatePipelineLayout(device, &plCI, nullptr, &hdrPipelineLayout));
		VkDescriptorPoolSize poolSize = vks::initializers::descriptorPoolSize(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 2);
		VkDescriptorPoolCreateInfo poolCI = vks::initializers::descriptorPoolCreateInfo(1, &poolSize, 1);
		VK_CHECK_RESULT(vkCreateDescriptorPool(device, &poolCI, nullptr, &hdrPool));
		VkDescriptorSetAllocateInfo allocInfo = vks::initializers::descriptorSetAllocateInfo(hdrPool, &hdrSetLayout, 1);
		VK_CHECK_RESULT(vkAllocateDescriptorSets(device, &allocInfo, &hdrSet));

		const VkFormat ten = VK_FORMAT_A2R10G10B10_UNORM_PACK32;
		std::array<VkPipelineShaderStageCreateInfo, 2> stages = {
			vertex,
			loadShader(getShadersPath() + "ogbox/hdr.frag.spv", VK_SHADER_STAGE_FRAGMENT_BIT),
		};
		VkPipelineRenderingCreateInfoKHR renderingCI{ VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO_KHR };
		renderingCI.colorAttachmentCount = 1;
		renderingCI.pColorAttachmentFormats = &ten;
		pipelineCI.pNext = &renderingCI;
		pipelineCI.layout = hdrPipelineLayout;
		pipelineCI.stageCount = 2;
		pipelineCI.pStages = stages.data();
		pipelineCI.pDepthStencilState = nullptr;
		if (vkCreateGraphicsPipelines(device, pipelineCache, 1, &pipelineCI, nullptr, &hdrPipeline) != VK_SUCCESS) {
			hdrPipeline = VK_NULL_HANDLE;
		}
		pshakux_log("presenter: HDR output %s", hdrPipeline != VK_NULL_HANDLE ? "offered (Settings > Picture > HDR)" :
			"not offered (hdr.frag's pipeline cannot be made)");
	}

	/* hdrPicture, hdrUi (the swapchain's format, so every pipeline drawing to the screen draws to them)
	 * and hdrTen at the frame's size. The GPU idle. */
	void ensureHdrImages()
	{
		if (hdrW == width && hdrH == height && hdrTen.image != VK_NULL_HANDLE) {
			return;
		}
		destroyAaImage(hdrPicture);
		destroyAaImage(hdrUi);
		destroyAaImage(hdrTen);
		const VkImageUsageFlags layer = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
		createAaImage(hdrPicture, swapChain.colorFormat, width, height, layer);
		createAaImage(hdrUi, swapChain.colorFormat, width, height, layer);
		createAaImage(hdrTen, VK_FORMAT_A2R10G10B10_UNORM_PACK32, width, height,
			VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT);
		VkDescriptorImageInfo infos[2] = {
			{ pointSampler, hdrPicture.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL },
			{ pointSampler, hdrUi.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL },
		};
		const VkWriteDescriptorSet writes[2] = {
			vks::initializers::writeDescriptorSet(hdrSet, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 0, &infos[0]),
			vks::initializers::writeDescriptorSet(hdrSet, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, &infos[1]),
		};
		vkUpdateDescriptorSets(device, 2, writes, 0, nullptr);
		hdrW = width;
		hdrH = height;
		pshakux_log("presenter: HDR targets %ux%u", width, height);
	}

	/* FSR1's RCAS: rcasIn at the screen's size (the swapchain's format, as hdrPicture: every pipeline
	 * drawing to the screen draws to it) and rcasSet on it; made when first needed and again when
	 * the screen's size changes (the GPU waited, as ensurePost does). false: it can't be used. */
	bool ensureRcas()
	{
		if (pipelineRcas == VK_NULL_HANDLE || rcasSet == VK_NULL_HANDLE || pointSampler == VK_NULL_HANDLE) {
			return false;
		}
		if (rcasW == width && rcasH == height && rcasIn.image != VK_NULL_HANDLE) {
			return true;
		}
		vkDeviceWaitIdle(device);
		destroyAaImage(rcasIn);
		createAaImage(rcasIn, swapChain.colorFormat, width, height, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT);
		VkDescriptorImageInfo info{ pointSampler, rcasIn.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
		VkWriteDescriptorSet write = vks::initializers::writeDescriptorSet(rcasSet, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 0, &info);
		vkUpdateDescriptorSets(device, 1, &write, 0, nullptr);
		rcasW = width;
		rcasH = height;
		pshakux_log("presenter: FSR1's sharpening (RCAS) image %ux%u", width, height);
		return true;
	}

	/* ---- 0.0.9: the presenter's time a pass (passTimes) ---- */
	void preparePassTimes()
	{
		const VkPhysicalDeviceLimits &limits = vulkanDevice->properties.limits;
		const uint32_t family = vulkanDevice->queueFamilyIndices.graphics;
		const uint32_t bits = family < vulkanDevice->queueFamilyProperties.size() ?
			vulkanDevice->queueFamilyProperties[family].timestampValidBits : 0;
		if (!limits.timestampComputeAndGraphics || !bits || limits.timestampPeriod <= 0.0f ||
			drawCmdBuffers.size() > sizeof(passStamped) / sizeof(passStamped[0])) {
			pshakux_log("presenter: no GPU timestamps here (%u bits, %.2f ns a tick): its passes' times are the CPU's only",
				bits, static_cast<double>(limits.timestampPeriod));
			return;
		}
		VkQueryPoolCreateInfo qi{ VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO };
		qi.queryType = VK_QUERY_TYPE_TIMESTAMP;
		qi.queryCount = kStamps * static_cast<uint32_t>(drawCmdBuffers.size());
		if (vkCreateQueryPool(device, &qi, nullptr, &passQueries) != VK_SUCCESS) {
			passQueries = VK_NULL_HANDLE;
			return;
		}
		stampNs = static_cast<double>(limits.timestampPeriod);
		stampMask = bits >= 64 ? ~0ull : ((1ull << bits) - 1);
		pshakux_log("presenter: its passes timed on the GPU (%u-bit timestamps, %.2f ns a tick): a line every 10 s", bits, stampNs);
	}

	void stampPass(VkCommandBuffer cmd, uint32_t at)
	{
		if (passQueries != VK_NULL_HANDLE) {
			vkCmdWriteTimestamp(cmd, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, passQueries, currentBuffer * kStamps + at);
		}
	}

	/* At a pass's start (its slot's fence waited): the last pass of this slot, counted; every 10 s, a line */
	void collectPassTimes()
	{
		PassTimes &pt = passTimes;
		const double now = now_seconds();
		const double at = passAcquiredAt > 0.0 ? passAcquiredAt : now;
		if (pt.lastAt > 0.0) {
			const double gap = (at - pt.lastAt) * 1000.0;
			pt.gapSum += gap;
			pt.gapWorst = std::max(pt.gapWorst, gap);
			pt.gaps++;
			pt.gapsLong += gap > 12.5 ? 1 : 0;   // a refresh and a half at 120 Hz
		}
		pt.lastAt = at;
		if (passQueries != VK_NULL_HANDLE && passStamped[currentBuffer]) {
			uint64_t t[kStamps] = {};
			if (vkGetQueryPoolResults(device, passQueries, currentBuffer * kStamps, kStamps, sizeof(t), t, sizeof(uint64_t),
					VK_QUERY_RESULT_64_BIT) == VK_SUCCESS) {
				const auto ms = [this, &t](uint32_t a, uint32_t b) {
					return static_cast<double>((t[b] - t[a]) & stampMask) * stampNs / 1e6;
				};
				for (uint32_t i = 1; i < kStamps; i++) {
					const double d = ms(i - 1, i);
					pt.sum[i] += d;
					pt.worst[i] = std::max(pt.worst[i], d);
				}
				const double total = ms(0, kStamps - 1);
				pt.sum[0] += total;
				pt.worst[0] = std::max(pt.worst[0], total);
				pt.passes++;
				pt.over8 += total > 8.33 ? 1 : 0;
				pt.over16 += total > 16.67 ? 1 : 0;
			}
		}
		if (pt.logAt == 0.0) {
			pt.logAt = now;
		} else if (now - pt.logAt >= 10.0) {
			const double n = static_cast<double>(std::max<uint64_t>(pt.passes, 1));
			const double g = static_cast<double>(std::max<uint64_t>(pt.gaps, 1));
			pshakux_log_later("presenter: %llu passes in %.0f s (%.1f a second); between two %.2f ms, the longest %.1f, %llu over 12.5 ms | "
				"GPU a pass %.2f ms (the worst %.2f, %llu over 8.3 ms, %llu over 16.7): the picture in %.2f (frame generation, "
				"upload), its passes %.2f, FSR1's upscale before its sharpening %.2f, scaled to the screen %.2f (FSR1's sharpening, when on), "
				"the menus %.2f, the end %.2f (HDR's) | the frame's copy "
				"%llu times, %.2f ms on average (the longest %.1f, %llu over 2 ms: the pass waited on the HLE GPU's queue)",
				static_cast<unsigned long long>(pt.gaps), now - pt.logAt, static_cast<double>(pt.gaps) / (now - pt.logAt),
				pt.gapSum / g, pt.gapWorst, static_cast<unsigned long long>(pt.gapsLong), pt.sum[0] / n, pt.worst[0],
				static_cast<unsigned long long>(pt.over8), static_cast<unsigned long long>(pt.over16), pt.sum[1] / n, pt.sum[2] / n,
				pt.sum[3] / n, pt.sum[4] / n, pt.sum[5] / n, pt.sum[6] / n, static_cast<unsigned long long>(pt.takes),
				pt.takeSum / static_cast<double>(std::max<uint64_t>(pt.takes, 1)), pt.takeWorst,
				static_cast<unsigned long long>(pt.takesLong));
			/* 1.0.4: two devices, the copy not waited for (ogbox_take.h) */
			if (presentWait == 0 && !pshx_core_gpu_shared()) {
				pshakux_log_later("presenter: the frame's copy in 10 s, not waited for: %llu started, picked up in the same pass %llu, "
					"the next %llu, later %llu; %llu passes kept the previous picture (the copy not done), %llu found no "
					"staging buffer free, %llu copies lost, %llu never shown (a newer one was done); the oldest picked up after %.1f ms (%llu passes)",
					static_cast<unsigned long long>(take.started), static_cast<unsigned long long>(take.samePass),
					static_cast<unsigned long long>(take.nextPass), static_cast<unsigned long long>(take.laterPass),
					static_cast<unsigned long long>(take.keptOld), static_cast<unsigned long long>(take.noBuffer),
					static_cast<unsigned long long>(take.failed), static_cast<unsigned long long>(take.dropped), take.ageWorstMs,
					static_cast<unsigned long long>(take.ageWorstPasses));
				take.clear();
			}
			/* 1.0.5: where the presenter waited for an image to draw into, and why (the driver's counts since the
			 * last line, Crux2's Mesa patch 0022): a vblank is the display's pace, the GPU a present still
			 * waiting for its frame, a full queue flips still to show, held images all held */
			if (wsi_videoout_take_wait_stats) {
				uint64_t w[10] = {};
				if (wsi_videoout_take_wait_stats(w, 10) == 10) {
					const double s = std::max(now - pt.logAt, 1.0);
					pshakux_log_later("presenter: acquire: per second %.0f acquires, %.0f waited; vblank %.0f (%.1f ms/s), "
						"GPU frame %.0f (%.1f ms/s), queue full %.0f (%.1f ms/s), images held %.0f (%.1f ms/s)",
						w[0] / s, w[1] / s, w[2] / s, w[3] / 1e6 / s, w[4] / s, w[5] / 1e6 / s, w[6] / s, w[7] / 1e6 / s,
						w[8] / s, w[9] / 1e6 / s);
				}
			}
			const double lastAt = pt.lastAt;
			pt = PassTimes{};
			pt.lastAt = lastAt;
			pt.logAt = now;
		}
	}

	/* ---- 0.0.9: Adjust HDR brightness (the test screen) ---- */
	void openHdrCal()
	{
		if (!hdrOn) {
			showToast(hdrPipeline == VK_NULL_HANDLE ? "HDR isn't offered by this console's graphics driver" :
				prefs.global("hdr") != "1" ? "Turn HDR on first" : "HDR is off: the console is sending SDR");
			return;
		}
		hdrCal.open = true;
		hdrCal.step = 0;
		hdrCal.peak = prefs.global("hdr_highlights");
		if (std::atoi(hdrCal.peak.c_str()) <= 0) {
			hdrCal.peak = "1000";
		}
		hdrCal.white = prefs.global("hdr_white");
		pshakux_log("hdr test: opened (highlights %s, white %s nits)", hdrCal.peak.c_str(), hdrCal.white.c_str());
	}

	/* v stepped by in list (Off left out), from the nearest choice when v is none of them */
	static std::string hdrCalStep(const std::vector<ogbox::Choice> &list, const std::string &v, int by)
	{
		const int n = static_cast<int>(list.size());
		const int lo = n > 1 && std::string(list[0].value) == "0" ? 1 : 0;
		int at = lo, best = 1 << 30;
		for (int i = lo; i < n; i++) {
			const int d = std::abs(std::atoi(list[static_cast<size_t>(i)].value) - std::atoi(v.c_str()));
			if (d < best) {
				best = d;
				at = i;
			}
		}
		return list[static_cast<size_t>(std::max(lo, std::min(n - 1, at + by)))].value;
	}

	void hdrCalInput(uint32_t nav)
	{
		if (!hdrOn) {
			hdrCal.open = false;
			return;
		}
		const bool peakStep = hdrCal.step == 0;
		std::string &v = peakStep ? hdrCal.peak : hdrCal.white;
		if (nav & (PAD_LEFT | PAD_RIGHT)) {
			const std::string was = v;
			v = hdrCalStep(peakStep ? ogbox::hdrPeakChoices() : ogbox::hdrWhiteChoices(), v, (nav & PAD_RIGHT) ? 1 : -1);
			if (v == was) {
				ui::listEdge();
			}
		}
		if (nav & PAD_TRIANGLE) {
			v = peakStep ? "1000" : "203";
		}
		if (nav & PAD_CROSS) {
			if (peakStep) {
				hdrCal.step = 1;
			} else {
				prefs.setGlobal("hdr_highlights", hdrCal.peak);
				prefs.setGlobal("hdr_white", hdrCal.white);
				hdrCal.open = false;
				pshakux_log("hdr test: saved: highlights %s nits, white %s nits", hdrCal.peak.c_str(), hdrCal.white.c_str());
				showToast("HDR: highlights " + hdrCal.peak + " nits, white " + hdrCal.white + " nits");
			}
		} else if (nav & PAD_CIRCLE) {
			if (peakStep) {
				hdrCal.open = false;
				pshakux_log("hdr test: left without a change");
			} else {
				hdrCal.step = 0;
			}
		}
	}

	/* Over everything: black, the words above and below; hdr.frag draws the pattern in the middle. */
	void drawHdrCal(ImDrawList *dl, ImVec2 S)
	{
		const bool peakStep = hdrCal.step == 0;
		const ImU32 white = IM_COL32(235, 235, 235, 255), dim = IM_COL32(170, 170, 170, 255);
		dl->AddRectFilled(ImVec2(0.0f, 0.0f), S, IM_COL32(0, 0, 0, 255));
		const float x = ui::px(ui::grid::margin), w = S.x - 2.0f * x;
		ui::text(dl, ui::F::Title, ui::px(40.0f), ImVec2(x, ui::px(64.0f)), white,
			peakStep ? "Adjust HDR: highlights (1 of 2)" : "Adjust HDR: white level (2 of 2)");
		ui::paragraph(dl, ui::F::Body, ui::px(22.0f), ImVec2(x, ui::px(128.0f)), dim, peakStep ?
			"Press LEFT or RIGHT until the X in it can only just no longer be seen: that is your TV's peak, and the "
			"game's brightest parts will go up to it." :
			"Choose what looks bright but comfortable, 203 nits is HDR's reference. The grey steps should all look "
			"different.", w, 4);
		const std::string value = (peakStep ? hdrCal.peak : hdrCal.white) + " nits";
		const ImVec2 vs = ui::measure(ui::F::Display, ui::px(46.0f), value.c_str());
		ui::text(dl, ui::F::Display, ui::px(46.0f), ImVec2((S.x - vs.x) * 0.5f, S.y * 0.72f + ui::px(18.0f)), white, value.c_str());
		ui::footer(dl, S, { { "LR", "Adjust" }, { "X", peakStep ? "Next" : "Save" }, { "O", peakStep ? "Cancel" : "Back" },
			{ "T", "Default" } });
	}

	void destroyHdr()
	{
		destroyAaImage(hdrPicture);
		destroyAaImage(hdrUi);
		destroyAaImage(hdrTen);
		vkDestroyPipeline(device, hdrPipeline, nullptr);
		vkDestroyPipelineLayout(device, hdrPipelineLayout, nullptr);
		vkDestroyDescriptorPool(device, hdrPool, nullptr);
		vkDestroyDescriptorSetLayout(device, hdrSetLayout, nullptr);
	}

	/* Before each frame: Settings > Picture > HDR acted on when it changes (and at the start). On only
	 * while the console sends HDR (its own HDR setting, and a TV that takes it); the framebuffers
	 * change between frames, the GPU idle, so no frame is shown as the other kind. */
	void hdrUpdate()
	{
		if (hdrPipeline == VK_NULL_HANDLE) {
			return;
		}
		hdrWhite = static_cast<float>(std::max(80, std::min(500, std::atoi(prefs.global("hdr_white").c_str()))));
		const int peak = std::atoi(prefs.global("hdr_highlights").c_str());
		hdrPeak = peak > 0 ? static_cast<float>(peak) : 0.0f;
		if (hdrCal.open && hdrCal.step == 1) {
			hdrWhite = static_cast<float>(std::max(80, std::min(500, std::atoi(hdrCal.white.c_str()))));   // the menus show it
		}
		if (hdrOn && wsi_videoout_hdr10 && !wsi_videoout_hdr10()) {
			hdrOn = false;   // the driver went back to SDR (a new swapchain's framebuffers refused HDR10)
			pshakux_log("presenter: HDR output off: the driver's framebuffers are SDR again");
		}
		const std::string want = prefs.global("hdr");
		if (!hdrAskedOnce || want != hdrAsked) {
			const bool first = !hdrAskedOnce;
			hdrAskedOnce = true;
			hdrAsked = want;
			if (want == "1" && !hdrOn) {
				hdrRange = wsi_videoout_output_range();
				if (hdrRange != 2) {
					pshakux_log("presenter: HDR output asked for, but the console's output is %s: the picture stays SDR",
						hdrRange == 1 ? "SDR" : "of an unknown range");
					if (!first) {
						showToast(hdrRange == 1 ? "HDR: the console is sending SDR (its HDR setting, or the TV)" :
							"HDR: the console did not say what it sends; staying SDR");
					}
				} else {
					vkDeviceWaitIdle(device);
					ensureHdrImages();
					const int rc = wsi_videoout_set_hdr10(1);
					hdrOn = rc == 0;
					pshakux_log("presenter: HDR output %s (white %.0f nits, highlights %s)", hdrOn ? "on" : "refused by VideoOut",
						hdrWhite, hdrPeak > hdrWhite ? (std::to_string(static_cast<int>(hdrPeak)) + " nits").c_str() : "off");
					if (!hdrOn && !first) {
						showToast("HDR: the console refused it; staying SDR");
					}
				}
			} else if (want != "1" && hdrOn) {
				vkDeviceWaitIdle(device);
				const int rc = wsi_videoout_set_hdr10(0);
				hdrOn = rc != 0;   // refused: the framebuffers stay HDR10, and so are the frames
				pshakux_log("presenter: HDR output %s", hdrOn ? "kept: VideoOut refused SDR" : "off");
			}
		}
		if (hdrOn && (hdrW != width || hdrH != height)) {
			vkDeviceWaitIdle(device);
			ensureHdrImages();
		}
	}

	/* A layer of the HDR frame (hdrPicture or hdrUi), drawn as the screen is (with the depth buffer,
	 * which the pipelines name), cleared: black, or (the menus) transparent. */
	void beginHdrLayer(VkCommandBuffer cmd, const AaImage &layer)
	{
		const VkImageSubresourceRange colour{ VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
		vks::tools::insertImageMemoryBarrier(cmd, layer.image, 0, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
			VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
			colour);
		vks::tools::insertImageMemoryBarrier(cmd, depthStencil.image, VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
			VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
			VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT,
			VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT,
			VkImageSubresourceRange{ VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT, 0, 1, 0, 1 });
		VkRenderingAttachmentInfoKHR colourAttachment{ VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO_KHR };
		colourAttachment.imageView = layer.view;
		colourAttachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
		colourAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
		colourAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
		colourAttachment.clearValue.color = { { 0.0f, 0.0f, 0.0f, 0.0f } };
		VkRenderingAttachmentInfoKHR depthAttachment{ VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO_KHR };
		depthAttachment.imageView = depthStencil.view;
		depthAttachment.imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
		depthAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
		depthAttachment.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
		depthAttachment.clearValue.depthStencil = { 1.0f, 0 };
		VkRenderingInfoKHR info{ VK_STRUCTURE_TYPE_RENDERING_INFO_KHR };
		info.renderArea = { { 0, 0 }, { width, height } };
		info.layerCount = 1;
		info.colorAttachmentCount = 1;
		info.pColorAttachments = &colourAttachment;
		info.pDepthAttachment = &depthAttachment;
		info.pStencilAttachment = &depthAttachment;
		vkCmdBeginRendering(cmd, &info);
	}

	void endHdrLayer(VkCommandBuffer cmd, const AaImage &layer)
	{
		vkCmdEndRendering(cmd);
		vks::tools::insertImageMemoryBarrier(cmd, layer.image, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT,
			VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
			VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
			VkImageSubresourceRange{ VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 });
	}

	/* The two layers made HDR10's pixels in hdrTen, copied into the framebuffer, which is presented.
	 * highlights: the game's picture is showing (its highlights raised). */
	void resolveHdr(VkCommandBuffer cmd, bool highlights)
	{
		const VkImageSubresourceRange colour{ VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
		vks::tools::insertImageMemoryBarrier(cmd, hdrTen.image, 0, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
			VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, colour);
		VkRenderingAttachmentInfoKHR target{ VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO_KHR };
		target.imageView = hdrTen.view;
		target.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
		target.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;   // every pixel written
		target.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
		VkRenderingInfoKHR info{ VK_STRUCTURE_TYPE_RENDERING_INFO_KHR };
		info.renderArea = { { 0, 0 }, { width, height } };
		info.layerCount = 1;
		info.colorAttachmentCount = 1;
		info.pColorAttachments = &target;
		vkCmdBeginRendering(cmd, &info);
		const VkViewport viewport{ 0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height), 0.0f, 1.0f };
		const VkRect2D scissor{ { 0, 0 }, { width, height } };
		vkCmdSetViewport(cmd, 0, 1, &viewport);
		vkCmdSetScissor(cmd, 0, 1, &scissor);
		vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, hdrPipeline);
		vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, hdrPipelineLayout, 0, 1, &hdrSet, 0, nullptr);
		const VkFormat sc = swapChain.colorFormat;
		const bool srgb = sc == VK_FORMAT_B8G8R8A8_SRGB || sc == VK_FORMAT_R8G8B8A8_SRGB || sc == VK_FORMAT_A8B8G8R8_SRGB_PACK32;
		/* metrics; cal: the test screen's pattern (1 the highlights', 2 the white level's) and its level */
		const bool cal = hdrCal.open;
		const float metrics[8] = { hdrWhite, hdrPeak, srgb ? 1.0f : 0.0f, highlights ? 1.0f : 0.0f,
			cal ? (hdrCal.step == 0 ? 1.0f : 2.0f) : 0.0f,
			cal ? static_cast<float>(std::atoi((hdrCal.step == 0 ? hdrCal.peak : hdrCal.white).c_str())) : 0.0f, 0.0f, 0.0f };
		vkCmdPushConstants(cmd, hdrPipelineLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(metrics), metrics);
		vkCmdDraw(cmd, 3, 1, 0, 0);
		vkCmdEndRendering(cmd);
		vks::tools::insertImageMemoryBarrier(cmd, hdrTen.image, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT,
			VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
			VK_PIPELINE_STAGE_TRANSFER_BIT, colour);
		/* the framebuffer: after the acquire (whose semaphore the submit waits for at the colour output
		 * stage, which this barrier follows) */
		const VkImage frame = swapChain.images[currentImageIndex];
		vks::tools::insertImageMemoryBarrier(cmd, frame, 0, VK_ACCESS_TRANSFER_WRITE_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
			VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, colour);
		VkImageCopy region{};
		region.srcSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
		region.dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
		region.extent = { width, height, 1 };
		vkCmdCopyImage(cmd, hdrTen.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, frame, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);
		vks::tools::insertImageMemoryBarrier(cmd, frame, VK_ACCESS_TRANSFER_WRITE_BIT, 0, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
			VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, colour);
	}

	// ---- 0.1.58: SMAA 1x (iryoku/smaa, MIT: shaders/glsl/ogbox/SMAA.hlsl, third_party/smaa) -------
	void destroyAaImage(AaImage &a)
	{
		vkDestroyImageView(device, a.view, nullptr);
		vkDestroyImage(device, a.image, nullptr);
		vkFreeMemory(device, a.memory, nullptr);
		a = AaImage{};
	}

	void createAaImage(AaImage &a, VkFormat format, uint32_t w, uint32_t h, VkImageUsageFlags usage)
	{
		VkImageCreateInfo imageCI = vks::initializers::imageCreateInfo();
		imageCI.imageType = VK_IMAGE_TYPE_2D;
		imageCI.format = format;
		imageCI.extent = { w, h, 1 };
		imageCI.mipLevels = 1;
		imageCI.arrayLayers = 1;
		imageCI.samples = VK_SAMPLE_COUNT_1_BIT;
		imageCI.tiling = VK_IMAGE_TILING_OPTIMAL;
		imageCI.usage = usage;
		imageCI.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		VK_CHECK_RESULT(vkCreateImage(device, &imageCI, nullptr, &a.image));
		VkMemoryRequirements req;
		vkGetImageMemoryRequirements(device, a.image, &req);
		VkMemoryAllocateInfo alloc = vks::initializers::memoryAllocateInfo();
		alloc.allocationSize = req.size;
		alloc.memoryTypeIndex = vulkanDevice->getMemoryType(req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
		VK_CHECK_RESULT(vkAllocateMemory(device, &alloc, nullptr, &a.memory));
		VK_CHECK_RESULT(vkBindImageMemory(device, a.image, a.memory, 0));
		VkImageViewCreateInfo viewCI = vks::initializers::imageViewCreateInfo();
		viewCI.image = a.image;
		viewCI.viewType = VK_IMAGE_VIEW_TYPE_2D;
		viewCI.format = format;
		viewCI.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
		VK_CHECK_RESULT(vkCreateImageView(device, &viewCI, nullptr, &a.view));
	}

	/* A constant texture (SMAA's area and search tables) up once, left shader-readable. */
	void uploadAaImage(AaImage &a, VkFormat format, uint32_t w, uint32_t h, const void *data, VkDeviceSize bytes)
	{
		createAaImage(a, format, w, h, VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT);
		Staging s{};
		ensureStaging(s, bytes);
		std::memcpy(s.mapped, data, static_cast<size_t>(bytes));
		VkCommandBuffer cmd = vulkanDevice->createCommandBuffer(VK_COMMAND_BUFFER_LEVEL_PRIMARY, true);
		const VkImageSubresourceRange range{ VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
		vks::tools::insertImageMemoryBarrier(cmd, a.image, 0, VK_ACCESS_TRANSFER_WRITE_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
			VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, range);
		VkBufferImageCopy copy{};
		copy.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
		copy.imageExtent = { w, h, 1 };
		vkCmdCopyBufferToImage(cmd, s.buffer, a.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &copy);
		vks::tools::insertImageMemoryBarrier(cmd, a.image, VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT,
			VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_PIPELINE_STAGE_TRANSFER_BIT,
			VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, range);
		vulkanDevice->flushCommandBuffer(cmd, queue, true);
		destroyStaging(s);
	}

	/* The three passes' pipelines, their sets and SMAA's two tables; none of it if a part can't be
	 * made (SMAA is then off: the picture as it is). */
	void prepareSmaa(VkGraphicsPipelineCreateInfo pipelineCI, const VkPipelineRasterizationStateCreateInfo &)
	{
		VkSamplerCreateInfo samplerCI = vks::initializers::samplerCreateInfo();
		samplerCI.magFilter = samplerCI.minFilter = VK_FILTER_NEAREST;
		samplerCI.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
		samplerCI.addressModeU = samplerCI.addressModeV = samplerCI.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
		samplerCI.maxLod = 0.0f;
		samplerCI.maxAnisotropy = 1.0f;
		VK_CHECK_RESULT(vkCreateSampler(device, &samplerCI, nullptr, &pointSampler));

		const VkDescriptorSetLayoutBinding bindings[3] = {
			vks::initializers::descriptorSetLayoutBinding(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT, 0),
			vks::initializers::descriptorSetLayoutBinding(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT, 1),
			vks::initializers::descriptorSetLayoutBinding(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT, 2),
		};
		VkDescriptorSetLayoutCreateInfo layoutCI = vks::initializers::descriptorSetLayoutCreateInfo(bindings, 3);
		VK_CHECK_RESULT(vkCreateDescriptorSetLayout(device, &layoutCI, nullptr, &smaaSetLayout));
		const VkPushConstantRange push{ VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 16 };
		VkPipelineLayoutCreateInfo plCI = vks::initializers::pipelineLayoutCreateInfo(&smaaSetLayout, 1);
		plCI.pushConstantRangeCount = 1;
		plCI.pPushConstantRanges = &push;
		VK_CHECK_RESULT(vkCreatePipelineLayout(device, &plCI, nullptr, &smaaPipelineLayout));

		VkDescriptorPoolSize poolSize = vks::initializers::descriptorPoolSize(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 10);
		VkDescriptorPoolCreateInfo poolCI = vks::initializers::descriptorPoolCreateInfo(1, &poolSize, 4);
		VK_CHECK_RESULT(vkCreateDescriptorPool(device, &poolCI, nullptr, &smaaPool));
		const VkDescriptorSetLayout three[3] = { smaaSetLayout, smaaSetLayout, smaaSetLayout };
		VkDescriptorSetAllocateInfo allocInfo = vks::initializers::descriptorSetAllocateInfo(smaaPool, three, 3);
		VkDescriptorSet sets[3];
		VK_CHECK_RESULT(vkAllocateDescriptorSets(device, &allocInfo, sets));
		smaaEdgeSet = sets[0];
		smaaWeightSet = sets[1];
		smaaBlendSet = sets[2];
		allocInfo = vks::initializers::descriptorSetAllocateInfo(smaaPool, &descriptorSetLayout, 1);
		VK_CHECK_RESULT(vkAllocateDescriptorSets(device, &allocInfo, &smaaPresentSet));

		const struct {
			const char *vert, *frag;
			VkFormat format;
			VkPipeline *out;
		} passes[] = {
			{ "ogbox/smaa_edge.vert.spv", "ogbox/smaa_edge.frag.spv", VK_FORMAT_R8G8_UNORM, &smaaEdge },
			{ "ogbox/smaa_weight.vert.spv", "ogbox/smaa_weight.frag.spv", VK_FORMAT_R8G8B8A8_UNORM, &smaaWeight },
			{ "ogbox/smaa_blend.vert.spv", "ogbox/smaa_blend.frag.spv", picture.format, &smaaBlend },
		};
		bool ok = true;
		for (const auto &pass : passes) {
			std::array<VkPipelineShaderStageCreateInfo, 2> stages = {
				loadShader(getShadersPath() + pass.vert, VK_SHADER_STAGE_VERTEX_BIT),
				loadShader(getShadersPath() + pass.frag, VK_SHADER_STAGE_FRAGMENT_BIT),
			};
			VkPipelineRenderingCreateInfoKHR renderingCI{ VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO_KHR };
			renderingCI.colorAttachmentCount = 1;
			renderingCI.pColorAttachmentFormats = &pass.format;
			pipelineCI.pNext = &renderingCI;
			pipelineCI.layout = smaaPipelineLayout;
			pipelineCI.stageCount = 2;
			pipelineCI.pStages = stages.data();
			pipelineCI.pDepthStencilState = nullptr;
			if (vkCreateGraphicsPipelines(device, pipelineCache, 1, &pipelineCI, nullptr, pass.out) != VK_SUCCESS) {
				*pass.out = VK_NULL_HANDLE;
				ok = false;
			}
		}
		uploadAaImage(smaaArea, VK_FORMAT_R8G8_UNORM, AREATEX_WIDTH, AREATEX_HEIGHT, areaTexBytes, sizeof(areaTexBytes));
		uploadAaImage(smaaSearch, VK_FORMAT_R8_UNORM, SEARCHTEX_WIDTH, SEARCHTEX_HEIGHT, searchTexBytes,
			sizeof(searchTexBytes));
		pshakux_log("presenter: SMAA %s (preset high: luma edges, area %ux%u, search %ux%u)",
			ok ? "ready" : "cannot be made: it is off", AREATEX_WIDTH, AREATEX_HEIGHT, SEARCHTEX_WIDTH, SEARCHTEX_HEIGHT);
	}

	bool smaaReady() const
	{
		return smaaEdge != VK_NULL_HANDLE && smaaWeight != VK_NULL_HANDLE && smaaBlend != VK_NULL_HANDLE;
	}

	/* The passes' images at the source's size, and the sets pointed at the source of now: the picture,
	 * or (0.0.9, SSAA + SMAA) the picture averaged down to the screen's size. */
	void ensureSmaa(VkImageView src, uint32_t srcW, uint32_t srcH)
	{
		if (src == VK_NULL_HANDLE) {
			return;
		}
		if (smaaW != srcW || smaaH != srcH) {
			vkDeviceWaitIdle(device);
			destroyAaImage(smaaEdges);
			destroyAaImage(smaaWeights);
			destroyAaImage(smaaOut);
			const VkImageUsageFlags rt = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
			createAaImage(smaaEdges, VK_FORMAT_R8G8_UNORM, srcW, srcH, rt);
			createAaImage(smaaWeights, VK_FORMAT_R8G8B8A8_UNORM, srcW, srcH, rt);
			createAaImage(smaaOut, picture.format, srcW, srcH, rt);
			smaaW = srcW;
			smaaH = srcH;
			smaaPictureView = VK_NULL_HANDLE;
			postSmaaView = VK_NULL_HANDLE;   // (Debanding's set for smaaOut: written again)
			smaaValid = false;
			VkDescriptorImageInfo edges{ sampler, smaaEdges.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
			VkDescriptorImageInfo area{ sampler, smaaArea.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
			VkDescriptorImageInfo search{ pointSampler, smaaSearch.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
			VkDescriptorImageInfo weights{ sampler, smaaWeights.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
			VkDescriptorImageInfo out{ sampler, smaaOut.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
			const VkWriteDescriptorSet writes[] = {
				vks::initializers::writeDescriptorSet(smaaWeightSet, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 0, &edges),
				vks::initializers::writeDescriptorSet(smaaWeightSet, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, &area),
				vks::initializers::writeDescriptorSet(smaaWeightSet, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 2, &search),
				vks::initializers::writeDescriptorSet(smaaBlendSet, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, &weights),
				vks::initializers::writeDescriptorSet(smaaPresentSet, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 0, &out),
			};
			vkUpdateDescriptorSets(device, 5, writes, 0, nullptr);
			pshakux_log("presenter: SMAA's images %ux%u", smaaW, smaaH);
		}
		if (smaaPictureView != src) {
			VkDescriptorImageInfo color{ sampler, src, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
			const VkWriteDescriptorSet writes[] = {
				vks::initializers::writeDescriptorSet(smaaEdgeSet, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 0, &color),
				vks::initializers::writeDescriptorSet(smaaBlendSet, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 0, &color),
			};
			vkUpdateDescriptorSets(device, 2, writes, 0, nullptr);
			smaaPictureView = src;
			smaaValid = false;
		}
	}

	/* One pass: its target cleared and drawn at the picture's size, then left shader-readable. */
	void smaaPass(VkCommandBuffer cmd, AaImage &target, VkPipeline pipe, VkDescriptorSet set)
	{
		const VkImageSubresourceRange range{ VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
		vks::tools::insertImageMemoryBarrier(cmd, target.image, VK_ACCESS_SHADER_READ_BIT, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
			VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
			VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, range);
		VkRenderingAttachmentInfoKHR color{ VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO_KHR };
		color.imageView = target.view;
		color.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
		color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
		color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
		color.clearValue.color = { { 0.0f, 0.0f, 0.0f, 0.0f } };
		VkRenderingInfoKHR info{ VK_STRUCTURE_TYPE_RENDERING_INFO_KHR };
		info.renderArea = { { 0, 0 }, { smaaW, smaaH } };
		info.layerCount = 1;
		info.colorAttachmentCount = 1;
		info.pColorAttachments = &color;
		vkCmdBeginRendering(cmd, &info);
		VkViewport viewport{ 0.0f, 0.0f, static_cast<float>(smaaW), static_cast<float>(smaaH), 0.0f, 1.0f };
		vkCmdSetViewport(cmd, 0, 1, &viewport);
		VkRect2D scissor{ { 0, 0 }, { smaaW, smaaH } };
		vkCmdSetScissor(cmd, 0, 1, &scissor);
		vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);
		vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, smaaPipelineLayout, 0, 1, &set, 0, nullptr);
		const float metrics[4] = { 1.0f / static_cast<float>(smaaW), 1.0f / static_cast<float>(smaaH),
			static_cast<float>(smaaW), static_cast<float>(smaaH) };
		vkCmdPushConstants(cmd, smaaPipelineLayout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0,
			sizeof(metrics), metrics);
		vkCmdDraw(cmd, 3, 1, 0, 0);
		vkCmdEndRendering(cmd);
		vks::tools::insertImageMemoryBarrier(cmd, target.image, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT,
			VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
			VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, range);
	}

	/* The three passes over a new picture (an unchanged one keeps its result). */
	void recordSmaa(VkCommandBuffer cmd)
	{
		ensureSmaa(picture.view, picture.width, picture.height);
		if (smaaValid && !pictureChanged) {
			return;
		}
		smaaPass(cmd, smaaEdges, smaaEdge, smaaEdgeSet);
		smaaPass(cmd, smaaWeights, smaaWeight, smaaWeightSet);
		smaaPass(cmd, smaaOut, smaaBlend, smaaBlendSet);
		smaaValid = true;
	}

	/* 0.0.9: SSAA + SMAA: the picture (or Debanding's result of it, srcSet) averaged down into ssaaDown at
	 * the size it takes on the screen (vw x vh), then SMAA's three passes over that, into smaaOut; true
	 * when smaaOut holds it (false: the pass can't be made, SSAA alone). An unchanged picture keeps it. */
	bool recordSsaaSmaa(VkCommandBuffer cmd, VkDescriptorSet srcSet, uint32_t vw, uint32_t vh)
	{
		if (ssaaToImage == VK_NULL_HANDLE || !smaaReady() || !vw || !vh) {
			return false;
		}
		if (downW != vw || downH != vh) {
			vkDeviceWaitIdle(device);
			destroyAaImage(ssaaDown);
			createAaImage(ssaaDown, picture.format, vw, vh, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT);
			downW = vw;
			downH = vh;
			downValid = false;
			smaaPictureView = VK_NULL_HANDLE;   // (SMAA's sets for ssaaDown: written again)
			pshakux_log("presenter: SSAA + SMAA's image %ux%u", vw, vh);
		}
		ensureSmaa(ssaaDown.view, vw, vh);
		if (downValid && smaaValid && !pictureChanged) {
			return true;
		}
		const VkImageSubresourceRange range{ VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
		vks::tools::insertImageMemoryBarrier(cmd, ssaaDown.image, VK_ACCESS_SHADER_READ_BIT, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
			VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
			VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, range);
		VkRenderingAttachmentInfoKHR color{ VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO_KHR };
		color.imageView = ssaaDown.view;
		color.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
		color.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
		VkRenderingInfoKHR info{ VK_STRUCTURE_TYPE_RENDERING_INFO_KHR };
		info.renderArea = { { 0, 0 }, { vw, vh } };
		info.layerCount = 1;
		info.colorAttachmentCount = 1;
		info.pColorAttachments = &color;
		vkCmdBeginRendering(cmd, &info);
		VkViewport viewport{ 0.0f, 0.0f, static_cast<float>(vw), static_cast<float>(vh), 0.0f, 1.0f };
		vkCmdSetViewport(cmd, 0, 1, &viewport);
		VkRect2D scissor{ { 0, 0 }, { vw, vh } };
		vkCmdSetScissor(cmd, 0, 1, &scissor);
		vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, ssaaToImage);
		vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineLayout, 0, 1, &srcSet, 0, nullptr);
		const float metrics[4] = { ssaaSharp ? 1.0f : 0.0f, 0.0f, static_cast<float>(vw), static_cast<float>(vh) };
		vkCmdPushConstants(cmd, pipelineLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(metrics), metrics);
		vkCmdDraw(cmd, 3, 1, 0, 0);
		vkCmdEndRendering(cmd);
		vks::tools::insertImageMemoryBarrier(cmd, ssaaDown.image, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT,
			VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
			VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, range);
		smaaPass(cmd, smaaEdges, smaaEdge, smaaEdgeSet);
		smaaPass(cmd, smaaWeights, smaaWeight, smaaWeightSet);
		smaaPass(cmd, smaaOut, smaaBlend, smaaBlendSet);
		smaaValid = true;
		downValid = true;
		return true;
	}

	/* 0.0.9: Debanding's pipeline (SMAA's layout: a picture at binding 0, a vec4) and its sets; off if
	 * it can't be made. */
	void preparePost(VkGraphicsPipelineCreateInfo pipelineCI)
	{
		/* 0.0.9: three sets of the passes' layout (from the picture, SMAA's result, postA) and two of the
		 * present's (postA, postB); and the present's for FSR1's RCAS (rcasIn) */
		VkDescriptorPoolSize poolSize = vks::initializers::descriptorPoolSize(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 13);
		VkDescriptorPoolCreateInfo poolCI = vks::initializers::descriptorPoolCreateInfo(1, &poolSize, 6);
		VK_CHECK_RESULT(vkCreateDescriptorPool(device, &poolCI, nullptr, &postPool));
		const VkDescriptorSetLayout three[3] = { smaaSetLayout, smaaSetLayout, smaaSetLayout };
		VkDescriptorSetAllocateInfo allocInfo = vks::initializers::descriptorSetAllocateInfo(postPool, three, 3);
		VkDescriptorSet sets[3];
		VK_CHECK_RESULT(vkAllocateDescriptorSets(device, &allocInfo, sets));
		postFromPicture = sets[0];
		postFromSmaa = sets[1];
		postFromA = sets[2];
		const VkDescriptorSetLayout presents[2] = { descriptorSetLayout, descriptorSetLayout };
		allocInfo = vks::initializers::descriptorSetAllocateInfo(postPool, presents, 2);
		VkDescriptorSet shown[2];
		VK_CHECK_RESULT(vkAllocateDescriptorSets(device, &allocInfo, shown));
		presentFromA = shown[0];
		presentFromB = shown[1];
		allocInfo = vks::initializers::descriptorSetAllocateInfo(postPool, &descriptorSetLayout, 1);
		VK_CHECK_RESULT(vkAllocateDescriptorSets(device, &allocInfo, &rcasSet));
		const struct {
			const char *frag;
			VkPipeline *out;
		} passes[] = { { "ogbox/deband.frag.spv", &postDeband }, { "ogbox/adjust.frag.spv", &postAdjust } };
		for (const auto &pass : passes) {
			std::array<VkPipelineShaderStageCreateInfo, 2> stages = {
				loadShader(getShadersPath() + "ogbox/present.vert.spv", VK_SHADER_STAGE_VERTEX_BIT),
				loadShader(getShadersPath() + pass.frag, VK_SHADER_STAGE_FRAGMENT_BIT),
			};
			VkPipelineRenderingCreateInfoKHR renderingCI{ VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO_KHR };
			renderingCI.colorAttachmentCount = 1;
			renderingCI.pColorAttachmentFormats = &picture.format;
			pipelineCI.pNext = &renderingCI;
			pipelineCI.layout = smaaPipelineLayout;
			pipelineCI.stageCount = 2;
			pipelineCI.pStages = stages.data();
			pipelineCI.pDepthStencilState = nullptr;
			if (vkCreateGraphicsPipelines(device, pipelineCache, 1, &pipelineCI, nullptr, pass.out) != VK_SUCCESS) {
				*pass.out = VK_NULL_HANDLE;
				pshakux_log("presenter: %s cannot be made: that pass is off", pass.frag);
			}
		}
		/* 0.0.9: SSAA + SMAA: ssaa.frag into an image at the screen's size (the present pipelines'
		 * layout: one picture, a vec4) */
		std::array<VkPipelineShaderStageCreateInfo, 2> down = {
			loadShader(getShadersPath() + "ogbox/present.vert.spv", VK_SHADER_STAGE_VERTEX_BIT),
			loadShader(getShadersPath() + "ogbox/ssaa.frag.spv", VK_SHADER_STAGE_FRAGMENT_BIT),
		};
		VkPipelineRenderingCreateInfoKHR downCI{ VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO_KHR };
		downCI.colorAttachmentCount = 1;
		downCI.pColorAttachmentFormats = &picture.format;
		pipelineCI.pNext = &downCI;
		pipelineCI.layout = pipelineLayout;
		pipelineCI.stageCount = 2;
		pipelineCI.pStages = down.data();
		pipelineCI.pDepthStencilState = nullptr;
		if (vkCreateGraphicsPipelines(device, pipelineCache, 1, &pipelineCI, nullptr, &ssaaToImage) != VK_SUCCESS) {
			ssaaToImage = VK_NULL_HANDLE;
			pshakux_log("presenter: SSAA + SMAA's down-sampling pass cannot be made: it is SSAA alone");
		}
	}

	/* The pass's image at the picture's size, and the sets pointed at what it reads now. */
	void ensurePost(bool two)
	{
		if (postW != picture.width || postH != picture.height) {
			vkDeviceWaitIdle(device);
			destroyAaImage(postA);
			destroyAaImage(postB);
			createAaImage(postA, picture.format, picture.width, picture.height,
				VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT);
			postW = picture.width;
			postH = picture.height;
			VkDescriptorImageInfo a{ sampler, postA.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
			VkWriteDescriptorSet writes[2] = {
				vks::initializers::writeDescriptorSet(presentFromA, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 0, &a),
				vks::initializers::writeDescriptorSet(postFromA, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 0, &a),
			};
			vkUpdateDescriptorSets(device, 2, writes, 0, nullptr);
			postValid = false;
			pshakux_log("presenter: the picture passes' image %ux%u", postW, postH);
		}
		if (two && postB.image == VK_NULL_HANDLE) {
			vkDeviceWaitIdle(device);
			createAaImage(postB, picture.format, picture.width, picture.height,
				VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT);
			VkDescriptorImageInfo b{ sampler, postB.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
			VkWriteDescriptorSet write = vks::initializers::writeDescriptorSet(presentFromB, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 0, &b);
			vkUpdateDescriptorSets(device, 1, &write, 0, nullptr);
			postValid = false;
		}
		if (postPictureView != picture.view) {
			VkDescriptorImageInfo color{ sampler, picture.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
			VkWriteDescriptorSet write = vks::initializers::writeDescriptorSet(postFromPicture, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 0, &color);
			vkUpdateDescriptorSets(device, 1, &write, 0, nullptr);
			postPictureView = picture.view;
			postValid = false;
		}
		if (smaaOut.view != VK_NULL_HANDLE && postSmaaView != smaaOut.view) {
			VkDescriptorImageInfo color{ sampler, smaaOut.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
			VkWriteDescriptorSet write = vks::initializers::writeDescriptorSet(postFromSmaa, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 0, &color);
			vkUpdateDescriptorSets(device, 1, &write, 0, nullptr);
			postSmaaView = smaaOut.view;
			postValid = false;
		}
	}

	/* One pass into target at the picture's size (smaaPass's, with the pass's own vec4). */
	void postPass(VkCommandBuffer cmd, AaImage &target, VkPipeline pipe, VkDescriptorSet set, const float params[4])
	{
		const VkImageSubresourceRange range{ VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
		vks::tools::insertImageMemoryBarrier(cmd, target.image, VK_ACCESS_SHADER_READ_BIT, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
			VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
			VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, range);
		VkRenderingAttachmentInfoKHR color{ VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO_KHR };
		color.imageView = target.view;
		color.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
		color.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
		VkRenderingInfoKHR info{ VK_STRUCTURE_TYPE_RENDERING_INFO_KHR };
		info.renderArea = { { 0, 0 }, { postW, postH } };
		info.layerCount = 1;
		info.colorAttachmentCount = 1;
		info.pColorAttachments = &color;
		vkCmdBeginRendering(cmd, &info);
		VkViewport viewport{ 0.0f, 0.0f, static_cast<float>(postW), static_cast<float>(postH), 0.0f, 1.0f };
		vkCmdSetViewport(cmd, 0, 1, &viewport);
		VkRect2D scissor{ { 0, 0 }, { postW, postH } };
		vkCmdSetScissor(cmd, 0, 1, &scissor);
		vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);
		vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, smaaPipelineLayout, 0, 1, &set, 0, nullptr);
		vkCmdPushConstants(cmd, smaaPipelineLayout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0,
			4 * sizeof(float), params);
		vkCmdDraw(cmd, 3, 1, 0, 0);
		vkCmdEndRendering(cmd);
		vks::tools::insertImageMemoryBarrier(cmd, target.image, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT,
			VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
			VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, range);
	}

	/* Debanding, then (0.0.9) Brightness, Contrast and Colour, over a new picture (or SMAA's result of
	 * it): the set the present pass reads then (VK_NULL_HANDLE: both are off). An unchanged picture
	 * keeps its result. */
	VkDescriptorSet recordPost(VkCommandBuffer cmd, bool fromSmaa)
	{
		const bool deband = debandOn && postDeband != VK_NULL_HANDLE;
		const bool adjust = adjustOn && postAdjust != VK_NULL_HANDLE;
		if (!deband && !adjust) {
			return VK_NULL_HANDLE;
		}
		const bool two = deband && adjust;
		ensurePost(two);
		if (!postValid || pictureChanged || fromSmaa != postFromSmaaNow || two != postTwoNow) {
			VkDescriptorSet from = fromSmaa ? postFromSmaa : postFromPicture;
			if (deband) {
				/* the step (debandStep); the dither half a level; the reach: 32 lines of the Xbox's 480,
				 * at the picture's scale (a 16-bit band's width at most) */
				const float params[4] = { debandStep, 0.5f / 255.0f, 32.0f * static_cast<float>(postH) / 480.0f, 0.0f };
				postPass(cmd, postA, postDeband, from, params);
				from = postFromA;
			}
			if (adjust) {
				postPass(cmd, two ? postB : postA, postAdjust, from, adjustParams);
			}
			postValid = true;
			postFromSmaaNow = fromSmaa;
			postTwoNow = two;
		}
		return two ? presentFromB : presentFromA;
	}

	void destroySmaa()
	{
		destroyAaImage(smaaEdges);
		destroyAaImage(smaaWeights);
		destroyAaImage(smaaOut);
		destroyAaImage(smaaArea);
		destroyAaImage(smaaSearch);
		vkDestroyPipeline(device, smaaEdge, nullptr);
		vkDestroyPipeline(device, smaaWeight, nullptr);
		vkDestroyPipeline(device, smaaBlend, nullptr);
		vkDestroyPipeline(device, pipelineSsaa, nullptr);
		vkDestroyPipeline(device, pipelineQuincunx, nullptr);
		vkDestroyPipeline(device, postDeband, nullptr);
		vkDestroyPipeline(device, postAdjust, nullptr);
		vkDestroyPipeline(device, pipelineCrt, nullptr);
		vkDestroyPipeline(device, ssaaToImage, nullptr);
		destroyAaImage(ssaaDown);
		destroyAaImage(rcasIn);
		destroyAaImage(postA);
		destroyAaImage(postB);
		vkDestroyDescriptorPool(device, postPool, nullptr);
		vkDestroyPipelineLayout(device, smaaPipelineLayout, nullptr);
		vkDestroyDescriptorSetLayout(device, smaaSetLayout, nullptr);
		vkDestroyDescriptorPool(device, smaaPool, nullptr);
		vkDestroySampler(device, pointSampler, nullptr);
	}

	/* One device: env NC_HLE_ONE_DEVICE=1 (boot.txt's env line, or the core's NC_ switch from the settings
	 * or the arguments: pshx_core_configure sets it, in the constructor, before the device is made).
	 * The device gets the HLE GPU's extensions and features besides the title's; offered to it in
	 * prepare. A game that waits for its share is configured after this: its own device then. */
	void getEnabledExtensions() override
	{
		const char *asked = std::getenv("NC_HLE_ONE_DEVICE");
		if (library || !asked || asked[0] != '1') {
			return;
		}
		PshxGpuNeeds needs{};
		char why[200] = "";
		if (!pshx_core_gpu_needs(instance, apiVersion, physicalDevice, &needs, why, sizeof(why))) {
			pshakux_log("GPU: own device (the HLE GPU can't share the title's: %s)", why);
			return;
		}
		const uint32_t family = vulkanDevice->getQueueFamilyIndex(VK_QUEUE_GRAPHICS_BIT);
		if (needs.queue_family != family) {
			pshakux_log("GPU: own device (the title's queue family %u, the HLE GPU's %u)", family, needs.queue_family);
			return;
		}
		for (uint32_t i = 0; i < needs.extension_count; i++) {
			const char *e = needs.extensions[i];
			const bool have = std::strcmp(e, VK_KHR_SWAPCHAIN_EXTENSION_NAME) == 0 ||   // (the template adds it)
				std::any_of(enabledDeviceExtensions.begin(), enabledDeviceExtensions.end(),
					[e](const char *x) { return std::strcmp(x, e) == 0; });
			if (!have) {
				enabledDeviceExtensions.push_back(e);
			}
		}
		/* the features: the HLE GPU's chain (Vulkan13Features among them on the console, where the
		 * title's own dynamic rendering struct may not be too), with the title's dynamic rendering on */
		auto *f2 = static_cast<VkPhysicalDeviceFeatures2 *>(needs.features);
		titleFeatures = enabledFeatures;
		VkBool32 *on = &enabledFeatures.robustBufferAccess;
		const VkBool32 *want = &f2->features.robustBufferAccess;
		for (size_t i = 0; i < sizeof(VkPhysicalDeviceFeatures) / sizeof(VkBool32); i++) {
			on[i] = on[i] || want[i];
		}
		bool dynamicRendering = false;
		VkBaseOutStructure *tail = nullptr;
		for (auto *n = static_cast<VkBaseOutStructure *>(f2->pNext); n; n = n->pNext) {
			if (n->sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES) {
				reinterpret_cast<VkPhysicalDeviceVulkan13Features *>(n)->dynamicRendering = VK_TRUE;
				dynamicRendering = true;
			} else if (n->sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_FEATURES) {
				reinterpret_cast<VkPhysicalDeviceDynamicRenderingFeatures *>(n)->dynamicRendering = VK_TRUE;
				dynamicRendering = true;
			}
			tail = n;
		}
		if (!dynamicRendering) {
			baseDynamicRenderingFeatures.pNext = nullptr;
			if (tail) {
				tail->pNext = reinterpret_cast<VkBaseOutStructure *>(&baseDynamicRenderingFeatures);
			} else {
				f2->pNext = &baseDynamicRenderingFeatures;
			}
		}
		deviceCreatepNextChain = f2->pNext;
		/* what vkCreateDevice gets (the template's createLogicalDevice), for the HLE GPU's check */
		oneDeviceExtensions = enabledDeviceExtensions;
		oneDeviceExtensions.push_back(VK_KHR_SWAPCHAIN_EXTENSION_NAME);
		oneDeviceFeatures.features = enabledFeatures;
		oneDeviceFeatures.pNext = deviceCreatepNextChain;
		oneDeviceOffer = true;
		pshakux_log("GPU: the title's device made for one device: %u extensions and the features of the HLE GPU's",
			needs.extension_count);
	}

	/* One device: the device made, the queue's uses under one lock, and the device offered to the HLE GPU
	 * (before the core starts; it says in the boot log whether it took it) */
	void shareDevice()
	{
		if (!oneDeviceOffer || device == VK_NULL_HANDLE) {
			return;
		}
		vulkanDevice->enabledFeatures = titleFeatures;   // the template's own use of them as before
		lockQueueEntryPoints();
		PshxGpuShare share{};
		share.instance = instance;
		share.api_version = apiVersion;
		share.physical_device = physicalDevice;
		share.device = device;
		share.queue_family = vulkanDevice->queueFamilyIndices.graphics;
		share.queue = queue;
		share.queue_lock = queueLock;
		share.queue_unlock = queueUnlock;
		share.extension_count = static_cast<uint32_t>(oneDeviceExtensions.size());
		share.extensions = oneDeviceExtensions.data();
		share.features = &oneDeviceFeatures;
		pshx_core_gpu_share(&share);
	}

	/* One device: this frame's slot into its staging buffer, first in the frame's commands (the submit
	 * waits for the slot's timeline value at the transfer stage); the buffer then read as one the CPU
	 * filled: the upload, frame generation, and (after the frame's fence) a screenshot or save state */
	void recordSlotCopy(VkCommandBuffer cmd)
	{
		const VkImage image = reinterpret_cast<VkImage>(slotFrame.image);
		const VkImageSubresourceRange range{ VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
		VkImageMemoryBarrier toSrc{ VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER };
		toSrc.srcAccessMask = 0;
		toSrc.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
		toSrc.oldLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		toSrc.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
		toSrc.srcQueueFamilyIndex = toSrc.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		toSrc.image = image;
		toSrc.subresourceRange = range;
		vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0,
			nullptr, 1, &toSrc);
		VkBufferImageCopy copy{};
		copy.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
		copy.imageExtent = { slotFrame.width, slotFrame.height, 1 };
		vkCmdCopyImageToBuffer(cmd, image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, staging[currentBuffer].buffer, 1, &copy);
		/* the slot back as the HLE GPU keeps it; the copy's writes to whatever reads the buffer next,
		 * the host's reads (after the fence) among them */
		VkImageMemoryBarrier back = toSrc;
		back.srcAccessMask = 0;
		back.dstAccessMask = 0;
		back.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
		back.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		VkMemoryBarrier written{ VK_STRUCTURE_TYPE_MEMORY_BARRIER };
		written.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
		written.dstAccessMask = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_HOST_READ_BIT;
		vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT,
			VK_PIPELINE_STAGE_ALL_COMMANDS_BIT | VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &written, 0, nullptr, 1, &back);
	}

	/* One device: staging buffer i as the CPU reads it: its GPU copy, if one is submitted, done */
	void settleStaging(size_t i)
	{
		if (i < stagingOnGpu.size() && stagingOnGpu[i]) {
			const VkResult r = vkWaitForFences(device, 1, &waitFences[i], VK_TRUE, 2000000000ull);
			if (r != VK_SUCCESS) {
				pshakux_log("presenter: the frame's copy into staging buffer %zu not seen done (%d)", i, static_cast<int>(r));
			}
			stagingOnGpu[i] = false;
		}
	}

	void prepare() override
	{
		/* GS: each start-up step's end logged (the log's own times): the black between a game's
		 * XBEs is the title starting again, some 6 s before the frozen frame showed (GR's log);
		 * 2 s of it after the GPU was ready said nothing */
		pshakux_log("start-up: the GPU's device made; preparing");
		shareDevice();   // (before the template's first submits and the core's start)
		pshakux_log("start-up: the device shared with the core");
		VulkanExampleBase::prepare();
		pshakux_log("start-up: the display's swap chain, render pass and frame buffers made");
		preparePresenter();
		pshakux_log("start-up: the presenter's passes made");
		preparePassTimes();
		loadLogo();
		pshakux_log("start-up: the first picture ready");
		prepared = true;
		if (configured) {
			pshakux_log("ogbox: starting the core");
			menuBuzz(0.7f, 0.18);   // 0.0.9: the start's buzz (PSWin's), if Settings > Interface > Vibration
			pshx_core_start();
		}
	}

	// ---- each frame ---------------------------------------------------------------------------
	/* OGBox's logo, the picture until the game's first frame (none when the file is missing). */
	void loadLogo()
	{
		/* 0.0.2: the game started another XBE: its last frame instead of the boot screen; a kept
		 * frame left from before (no relaunch now) is removed unread */
		const bool xbeSwitch = !library && std::find(boot.options.begin(), boot.options.end(), "relaunch") != boot.options.end();
		if (xbeSwitch ? loadFrozenFrame() : (std::remove(frozenPath().c_str()), false)) {
			return;
		}
		const std::string path = getAssetPath() + "ogbox-logo.png";
		int w = 0, h = 0, n = 0;
		stbi_uc *pixels = stbi_load(path.c_str(), &w, &h, &n, STBI_rgb_alpha);
		if (!pixels || w <= 0 || h <= 0) {
			pshakux_log("presenter: no logo (%s: %s)", path.c_str(), pixels ? "empty" : stbi_failure_reason());
			if (pixels) {
				stbi_image_free(pixels);
			}
			return;
		}
		logoWidth = static_cast<uint32_t>(w);
		logoHeight = static_cast<uint32_t>(h);
		logoPixels.assign(pixels, pixels + size_t(logoWidth) * logoHeight * 4);
		stbi_image_free(pixels);
		pshakux_log("presenter: logo %ux%u from %s, shown until the game's first frame", logoWidth, logoHeight, path.c_str());
	}

	/* 0.0.9: the startup video's frame for now into this frame's staging buffer (true: a new one
	 * to upload). It starts at OGBox's start into the game list (Settings > Interface > Startup
	 * video), and its clock with its first decoded frame.
	 * After 1.1.0: the video is one of four (assets/intro_a.ivf .. intro_d.ivf: the same eight seconds
	 * seen along four camera paths, one sound), drawn by the clock at each start; a path whose
	 * file is missing or unreadable gives way to the next. */
	bool introFrame()
	{
		if (!introTried) {
			introTried = true;
			if (prefs.global("startup_video") != "0") {
				static const char kPaths[] = { 'a', 'b', 'c', 'd' };
				const size_t count = sizeof kPaths;
				std::mt19937_64 rng(static_cast<uint64_t>(now_seconds() * 1e6));
				const size_t first = rng() % count;
				for (size_t i = 0; i < count && !introOn; ++i) {
					const char path = kPaths[(first + i) % count];
					introOn = intro.open(getAssetPath() + "intro_" + path + ".ivf", getAssetPath() + "intro.wav");
					if (introOn) {
						pshakux_log("intro: camera path %c", path);
					}
				}
			}
		}
		if (!introOn) {
			return false;
		}
		uint32_t w = 0, h = 0;
		uint64_t serial = 0;
		const uint8_t *pixels = intro.frame(&w, &h, &serial);
		if (pixels && !introStarted && intro.ready()) {   // (the first frame up while a few more decode)
			introStarted = true;
			intro.start();
		}
		if (!pixels || serial == introSerial) {
			return false;
		}
		Staging &s = staging[currentBuffer];
		ensureStaging(s, VkDeviceSize(w) * h * 4);
		std::memcpy(s.mapped, pixels, size_t(w) * h * 4);
		ensurePicture(w, h);
		showingIntro = true;
		introSerial = serial;
		return true;
	}

	/* 0.0.9: the startup video's end (its last frame, or CROSS / CIRCLE): the game list. */
	void endIntro()
	{
		intro.close();
		introOn = showingIntro = false;
		screen = Screen::Library;
		screenSince = now_seconds();
		fadeSince = -2.0;   // the list fades in from its first frame
		pshakux_log("intro: over");
	}

	/* The logo into this frame's staging buffer, once, while no game frame has come. */
	bool fetchLogo()
	{
		if (!havePicture && !showingLogo && !frozenPixels.empty()) {
			Staging &s = staging[currentBuffer];
			ensureStaging(s, VkDeviceSize(frozenPixels.size()));
			std::memcpy(s.mapped, frozenPixels.data(), frozenPixels.size());
			ensurePicture(frozenWidth, frozenHeight);
			showingLogo = showingFrozen = true;
			std::vector<uint8_t>().swap(frozenPixels);
			return true;
		}
		if (havePicture || showingLogo || logoPixels.empty()) {
			return false;
		}
		Staging &s = staging[currentBuffer];
		ensureStaging(s, VkDeviceSize(logoPixels.size()));
		std::memcpy(s.mapped, logoPixels.data(), logoPixels.size());
		ensurePicture(logoWidth, logoHeight);
		showingLogo = true;
		std::vector<uint8_t>().swap(logoPixels);   // uploaded this frame: not needed again
		return true;
	}

	/* The newest frame into this frame's staging buffer, when there is one. */
	void fetchPicture()
	{
		upload = false;
		fgFresh = fgPush = fgShow = false;
		if (!take.busy() && fetchLogo()) {   // (1.0.4: never into a staging buffer a copy writes)
			upload = true;
			return;
		}
		uint32_t w = 0, h = 0;
		pshx_core_frame_size(&w, &h);
		if (!w || !h) {
			return;
		}
		uint32_t fw = 0, fh = 0;
		pshx_core_display_pickup();   // 0.0.4: the guest's vblank keeps clear of it
		/* a 60 Hz game on a 120 Hz screen: a new frame only at its vblank's last pickup, so that one the game
		 * flipped a little late is not shown a refresh late (hakuX nv2a.c nc_dev_nv2a_display_hold); frame
		 * generation paces its own pictures */
		const bool hold = (fgWanted == ogbox::FgMethod::Off || fgFailed) && pshx_core_display_hold();
		if (hold && !holdSaid) {
			holdSaid = true;
			pshakux_log("presenter: the game's vblank spans refreshes: a new frame is taken at its last pickup");
		}
		// 0.0.4: the HLE GPU copies the frame straight into the staging buffer where it can
		const double takeFrom = now_seconds();
		/* one device: the HLE GPU's display image itself, copied into the staging buffer on the GPU in
		 * this frame's commands (recordSlotCopy) */
		const bool slot = pshx_core_gpu_shared();
		if (presentWait < 0) {
			const char *e = std::getenv("NC_PRESENT_WAIT");
			presentWait = e && std::strcmp(e, "1") == 0 ? 1 : 0;
			if (!slot) {
				pshakux_log("presenter: two devices: %s", presentWait ? "each frame's copy waited for (NC_PRESENT_WAIT=1)" :
					"the frame's copy picked up by a later pass, not waited for (NC_PRESENT_WAIT=1: waited for)");
			}
		}
		size_t into = currentBuffer;   // the staging buffer the new picture is in
		uint32_t rowW = w;             // its rows' pitch in pixels
		if (slot) {
			Staging &s = staging[currentBuffer];
			if (hold || !pshx_core_take_slot(&frameSeen, &slotFrame)) {
				return;
			}
			slotHeld = true;
			fw = w = rowW = slotFrame.width;
			fh = slotFrame.height;
			ensureStaging(s, VkDeviceSize(fw) * fh * 4);
		} else if (presentWait) {
			Staging &s = staging[currentBuffer];
			ensureStaging(s, VkDeviceSize(w) * h * 4);
			if (hold || !pshx_core_take_frame_into(&frameSeen, s.mapped, static_cast<size_t>(s.size), w * 4, w, h, &fw, &fh)) {
				return;
			}
		} else {
			/* 1.0.4: the copy started here is picked up by a later pass (its fence read, no wait); meanwhile the
			 * picture stays as it is. A staging buffer the copy writes is made large enough only before it starts. */
			const int got = take.pass(++takePass, takeFrom, pictureBuffer, static_cast<int>(currentBuffer),
				[&](size_t i) { return pshx_core_take_poll(&frameSeen, &takeSize[i].w, &takeSize[i].h); },
				[&](size_t i) {
					if (hold) {
						return static_cast<int>(ogbox::kTakeNone);   // a copy in flight is still picked up
					}
					Staging &t = staging[i];
					ensureStaging(t, VkDeviceSize(w) * h * 4);
					takeSize[i].rowW = w;
					return pshx_core_take_start(&frameSeen, t.mapped, static_cast<size_t>(t.size), w * 4, w, h);
				},
				[&](int k) { return vkGetFenceStatus(device, waitFences[static_cast<size_t>(k)]) == VK_SUCCESS; });
			if (got < 0) {
				return;
			}
			into = static_cast<size_t>(got);
			rowW = takeSize[into].rowW;
			fw = takeSize[into].w;
			fh = takeSize[into].h;
		}
		Staging &s = staging[into];
		{
			/* 1.0.2: its wait (the copy queued behind the HLE renderer's work for the next frame) */
			const double ms = (now_seconds() - takeFrom) * 1000.0;
			passTimes.takeSum += ms;
			passTimes.takeWorst = std::max(passTimes.takeWorst, ms);
			passTimes.takes++;
			passTimes.takesLong += ms > 2.0 ? 1 : 0;
		}
		if (fw < rowW) {
			/* the frame shrank after its size was read: its rows came rowW * 4 bytes apart; packed now, as
			 * the upload, frame generation and a screenshot read them (it was one sheared frame) */
			uint8_t *px = static_cast<uint8_t *>(s.mapped);
			for (uint32_t y = 1; y < fh; y++) {
				std::memmove(px + size_t(y) * fw * 4, px + size_t(y) * rowW * 4, size_t(fw) * 4);
			}
		}
		ensurePicture(fw, fh);
		fgFresh = true;
		fgPush = frameGenFor(fw, fh);
		upload = !fgPush;
		havePicture = true;
		if (!applyStateSwept) {
			applyStateSwept = true;
			sweepApplyState();
		}
		pictureBuffer = static_cast<int>(into);   // 0.1.53: a save state's picture comes from it
		uploadFrom = static_cast<int>(into);
		showingLogo = false;
		showingFrozen = false;
		lastPictureAt = now_seconds();
		if (!picturesTaken++) {
			pshakux_log("presenter: the first frame, %ux%u, after %llu display frames%s", fw, fh,
				static_cast<unsigned long long>(framesDrawn), slot ? " (one device: the HLE GPU's display image, copied on the GPU)" : "");
			checkInstanceTable("the first frame (the HLE GPU's instance made)");
		}
	}

	/* 0.0.7: frame generation for frames of w x h: made (again) when the size or the method asks; false
	 * when it is off or cannot be, and the frames then go straight to the picture. */
	bool frameGenFor(uint32_t w, uint32_t h)
	{
		if (fgWanted == ogbox::FgMethod::Off || fgFailed) {
			return false;
		}
		if (frameGen.ready() && frameGen.width() == w && frameGen.height() == h) {
			return true;
		}
		if (frameGen.width() && !frameGen.ready()) {
			fgFailed = true;   // it failed while running (frameGen said why)
			return false;
		}
		/* the own method and optical flow search on a reduced picture (only the last pass is full size); the
		 * neural network and the blend work at full size */
		auto mostFor = [](ogbox::FgMethod m) {
			return (m == ogbox::FgMethod::Own || m == ogbox::FgMethod::Flow) ? 12000000ull : 5000000ull;
		};
		if ((fgWanted == ogbox::FgMethod::Neural || fgWanted == ogbox::FgMethod::Blend) && uint64_t(w) * h > mostFor(fgWanted) &&
			uint64_t(w) * h <= mostFor(ogbox::FgMethod::Own)) {
			pshakux_log("framegen: frames of %ux%u are too large for MihawkGen (the most is 5 million pixels, 4x): Crux2's own "
				"method makes them instead", w, h);
			fgWanted = ogbox::FgMethod::Own;
		}
		const uint64_t most = mostFor(fgWanted);
		if (uint64_t(w) * h > most) {
			pshakux_log("framegen: frames of %ux%u are too large for this method (the most is %.1f million pixels): off", w, h,
				static_cast<double>(most) / 1e6);
			fgFailed = true;
			return false;
		}
		ogbox::FrameGen::Init in;
		in.physical = vulkanDevice->physicalDevice;
		in.device = device;
		in.cache = pipelineCache;
		in.linear = sampler;
		in.shaderDir = getShadersPath();
		in.slots = static_cast<uint32_t>(drawCmdBuffers.size());
		in.quality = fgQuality;
		if (!frameGen.create(in, fgWanted, w, h)) {
			pshakux_log("framegen: could not be made (%s): off", frameGen.error().c_str());
			fgFailed = true;
			return false;
		}
		fgPacer.Reset();
		fgMade = false;
		return true;
	}

	/* 0.0.7: the quick menu changes the method or the quality of a running game's frame generation at once */
	void refreshFrameGen(const std::string &key)
	{
		if (key == "framegen_rate") {
			fgHold = prefs.value("framegen_rate") == "60" ? 2u : 1u;   // the pacer reads it at the next refresh
			pshakux_log("framegen: up to %s fps", fgHold > 1 ? "60" : "120");
			return;
		}
		if (key != "framegen" && key != "framegen_quality") {
			return;
		}
		fgWanted = ogbox::fgMethodFromSetting(prefs.value("framegen"));
		fgQuality = static_cast<uint32_t>(std::max(0, std::min(2, prefs.number("framegen_quality"))));
		fgFailed = false;
		fgMade = false;
		frameGen.destroy();
		pshakux_log("framegen: %s", fgWanted == ogbox::FgMethod::Off ? "off" : "changed in the quick menu");
	}

	/* 0.0.7: what this refresh shows: the pacer counts the game's pictures per refresh (a game at 30 fps on
	 * a 60 Hz screen: a new one every second refresh); when one arrives the picture between it and the one
	 * before is shown, the refresh after it the new one itself (Crux2's ps5_framegen_pacer.h). */
	void frameGenPlan()
	{
		fgShow = false;
		if (library || !frameGen.ready() || !havePicture || showingLogo || !frameGen.width()) {
			return;
		}
		fgPacer.Vsync(fgFresh);
		float t = 1.0f;
		/* 1.0.4: up to 60 fps on a 120 Hz screen (Frame generation rate): each picture stays two refreshes (the
		 * measured refresh, once there is one, has the last word: a TV that kept 60 Hz holds nothing) */
		const uint32_t hold = (fgHold > 1 && display120 && (passRefresh <= 0 || passRefresh < 12.5)) ? fgHold : 1u;
		if (fgPacer.Makes(1)) {
			t = hold > 1 ? fgPacer.TimeHeld(hold) : fgPacer.Time(0, 1);
		}
		const bool made = t < 1.0f && frameGen.havePair();
		/* the same made picture as the refresh before: it stays on the screen, nothing is made again */
		const bool again = made && fgMade && !fgFresh && t == fgTime;
		if (!again && (fgFresh || made || fgMade)) {
			fgShow = true;
			fgTime = made ? t : 1.0f;
		}
		fgMade = made;
		if (fgShow) {
			fgShownCount++;
			fgMadeCount += made ? 1 : 0;
		}
		/* each half second: the rate shown; each 10 s: a line in the boot log */
		const double now = now_seconds();
		if (fgRateAt == 0.0) {
			fgRateAt = fgLogAt = now;
		} else if (now - fgRateAt >= 0.5) {
			fgShownFps = static_cast<float>(static_cast<double>(fgShownCount - fgShownMark) / (now - fgRateAt));
			fgShownMark = fgShownCount;
			fgRateAt = now;
		}
		if (now - fgLogAt >= 10.0) {
			pshakux_log("framegen: in %.0f s the screen was given %llu pictures, %llu of them made; the game gave %llu "
				"(the pacer takes each to stay %u refreshes)", now - fgLogAt,
				static_cast<unsigned long long>(fgShownCount - fgShownMark2),
				static_cast<unsigned long long>(fgMadeCount - fgMadeMark),
				static_cast<unsigned long long>(picturesTaken - fgPicMark), fgPacer.period);
			fgShownMark2 = fgShownCount;
			fgMadeMark = fgMadeCount;
			fgPicMark = picturesTaken;
			fgLogAt = now;
		}
	}

	/* The shape the frame is shown at: its own, 16:9 for a 4:3-sized frame of a console set to
	 * widescreen (anamorphic, as hakuX's "auto" does). */
	float displayAspect() const
	{
		float aspect = static_cast<float>(picture.width) / static_cast<float>(picture.height);
		if (showingLogo) {
			return showingFrozen && frozenAspect > 0.0f ? frozenAspect : aspect;   // the logo at its own shape
		}
		/* 0.1.26: the settings' aspect ratio (hakuX's: auto, 4:3, 16:9, stretch) */
		if (aspectMode == "4:3") {
			return 4.0f / 3.0f;
		}
		if (aspectMode == "16:9") {
			return 16.0f / 9.0f;
		}
		if (aspectMode == "stretch") {
			return static_cast<float>(width) / static_cast<float>(height);
		}
		if (pshx_core_widescreen() && aspect < 1.6f) {
			aspect = 16.0f / 9.0f;
		}
		return aspect;
	}

	/* 0.0.9: the size the game's picture is drawn at (buildCommandBuffer's viewport for it: the screen at the
	 * picture's shape, enlarged when the overscan is cropped) */
	void pictureBox(float &w, float &h)
	{
		const float aspect = displayAspect();
		w = static_cast<float>(width);
		h = static_cast<float>(height);
		if (w / h > aspect) {
			w = std::floor(h * aspect + 0.5f);
		} else {
			h = std::floor(w / aspect + 0.5f);
		}
		if (cropOn) {
			const float k = 1.0f / (1.0f - 2.0f * 3.0f / 80.0f);
			w *= k;
			h *= k;
		}
	}

	void buildCommandBuffer()
	{
		VkCommandBuffer cmdBuffer = drawCmdBuffers[currentBuffer];
		collectPassTimes();   // 0.0.9: this slot's last pass (its fence waited in prepareFrame)
		VkCommandBufferBeginInfo cmdBufInfo = vks::initializers::commandBufferBeginInfo();
		VK_CHECK_RESULT(vkBeginCommandBuffer(cmdBuffer, &cmdBufInfo));
		if (passQueries != VK_NULL_HANDLE) {
			vkCmdResetQueryPool(cmdBuffer, passQueries, currentBuffer * kStamps, kStamps);
			stampPass(cmdBuffer, 0);
		}
		const VkImageSubresourceRange range{ VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
		if (slotHeld) {
			recordSlotCopy(cmdBuffer);   // one device: the frame into the staging buffer, on the GPU
		}
		pictureChanged = upload || fgShow;
		/* 1.0.4: the staging buffer the picture came in (two devices: the one its copy went into) */
		const size_t from = uploadFrom >= 0 ? static_cast<size_t>(uploadFrom) : currentBuffer;
		uploadFrom = -1;
		if (upload || fgPush) {
			take.reading(from, static_cast<int>(currentBuffer));   // read on the GPU until this slot's fence
		}
		if (fgPush) {
			frameGen.push(cmdBuffer, staging[from].buffer);
		}
		if (fgShow) {
			frameGen.show(cmdBuffer, currentBuffer, fgTime, picture.image, picture.layout);
			picture.layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		}
		if (upload) {
			vks::tools::insertImageMemoryBarrier(cmdBuffer, picture.image,
				picture.layout == VK_IMAGE_LAYOUT_UNDEFINED ? 0 : VK_ACCESS_SHADER_READ_BIT, VK_ACCESS_TRANSFER_WRITE_BIT,
				picture.layout, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
				VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, range);
			VkBufferImageCopy copy{};
			copy.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
			copy.imageExtent = { picture.width, picture.height, 1 };
			vkCmdCopyBufferToImage(cmdBuffer, staging[from].buffer, picture.image,
				VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &copy);
			vks::tools::insertImageMemoryBarrier(cmdBuffer, picture.image,
				VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT,
				VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
				VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, range);
			picture.layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		}
		stampPass(cmdBuffer, 1);   // the picture in: frame generation's, or the game's upload
		const bool gamePicture = havePicture && !showingLogo && picture.layout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		/* 0.0.9: the size the game's picture takes on the screen, known before the passes (SSAA + SMAA
		 * draws at it); SSAA + SMAA over a picture no larger than that is SMAA */
		float gameW = 0.0f, gameH = 0.0f;
		if (gamePicture) {
			pictureBox(gameW, gameH);
		}
		const bool gameLarger = gamePicture && (static_cast<float>(picture.width) > gameW + 0.5f ||
			static_cast<float>(picture.height) > gameH + 0.5f);
		const bool smaaNow = (smaaOn || (ssaaSmaa && !gameLarger)) && smaaReady() && gamePicture;
		if (smaaNow) {
			recordSmaa(cmdBuffer);
		}
		/* 0.0.9: Debanding, on the game's picture (not the logo, not the intro) */
		const VkDescriptorSet postSet = gamePicture ? recordPost(cmdBuffer, smaaNow && smaaValid) : VK_NULL_HANDLE;
		/* 0.0.9: SSAA + SMAA: down to the screen's size first (Debanding's result, if it is on), SMAA after */
		const bool comboNow = ssaaSmaa && gameLarger &&
			recordSsaaSmaa(cmdBuffer, postSet != VK_NULL_HANDLE ? postSet : descriptorSet,
				static_cast<uint32_t>(std::lround(gameW)), static_cast<uint32_t>(std::lround(gameH)));
		stampPass(cmdBuffer, 2);   // its passes: SMAA, Debanding, Brightness and Colour, SSAA + SMAA
		const bool splash = library && screen == Screen::Boot && showingLogo;
		const bool introNow = showingIntro && library && screen == Screen::Boot;
		/* where the picture goes and how it is drawn, known before the screen's pass begins (FSR1's EASU
		 * is drawn into rcasIn before it when RCAS follows) */
		const bool drawPicture = (havePicture || (showingLogo && (!library || splash)) || introNow) &&
			picture.layout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		VkViewport viewport{};
		VkRect2D scissor{};
		VkPipeline chosen = pipeline;
		VkDescriptorSet set = descriptorSet;
		if (drawPicture) {
			const float aspect = introNow ? static_cast<float>(picture.width) / static_cast<float>(picture.height) : displayAspect();
			/* 0.1.26: the boot screen's logo in a box above its middle */
			const float boxW = static_cast<float>(width), boxH = splash ? static_cast<float>(height) * 0.46f : static_cast<float>(height);
			float w = boxW, h = boxH;
			if (w / h > aspect) {
				w = std::floor(h * aspect + 0.5f);
			} else {
				h = std::floor(w / aspect + 0.5f);
			}
			const float x = std::floor((static_cast<float>(width) - w) * 0.5f);
			const float y = splash ? std::floor(static_cast<float>(height) * kSplashTop) : std::floor((static_cast<float>(height) - h) * 0.5f);
			viewport = VkViewport{ x, y, w, h, 0.0f, 1.0f };
			if (cropOn && ((havePicture && !showingLogo) || showingFrozen)) {
				/* the overscan cropped: the picture drawn 1 / (1 - 2 * 3/80) larger about its
				 * middle, the scissor keeping its place (its shape kept: both sides alike) */
				const float k = 1.0f / (1.0f - 2.0f * 3.0f / 80.0f);
				viewport = VkViewport{ x - (k - 1.0f) * w * 0.5f, y - (k - 1.0f) * h * 0.5f, w * k, h * k, 0.0f, 1.0f };
			}
			scissor = VkRect2D{ { static_cast<int32_t>(x), static_cast<int32_t>(y) }, { static_cast<uint32_t>(w), static_cast<uint32_t>(h) } };
			if (havePicture && !showingLogo) {
				gameVpX = viewport.x;
				gameVpY = viewport.y;
				gameVpW = viewport.width;
				gameVpH = viewport.height;
				const bool smaller = static_cast<float>(picture.width) < viewport.width - 0.5f || static_cast<float>(picture.height) < viewport.height - 0.5f;
				const bool larger = static_cast<float>(picture.width) > viewport.width + 0.5f || static_cast<float>(picture.height) > viewport.height + 0.5f;
				if (smaaNow && smaaValid) {
					set = smaaPresentSet;   // SMAA's result, scaled as the picture would be
				}
				if (postSet != VK_NULL_HANDLE) {
					set = postSet;          // 0.0.9: debanded (SMAA's result, if it is on)
				}
				if (comboNow) {
					set = smaaPresentSet;   // 0.0.9: SSAA + SMAA's result, at the screen's size already
				}
				if (fxaaOn && pipelineFxaa != VK_NULL_HANDLE) {
					chosen = pipelineFxaa;
				} else if (sgsrOn && smaller && pipelineSgsr != VK_NULL_HANDLE) {
					chosen = pipelineSgsr;
				} else if (sharpOn && smaller && pipelineSharp != VK_NULL_HANDLE) {
					chosen = pipelineSharp;
				} else if (ssaaOn && larger && pipelineSsaa != VK_NULL_HANDLE) {
					chosen = pipelineSsaa;   // averaged down over every texel a pixel covers
				} else if (quincunxOn && larger && pipelineQuincunx != VK_NULL_HANDLE) {
					chosen = pipelineQuincunx;   // 0.0.9: the Xbox's own: the middle and the four corners
				}
				if (comboNow) {
					chosen = pipeline;           // 0.0.9: shown as it is (1:1)
				}
				if (crtMode && pipelineCrt != VK_NULL_HANDLE) {
					chosen = pipelineCrt;        // 0.0.9: the CRT look, the last pass, in place of the scaling
				}
			}
			if (splash && pipelineLogo != VK_NULL_HANDLE) {
				chosen = pipelineLogo;
			}
		}
		/* FSR1 is AMD's EASU then RCAS: with its sharpening on, EASU into rcasIn where the picture goes
		 * (the rest of it cleared to black, which stops RCAS at the picture's border), then RCAS from it
		 * into the screen, in the same place (its texels the screen's pixels, read 1:1) */
		const bool rcasNow = drawPicture && chosen == pipelineSgsr && pipelineSgsr != VK_NULL_HANDLE && rcasSharp > 0.0f && ensureRcas();
		if (rcasNow) {
			beginHdrLayer(cmdBuffer, rcasIn);   // (a layer as HDR's are: the screen's format, cleared, the depth buffer)
			vkCmdSetViewport(cmdBuffer, 0, 1, &viewport);
			vkCmdSetScissor(cmdBuffer, 0, 1, &scissor);
			vkCmdBindPipeline(cmdBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineSgsr);
			vkCmdBindDescriptorSets(cmdBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineLayout, 0, 1, &set, 0, nullptr);
			vkCmdDraw(cmdBuffer, 3, 1, 0, 0);
			endHdrLayer(cmdBuffer, rcasIn);
			chosen = pipelineRcas;
			set = rcasSet;
		}
		stampPass(cmdBuffer, 3);   // FSR1's EASU before its RCAS (nothing when that is off)
		/* 0.0.9: HDR output: the picture and the menus into layers of their own (resolveHdr) */
		const bool hdrNow = hdrOn;
		if (hdrNow) {
			beginHdrLayer(cmdBuffer, hdrPicture);
		} else {
			beginDynamicRendering(cmdBuffer); // clears to black: the letterbox, or the whole screen
		}
		if (drawPicture) {
			vkCmdSetViewport(cmdBuffer, 0, 1, &viewport);
			vkCmdSetScissor(cmdBuffer, 0, 1, &scissor);
			vkCmdBindPipeline(cmdBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, chosen);
			vkCmdBindDescriptorSets(cmdBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineLayout, 0, 1, &set, 0, nullptr);
			if (chosen == pipelineLogo) {
				const SplashTimes st = splashTimes(static_cast<float>(now_seconds() - screenSince));
				const float params[4] = { st.logo, st.shine, 0.0f, 0.0f };
				vkCmdPushConstants(cmdBuffer, pipelineLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(params), params);
			} else if (chosen == pipelineSsaa || chosen == pipelineSharp || chosen == pipelineQuincunx) {
				/* .x 1: SSAA's Sharp down-sampling (0.0.9) */
				const float metrics[4] = { chosen == pipelineSsaa && ssaaSharp ? 1.0f : 0.0f, 0.0f, viewport.width, viewport.height };
				vkCmdPushConstants(cmdBuffer, pipelineLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(metrics), metrics);
			} else if (chosen == pipelineRcas) {
				const float metrics[4] = { rcasSharp, 0.0f, viewport.width, viewport.height };   // .x FsrRcasCon's con.x
				vkCmdPushConstants(cmdBuffer, pipelineLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(metrics), metrics);
			} else if (chosen == pipelineCrt) {
				/* the game's own lines (the picture's at its resolution scale), the strength, the viewport */
				const float lines = std::max(120.0f, static_cast<float>(picture.height) / static_cast<float>(std::max(coreScale, 1)));
				const float metrics[4] = { lines, crtMode == 2 ? 1.0f : 0.5f, viewport.width, viewport.height };
				vkCmdPushConstants(cmdBuffer, pipelineLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(metrics), metrics);
			}
			vkCmdDraw(cmdBuffer, 3, 1, 0, 0);
		}
		stampPass(cmdBuffer, 4);   // scaled to the screen (the filter, or the CRT look; FSR1's RCAS)
		if (hdrNow) {
			endHdrLayer(cmdBuffer, hdrPicture);
			beginHdrLayer(cmdBuffer, hdrUi);
			ui.coverage = true;   // the layer's alpha the menus' cover (hdr.frag blends them by it)
			drawUI(cmdBuffer);
			ui.coverage = false;
			endHdrLayer(cmdBuffer, hdrUi);
			stampPass(cmdBuffer, 5);   // the menus
			resolveHdr(cmdBuffer, !library && havePicture && !showingLogo);
		} else {
			drawUI(cmdBuffer);
			stampPass(cmdBuffer, 5);
			endDynamicRendering(cmdBuffer);
		}
		stampPass(cmdBuffer, 6);   // the end (HDR's pixels and their copy, when it is on)
		if (passQueries != VK_NULL_HANDLE) {
			passStamped[currentBuffer] = true;
		}
		VK_CHECK_RESULT(vkEndCommandBuffer(cmdBuffer));
	}

	/* Each signed-in user's controller to the Core; the rumble back; the quit combination. */
	void feedControllers()
	{
		if (library) {
			libraryControls();
			return;
		}
		const uint32_t connected = pad_players();
		if (connected != players) {
			players = connected;
			pshx_core_set_players(connected);
			pshakux_log("controllers: players 0x%x", connected);
		}
		const uint32_t wantMic = commOn ? connected : 0u;   // 1.0.8: each player's own microphone
		if (wantMic != micPlayers) {
			micPlayers = wantMic;
			mic_set(wantMic, micToCore, this);
			pshakux_log("ogbox: microphones for players 0x%x", wantMic);
		}
		/* 1.1.3: and their headset's voice on their own controller's speaker (Headset sound) */
		const uint32_t wantSpk = commOn && headsetOnPad ? connected : 0u;
		if (wantSpk != spkPlayers) {
			spkPlayers = wantSpk;
			padspk_set(wantSpk, headsetFromCore, headsetPortState, this);
			pshakux_log("ogbox: headset sound on the controller speakers of players 0x%x", wantSpk);
		}
		/* 0.1.53: player 1's OPTIONS opens the quick menu (or, held, in the "OPTIONS held" mode); the
		 * menu and its screens have the controller, and the game gets none while it is open */
		pad_player(0, &menuPad);
		menuButtons(menuPad);
		ui::setScrollInput(menuPad.right_y);
		lightBars(false);
		if (leave.active) {
			leaveInput(menuPad.pressed);   // 0.0.9: an exit waiting for the disk has the controller
			for (int player = 0; player < PAD_PLAYERS; player++) {
				pad_player_vibrate(player, 0.0f, 0.0f);   // 1.0.4: the game's last rumble went on through the wait
			}
			return;
		}
		if (shareWait.active) {
			if ((menuPad.pressed & PAD_CIRCLE) && !relaunchAsked) {
				pshakux_log("ogbox: waiting for the share given up (CIRCLE)");
				relaunchToLibrary();
			}
			return;
		}
		gameMenuControls();
		if (ui::takeListEdge()) {
			menuBuzz(0.4f, 0.08);   // 0.0.9: the quick menu's screens' lists too
		}
		const bool menu = qm.open || qm.sub != Quick::Sub::None;
		const bool holdMode = prefs.global("quick_menu") == "options_hold";
		const std::string quickMode = prefs.global("quick_menu");
		for (int player = 0; player < PAD_PLAYERS; player++) {
			const struct pad_reading *readings = nullptr;
			const int count = pad_player_readings(player, &readings);
			if (count <= 0) {
				continue;
			}
			/* the newest reading the shell did not have, and every button any of the frame's readings
			 * had: a tap that went down and up between two frames is held for the game (TapLatch) */
			int newest = -1;
			uint32_t any = 0;
			for (int i = 0; i < count; i++) {
				if (readings[i].connected && !(readings[i].buttons & PAD_INTERCEPTED)) {
					any |= readings[i].buttons;
					newest = i;
				}
			}
			if (newest >= 0) {
				const struct pad_reading &r = readings[newest];
				const uint32_t buttons = menuGate[player].filter(tapLatch[player].update(any, r.buttons, now_seconds()));
				/* the touch pad's click: which half is decided when it goes down (the first reading
				 * with it down this frame, or the newest) */
				const bool touch = (buttons & PAD_TOUCH_PAD) != 0;
				if (touch && !touchWas[player]) {
					int16_t tx = r.touch_x;
					for (int i = 0; i < count; i++) {
						if ((readings[i].buttons & PAD_TOUCH_PAD) && readings[i].touch_x >= 0) {
							tx = readings[i].touch_x;
							break;
						}
					}
					touchBack[player] = tx < 960;
				}
				touchWas[player] = touch;
				ogbox::PadFrame f;
				f.buttons = buttons;
				if (touch) {
					f.buttons |= touchBack[player] ? ogbox::src::touchLeft : ogbox::src::touchRight;
				}
				f.lx = r.left_x;
				f.ly = r.left_y;
				f.rx = r.right_x;
				f.ry = r.right_y;
				f.l2 = r.l2;
				f.r2 = r.r2;
				PshxPad x;
				ogbox::mapPad(padMap, f, x);
				/* Start and Back left automatic: OPTIONS mode: the touch pad's left half Back, its right
				 * half Start; OPTIONS held mode: the whole pad Back. OPTIONS: the quick menu's for
				 * player 1, the others' Start. */
				const bool autoStart = padMap.source[static_cast<int>(ogbox::XboxControl::Start)] == ogbox::src::automatic;
				const bool autoBack = padMap.source[static_cast<int>(ogbox::XboxControl::Back)] == ogbox::src::automatic;
				/* 0.0.6: with a combination opening the menu, OPTIONS is Start and the whole touch pad Back
				 * (held, in the touch pad mode, it opens the menu: Back while held a moment only) */
				const bool comboMode = quickMode == "combo" || quickMode == "touch_hold" || quickMode == "l3r3";
				const bool back = holdMode || comboMode || runOnline || touchBack[player];
				const bool shouldersHeld = player == 0 && quickMode == "combo" && (buttons & (PAD_L1 | PAD_R1)) == (PAD_L1 | PAD_R1) &&
					r.l2 > 127 && r.r2 > 127;
				if (touch && back && autoBack && !(player == 0 && !runOnline && quickMode == "touch_hold" && qm.optionsSince >= 0.0 &&
						now_seconds() - qm.optionsSince > 0.25)) {
					x.buttons |= PSHX_PAD_BACK;
				}
				if (autoStart && ((touch && !back) || ((buttons & PAD_OPTIONS) && (player != 0 || comboMode || runOnline) && !shouldersHeld) ||
						(player == 0 && now_seconds() < qm.startPulseUntil))) {
					x.buttons |= PSHX_PAD_START;   // (the last: a short OPTIONS press in the held mode)
				}
				if (menu) {
					x = PshxPad{};
				}
				pshx_core_set_pad(static_cast<unsigned>(player), &x);
			}
			float large = 0.0f, small = 0.0f;
			pshx_core_rumble(static_cast<unsigned>(player), &large, &small);
			/* 0.0.6: Settings > Controller's rumble strength (a percent, PSWin's way) */
			const float strength = menu ? 0.0f : static_cast<float>(rumblePercent) / 100.0f;
			if (player == 0 && buzzUntil > 0.0 && now_seconds() < buzzUntil) {
				pad_player_vibrate(0, buzzLarge, buzzSmall);   // 0.0.9: a buzz of the menus' (the start's, the test's)
			} else {
				pad_player_vibrate(player, large * strength, small * strength);
			}
		}
		struct pad first{};
		pad_player(0, &first);
		const double now = now_seconds();
		const uint32_t sticks = PAD_L3 | PAD_R3;
		if ((first.held & sticks) == sticks) {
			if (shotHeldSince < 0.0) {
				shotHeldSince = now;
			} else if (now - shotHeldSince >= 1.0 && shotHeldSince < 1e17) {
				shotWanted = true;
				shotHeldSince = 1e18;   // once a hold
			}
		} else {
			shotHeldSince = -1.0;
		}
	}

	/* The menus' controller: one screen has it a frame, and reads it itself (with the D-pad's
	 * repeats, L2 / R2 as presses). */
	void libraryControls()
	{
		if (buzzUntil > 0.0 && now_seconds() >= buzzUntil) {
			buzzUntil = 0.0;
			pad_vibrate(0.0f, 0.0f);
		}
		pad_player(0, &menuPad);
		menuButtons(menuPad);
		libraryInput();
		if (ui::takeListEdge()) {
			menuBuzz(0.4f, 0.08);
		}
		lightBars(true);
	}

	/* ---- 0.0.9: the DualSense as PSWin has it in its menus -------------------------------------- */

	/* Settings > Interface > Circle confirms: CROSS and CIRCLE swapped for the menus (the game's
	 * controllers are never swapped). */
	void menuButtons(struct pad &p)
	{
		const bool swap = prefs.global("circle_confirms") == "1";
		ui::setSwapConfirm(swap);
		if (!swap) {
			return;
		}
		const auto swapped = [](uint32_t b) {
			const uint32_t x = b & PAD_CROSS, o = b & PAD_CIRCLE;
			b &= ~(PAD_CROSS | PAD_CIRCLE);
			return b | (x ? PAD_CIRCLE : 0u) | (o ? PAD_CROSS : 0u);
		};
		p.pressed = swapped(p.pressed);
		p.held = swapped(p.held);
	}

	/* Settings > Interface > Vibration: a short buzz on player 1's controller (PSWin's: the small
	 * motor's tick, the large one only for strong ones), at the end of a list and when a game starts. */
	void menuBuzz(float strength, double seconds)
	{
		if (prefs.global("menu_vibration") == "0") {
			return;
		}
		buzzLarge = strength > 0.6f ? (strength - 0.6f) * 2.5f : 0.0f;
		buzzSmall = strength;
		pad_vibrate(buzzLarge, buzzSmall);
		buzzUntil = now_seconds() + seconds;
	}

	/* Settings > Interface > Light bar: in the menus player 1's follows the menus' light (the chosen
	 * game's colour, else the theme's accent), as PSWin's follows its accent; in a game, and for the
	 * other players, each player's colour as the PS5 gives them (blue, red, green, pink). Set when it
	 * changes; "console": left as the console has it. */
	void lightBars(bool menus)
	{
		if (prefs.global("light_bar") == "console") {
			return;
		}
		const uint32_t connected = pad_players();
		if (connected != lightBarPlayers) {
			lightBarPlayers = connected;
			for (uint32_t &was : lightBarWas) {
				was = 1u << 31;   // (a controller come or gone: its light bar again)
			}
		}
		static const uint32_t kPlayer[PAD_PLAYERS] = { 0x0050FF, 0xFF2020, 0x20FF30, 0xFF30C8 };
		for (int player = 0; player < PAD_PLAYERS; player++) {
			if (!(connected & (1u << player))) {
				continue;
			}
			uint32_t rgb = kPlayer[player];
			if (menus && player == 0) {
				const ImU32 c = themeCode ? ui::P().accent : ui::backdropLight();
				rgb = ((c >> IM_COL32_R_SHIFT) & 0xFF) << 16 | ((c >> IM_COL32_G_SHIFT) & 0xFF) << 8 | ((c >> IM_COL32_B_SHIFT) & 0xFF);
			}
			if (rgb != lightBarWas[player]) {
				lightBarWas[player] = rgb;
				pad_player_light_bar(player, static_cast<uint8_t>(rgb >> 16), static_cast<uint8_t>(rgb >> 8), static_cast<uint8_t>(rgb));
			}
		}
	}

	void libraryInput()
	{
		ui::setScrollInput(menuPad.right_y);   // 0.0.6: long text scrolls with the right stick
		const uint32_t pressed = menuPad.pressed;
		if (leave.active) {
			leaveInput(pressed);   // 0.0.9: an exit waiting for the disk has the controller
			return;
		}
		const uint32_t nav = navPressed();   // 0.0.3: with the D-pad's repeats, L2 / R2 as presses
		if (hdrCal.open) {
			hdrCalInput(nav);   // 0.0.9: Adjust HDR brightness has the controller while it is open
			return;
		}
		/* 0.1.53: one owner of the controller a frame: the keyboard (0.0.3), a list of choices, the
		 * game page, the hard disk */
		if (kb.isOpen()) {
			keyboardInput(nav);
			return;
		}
		if (pop.open) {
			popupInput(nav);
			return;
		}
		if (gp.open && screen == Screen::Library) {
			gamePageInputNew(nav);
			return;
		}
		if (screen == Screen::Hdd) {
			hddInput(pressed);
			return;
		}
		if (screen == Screen::News) {
			if (pressed & (PAD_CROSS | PAD_CIRCLE)) {
				screen = newsPage.back;
				screenSince = now_seconds();
			}
			return;   // (its scrolling is read where it is drawn: drawNewsPage)
		}
		if (screen == Screen::Library && !gp.open) {
			newsAfterUpdate();
			if (screen == Screen::News) {
				return;
			}
		}
		if (screen == Screen::Notice) {
			/* 0.0.1: CROSS, after a second (a press held from the launch is not an answer) */
			if ((pressed & PAD_CROSS) && now_seconds() - screenSince > 1.0) {
				screen = afterNotice;
				screenSince = now_seconds();
				pshakux_log("ogbox: the experimental build's notice read");
				if (FILE *f = std::fopen(kNoticeSeenFile, "w")) {
					std::fputs(pshakux_build_label(), f);
					std::fclose(f);
				}
			}
			return;
		}
		switch (screen) {
		case Screen::Boot:
			if (introOn) {   // 0.0.9: the startup video: CROSS or CIRCLE cuts it short
				if (pressed & (PAD_CROSS | PAD_CIRCLE)) {
					intro.skip();
				}
				if (intro.finished()) {
					endIntro();
				}
				break;
			}
			/* CROSS or CIRCLE skips the splash (0.0.1: no longer said on it) */
			if ((pressed & (PAD_CROSS | PAD_CIRCLE)) || now_seconds() - screenSince > kSplashLength) {
				screen = Screen::Library;
				screenSince = now_seconds();
			}
			break;
		case Screen::Library: homeInput(nav); break;
		case Screen::Settings: settingsInput(nav); break;
		case Screen::Storage: storageInput(nav); break;
		case Screen::Mods: modsInput(nav); break;
		default: break;
		}
	}

	/* The settings screen: the app's ("" key), or a game's. */
	void openSettings(const std::string &key, const std::string &title)
	{
		forGame = !key.empty();
		forGameKey = key;
		forGameTitle = title;
		prefs.load(key);
		section = 0;
		setNavSel = 0;   // 0.0.3
		setRowSel = 0;
		setFocusNav = true;
		form.open = false;
		screen = Screen::Settings;
		screenSince = now_seconds();
		pshakux_log("ogbox: settings%s%s", forGame ? " of " : "", forGame ? key.c_str() : "");
	}

	/* ---- 0.1.54: the trainers ------------------------------------------------------------------- */

	/* Where they are looked for: the data folder's trainers, /data/ogbox/trainers, the USB drives'. */
	void setTrainerRoots()
	{
		std::vector<std::string> roots = { ogbox::storagePath("trainers"), std::string(ogbox::kConfigRoot) + "/trainers" };
		for (int i = 0; i < 8; i++) {
			roots.push_back("/mnt/usb" + std::to_string(i) + "/OGBox/trainers");
		}
		std::vector<const char *> c;
		for (const std::string &r : roots) {
			c.push_back(r.c_str());
		}
		ogbox_trainers_set_roots(c.data(), static_cast<int>(c.size()));
	}

	/* The folders read on a thread of their own (the index makes it quick after the first time). */
	void scanTrainers()
	{
		setTrainerRoots();
		mkdir(ogbox::storagePath("trainers").c_str(), 0777);   // the folder to copy them into
		const std::string cache = ogbox::storagePath("cache");
		mkdir(cache.c_str(), 0777);
		const std::string index = cache + "/trainers.idx";
		std::thread([index]() { ogbox_trainers_scan(index.c_str()); }).detach();
	}

	/* The Mods screen's trainers for tv.titleId, and the one chosen with its options. */
	void loadTrainerView()
	{
		unsigned gen = 0;
		if (ogbox_trainers_state(&gen, nullptr) == 0) {
			scanTrainers();
		}
		tv.generation = gen;
		tv.list.assign(64, OgboxTrainer{});
		tv.list.resize(static_cast<size_t>(std::max(0, ogbox_trainers_for_title(tv.titleId, tv.list.data(), 64))));
		const uint32_t mine = tv.xbeTime;
		std::stable_sort(tv.list.begin(), tv.list.end(), [mine](const OgboxTrainer &a, const OgboxTrainer &b) {
			const bool ao = mine && a.xbe_time && a.xbe_time != mine, bo = mine && b.xbe_time && b.xbe_time != mine;
			return !ao && bo;
		});
		char rel[384] = "", bits[128] = "";
		tv.chosen.clear();
		tv.bits.clear();
		if (!modsKey.empty() && ogbox_trainers_chosen(modsKey.c_str(), rel, sizeof(rel), bits, sizeof(bits))) {
			tv.chosen = rel;
			tv.bits = bits;
		}
		loadTrainerOptions();
	}

	void loadTrainerOptions()
	{
		tv.options.clear();
		tv.scroller.clear();
		if (tv.chosen.empty()) {
			return;
		}
		static char names[OGBOX_TRAINER_MAX_OPTIONS][OGBOX_TRAINER_TEXT];
		char scroller[256] = "";
		const int n = ogbox_trainers_options(tv.chosen.c_str(), names, OGBOX_TRAINER_MAX_OPTIONS, scroller, sizeof(scroller));
		for (int i = 0; i < n; i++) {
			tv.options.push_back(names[i]);
		}
		tv.scroller = scroller;
		tv.bits.resize(tv.options.size(), '0');
	}

	void chooseTrainer(const std::string &rel)
	{
		if (!ogbox_trainers_choose(modsKey.c_str(), rel.c_str())) {   // 1.0.4: shown chosen only when written
			showToast("Not changed: the game's trainer choice can't be written");
			return;
		}
		tv.chosen = rel;
		tv.bits.clear();
		loadTrainerOptions();
		detailsPath.clear();   // the details again, with the change
	}

	static bool hasIgk(const std::string &name)
	{
		std::string u = name;
		for (char &ch : u) {
			ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
		}
		return u.find("IGK") != std::string::npos || u.find("IN GAME") != std::string::npos ||
			u.find("IN-GAME") != std::string::npos;
	}

	/* The Mods screen's rows: its mods, patches and cheats by kind, then the trainers (none, each for
	 * the game, the chosen one's options under it). Each row's press and words beside the list. */
	struct ModsRow {
		std::function<void()> press;
		std::string help;
	};

	void modsModel(std::vector<ui::ListRow> &rows, std::vector<ModsRow> &acts)
	{
		using R = ui::ListRow;
		/* each row's key is its own (a mod's id, a trainer's file): the cursor follows it when the rows
		 * above it change (a trainer chosen: its options in, the last one's out) */
		const auto add = [&](R r, ModsRow a) {
			if (r.key.empty()) {
				r.key = "s" + std::to_string(rows.size());
			}
			rows.push_back(std::move(r));
			acts.push_back(std::move(a));
		};
		const auto section = [&](const std::string &title, int indent = 0) {
			R r;
			r.kind = R::Kind::Section;
			r.title = title;
			r.indent = indent;
			add(r, {});
		};
		if (modList.empty()) {
			R r;
			r.key = "mempty";
			r.title = "No mods, patches or cheats for this game";
			r.sub = "hakuX's, in the title folder's mods/" + modsKey + "/";
			r.icon = ui::Icon::Info;
			r.dim = true;
			add(r, { nullptr, "OGBox has hakuX's mods (the title folder's mods/); a game's are in mods/" + modsKey +
				"/: a folder a mod, cheats.txt the cheats. Patches come from gamedata/patches.db." });
		}
		/* 1.0.4: the player's own patches (core/ogbox_patches.h: "user:<file>", after the database's) */
		const auto isUser = [](const OgboxModEntry &e) { return e.patch && !std::strncmp(e.id, "user:", 5); };
		const auto kindOf = [&](const OgboxModEntry &e) { return e.cheat ? 2 : isUser(e) ? 3 : e.patch ? 1 : e.gamefix ? -1 : 0; };
		/* their group's foot (its heading too, if none of theirs is listed): the files to attach by hand */
		bool yoursHead = false, yoursFoot = false;
		const auto yours = [&]() {
			yoursFoot = true;
			if (!yoursHead) {
				section("Your patches");
			}
			const std::string folder = ogbox::storagePath("patches");
			R r;
			r.key = "uadd";
			r.title = "Add a patch from the patches folder";
			r.icon = ui::Icon::Plus;
			r.sub = userFiles.empty() ? "None to add \xC2\xB7 " + folder
				: std::to_string(userFiles.size()) + (userFiles.size() == 1 ? " file" : " files") + " no rule gives a game";
			r.dim = userFiles.empty();
			r.right = userFiles.empty() ? std::string() : userPatchesOpen ? std::string("hide") : std::string("show");
			const std::string help = "Copy .jmp, .ips and .bps patches into " + folder + " (or a folder in it): each game "
				"lists its own here, off till turned on. A BPS is this game's when it was made from this disc's default.xbe "
				"(its CRC-32); a JMP when its version= line has this disc's CRC-32 or this title ID; an IPS, or a JMP that says "
				"neither, when its name has this title ID or the game's name. The others are listed here to attach to the "
				"game by hand (CROSS), or detach. OGBox's updates and game fixes never change that folder.";
			add(r, { userFiles.empty() ? std::function<void()>() : [this]() { userPatchesOpen = !userPatchesOpen; }, help });
			for (size_t k = 0; userPatchesOpen && k < userFiles.size(); k++) {
				R f;
				f.key = "uf:" + std::string(userFiles[k].rel);
				f.title = userFiles[k].rel;
				f.toggle = userFiles[k].attached ? 1 : 0;
				f.indent = 1;
				add(f, { [this, k]() {
					const OgboxUserPatchFile u = userFiles[k];
					std::lock_guard<std::mutex> disc(g_discInfoMutex);
					if (!ogbox_patches_attach(modsKey.c_str(), u.rel, !u.attached)) {
						showToast("Not changed: the list of attached patches can't be written");   // 1.0.4
					} else if (u.attached) {
						ogbox_mods_choose_kind(modsKey.c_str(), "patch", ("user:" + std::string(u.rel)).c_str(), false);
					}
					loadModList();
					detailsPath.clear();
				}, std::string(userFiles[k].attached ? "Attached to this game by hand: CROSS detaches it (and turns it off)."
					: "Not attached to any game: CROSS attaches it to this one, listed above, off till turned on. Its release "
					"isn't checked: attach it only to the game it was made for.") });
			}
		};
		for (size_t i = 0; i < modList.size(); i++) {
			OgboxModEntry &m = modList[i];
			if (!yoursFoot && kindOf(m) == 2) {
				yours();
			}
			/* 0.0.6: the patches in one group, Patches (no headings by kind: "Misc" was most of them) */
			if (i == 0 || kindOf(modList[i - 1]) != kindOf(m)) {
				yoursHead |= kindOf(m) == 3;
				section(m.cheat ? "Cheats" : kindOf(m) == 3 ? "Your patches" : m.patch ? "Patches"
					: m.gamefix ? "Game fixes \xC2\xB7 always on" : "Mods");
			}
			/* 0.0.2: the release check (core/ogbox_mods.h): one made for another release of the game is
			 * greyed out, without its switch, and can't be turned on (one on from before can be turned
			 * off: it's left out at the start anyway). 0.0.3: a game fix is on whatever is chosen. */
			const bool other = m.fit == OGBOX_FIT_NO, unchecked = m.fit == OGBOX_FIT_UNCHECKED;
			R r;
			r.key = "m" + std::to_string(kindOf(m)) + ":" + m.id;
			r.title = m.name;
			r.sub = isUser(m) ? "patches/" + std::string(m.id + 5)
				: (m.patch || (!m.cheat && m.author[0])) ? std::string("by ") + m.author : std::string();
			r.right = other ? std::string(m.on ? "Incompatible: left out" : "Incompatible")
				: m.gamefix ? std::string("always on")
				: m.cheat ? (m.once ? "once" : std::string())
				: (!m.patch && m.refresh ? std::to_string(m.refresh) + " Hz" : std::string());
			if (unchecked && (!m.patch || isUser(m)) && !m.gamefix) {
				r.right = r.right.empty() ? std::string("release not checked") : r.right + " \xC2\xB7 release not checked";
			}
			r.toggle = other && !m.on ? -1 : m.on ? 1 : 0;
			r.dim = other || m.gamefix;
			if (other && m.on) {
				r.dot = ui::P().fail;
			}
			std::string help;
			if (other && isUser(m)) {
				help = std::string("Can't be applied: ") + m.fit_why + ". " + m.description + " " +
					(m.on ? "It's left out when the game starts. CROSS turns it off." : "It can't be turned on.");
			} else if (other) {
				/* 0.0.6: which version of the game it is for */
				const std::string region = m.region[0] ? std::string(m.region) : std::string();
				help = (region.empty() ? std::string("Incompatible: made for another version of the game")
						: "Incompatible: made for the " + region + " version of the game") +
					(m.fit_why[0] ? std::string(" (") + m.fit_why + ")" : std::string()) + ". " +
					(m.on ? "It's left out when the game starts. CROSS turns it off."
						  : "It can't be turned on: it would change bytes this disc doesn't have where it expects them.");
			} else {
				help = m.description[0] ? std::string(m.description) + " " : std::string(m.cheat ? "A cheat. " : m.patch ? "" : "A mod. ");
				if (m.patch) {
					help += std::string("By ") + m.author + ", from " + m.source + ". Applied at the game's next start; a patch "
						"whose bytes are not in this disc's XBE is left out (the boot log says so).";
					const std::string all = std::string(m.name) + " " + m.description;
					if (all.find("128") != std::string::npos) {
						help += " Needs the 128 MB RAM upgrade: with Settings > Advanced > Memory on Auto, OGBox gives the game 128 MB while it's on.";
					}
				} else if (m.gamefix) {
					help += "A game fix: OGBox always applies it, because the game doesn't run well on the PS5 without it. It can't be turned off.";
				} else {
					if (!m.cheat && m.author[0]) {
						help += std::string("By ") + m.author + ". ";
					}
					help += m.cheat ? "Cheats apply while the game runs, from its next start." : "Mods change the game's code and files, from its next start.";
				}
				if (unchecked && !m.patch) {
					help += m.cheat ? " Their release isn't checked: cheats.txt has no crc: line (the CRC-32 of the default.xbe "
						"they're for). On another release with the same title ID and version they may write the wrong places."
						: " Its release isn't checked: none of its lines says which bytes it replaces (\"old -> new\"). On "
						"another release with the same title ID and version it may break the game.";
				}
			}
			std::function<void()> press;
			if (!m.gamefix && !(other && !m.on)) {
				press = [this, i]() {
					OgboxModEntry &e = modList[i];
					std::lock_guard<std::mutex> disc(g_discInfoMutex);
					/* 1.0.4: shown as changed only when written (it showed on while the file kept it off) */
					if (ogbox_mods_choose_kind(modsKey.c_str(), e.cheat ? "cheat" : e.patch ? "patch" : "mod", e.id, !e.on)) {
						e.on = !e.on;
					} else {
						showToast("Not changed: the game's choices (mods.txt) can't be written");
					}
					detailsPath.clear();   // the details again, with the change
				};
			}
			add(r, { press, help });
		}
		if (!yoursFoot) {
			yours();
		}
		// ---- 0.1.54: the trainers
		unsigned gen = 0, found = 0;
		const int state = ogbox_trainers_state(&gen, &found);
		if (state == 2 && gen != tv.generation) {
			loadTrainerView();   // a scan finished meanwhile
		}
		section("Trainers \xC2\xB7 one at a time, run as the game starts");
		bool chosenListed = false;
		for (const OgboxTrainer &t : tv.list) {
			chosenListed |= tv.chosen == t.rel;
		}
		if (tv.list.empty() && tv.chosen.empty()) {
			R r;
			r.key = "tempty";
			r.icon = state != 2 ? ui::Icon::None : ui::Icon::Info;
			r.dim = true;
			std::string help;
			if (state != 2) {
				r.title = "Reading the trainers folder\xE2\x80\xA6";
			} else if (!found) {
				r.title = "No trainers yet";
				r.sub = "Copy .etm and .xbtf trainers into " + ogbox::storagePath("trainers");
				help = "Copy the Xbox's .etm and .xbtf trainers into " + ogbox::storagePath("trainers") + " (subfolders are fine) or a "
					"USB drive's OGBox/trainers: each game lists its own here.";
			} else {
				char t[64];
				std::snprintf(t, sizeof(t), "%08X", static_cast<unsigned>(tv.titleId));
				r.title = "None for this game";
				r.sub = std::to_string(found) + " trainers in the folders, none for title ID " + t;
				help = "None of the " + std::to_string(found) + " trainers in the folders is for this game (title ID " + t + ").";
			}
			add(r, { nullptr, help });
			return;
		}
		{
			R r;
			r.key = "tnone";
			r.title = "No trainer";
			r.toggle = tv.chosen.empty() ? 1 : 0;
			add(r, { [this]() { chooseTrainer(std::string()); }, "The game starts without a trainer." });
		}
		const auto options = [&]() {
			for (size_t k = 0; k < tv.options.size(); k++) {
				const bool o = k < tv.bits.size() && tv.bits[k] == '1';
				const std::string &name = tv.options[k];
				const bool igk = hasIgk(name);
				R r;
				r.key = "to" + std::to_string(k);
				r.title = name.empty() ? "(option " + std::to_string(k + 1) + ")" : name;
				r.right = igk ? "in-game keys" : "";
				r.toggle = o ? 1 : 0;
				r.indent = 1;
				std::string help = "One of the trainer's options: on, it's set as the game starts. ";
				if (igk) {
					help += "In-game keys: the trainer also turns it on and off in the game with a button combination "
						"(its readme says which); the console's LED shows it, top right. ";
				}
				if (!tv.scroller.empty()) {
					help += "The trainer says: " + tv.scroller;
				}
				add(r, { [this, k]() {
					if (tv.bits.size() < tv.options.size()) {
						tv.bits.resize(tv.options.size(), '0');
					}
					tv.bits[k] = tv.bits[k] == '1' ? '0' : '1';
					if (!ogbox_trainers_set_options(modsKey.c_str(), tv.bits.c_str())) {   // 1.0.4
						tv.bits[k] = tv.bits[k] == '1' ? '0' : '1';
						showToast("Not changed: the trainer's choices can't be written");
					}
					detailsPath.clear();
				}, help });
			}
		};
		for (size_t i = 0; i < tv.list.size(); i++) {
			const OgboxTrainer &t = tv.list[i];
			const bool on = tv.chosen == t.rel;
			/* 0.0.2: one for another release is greyed out and can't be chosen (one chosen from before
			 * can be put back to none: it doesn't run at the start anyway) */
			const bool other = tv.xbeTime && t.xbe_time && t.xbe_time != tv.xbeTime;
			R r;
			r.key = "t" + std::string(t.rel);
			r.title = t.name[0] ? t.name : baseName(t.rel);
			r.sub = std::string(t.author[0] ? t.author : "a trainer") + " \xC2\xB7 " + (t.xbtf ? "XBTF" : "ETM");
			r.right = other ? std::string(on ? "Incompatible: doesn't run" : "Incompatible")
				: std::to_string(t.noptions) + (t.noptions == 1 ? " option" : " options");
			r.toggle = other && !on ? -1 : on ? 1 : 0;
			r.dim = other;
			if (other && on) {
				r.dot = ui::P().fail;
			}
			std::string help = std::string(t.author[0] ? t.author : "A trainer") + ". " + (t.xbtf ? "XBTF" : "ETM") + ", " +
				std::to_string(t.noptions) + (t.noptions == 1 ? " option" : " options") + ": " + t.rel + ". ";
			if (other) {
				char d[256];   // 0.0.1: 96 cut the sentence short
				std::snprintf(d, sizeof(d), "Incompatible: made for another version of the game (its default.xbe dated %08X, this "
					"disc's %08X): it would find nothing to change, so it can't be chosen%s. ", static_cast<unsigned>(t.xbe_time),
					static_cast<unsigned>(tv.xbeTime), on ? ", and it doesn't run at the start" : "");
				help += d;
			}
			help += on ? "Chosen: CROSS again for none. Its options are below it."
				: other ? std::string() : "CROSS chooses it (one trainer at a time).";
			std::function<void()> press;
			if (!(other && !on)) {
				const std::string rel = t.rel;
				press = [this, rel, on]() { chooseTrainer(on ? std::string() : rel); };
			}
			add(r, { press, help });
			if (on) {
				options();
			}
		}
		if (!tv.chosen.empty() && !chosenListed) {
			R r;
			r.key = "tgone";
			r.title = baseName(tv.chosen);
			r.right = "not in the folders now";
			r.dot = ui::P().fail;
			r.toggle = 1;
			add(r, { [this]() { chooseTrainer(std::string()); }, "The trainer chosen for this game (" + tv.chosen + ") isn't in the "
				"trainers folders any more: the game starts without it. CROSS: none." });
			options();
		}
	}

	/* The Mods screen's first row that does something (else its first). */
	static int modsFirst(const std::vector<ui::ListRow> &rows, const std::vector<ModsRow> &acts)
	{
		for (size_t i = 0; i < rows.size(); i++) {
			if (rows[i].kind == ui::ListRow::Kind::Item && acts[i].press) {
				return static_cast<int>(i);
			}
		}
		return ui::listStep(rows, -1, 1);
	}

	void modsInput(uint32_t p)
	{
		std::vector<ui::ListRow> rows;
		std::vector<ModsRow> acts;
		modsModel(rows, acts);
		if (modsSel < 0 || modsSel >= static_cast<int>(rows.size()) || rows[static_cast<size_t>(modsSel)].kind != ui::ListRow::Kind::Item) {
			modsSel = modsFirst(rows, acts);
		}
		if (p & PAD_UP) {
			modsSel = ui::listStep(rows, modsSel, -1);
		}
		if (p & PAD_DOWN) {
			modsSel = ui::listStep(rows, modsSel, 1);
		}
		if ((p & PAD_CROSS) && modsSel >= 0 && acts[static_cast<size_t>(modsSel)].press) {
			const std::string key = rows[static_cast<size_t>(modsSel)].key;
			acts[static_cast<size_t>(modsSel)].press();
			// the rows again (a trainer's options in or out): the cursor stays on the row pressed
			rows.clear();
			acts.clear();
			modsModel(rows, acts);
			for (size_t i = 0; i < rows.size(); i++) {
				if (rows[i].key == key) {
					modsSel = static_cast<int>(i);
				}
			}
		}
		if (p & PAD_CIRCLE) {
			if (!library) {
				pshakux_log("quick menu: back from the game's mods");
				qm.sub = Quick::Sub::None;   // back to the quick menu
				prefs.load(runKey);
			} else {
				screen = Screen::Library;
				screenSince = now_seconds();
				reopenGamePage();
			}
		}
	}

	/* The game's catalog, and the player's patch files that can be attached to it by hand (1.0.4).
	 * Under g_discInfoMutex. */
	void loadModList()
	{
		modList.assign(OGBOX_MODS_CATALOG_MAX, OgboxModEntry{});
		modList.resize(static_cast<size_t>(std::max(0, ogbox_mods_catalog(modsKey.c_str(), modList.data(), OGBOX_MODS_CATALOG_MAX))));
		userFiles.assign(128, OgboxUserPatchFile{});
		userFiles.resize(static_cast<size_t>(std::max(0, ogbox_patches_user_files(modsKey.c_str(), userFiles.data(), 128))));
	}

	/* The game's mods, patches, cheats and trainers: CROSS turns one on or off. */
	void drawMods()
	{
		ui::ListScreenView v;
		v.head.logo = uiLogo();
		v.head.title = "Game Patches";   // 0.0.6
		v.head.subtitle = modsTitle + " \xC2\xB7 " + modsKey;
		std::vector<ModsRow> acts;
		modsModel(v.rows, acts);
		if (modsSel < 0 || modsSel >= static_cast<int>(v.rows.size()) || v.rows[static_cast<size_t>(modsSel)].kind != ui::ListRow::Kind::Item) {
			modsSel = modsFirst(v.rows, acts);
		}
		v.sel = modsSel;
		if (modsSel >= 0) {
			v.aside.title = v.rows[static_cast<size_t>(modsSel)].title;
			v.aside.text = acts[static_cast<size_t>(modsSel)].help;
			v.aside.warn = v.rows[static_cast<size_t>(modsSel)].dot != 0;
		}
		char crc[64] = "";
		if (modsCrc) {
			std::snprintf(crc, sizeof(crc), " \xC2\xB7 default.xbe CRC-32 %08X", static_cast<unsigned>(modsCrc));
		}
		v.aside.note = std::string("/data/ogbox/mods.txt") + crc + " \xC2\xB7 the trainers: " + ogbox::storagePath("trainers");
		v.footer = { { "UD", "Choose" }, { "X", "On / off" }, { "O", library ? "Back" : "Back to the menu" } };
		ImDrawList *dl = beginUiScreen("##mods", library ? Ground::Full : Ground::Dim);
		ui::drawListScreen(dl, ImVec2(static_cast<float>(width), static_cast<float>(height)), v);
		endUiScreen();
	}

	/* 1.0.4: Xbox Live through Insignia for a game: the run's (it started so), or its settings' now. With it
	 * the game's Patches and Mods screen stays shut: the core leaves every patch, mod, cheat and trainer
	 * out (the game fixes kept), and the choices made there stay as they were for when it is off. */
	bool insigniaOn(const std::string &key)
	{
		if (key.empty()) {
			return false;
		}
		if (!library && key == runKey) {
			return runOnline;   // a run is what it started as (its Insignia isn't changed from the quick menu)
		}
		if (prefs.game() == key) {
			return prefs.online();
		}
		ogbox::Settings s;
		s.load(key);
		return s.online();
	}

	void insigniaRefusal()
	{
		pshakux_log("ogbox: Xbox Live (Insignia) is on: the game's patches and mods not opened");
		openPopup("Xbox Live (Insignia) is on", "Patches, mods, cheats and trainers are off while this game plays on Xbox "
			"Live through Insignia: nobody plays online with an advantage. To use them, turn Xbox Live: Insignia off in "
			"the game's Settings > Network. They come back as you left them.", { "OK" }, [](int) {});
	}

	void openMods(const std::string &key, const std::string &title, const std::string &image = std::string())
	{
		modsKey = key;
		modsTitle = title;
		std::lock_guard<std::mutex> disc(g_discInfoMutex);
		setUserPatches(key, title);
		userPatchesOpen = false;
		/* 0.1.52: the disc's default.xbe's CRC-32, for the patches made for another release of the game.
		 * 0.0.2: the release check of its mods, patches and cheats against the disc (core/ogbox_mods.h:
		 * one made for another release is greyed out and can't be turned on); in a game, the start's
		 * (ogbox_mods_prepare) */
		uint32_t crc = 0;
		if (!image.empty() && ogbox_mods_check_disc(image.c_str(), key.c_str(), &crc)) {
			pshakux_log("ogbox: %s: default.xbe's CRC-32 %08X", key.c_str(), static_cast<unsigned>(crc));
		}
		modsCrc = ogbox_mods_disc_crc(key.c_str());
		loadModList();
		/* 0.1.54: the trainers for its title ID, those for this release (its default.xbe's date) first */
		tv.titleId = static_cast<uint32_t>(std::strtoul(key.substr(0, 8).c_str(), nullptr, 16));
		fetchGameCheats(tv.titleId);   // 1.0.4: (from the game list's settings of a game too)
		tv.xbeTime = runXbeTime;
		if (!image.empty()) {
			OgboxGameInfo info{};
			if (ogbox_game_info(image.c_str(), &info)) {
				tv.xbeTime = info.xbe_time;
			}
		}
		loadTrainerView();
		screen = Screen::Mods;
		screenSince = now_seconds();
		modsSel = -1;
	}

	void renderLibrary()
	{
		if (!trainerScanStarted && screen == Screen::Library) {
			trainerScanStarted = true;   // 0.1.54: the trainers folders read once, in the background
			scanTrainers();
		}
		collectListing();
		pollDrives();
		{
			std::string text;
			{
				std::lock_guard<std::mutex> lock(driveNews->mutex);
				text.swap(driveNews->text);
			}
			if (!text.empty()) {
				showToast(text);
			}
		}
		coverHousekeeping();
		/* a save sync under way: asked to stop after the save it is copying, the start waiting for it with
		 * the list drawing ("Starting..."; it waited inside saveSyncFinish, the screen frozen, as long as a
		 * share took to answer). Not ended in 30 s: not started (cut off by the relaunch, a save could be
		 * left half copied), and said. */
		if (!startPath.empty() && startDelay <= 0 && ogbox::saveSyncRunning()) {
			const double now = now_seconds();
			if (startSyncWait < 0.0) {
				startSyncWait = now;
				ogbox::saveSyncAskStop();
				pshakux_log("library: %s waits for the save sync to end", startPath.c_str());
			}
			startDelay = 1;
			if (now - startSyncWait > 30.0) {
				pshakux_log("library: the save sync didn't end in 30 s: %s not started", startPath.c_str());
				startPath.clear();
				startState.clear();
				startSyncWait = -1.0;
				openPopup("Not started", "Your saves' sync with its place is still copying a save (the place may not be "
					"answering). Start the game again in a moment.", { "OK" }, [](int) {});
			}
		} else if (!startPath.empty() && startDelay <= 0) {
			startSyncWait = -1.0;
		}
		if (!startPath.empty() && --startDelay < 0) {
			const std::string path = startPath;
			startPath.clear();
			std::string key;
			if (details && detailsPath == path) {
				std::lock_guard<std::mutex> lock(details->mutex);
				if (details->done && details->info.ok) {
					key = details->info.key;
				}
			}
			std::vector<const char *> args;
			if (path == "none") {
				args = { "--boot", "none", "--option", "dash" };
			} else {
				writeLastGame(path);
				ogbox::notePlayed(path);
				args = { "--boot", path.c_str() };
				if (!key.empty()) {
					args.push_back("--game");
					args.push_back(key.c_str());
				}
				if (!startState.empty()) {
					args.push_back("--loadstate");   // 0.1.53: from the game page's Load state
					args.push_back(startState.c_str());
				}
			}
			args.push_back(nullptr);
			ogbox::saveSyncFinish();   // 0.0.8: the hard disk becomes the game's: a sync under way ends first
			quiesceForExit();
			const int r = pshakux_relaunch(args.data());
			startState.clear();
			listError = "The console refused to start the title again (" + std::to_string(r) + ").";
			pshakux_log("library: the relaunch for %s was refused (%#x)", path.c_str(), static_cast<unsigned>(r));
		}
		ui.visible = true;
		VulkanExampleBase::prepareFrame();
		passAcquiredAt = now_seconds();
		upload = screen == Screen::Boot && (introFrame() || (!introOn && fetchLogo()));
		buildCommandBuffer();
		VulkanExampleBase::submitFrame();
		framesDrawn++;
	}

	/* 1.0.4: what a game pass spent its time on (CPU, ms), to find why the presenter skips a
	 * refresh now and then (the owner's runs: one in 8-9 s in 1.0.3, one in 50 s in v1.0.1). When the
	 * gap between two acquires is over 1.5 refreshes, the pass before and this one are logged. */
	struct PassSteps {
		double at{ 0 }, input{ 0 }, settle{ 0 }, acquire{ 0 }, vsync{ 0 }, fetch{ 0 }, plan{ 0 }, record{ 0 },
			submit{ 0 }, end{ 0 };
		/* the overlay update just before this pass (outside render(): the menus' and HUD's ImGui
		 * frame, ImGui's render, the vertex upload), ms */
		double ovDraw{ 0 }, ovRender{ 0 }, ovUpload{ 0 };
	};
	PassSteps passNow, passLast;
	double passEndedAt{ 0 }, passOutside{ 0 }, passOutsideLast{ 0 }, passAcquiredLast{ 0 };
	unsigned passSkipsLogged{ 0 };
	double passRefresh{ 0 };
	double passGapSum{ 0 };
	unsigned passGapN{ 0 };
	/* the skips of the last 10 s by the step that took longest (in the pass before or this one) */
	std::map<std::string, std::pair<unsigned, double>> passSkipBy;
	unsigned passSkips10{ 0 }, passesIn10{ 0 };
	double passSkipLogAt{ 0 };
	static std::string passStepsText(const PassSteps &p)
	{
		char b[256];
		std::snprintf(b, sizeof(b), "input %.2f, settle %.2f, acquire %.2f, vsync %.2f, frame %.2f, plan %.2f, record %.2f, "
			"submit+present %.2f, the rest %.2f", (p.input - p.at) * 1e3, (p.settle - p.input) * 1e3, (p.acquire - p.settle) * 1e3,
			(p.vsync - p.acquire) * 1e3, (p.fetch - p.vsync) * 1e3, (p.plan - p.fetch) * 1e3, (p.record - p.plan) * 1e3,
			(p.submit - p.record) * 1e3, (p.end - p.submit) * 1e3);
		return b;
	}
	void passSkipCheck()
	{
		const double gap = passAcquiredLast > 0 ? (passNow.acquire - passAcquiredLast) * 1e3 : 0;
		/* the refresh: the panel's, 8.33 or 16.67 ms, whichever the last 10 s' average gap is nearer (test
		 * build FC: an average of the short gaps drifted below a refresh once acquires came in pairs, and
		 * then nearly every pass counted as a skip) */
		if (gap > 0) {
			passGapSum += gap;
			passGapN++;
		}
		const double refresh = passRefresh > 0 ? passRefresh : 1000.0 / (display120 ? 120.0 : 60.0);
		passAcquiredLast = passNow.acquire;
		/* in play only: from the game's first picture on (the loading screen before it is timed apart) */
		if (!havePicture) {
			return;
		}
		passesIn10++;
		if (gap > 1.5 * refresh && refresh > 0) {
			passSkips10++;
			const PassSteps *ps[2] = { &passLast, &passNow };
			const char *names[] = { "input", "settle", "acquire", "vsync", "frame", "plan", "record", "submit+present", "the rest" };
			std::string worst = "outside render";
			double wv = std::max(passOutsideLast, passOutside) * 1e3;
			{
				/* outside render(): which part of the overlay update, when one is most of it */
				const PassSteps &o = passOutside >= passOutsideLast ? passNow : passLast;
				const double parts[] = { o.ovDraw, o.ovRender, o.ovUpload };
				const char *pn[] = { "overlay: menus", "overlay: ImGui render", "overlay: upload" };
				for (int i = 0; i < 3; i++) {
					if (parts[i] > 0.5 * wv) {
						worst = pn[i];
					}
				}
			}
			for (int k = 0; k < 2; k++) {
				const PassSteps &p = *ps[k];
				const double v[] = { p.input - p.at, p.settle - p.input, p.acquire - p.settle, p.vsync - p.acquire,
					p.fetch - p.vsync, p.plan - p.fetch, p.record - p.plan, p.submit - p.record, p.end - p.submit };
				for (int i = 0; i < 9; i++) {
					if (k == 1 && i > 2) {
						break;   // this pass only up to its acquire
					}
					if (v[i] * 1e3 > wv) {
						wv = v[i] * 1e3;
						worst = names[i];
					}
				}
			}
			auto &b = passSkipBy[worst];
			b.first++;
			b.second += wv;
		}
		const double nowS = passNow.end;
		if (passSkipLogAt <= 0) {
			passSkipLogAt = nowS;
		} else if (nowS - passSkipLogAt >= 10.0) {
			std::string by;
			for (const auto &e : passSkipBy) {
				char b[96];
				std::snprintf(b, sizeof(b), "%s%s %u (%.1f ms on average)", by.empty() ? "" : ", ", e.first.c_str(), e.second.first,
					e.second.second / e.second.first);
				by += b;
			}
			pshakux_log_later("presenter: %u refreshes skipped in %u passes (%.0f s)%s%s", passSkips10, passesIn10, nowS - passSkipLogAt,
				by.empty() ? "" : "; the longest step: ", by.c_str());
			passSkipBy.clear();
			passSkips10 = passesIn10 = 0;
			passSkipLogAt = nowS;
			if (passGapN) {
				const double avg = passGapSum / passGapN;
				passRefresh = avg < 12.5 ? 1000.0 / 120.0 : 1000.0 / 60.0;
			}
			passGapSum = 0;
			passGapN = 0;
		}
		if (gap > 1.5 * refresh && refresh > 0 && passSkipsLogged < 60) {
			passSkipsLogged++;
			pshakux_log_later("presenter: a refresh skipped, %.1f ms between two acquires (%.1f a refresh) | the pass before: %s; "
				"outside render %.2f (overlay: menus %.2f, ImGui render %.2f, upload %.2f) | this pass to its acquire: outside "
				"render %.2f (overlay: menus %.2f, ImGui render %.2f, upload %.2f), %s", gap, refresh,
				passStepsText(passLast).c_str(), passOutsideLast * 1e3, passLast.ovDraw, passLast.ovRender, passLast.ovUpload,
				passOutside * 1e3, passNow.ovDraw, passNow.ovRender, passNow.ovUpload, passStepsText(passNow).c_str());
		}
	}

	void render() override
	{
		if (!prepared) {
			return;
		}
		passNow = PassSteps{};
		passNow.at = now_seconds();
		passNow.ovDraw = ps5.overlayDrawMs;
		passNow.ovRender = ps5.overlayRenderMs;
		passNow.ovUpload = ps5.overlayUploadMs;
		passOutside = passEndedAt > 0 ? passNow.at - passEndedAt : 0;
		feedControllers();
		hdrUpdate();   // 0.0.9: HDR output turned on or off between frames
		pollLeave();   // 0.0.9: an exit waiting for the disk
		/* every screen reads the controller itself (ogbox_ui draws them): ImGui's navigation gets none of it */
		std::memset(ImGui::GetIO().NavInputs, 0, sizeof(ImGui::GetIO().NavInputs));
		if (library) {
			renderLibrary();
			return;
		}
		coverHousekeeping();   // in a game too: the frame's upload count, and retired pictures freed
		if (shareWait.active) {
			pollShareWait();
		}
		const int state = pshx_core_state();
		if (state != lastState) {
			lastState = state;
			pshakux_log("ogbox: core %s%s%s", stateName(state), pshx_core_message()[0] ? ": " : "",
				pshx_core_message());
			if (state == PSHX_CORE_FAILED) {
				pshakux_log_keep("the game failed");   // 0.0.7: a log kept in memory goes to the file
			}
		}
		if (!relaunchAsked && !guestRelaunchRefused && pshx_core_relaunch_wanted()) {
			relaunchForGuest();
		}
		// The overlay only says what went wrong; OPTIONS is the game's START here, not the
		// template's settings window.
		ui.visible = true;   // 0.1.26: the FPS counter and the quit ring over the game too
		passNow.input = now_seconds();
		settleStaging(currentBuffer);   // one device: before prepareFrame resets the fence
		passNow.settle = now_seconds();
		VulkanExampleBase::prepareFrame();
		passAcquiredAt = now_seconds();
		passNow.acquire = passAcquiredAt;
		pshx_core_display_vsync();    // 0.0.4: the display let the loop go (FIFO: once a refresh)
		passNow.vsync = now_seconds();
		fetchPicture();
		passNow.fetch = now_seconds();
		frameGenPlan();
		probeStall(state);
		passNow.plan = now_seconds();
		/* (fgPush: frame generation takes the new frame instead of the upload; it is in this staging buffer all the same) */
		if (shotWanted && (upload || fgPush) && havePicture) {
			shotWanted = false;
			if (slotHeld) {
				shotBuffer = static_cast<int>(currentBuffer);   // one device: once the GPU's copy is done
			} else {
				takeShot(uploadFrom >= 0 ? static_cast<size_t>(uploadFrom) : currentBuffer);
			}
		}
		buildCommandBuffer();
		passNow.record = now_seconds();
		const uint32_t submitted = currentBuffer;
		if (slotHeld) {
			submitWaitTimeline = reinterpret_cast<VkSemaphore>(slotFrame.semaphore);
			submitWaitValue = slotFrame.value;
			submitWaitStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
		}
		VulkanExampleBase::submitFrame();
		passNow.submit = now_seconds();
		if (slotHeld) {
			/* submitted: the HLE GPU may write the slot again (its write comes after on the queue) */
			slotHeld = false;
			stagingOnGpu[submitted] = true;
			pshx_core_slot_done(slotFrame.slot);
		}
		if (shotBuffer >= 0) {
			settleStaging(static_cast<size_t>(shotBuffer));
			takeShot(static_cast<size_t>(shotBuffer));
			shotBuffer = -1;
		}
		framesDrawn++;
		passNow.end = now_seconds();
		passEndedAt = passNow.end;
		passSkipCheck();
		passLast = passNow;
		passOutsideLast = passOutside;
	}

	/* 0.1.28: a running game that has given no new frame for 0.4 s: where its emulated CPU's thread
	 * is, every 0.3 s, at most 8 times a stall and 400 a run (pshakux_stall_report, the boot log's
	 * "stall:" lines). env OGBOX_STALL_PROBE=0 in boot.txt: none. */
	void probeStall(int state)
	{
		if (probeWanted < 0) {
			const char *e = std::getenv("OGBOX_STALL_PROBE");
			probeWanted = !(e && e[0] == '0');
		}
		const double now = now_seconds();
		if (picturesTaken != probePictures) {
			probePictures = picturesTaken;
			probeLastFrame = now;
			if (probeThisStall) {
				pshakux_log("stall: over, a new frame after the probe's %u looks", probeThisStall);
			}
			probeThisStall = 0;
			return;
		}
		/* 0.0.7: the menu pauses the game: no frames is no stall then */
		if (qm.open || qm.sub != Quick::Sub::None) {
			probeLastFrame = now;
			return;
		}
		/* 0.0.7: a log kept in memory goes to the file after 15 s with no new frame (a freeze) */
		if (havePicture && state == PSHX_CORE_RUNNING && probeLastFrame >= 0.0 && now - probeLastFrame > 15.0 &&
			pshakux_log_in_memory()) {
			pshakux_log_keep("the game gave no new frame for 15 s (frozen?)");
		}
		if (!probeWanted || !havePicture || state != PSHX_CORE_RUNNING || probeLastFrame < 0.0 ||
			now - probeLastFrame < 0.4 || now < probeNext || probeThisStall >= 8 || probeTotal >= 400) {
			return;
		}
		pshakux_stall_report(now - probeLastFrame);
		probeNext = now + 0.3;
		probeThisStall++;
		probeTotal++;
	}

	/* The frame just taken from the core (this frame's staging buffer) to /data/ogbox/shots. */
	void takeShot(size_t buffer)
	{
		const std::string folder = ogbox::storagePath("shots");
		mkdir(folder.c_str(), 0777);
		char name[96];
		std::snprintf(name, sizeof(name), "/shot-%04u-%.0fs.bmp", ++shotsTaken, now_seconds());
		const std::string path = folder + name;
		const bool ok = writeBmp(path, static_cast<const uint8_t *>(staging[buffer].mapped), picture.width,
			picture.height, picture.width * 4);
		pshakux_log("ogbox: screenshot %ux%u %s: %s", picture.width, picture.height, path.c_str(), ok ? "saved" : std::strerror(errno));
	}

	// ---- 0.1.26: drawing the menus ------------------------------------------------------------

	/* The falling code (the Code theme's ground), in a draw list; none inside `hole`. */
	void drawRain(ImDrawList *dl, float alpha, const ImVec4 &hole = ImVec4(0, 0, 0, 0))
	{
		if (!rainOn || alpha <= 0.0f) {
			return;
		}
		static const char kGlyphs[] = "0123456789ABCDEFGHJKLMNPRSTUVWXYZ:=+*<>|$#%&?";
		const float W = static_cast<float>(width), H = static_cast<float>(height);
		const float glyph = ImGui::GetFontSize() * 0.8f;
		const auto pick = [&]() { return kGlyphs[rng() % (sizeof(kGlyphs) - 1)]; };
		const auto reset = [&](Drop &d, bool anywhere) {
			d.length = 8 + static_cast<int>(rng() % 22);
			d.speed = glyph * (5.0f + static_cast<float>(rng() % 1000) / 1000.0f * 13.0f);
			d.alpha = 0.25f + static_cast<float>(rng() % 1000) / 1000.0f * 0.75f;
			d.y = anywhere ? static_cast<float>(rng() % static_cast<unsigned>(H + 1.0f))
				: -static_cast<float>(rng() % static_cast<unsigned>(H * 0.5f + 1.0f));
			d.glyphs.resize(static_cast<size_t>(d.length));
			for (char &g : d.glyphs) {
				g = pick();
			}
		};
		if (rainWidth != W || rainGlyph != glyph || rain.empty()) {
			rain.clear();
			rainWidth = W;
			rainGlyph = glyph;
			const int columns = static_cast<int>(W / (glyph * 1.15f));
			for (int i = 0; i < columns; i++) {
				Drop d{};
				d.x = static_cast<float>(i) * glyph * 1.15f;
				reset(d, true);
				rain.push_back(d);
			}
			rainLast = now_seconds();
		}
		const double now = now_seconds();
		/* 1.0.4: Reduce motion: the code stays where it is */
		const bool still = ui::access().still;
		const float dt = still ? 0.0f : static_cast<float>(std::min(0.1, std::max(0.0, now - rainLast)));
		rainLast = now;
		ImFont *font = ImGui::GetFont();
		const ImU32 body = ui::P().accent, head = ui::mix(ui::P().accent, IM_COL32(255, 255, 255, 255), 0.65f);
		for (Drop &d : rain) {
			d.y += d.speed * dt;
			if (d.y - static_cast<float>(d.length) * glyph > H) {
				reset(d, false);
			}
			if (!still && rng() % 24 == 0) {
				d.glyphs[rng() % d.glyphs.size()] = pick();
			}
			for (int k = 0; k < d.length; k++) {
				const float y = d.y - static_cast<float>(k) * glyph;
				if (y < -glyph || y > H) {
					continue;
				}
				if (hole.z > 0.0f && d.x + glyph > hole.x && d.x < hole.x + hole.z && y + glyph > hole.y && y < hole.y + hole.w) {
					continue;
				}
				const float fade = 1.0f - static_cast<float>(k) / static_cast<float>(d.length);
				const ImU32 c = k == 0 ? ui::alpha(head, alpha * d.alpha) : ui::alpha(body, alpha * d.alpha * fade * 0.85f);
				const char *g = &d.glyphs[static_cast<size_t>(k)];
				dl->AddText(font, glyph, ImVec2(d.x, y), c, g, g + 1);
			}
		}
	}

	/* 0.0.7: the start: the logo fades in, a light crosses it from left to right, "by Press5elect" fades in
	 * under it, and all of it fades out into the game list (kSplashLength; CROSS or CIRCLE sooner). */
	static constexpr float kSplashTop = 0.17f;      // the logo's box from the top, in screen heights
	static constexpr float kSplashLength = 3.4f;    // seconds
	struct SplashTimes {
		float logo, shine, byline;
	};
	static float ease(float a, float b, float t)   // 0 before a, 1 after b, smooth between
	{
		const float x = std::max(0.0f, std::min(1.0f, (t - a) / (b - a)));
		return x * x * (3.0f - 2.0f * x);
	}
	static SplashTimes splashTimes(float t)
	{
		const float out = 1.0f - ease(kSplashLength - 0.5f, kSplashLength, t);
		SplashTimes s;
		s.logo = ease(0.0f, 1.0f, t) * out;
		s.shine = -0.35f + 1.75f * ease(0.6f, 2.0f, t);   // from left of the logo to right of it
		s.byline = ease(1.3f, 2.1f, t) * out;
		return s;
	}

	/* The boot screen: the logo (the presenter's, logo.frag) and Press5elect's name under it. */
	void drawBoot()
	{
		const float W = static_cast<float>(width), H = static_cast<float>(height);
		const float aspect = logoWidth && logoHeight ? static_cast<float>(logoWidth) / static_cast<float>(logoHeight) : 1.5f;
		const float logoH = H * 0.46f, logoW = std::min(W, logoH * aspect);
		ui::BootView v;
		v.logoBox = ImVec4((W - logoW) * 0.5f, H * kSplashTop, logoW, logoH);   // as buildCommandBuffer places it
		v.elapsed = static_cast<float>(now_seconds() - screenSince);
		v.progress = splashTimes(v.elapsed).byline;   // (the byline's opacity)
		v.right = "by Press5elect";
		ImDrawList *dl = beginUiScreen("##boot", Ground::None);
		if (themeCode) {
			drawRain(dl, 0.9f, v.logoBox);
		}
		ui::drawBoot(dl, ImVec2(W, H), v);
		endUiScreen();
	}

	/* 0.0.1: before the splash, what this build is: an experimental one, crashes and freezes
	 * expected; no games with it. CROSS goes on. */
	void drawNotice()
	{
		ui::NoticeView v;
		/* 0.0.6: Press5elect's words */
		v.kicker = "Not so much of an experimental build";
		v.title = "But it might still crash or show glitches in games";
		v.subtitle = std::string("OGBox ") + pshakux_build_label() + " for PS5";
		v.lead = "If anything goes wrong, please send me ogbox-boot.log from OGBox's title folder.";
		v.paragraphs = { "Thanks, and enjoy!", "Press5elect" };
		v.fine = "OGBox comes with no games, BIOS or keys. Use it only with backups of games you own.";
		v.canContinue = now_seconds() - screenSince > 1.0;
		bd.key = "notice";
		bd.blur = ui::Tex{};
		bd.tint = 0;
		bd.focus = ImVec2(0.5f, 0.3f);
		bd.strength = 0.5f;
		ImDrawList *dl = beginUiScreen("##notice");
		ui::drawNotice(dl, ImVec2(static_cast<float>(width), static_cast<float>(height)), v);
		endUiScreen();
	}

	/* The selected entry of the list, or nothing. */
	const LibraryEntry *selectedEntry() const
	{
		return selected >= 0 && selected < static_cast<int>(entries.size()) ? &entries[static_cast<size_t>(selected)] : nullptr;
	}

	/* The selected disc's details, read once the selection has rested a moment. */
	void ensureDetails()
	{
		const LibraryEntry *e = selectedEntry();
		const std::string path = e && e->kind == LibraryEntry::Image ? e->path : std::string();
		const double now = now_seconds();
		if (path != restingPath) {
			restingPath = path;
			restingSince = now;
		}
		/* (not while a folder is being listed: one request at a time to a share's server; not while a
		 * game's page is open: the page reads its own disc, gamePageInfo) */
		if (path.empty() || path == detailsPath || now - restingSince < 0.25 || listing || gp.open) {
			return;
		}
		startDetails(path);
	}

	/* 0.0.3: a disc's details read on a thread (the selection's, or the game page's own) */
	void startDetails(const std::string &path)
	{
		detailsPath = path;
		detailsSince = now_seconds();
		auto job = std::make_shared<Details>();
		details = job;
		auto infos = driveInfos;
		std::thread([job, path, infos]() {
			std::lock_guard<std::mutex> disc(g_discInfoMutex);
			OgboxGameInfo info{};
			if (!driveGame(infos, path, info)) {   // 1.1.9: (a drive's disc: read when it was put in)
				ogbox_game_info(path.c_str(), &info);
			}
			if (info.ok) {
				setUserPatches(info.key, ogbox::shortName(baseName(path)));   // the list's name, not the certificate's label
			}
			countDetails(info, *job);
			std::lock_guard<std::mutex> lock(job->mutex);
			job->info = info;
			job->done = true;
		}).detach();
	}

	/* The game's mods, patches, cheats, trainers and own settings counted into its details (on the
	 * details' thread; again after a screen the game page opened closes: refreshDetailCounts). */
	static void countDetails(const OgboxGameInfo &info, Details &out)
	{
		{
			Details *job = &out;
			int mods = 0, modsOn = 0, cheats = 0, cheatsOn = 0, overrides = 0, patches = 0, patchesOn = 0;
			if (info.ok) {
				std::vector<OgboxModEntry> list(OGBOX_MODS_CATALOG_MAX);
				const int n = ogbox_mods_catalog(info.key, list.data(), OGBOX_MODS_CATALOG_MAX);
				for (int i = 0; i < n; i++) {
					const OgboxModEntry &m = list[static_cast<size_t>(i)];
					(m.cheat ? cheats : m.patch ? patches : mods)++;
					if (m.on) {
						(m.cheat ? cheatsOn : m.patch ? patchesOn : modsOn)++;
					}
				}
				ogbox::Settings s;
				s.load(info.key);
				overrides = s.overrides();
			}
			int trainers = 0;
			bool trainerOn = false;
			if (info.ok) {
				char rel[384], bits[128];
				trainers = ogbox_trainers_count(info.title_id);
				trainerOn = ogbox_trainers_chosen(info.key, rel, sizeof(rel), bits, sizeof(bits));
			}
			std::lock_guard<std::mutex> lock(job->mutex);
			job->trainers = trainers;
			job->trainerOn = trainerOn;
			job->mods = mods;
			job->modsOn = modsOn;
			job->cheats = cheats;
			job->cheatsOn = cheatsOn;
			job->overrides = overrides;
			job->patches = patches;
			job->patchesOn = patchesOn;
		}
	}

	/* The game page's counts looked at again (its own settings, the patches on), without reading the
	 * disc again: what its Settings or Game Patches changed shows when the page comes back. */
	void refreshDetailCounts()
	{
		if (!details || detailsPath != gp.path) {
			return;
		}
		OgboxGameInfo info{};
		{
			std::lock_guard<std::mutex> lock(details->mutex);
			if (!details->done || !details->info.ok) {
				return;   // (being read: the reading counts them)
			}
			info = details->info;
		}
		auto job = details;
		std::thread([job, info]() {
			std::lock_guard<std::mutex> disc(g_discInfoMutex);
			countDetails(info, *job);
		}).detach();
	}

	/* 0.1.48: the small pictures before a row's text */
	/* 0.1.54: what the game's trainer shows: loaded and its LCD lines as a note at the foot, the
	 * console's LED (its options going on and off, as on the Xbox) top right for a few seconds */
	void pollTrainer()
	{
		int kind = 0;
		unsigned led = 0;
		char text[160];
		while (pshx_core_trainer_message(&kind, &led, text, sizeof(text))) {
			if (kind == 1) {
				showToast(std::string("Trainer on: ") + text);
			} else if (kind == 2) {
				showToast(std::string("Trainer: ") + text);
			} else if (kind == 3) {
				ledSeq = led;
				ledText = text;
				ledUntil = now_seconds() + 4.0;
			}
		}
	}

	/* Over a running game: the frame rate, the trainer's LED (like the console's power button: a
	 * sequence turns through four quarters of a second), and what is happening until the first frame. */
	void drawGame()
	{
		const int state = pshx_core_state();
		/* the frame rate: the game's frames that reached the screen, each half second; timed from frame to frame
		 * (a half second's whole frames over the half second read 58 or 62 for a steady 60) */
		const double now = now_seconds();
		if (fpsSince < 0.0 || now - lastPictureAt >= 1.0) {
			if (fpsSince >= 0.0 && now - fpsSince >= 0.5) {
				fps = 0.0f;   // no frame for a second
			}
			fpsSince = picturesTaken ? lastPictureAt : now;
			fpsPictures = picturesTaken;
		} else if (now - fpsSince >= 0.5 && lastPictureAt > fpsSince) {
			fps = static_cast<float>(static_cast<double>(picturesTaken - fpsPictures) / (lastPictureAt - fpsSince));
			fpsSince = lastPictureAt;
			fpsPictures = picturesTaken;
		}
		pollTrainer();
		if (qm.open || qm.sub != Quick::Sub::None) {
			return;   // the quick menu and its screens cover the game
		}
		ui::HudView v;
		v.showFps = showFps && havePicture;
		v.fpsCorner = fpsCorner == "tl" ? 0 : fpsCorner == "bl" ? 2 : fpsCorner == "br" ? 3 : 1;
		if (v.fpsCorner == 0 && (!problem.empty() || !havePicture)) {
			v.fpsCorner = 1;   // (the status panel's corner)
		}
		v.fps = fps;
		v.shownFps = frameGen.ready() && fgShownFps > 0.5f ? fgShownFps : 0.0f;
		if (now <= ledUntil) {
			const int phase = static_cast<int>(now * 4.0) & 3;
			const bool g = (ledSeq >> phase) & 1, r = (ledSeq >> (4 + phase)) & 1;
			v.showLed = true;
			v.ledAlpha = static_cast<float>(std::min(1.0, (ledUntil - now) / 0.5));
			v.ledColour = r && g ? IM_COL32(255, 158, 26, 255) : r ? IM_COL32(255, 46, 31, 255) : g ? IM_COL32(77, 255, 64, 255) : 0;
			v.ledText = ledText;
		}
		/* 1.0.4: until the game's first picture, the loading screen (not over a game's frozen last
		 * frame: its next XBE is starting) */
		if (!havePicture && !showingFrozen) {
			const double t0 = now_seconds();
			drawLoadingScreen(state);
			sv.drawn++;
			sv.drawSum += now_seconds() - t0;
			return;
		}
		if (sv.drawn && !sv.drawLogged) {
			/* 1.0.4: what the loading screen cost the presenter's thread (the owner's EW run: about 30
			 * ms outside render() a pass while it showed, a refresh in four) */
			sv.drawLogged = true;
			pshakux_log("ogbox: loading screen: drawn %u times, %.2f ms each on average", sv.drawn, sv.drawSum * 1e3 / sv.drawn);
		}
		if (shareWait.active) {
			/* 0.0.6: waiting for the share, the seconds counted */
			v.showStatus = true;
			v.statusTitle = "Waiting for the network share\xE2\x80\xA6 " + std::to_string(static_cast<int>(now - shareWait.since)) + " s";
			v.statusLines.push_back({ "Disc", baseName(boot.image) });
			v.statusLines.push_back({ "Share", parentOf(boot.image) });
			v.note = "The game starts as soon as the share answers.";
			v.waiting = true;
			v.statusHints = { { "O", "Back to the game list" } };
			ImDrawList *dl = beginUiScreen("##hud", Ground::None);
			ui::drawHud(dl, ImVec2(static_cast<float>(width), static_cast<float>(height)), v);
			endUiScreen();
			return;
		}
		/* 0.0.6: a read of the share that hasn't finished for 2 s (the share stopped answering): said,
		 * with the seconds, until it answers (the game waits for it meanwhile) */
		const double stalled = havePicture ? ps5vfs_stalled_seconds() : 0.0;
		if (stalled >= 2.0 && problem.empty() && state == PSHX_CORE_RUNNING) {
			v.showStatus = true;
			v.statusTitle = "Waiting for the network share\xE2\x80\xA6 " + std::to_string(static_cast<int>(stalled)) + " s";
			v.statusLines.push_back({ "Disc", baseName(boot.image) });
			v.note = "The game goes on when the share answers.";
			v.waiting = true;
			ImDrawList *dl = beginUiScreen("##hud", Ground::None);
			ui::drawHud(dl, ImVec2(static_cast<float>(width), static_cast<float>(height)), v);
			endUiScreen();
			return;
		}
		const bool trouble = !problem.empty() || state == PSHX_CORE_FAILED || state == PSHX_CORE_STOPPED;
		/* 0.0.2: no panel over a game's frozen last frame (its next XBE is starting), only trouble */
		if (trouble || (!havePicture && !showingFrozen)) {
			v.showStatus = true;
			v.statusTitle = std::string("OGBox ") + pshakux_build_label();
			v.problem = problem;
			if (problem.empty()) {
				v.statusLines.push_back({ "Disc", boot.image == "none" ? std::string("none: the Xbox dashboard") : baseName(boot.image) });
				v.statusLines.push_back({ "Core", stateName(state) });
				if (state == PSHX_CORE_FAILED) {
					v.badLine = 1;
				}
				v.note = pshx_core_message();
				v.waiting = state == PSHX_CORE_BOOTING || (state == PSHX_CORE_RUNNING && !havePicture);
			}
			{
				const std::string m = prefs.global("quick_menu");
				v.statusHints = { { m == "combo" ? "L1+L2+R1+R2+OPTIONS" : m == "touch_hold" ? "TP" : m == "l3r3" ? "L3+R3" : "OPT",
					"Quick menu: save, load, quit" } };
			}
		}
		/* a Sega Chihiro light-gun game: each player's sight (the right stick's), over the game's frame */
		struct Sight {
			float x, y;
			bool off;
		} sights[2];
		bool sightOn[2] = { false, false };
		const bool sightsShown = havePicture && !trouble && gameVpW > 0.0f && gameVpH > 0.0f;
		for (unsigned p = 0; p < 2 && sightsShown; p++) {
			sightOn[p] = pshx_core_gun_sight(p, &sights[p].x, &sights[p].y, &sights[p].off);
		}
		if (!v.showFps && !v.showLed && !v.showStatus && !sightOn[0] && !sightOn[1]) {
			return;
		}
		ImDrawList *dl = beginUiScreen("##hud", Ground::None);
		for (unsigned p = 0; p < 2; p++) {
			if (!sightOn[p]) {
				continue;
			}
			const float cx = gameVpX + (sights[p].x + 1.0f) * 0.5f * gameVpW;
			const float cy = gameVpY + (sights[p].y + 1.0f) * 0.5f * gameVpH;
			const float r = std::max(8.0f, static_cast<float>(height) * 0.022f);
			const int a = sights[p].off ? 90 : 235;   // fainter while pointed off the screen
			const ImU32 col = p == 0 ? IM_COL32(255, 64, 64, a) : IM_COL32(64, 150, 255, a);
			const ImU32 edge = IM_COL32(0, 0, 0, a * 2 / 3);
			const ImVec2 c(cx, cy);
			dl->AddCircle(c, r, edge, 32, 5.0f);
			dl->AddCircle(c, r, col, 32, 2.5f);
			for (int k = 0; k < 4; k++) {
				const float dx = k == 0 ? 1.0f : k == 1 ? -1.0f : 0.0f, dy = k == 2 ? 1.0f : k == 3 ? -1.0f : 0.0f;
				const ImVec2 a0(cx + dx * r * 0.45f, cy + dy * r * 0.45f), a1(cx + dx * r * 1.35f, cy + dy * r * 1.35f);
				dl->AddLine(a0, a1, edge, 5.0f);
				dl->AddLine(a0, a1, col, 2.5f);
			}
			dl->AddCircleFilled(c, 2.5f, col);
		}
		ui::drawHud(dl, ImVec2(static_cast<float>(width), static_cast<float>(height)), v);
		endUiScreen();
	}

	/* 1.0.4: the loading screen (idea after ProsperoEden's): the game's cover and name, and the steps of
	 * its start as the core reports them (pshx_core_state, pshx_core_start_progress): the disc (and a
	 * share waited for), the Xbox booting (memory, kernel, the game's XBE), the HLE GPU's Vulkan back
	 * end, the cached shaders it builds first (counted), a save state loaded, then the game running
	 * until its first picture. A step only goes forward; one under way for long says so. */
	enum { ST_DISC, ST_XBOX, ST_GRAPHICS, ST_SHADERS, ST_STATE, ST_GAME, ST_COUNT };
	void drawLoadingScreen(int state)
	{
		const double now = now_seconds();
		PshxCoreStart cs{};
		pshx_core_start_progress(&cs);
		if (cs.shaders_total) {
			sv.shadersDone = cs.shaders_done;
			sv.shadersTotal = cs.shaders_total;
		}
		const bool loadState = std::any_of(boot.options.begin(), boot.options.end(),
			[](const std::string &o) { return o.rfind("loadstate=", 0) == 0; });
		int step = ST_DISC;
		if (shareWait.active || state == PSHX_CORE_IDLE) {
			step = ST_DISC;
		} else if (state == PSHX_CORE_BOOTING) {
			step = !cs.gpu ? ST_XBOX : cs.shaders_total ? ST_SHADERS : !cs.graphics ? ST_GRAPHICS : loadState ? ST_STATE : ST_GAME;
		} else if (state == PSHX_CORE_RUNNING) {
			step = ST_GAME;
		} else {
			step = std::max(sv.step, 0);   // (failed or stopped: where it was)
		}
		if (step > sv.step) {
			if (sv.step >= 0) {
				pshakux_log("ogbox: loading screen: step %d after %.1f s", step, now - sv.since);
			}
			sv.step = step;
			sv.since = now;
		}
		step = sv.step;
		const bool failed = state == PSHX_CORE_FAILED || !problem.empty();
		const bool stopped = state == PSHX_CORE_STOPPED;
		const float secs = static_cast<float>(now - sv.since);

		ui::LoadingView v;
		const bool dash = boot.image == "none";
		const std::string file = baseName(boot.image);
		if (dash) {
			v.title = "Xbox dashboard";
		} else if (strcasecmp(file.c_str(), "default.xbe") == 0) {
			v.title = baseName(parentOf(boot.image));   // (an extracted game: its folder's name)
		} else {
			v.title = ogbox::shortName(file);
		}
		v.sub = dash ? std::string("from the Xbox hard disk") : (runKey.empty() ? file : runKey + "  \xC2\xB7  " + file);
		if (!sv.namesRead) {
			sv.namesRead = true;
			if (!dash) {
				sv.names = coverNames(file, runInfo.ok ? &runInfo : nullptr, boot.image);
			}
		}
		ImU32 tint = 0;
		/* one found is asked each frame, as the list does (its texture is the one kept); one not
		 * found yet at most every 0.5 s */
		const bool look = now - sv.coverLookAt >= 0.5;
		if (look && (!sv.cover.id || !sv.blur.id)) {
			sv.coverLookAt = now;
		}
		if (sv.cover.id || look) {
			sv.cover = uiCover(sv.names);
		}
		if (sv.blur.id || look) {
			sv.blur = uiBlur(sv.names, &sv.tint);
		}
		v.cover = sv.cover;
		bd.blur = sv.blur;
		tint = sv.tint;
		v.tint = tint ? tint : ui::tintFor(v.title);
		bd.key = "loading";
		bd.tint = tint;
		bd.focus = ImVec2(0.5f, 0.32f);
		bd.strength = 0.8f;

		const bool prebuild = prefs.on("prebuild_shaders");
		struct Row {
			int id;
			const char *name;
		};
		std::vector<Row> rows = { { ST_DISC, "Reading the disc" }, { ST_XBOX, "Starting the Xbox" }, { ST_GRAPHICS, "Starting graphics" } };
		if (prebuild) {
			rows.push_back({ ST_SHADERS, "Building cached shaders" });
		}
		if (loadState) {
			rows.push_back({ ST_STATE, "Loading the save state" });
		}
		rows.push_back({ ST_GAME, "Starting the game" });
		if (dash) {
			rows[0].name = "Reading the Xbox hard disk";
		}
		int shown = 0;
		float part = 0.0f;
		for (const Row &r : rows) {
			ui::LoadStep st;
			st.name = r.name;
			using S = ui::LoadStep::State;
			st.state = r.id < step ? S::Done : r.id == step ? (failed ? S::Failed : stopped ? S::Done : S::Active) : S::Waiting;
			if (r.id == step) {
				st.seconds = secs;
			}
			if (r.id == ST_DISC && st.state == S::Active && shareWait.active) {
				st.detail = "waiting for the network share";
			}
			if (r.id == ST_SHADERS && sv.shadersTotal) {
				if (st.state == S::Active) {
					st.detail = std::to_string(sv.shadersDone) + " of " + std::to_string(sv.shadersTotal);
					st.progress = static_cast<float>(sv.shadersDone) / static_cast<float>(sv.shadersTotal);
					part = st.progress;
				} else if (st.state == S::Done) {
					st.detail = std::to_string(sv.shadersTotal) + " built";
				}
			}
			if (r.id < step) {
				shown++;
			}
			v.steps.push_back(st);
		}
		v.progress = (static_cast<float>(shown) + part) / static_cast<float>(rows.size());
		if (failed) {
			v.note = !problem.empty() ? problem : pshx_core_message();
			if (v.note.empty()) {
				v.note = "The game stopped while starting. ogbox-boot.log in OGBox's folder says why.";
			}
			v.noteBad = true;
		} else if (stopped) {
			v.note = pshx_core_message();
		} else if (step == ST_DISC && shareWait.active) {
			v.note = "Waiting for the network share (" + parentOf(boot.image) + ") for " + std::to_string(static_cast<int>(now - shareWait.since)) +
				" s. The game starts as soon as the share answers.";
		} else if (step == ST_SHADERS && secs >= ui::kLoadLong) {
			v.note = "Building the shaders this game used before, so it doesn't stutter on them later. Settings > Advanced > "
				"Build cached shaders at start turns this off.";
		} else if (step == ST_GAME && secs >= 20.0f) {
			v.note = "The game is running but hasn't shown a picture yet. Some games take a while; if it stays like this, "
				"ogbox-boot.log in OGBox's folder says what it is doing.";
		} else if (secs >= 20.0f) {
			v.note = "This is taking longer than usual. If it stays here, the game may not run in OGBox yet: ogbox-boot.log in "
				"OGBox's folder says where it stopped.";
		}
		if (shareWait.active) {
			v.footer = { { "O", "Back to the game list" } };
		} else {
			const std::string m = prefs.global("quick_menu");
			v.footer = { { m == "combo" ? "L1+L2+R1+R2+OPTIONS" : m == "touch_hold" ? "TP" : m == "l3r3" ? "L3+R3" : "OPT",
				"Quick menu: save, load, quit" } };
		}
		ImDrawList *dl = beginUiScreen("##loading");
		ui::drawLoading(dl, ImVec2(static_cast<float>(width), static_cast<float>(height)), v);
		endUiScreen();
	}

	// ---- 0.1.48: the data folder ------------------------------------------------------------

	void openStorage(bool first)
	{
		storageFirst = first;
		storageStep = StorageStep::Places;
		storageList = ogbox::storagePlaces();
		storageMessage.clear();
		screen = Screen::Storage;
		screenSince = now_seconds();
		storageSel = -1;
		pshakux_log("storage: %s (now %s)", first ? "the first start asks where the data goes" : "choosing the data folder again",
			ogbox::storageRoot().c_str());
	}

	void storageBrowse(const std::string &path)
	{
		storageFolder = path;
		storageSubs.clear();
		if (!path.empty()) {
			if (DIR *dir = opendir(path.c_str())) {
				while (struct dirent *e = readdir(dir)) {
					const std::string n = e->d_name;
					if (n.empty() || n[0] == '.' || n == "$RECYCLE.BIN" || n == "System Volume Information") {
						continue;
					}
					if (isFolder(path + "/" + n)) {
						storageSubs.push_back(n);
					}
				}
				closedir(dir);
			}
			std::sort(storageSubs.begin(), storageSubs.end(),
				[](const std::string &a, const std::string &b) { return strcasecmp(a.c_str(), b.c_str()) < 0; });
		}
		storageStep = StorageStep::Browse;
		storageSel = -1;
	}

	/* A folder chosen: the same one, an empty one, or one to move the data to. */
	void storageChoose(const std::string &target)
	{
		const std::string now = ogbox::storageRoot();
		std::string why;
		if (!ogbox::writableFolder(target, why)) {
			storageMessage = target + ": " + why;
			return;
		}
		storageTarget = target;
		storageHave = target == now ? 0 : ogbox::storageBytes(now);
		if (target != now && storageHave > 0) {
			storageStep = StorageStep::Confirm;
			storageSel = -1;
			storageMessage.clear();
			return;
		}
		if (!ogbox::setStorageRoot(target, why)) {
			storageMessage = why;
			return;
		}
		storageFollow(now);
		storageDone("OGBox keeps its data in " + target + ".");
	}

	void storageDone(const std::string &message)
	{
		storageMessage = message;
		storageStep = StorageStep::Done;
		storageSel = -1;
	}

	void storageLeave()
	{
		if (storageFirst) {
			screen = Screen::Library;
		} else {
			screen = Screen::Settings;
		}
		screenSince = now_seconds();
	}

	/* CIRCLE on the data folder's screen. */
	void storageBack()
	{
		switch (storageStep) {
		case StorageStep::Browse:
			if (storageFolder.empty()) {
				storageStep = StorageStep::Places;
			} else {
				const bool root = storageFolder == "/data" ||
					(storageFolder.rfind("/mnt/", 0) == 0 && std::count(storageFolder.begin(), storageFolder.end(), '/') <= 2);
				storageBrowse(root ? std::string() : parentOf(storageFolder));
			}
			storageSel = -1;
			break;
		case StorageStep::Confirm:
			storageStep = StorageStep::Places;
			storageSel = -1;
			break;
		case StorageStep::Moving:
			break;
		case StorageStep::Done:
		case StorageStep::Places:
			if (!storageFirst || ogbox::storageChosen()) {
				storageLeave();
			}
			break;
		}
	}

	/* 1.0.3: the Xbox hard disk follows a new data folder at once (boot.hdd was set at the start only:
	 * the hard disk manager, the sync and the games used the old one), unless boot.txt's hdd= or --hdd
	 * named another */
	void storageFollow(const std::string &was)
	{
		if (boot.hdd == was + "/hdd") {
			boot.hdd = ogbox::storagePath("hdd");
		}
	}

	/* A move under way: its end. */
	void storageTick()
	{
		if (storageStep != StorageStep::Moving) {
			return;
		}
		const ogbox::StorageMove::Progress pr = ogbox::StorageMove::get().progress();
		if (!pr.done) {
			return;
		}
		if (pr.ok) {
			storageFollow(pr.from);
			storageDone("Done: OGBox keeps its data in " + storageTarget + " now." + (pr.note.empty() ? "" : " " + pr.note));
		} else {
			storageMessage = "The move stopped: " + pr.error + ". Your data is still in " + ogbox::storageRoot() + ".";
			storageStep = StorageStep::Places;
			storageSel = -1;
		}
	}

	/* 0.0.8: why a USB drive is recommended for the data folder (the data folder's screen) */
	std::string storageAdvice() const
	{
		bool usb = false;
		for (const ogbox::StoragePlace &p : storageList) {
			usb |= p.path.rfind("/mnt/usb", 0) == 0;
		}
		const std::string why = "games write to the Xbox hard disk and the caches as they play, and the console slows a title's "
			"writes to its own storage down after a few GB, which slows the game; on a USB drive it doesn't.";
		return usb ? "A USB drive is recommended: " + why
				   : "Recommended: plug in a USB drive and keep the data there (Another folder\xE2\x80\xA6 if it isn't listed): " + why;
	}

	/* The data folder's screen for its step: its words, its rows and what each does. */
	void storageModel(ui::ListScreenView &v, std::vector<std::function<void()>> &acts)
	{
		using R = ui::ListRow;
		const std::string now = ogbox::storageRoot();
		const auto add = [&](R r, std::function<void()> f) {
			r.key = std::to_string(v.rows.size()) + r.key;
			v.rows.push_back(std::move(r));
			acts.push_back(std::move(f));
		};
		v.head.logo = uiLogo();
		v.head.title = storageFirst ? "Welcome to OGBox" : "Data folder";
		v.head.subtitle = "where OGBox keeps the Xbox hard disk, caches, covers";
		switch (storageStep) {
		case StorageStep::Places:
			if (storageFirst) {
				v.intro = "Where should OGBox keep its data? That is the Xbox's hard disk (your saves), the shader caches, the covers and "
					"your screenshots: a few GB as you play. OGBox's settings stay on the console either way, and you can change this "
					"later in Settings. " + storageAdvice();
			} else if (isFolder(now)) {
				v.intro = "Now: " + now + " (" + ogbox::freeSpaceText(now) + "). Choose another place and OGBox moves your Xbox hard "
					"disk, caches, covers and screenshots there. " + storageAdvice();
			} else {   // 0.0.3: its drive unplugged
				v.intro = "Now: " + now + ", which isn't there: is its drive plugged in? Your Xbox hard disk is on it.";
				v.introWarn = true;
			}
			for (const ogbox::StoragePlace &p : storageList) {
				R r;
				r.key = p.path;
				r.title = p.name;
				r.sub = p.path + (p.note.empty() ? std::string() : " \xC2\xB7 " + p.note);
				r.icon = p.path.rfind("/mnt/", 0) == 0 ? ui::Icon::Usb : ui::Icon::Console;
				r.current = p.path == now;
				r.accent = p.recommended;
				r.right = p.recommended ? "recommended" : "";
				const std::string path = p.path;
				add(r, [this, path]() { storageChoose(path); });
			}
			{
				R r;
				r.key = "browse";
				r.title = "Another folder\xE2\x80\xA6";
				r.sub = "internal storage, USB, extended storage";
				r.icon = ui::Icon::Folder;
				add(r, [this]() { storageBrowse(std::string()); });
			}
			break;
		case StorageStep::Browse:
			v.title1 = storageFolder.empty() ? std::string("Drives") : storageFolder;
			if (storageFolder.empty()) {
				std::vector<std::pair<std::string, std::string>> roots = { { "This console", "/data" } };
				for (int i = 0; i < 8; i++) {
					const std::string u = "/mnt/usb" + std::to_string(i);
					if (isMountPoint(u)) {
						roots.push_back({ "USB drive " + std::to_string(i), u });
					}
				}
				for (int i = 0; i < 2; i++) {
					const std::string e = "/mnt/ext" + std::to_string(i);
					if (isMountPoint(e)) {
						roots.push_back({ "Extended storage " + std::to_string(i), e });
					}
				}
				for (const auto &root : roots) {
					R r;
					r.key = root.second;
					r.title = root.first;
					r.sub = root.second + " \xC2\xB7 " + ogbox::freeSpaceText(root.second);
					r.icon = root.second == "/data" ? ui::Icon::Console : ui::Icon::Usb;
					const std::string path = root.second;
					add(r, [this, path]() { storageBrowse(path); });
				}
			} else {
				R r;
				r.key = "use";
				r.title = "Use this folder";
				r.right = ogbox::freeSpaceText(storageFolder);
				r.icon = ui::Icon::Check;
				r.accent = true;
				add(r, [this]() { storageChoose(storageFolder); });
				r = {};
				r.key = "make";
				r.title = "Make a folder named OGBox here and use it";
				r.icon = ui::Icon::Plus;
				add(r, [this]() { storageChoose(storageFolder + "/OGBox"); });
				r = {};
				r.key = "up";
				r.title = "Go back";
				r.icon = ui::Icon::Back;
				r.back = true;
				add(r, [this]() { storageBack(); });
				for (const std::string &sub : storageSubs) {
					r = {};
					r.key = "f" + sub;
					r.title = sub;
					r.icon = ui::Icon::Folder;
					const std::string path = storageFolder + "/" + sub;
					add(r, [this, path]() { storageBrowse(path); });
				}
			}
			break;
		case StorageStep::Confirm: {
			v.intro = "OGBox has " + sizeText(static_cast<int64_t>(storageHave)) + " of data in " + now + ". The new folder: " +
				storageTarget + " (" + ogbox::freeSpaceText(storageTarget) + ").";
			R r;
			r.key = "move";
			r.title = "Move my data there";
			r.right = sizeText(static_cast<int64_t>(storageHave));
			r.icon = ui::Icon::Check;
			r.accent = true;
			add(r, [this, now]() {
				if (ogbox::saveSyncRunning()) {   // 1.0.3: the sync writes to the hard disk and its list in the cache
					storageMessage = "The saves are being synced: move the data when that is done.";
					return;
				}
				/* 1.0.4: onto the console's storage, the write broker copies the files (ogbox_storage.h) */
				const std::string elf = std::string(pshakux_title_dir()) + "/write-broker.elf";
				const ogbox::StorageMove::HelperConnect helper = [elf](std::string &why) { return ogbox::broker::Launch(elf, why); };
				if (ogbox::StorageMove::get().start(now, storageTarget, helper)) {
					storageMessage.clear();
					storageStep = StorageStep::Moving;
				}
			});
			r = {};
			r.key = "empty";
			r.title = "Start there empty";
			r.sub = "the data stays in " + now;
			r.icon = ui::Icon::Plus;
			add(r, [this, now]() {
				std::string why;
				if (ogbox::setStorageRoot(storageTarget, why)) {
					storageFollow(now);
					storageDone("OGBox keeps its data in " + storageTarget + " from now on. What was in " + now + " is still there.");
				} else {
					storageMessage = why;
				}
			});
			r = {};
			r.key = "cancel";
			r.title = "Go back";
			r.icon = ui::Icon::Back;
			r.back = true;
			add(r, [this]() {
				storageStep = StorageStep::Places;
				storageSel = -1;
			});
			break;
		}
		case StorageStep::Moving: {
			const ogbox::StorageMove::Progress pr = ogbox::StorageMove::get().progress();
			v.intro = pr.removing ? "Your data is in " + storageTarget + " now; deleting the old copy in " + pr.from +
					". Leave OGBox open until it's done."
								  : "Moving your data to " + storageTarget + ". Leave OGBox open until it's done.";
			v.progress = pr.total ? std::min(1.0f, static_cast<float>(static_cast<double>(pr.bytes) / static_cast<double>(pr.total))) : 0.0f;
			v.progressText = sizeText(static_cast<int64_t>(pr.bytes)) + " of " + sizeText(static_cast<int64_t>(pr.total)) + " \xC2\xB7 " +
				pr.current;
			break;
		}
		case StorageStep::Done: {
			v.intro = storageMessage;
			R r;
			r.key = "ok";
			r.title = storageFirst ? "Go to the game list" : "Back to the settings";
			r.icon = ui::Icon::Check;
			r.accent = true;
			add(r, [this]() { storageLeave(); });
			break;
		}
		}
		if (!storageMessage.empty() && storageStep != StorageStep::Done) {
			v.message = storageMessage;
			v.messageBad = true;
		}
		v.aside.title = "What goes there";
		v.aside.facts = { { "hdd", "The Xbox's hard disk: saves, the dashboard if you add one" },
			{ "cache", "Shaders built for your games, patched XBEs" }, { "covers, shots", "The game list's covers, your screenshots" } };
		v.aside.note = "A USB drive must stay plugged in while you play. exFAT is best; FAT32 can't hold files over 4 GB.";
		if (storageStep == StorageStep::Moving) {
			v.footerRight = "Moving\xE2\x80\xA6";
		} else if (storageFirst && storageStep == StorageStep::Places) {
			v.footer = { { "UD", "Choose" }, { "X", "Choose this" } };
		} else {
			v.footer = { { "UD", "Choose" }, { "X", "Choose this" }, { "O", "Back" } };
		}
	}

	void storageInput(uint32_t p)
	{
		storageTick();
		ui::ListScreenView v;
		std::vector<std::function<void()>> acts;
		storageModel(v, acts);
		if (storageSel < 0 || storageSel >= static_cast<int>(v.rows.size())) {
			storageSel = ui::listStep(v.rows, -1, 1);
		}
		if (p & PAD_UP) {
			storageSel = ui::listStep(v.rows, storageSel, -1);
		}
		if (p & PAD_DOWN) {
			storageSel = ui::listStep(v.rows, storageSel, 1);
		}
		if ((p & PAD_CROSS) && storageSel >= 0 && acts[static_cast<size_t>(storageSel)]) {
			acts[static_cast<size_t>(storageSel)]();
		} else if (p & PAD_CIRCLE) {
			storageBack();
		}
	}

	void drawStorage()
	{
		storageTick();
		ui::ListScreenView v;
		std::vector<std::function<void()>> acts;
		storageModel(v, acts);
		if (storageSel < 0 || storageSel >= static_cast<int>(v.rows.size())) {
			storageSel = ui::listStep(v.rows, -1, 1);
		}
		v.sel = storageSel;
		bd.key = "storage";
		bd.blur = ui::Tex{};
		bd.tint = 0;
		bd.focus = ImVec2(0.2f, 0.3f);
		bd.strength = 0.6f;
		ImDrawList *dl = beginUiScreen("##storage");
		ui::drawListScreen(dl, ImVec2(static_cast<float>(width), static_cast<float>(height)), v);
		endUiScreen();
	}

	void OnUpdateUIOverlay(vks::UIOverlay *overlay) override
	{
		(void)overlay;
		uiInit();
		ui::beginFrame(now_seconds());
		if (themeApplied != (themeCode ? 1 : 0)) {
			applyTheme(themeCode);
		}
		if (!library) {
			drawGame();
			if (qm.sub == Quick::Sub::Settings) {
				drawSettingsScreen();
			} else if (qm.sub == Quick::Sub::Mods) {
				drawMods();
			} else if (qm.open) {
				drawQuickMenu();
			}
		} else {
			switch (screen) {
			case Screen::Notice: drawNotice(); break;
			case Screen::Boot:
				if (!introOn) {
					drawBoot();
				}
				break;
			case Screen::Library:
				if (gp.open) {
					drawGamePageNew();
				} else {
					drawHomeScreen();
				}
				break;
			case Screen::Settings: drawSettingsScreen(); break;
			case Screen::Mods: drawMods(); break;
			case Screen::Storage: drawStorage(); break;
			case Screen::News: drawNewsPage(); break;
			case Screen::Hdd: drawHdd(); break;
			}
			crashTick();      // 1.0.4
			updateTick();
			saveSyncTick();   // 0.0.8
			placeTick();      // 1.0.3
			hddJobTick();     // 1.0.3
			fixesTick();      // 1.0.2
			cheatsTick();     // 1.0.3
			writeTestTick();  // 1.0.4
		}
		drawOverlays();
	}

	/* ---- 0.1.53: the in-game quick menu ---------------------------------------------------------
	 * OPTIONS (or OPTIONS held, Settings > Interface) opens it over the paused game: Resume, save and
	 * load a state in ten slots (each with the picture of its moment), the game where it was left,
	 * the game's own settings and its mods, patches and cheats (the screens of the game list), restart
	 * and quit. PSFlyCast's and Crux2's: a panel from the right, the game dimmed behind. */

	/* 0.0.6: the rows shown, in order; the state slot (LEFT and RIGHT on Save State and Load State choose it)
	 * and "Where you left off" (the game's start offers it) aren't rows any more */
	enum QuickRow { QR_RESUME, QR_SAVE, QR_LOAD, QR_SETTINGS, QR_MODS, QR_DRAWLOG, QR_RESTART, QR_QUIT, QR_SAVELOG, QR_COUNT, QR_APPLY, QR_OPT, QR_TEST, QR_SERVICE };
	/* 0.0.7: the quick menu's entries: its actions (by QuickRow) and settings, as Settings > Interface >
	 * Quick menu layout ("quick_layout") orders them; "Apply changes now" first while a change waits */
	static constexpr const char *kQuickActions[QR_COUNT] = { "resume", "save", "load", "settings", "mods", "drawlog", "restart", "quit",
		"savelog" };
	static constexpr const char *kQuickDefault =
		"resume,save,load,opt:render_scale,opt:framegen,opt:fxaa,opt:upscale,settings,mods,savelog,restart,quit";
	struct QuickEntry {
		std::string id;
		int action{ QR_OPT };
		const ogbox::Option *opt{ nullptr };
	};

	static constexpr const char *kNoTitleId = "Not for this game: it has no title ID to keep states and settings under.";

	/* 1.0.7: the FPS counter too (#32): a global setting the quick menu changes at once */
	static bool quickOptLive(const ogbox::Option &o)
	{
		return std::string(o.key) == "show_fps";
	}

	static bool quickOptAllowed(const ogbox::Option *o)
	{
		if (o && quickOptLive(*o)) {
			return true;
		}
		return o && o->perGame && !o->text && !o->choices.empty() &&
			(o->section == ogbox::Section::Graphics || o->section == ogbox::Section::Performance ||
				o->section == ogbox::Section::Audio || o->section == ogbox::Section::Console || o->section == ogbox::Section::Video);
	}

	static QuickEntry quickEntry(const std::string &id)
	{
		QuickEntry e;
		e.id = id;
		for (int i = 0; i < QR_COUNT; i++) {
			if (id == kQuickActions[i]) {
				e.action = i;
				return e;
			}
		}
		if (id.rfind("opt:", 0) == 0) {
			const ogbox::Option *o = ogbox::option(id.substr(4));
			if (quickOptAllowed(o)) {
				e.opt = o;
				return e;
			}
		}
		e.action = -1;   // (not one: left out)
		return e;
	}

	/* The ids shown, in order: the setting's, its unknown ones left out; Resume and Quit always there. */
	std::vector<std::string> quickLayout() const
	{
		std::string s = prefs.global("quick_layout");
		if (s.empty()) {
			s = kQuickDefault;
		}
		std::vector<std::string> ids;
		size_t at = 0;
		while (at <= s.size()) {
			const size_t comma = s.find(',', at);
			std::string id = s.substr(at, comma == std::string::npos ? std::string::npos : comma - at);
			id.erase(std::remove(id.begin(), id.end(), ' '), id.end());
			if (!id.empty() && quickEntry(id).action != -1 && std::find(ids.begin(), ids.end(), id) == ids.end()) {
				ids.push_back(id);
			}
			if (comma == std::string::npos) {
				break;
			}
			at = comma + 1;
		}
		if (std::find(ids.begin(), ids.end(), "resume") == ids.end()) {
			ids.insert(ids.begin(), "resume");
		}
		if (std::find(ids.begin(), ids.end(), "quit") == ids.end()) {
			ids.push_back("quit");
		}
		return ids;
	}

	std::vector<QuickEntry> quickEntries() const
	{
		std::vector<QuickEntry> v;
		if (qm.applyPending) {
			QuickEntry e;
			e.id = "apply";
			e.action = QR_APPLY;
			v.push_back(e);
		}
		for (const std::string &id : quickLayout()) {
			v.push_back(quickEntry(id));
			if (id == "resume" && pshx_core_arcade()) {
				/* a Sega Chihiro game: its cabinet's Test and Service buttons, after Resume (not in the layout) */
				QuickEntry t;
				t.id = "cab_test";
				t.action = QR_TEST;
				v.push_back(t);
				QuickEntry sv;
				sv.id = "cab_service";
				sv.action = QR_SERVICE;
				v.push_back(sv);
			}
		}
		return v;
	}

	/* Does this setting, as it is now, wait for the game's next start? Its value differs from the one the
	 * run started with (put back, it waits no more), and the running game doesn't take it
	 * (ogbox_settings.cpp restartNeeded). */
	bool waitsForRestart(const ogbox::Option &o) const
	{
		if (runStart.empty()) {
			return false;
		}
		return ogbox::restartNeeded(o,
			[this](const char *k) {
				const auto v = runStart.find(k);
				return v == runStart.end() ? std::string() : v->second;
			},
			[this](const char *k) { return prefs.value(k); }, pshx_core_takes_live(), runSaving);
	}

	/* 1.1.5: the settings the running core takes (coreLive), given to it as the menu closes, whatever
	 * changed them (a row, a preset, a section put back): it has them from the game's next frame on. */
	void sendCoreChanges()
	{
		if (runStart.empty() || !pshx_core_takes_live()) {
			return;
		}
		const std::vector<std::string> now = prefs.coreArgs();
		for (const std::string &w : ogbox::coreWordChanges(runWords, now)) {
			pshx_core_live(w.c_str());
		}
		runWords = now;
	}

	std::vector<const ogbox::Option *> quickWaiting() const
	{
		std::vector<const ogbox::Option *> v;
		for (const ogbox::Option &o : ogbox::options()) {
			if (waitsForRestart(o)) {
				v.push_back(&o);
			}
		}
		return v;
	}

	/* "Apply Changes Now" is in the menu while a change waits and gone when none does (each put back): the
	 * cursor stays on the entry it was on as the row comes and goes above it. */
	void refreshApply()
	{
		const bool waits = !quickWaiting().empty();
		if (waits == qm.applyPending) {
			return;
		}
		qm.applyPending = waits;
		if (!qm.edit) {
			qm.sel = std::max(0, qm.sel + (waits ? 1 : -1));
		}
	}

	/* The waiting changes' names, for the Apply row's second line and the words as the menu closes */
	static std::string waitingNames(const std::vector<const ogbox::Option *> &w)
	{
		std::string s;
		for (size_t i = 0; i < w.size() && i < 2; i++) {
			s += (s.empty() ? "" : ", ") + std::string(w[i]->label);
		}
		if (w.size() > 2) {
			s += " and " + std::to_string(w.size() - 2) + " more";
		}
		return s;
	}

	/* The row the cursor starts on: the menu's first, not "Apply Changes Now" above it while a change
	 * waits (it came back onto it at each opening: the X meant for Resume started the game again). */
	int quickFirstRow() const
	{
		return qm.applyPending ? 1 : 0;
	}

	/* The directions held as the menu opens (the game's: a stick pushed, a D-pad direction) are not the
	 * menu's: each moves the cursor once let go and pressed again (navPressed's repeats). */
	void quickHoldOff()
	{
		navPressed();
		for (double &at : repeatAt) {
			at = 1e18;
		}
	}

	/* TRIANGLE: every entry there can be, the shown ones first in their order */
	void quickEditOpen()
	{
		qm.edit = true;
		qm.editList.clear();
		for (const std::string &id : quickLayout()) {
			qm.editList.push_back({ id, true });
		}
		auto have = [this](const std::string &id) {
			return std::any_of(qm.editList.begin(), qm.editList.end(), [&](const auto &e) { return e.first == id; });
		};
		for (int i = 0; i < QR_COUNT; i++) {
			if (!have(kQuickActions[i])) {
				qm.editList.push_back({ kQuickActions[i], false });
			}
		}
		for (const ogbox::Option &o : ogbox::options()) {
			const std::string id = std::string("opt:") + o.key;
			if (quickOptAllowed(&o) && !have(id)) {
				qm.editList.push_back({ id, false });
			}
		}
		qm.sel = 0;
	}

	void quickEditSave()
	{
		std::string s;
		for (const auto &e : qm.editList) {
			if (e.second) {
				s += (s.empty() ? "" : ",") + e.first;
			}
		}
		const ogbox::Option *o = ogbox::option("quick_layout");
		if (o) {
			prefs.setGlobal("quick_layout", s == kQuickDefault ? std::string() : s);
			prefs.flush();
		}
		qm.edit = false;
		qm.sel = quickFirstRow();
	}

	void quickEditInput(uint32_t pressed)
	{
		const int n = static_cast<int>(qm.editList.size());
		if (pressed & (PAD_TRIANGLE | PAD_CIRCLE)) {
			quickEditSave();
			return;
		}
		if (pressed & PAD_UP) {
			qm.sel = (qm.sel + n - 1) % n;
		}
		if (pressed & PAD_DOWN) {
			qm.sel = (qm.sel + 1) % n;
		}
		auto &cur = qm.editList[static_cast<size_t>(qm.sel)];
		if (pressed & PAD_CROSS) {
			if (cur.first != "resume" && cur.first != "quit") {
				cur.second = !cur.second;
			}
		}
		/* LEFT / RIGHT (or L1 / R1): the entry one place up or down */
		if ((pressed & (PAD_LEFT | PAD_L1)) && qm.sel > 0) {
			std::swap(qm.editList[static_cast<size_t>(qm.sel)], qm.editList[static_cast<size_t>(qm.sel - 1)]);
			qm.sel--;
		} else if ((pressed & (PAD_RIGHT | PAD_R1)) && qm.sel + 1 < n) {
			std::swap(qm.editList[static_cast<size_t>(qm.sel)], qm.editList[static_cast<size_t>(qm.sel + 1)]);
			qm.sel++;
		}
		if (pressed & PAD_SQUARE) {   // the default layout
			const ogbox::Option *o = ogbox::option("quick_layout");
			if (o) {
				prefs.setGlobal("quick_layout", std::string());
			}
			quickEditOpen();
		}
	}

	/* A setting's row: its value one step on (by -1 or +1), the game's own (as Game Settings sets it) */
	void quickStepOption(const ogbox::Option &o, int by)
	{
		std::string next = ogbox::Settings::step(o, prefs.value(o.key), by);
		if (quickOptLive(o)) {
			prefs.setGlobal(o.key, next);
			prefs.flush();
			showFps = next != "0";
			fpsCorner = next;
			return;
		}
		if (runKey.empty()) {
			/* no title ID to keep a game's setting under (setOverride keeps none): said, and no "Apply Changes
			 * Now" for a change that wasn't made */
			showToast(kNoTitleId);
			return;
		}
		if (std::string(o.key) == "render_scale" && prefs.global("high_res") != "1") {
			/* 0.0.9: 1x to 6x round, unless Settings > Advanced unlocks 7x to 12x */
			const int at = std::max(1, std::min(6, std::atoi(prefs.value(o.key).c_str())));
			next = std::to_string((at - 1 + by % 6 + 6) % 6 + 1);
		}
		prefs.setOverride(o.key, next == prefs.global(o.key) ? std::string() : next);
		afterGameChange(o);
	}

	/* "Apply changes now" starts the game again from a state of its own (<states>/<key>/apply.state). Once
	 * the game is drawing, the core has read it whole (nc_state_load, before the guest runs) and nothing
	 * reads it again: deleted at the run's first picture (one stayed, a whole state, for every game the
	 * settings were applied in). Not once this run has asked for one of its own. */
	void sweepApplyState()
	{
		if (runKey.empty() || !qm.applyPath.empty()) {
			return;
		}
		const std::string path = ogbox::stateFolder(runKey) + "/apply.state";
		if (std::remove(path.c_str()) == 0) {
			pshakux_log("quick menu: %s deleted (the state Apply Changes Now started the game from: read, not needed again)",
				path.c_str());
		}
	}

	/* "Apply changes now": a state saved where the game is, and the game started again from it. */
	void quickApply()
	{
		if (!qm.busy.empty()) {
			return;
		}
		if (runKey.empty()) {
			qm.pendingRestart = true;
			qm.busy = "Restarting";
			return;
		}
		mkdir(ogbox::storagePath("states").c_str(), 0777);
		mkdir(ogbox::stateFolder(runKey).c_str(), 0777);
		qm.applyPath = ogbox::stateFolder(runKey) + "/apply.state";
		qm.busy = "Applying Settings";
		qm.after = Quick::After::Apply;
		qm.result = std::make_shared<std::atomic<int>>(0);
		qm.why = std::make_shared<std::string>();
		auto result = qm.result;
		auto why = qm.why;
		const std::string path = qm.applyPath, tmp = path + ".part";
		std::thread([result, why, tmp, path]() {
			char err[256] = "";
			bool ok = pshx_core_save_state(tmp.c_str(), err, sizeof(err));
			if (ok && std::rename(tmp.c_str(), path.c_str()) != 0) {
				std::snprintf(err, sizeof(err), "the state could not be put in place (%s)", std::strerror(errno));
				ok = false;
			}
			if (!ok) {
				std::remove(tmp.c_str());
				*why = err;
			}
			result->store(ok ? 1 : 2);
		}).detach();
	}
	/* 0.0.2: the quick menu's "Log what the GPU draws": this many draws (a few frames of a game),
	 * from this long after it closes (time to bring the problem on screen) */
	static constexpr int kDrawLogDraws = 5000;
	static constexpr unsigned kDrawLogDelayMs = 5000;

	void quickOpen()
	{
		if (qm.open || relaunchAsked || runOnline) {
			return;   // (a game that failed has the menu too: its way back to the list; 1.0.4: none with Insignia)
		}
		qm.open = true;
		qm.sel = quickFirstRow();
		quickHoldOff();
		qm.edit = false;   // 0.0.7: it opens as the menu, never in its editing
		qm.openedAt = now_seconds();
		qm.optionsDown = false;
		refreshApply();
		qm.sel = quickFirstRow();
		qm.waitingAtOpen = waitingNames(quickWaiting());
		pshx_core_pause(true);
		/* the frozen picture, 320 wide, for a state saved now */
		qm.thumb.clear();
		qm.thumbW = qm.thumbH = 0;
		if (pictureBuffer >= 0) {
			settleStaging(static_cast<size_t>(pictureBuffer));   // one device: its GPU copy done
		}
		if (pictureBuffer >= 0 && picture.width && picture.height && staging[static_cast<size_t>(pictureBuffer)].mapped) {
			const uint8_t *src = static_cast<const uint8_t *>(staging[static_cast<size_t>(pictureBuffer)].mapped);
			const uint32_t tw = 320, th = std::max(1u, static_cast<uint32_t>(320.0f / displayAspect() + 0.5f));
			qm.thumb.resize(static_cast<size_t>(tw) * th * 4);
			for (uint32_t y = 0; y < th; y++) {
				const uint32_t sy = std::min(picture.height - 1, y * picture.height / th);
				for (uint32_t x = 0; x < tw; x++) {
					const uint32_t sx = std::min(picture.width - 1, x * picture.width / tw);
					std::memcpy(&qm.thumb[(static_cast<size_t>(y) * tw + x) * 4], src + (static_cast<size_t>(sy) * picture.width + sx) * 4, 4);
				}
			}
			qm.thumbW = tw;
			qm.thumbH = th;
		}
		pshakux_log("quick menu: open (the game paused)");
	}

	void quickClose()
	{
		if (!qm.open) {
			return;
		}
		if (qm.edit) {
			quickEditSave();   // 0.0.7: closed while editing: the layout kept, the editing over
		}
		qm.open = false;
		qm.sub = Quick::Sub::None;
		prefs.flush();   // 0.0.7: the quick menu's setting rows, written as it closes
		{
			/* changes made in this opening that the game takes only at a start: said once as it goes on */
			const std::vector<const ogbox::Option *> w = quickWaiting();
			const std::string names = waitingNames(w);
			if (!w.empty() && names != qm.waitingAtOpen && relaunchAsked == false) {
				showToast(names + (w.size() == 1 ? " changes" : " change") + " at the game's next start, or now with Apply Changes Now.");
			}
		}
		for (ogbox::ReleaseGate &g : menuGate) {
			g.arm();   // 1.0.9 (#40): Resume's X or CIRCLE was also the game's jump or melee
		}
		sendCoreChanges();
		pshx_core_pause(false);
		pshakux_log("quick menu: closed (the game goes on)");
	}

	/* A state saved on a thread of its own (a second or so), then the menu closes or the title goes
	 * back to the game list. */
	void quickSave(int slot, Quick::After after)
	{
		if (!qm.busy.empty() || runKey.empty()) {
			return;
		}
		const ogbox::StateSlot st = ogbox::stateSlot(runKey, slot);
		mkdir(ogbox::storagePath("states").c_str(), 0777);
		mkdir(ogbox::stateFolder(runKey).c_str(), 0777);
		qm.busy = slot == ogbox::kQuitSlot ? "Saving where you are" : "Saving to slot " + std::to_string(slot);
		qm.busySlot = slot;
		qm.after = after;
		qm.result = std::make_shared<std::atomic<int>>(0);
		qm.why = std::make_shared<std::string>();
		auto result = qm.result;
		auto why = qm.why;
		const std::string tmp = st.path + ".part";
		const std::string path = st.path, thumbPath = st.thumb;
		const std::vector<uint8_t> thumb = qm.thumb;
		const uint32_t tw = qm.thumbW, th = qm.thumbH;
		std::thread([result, why, tmp, path, thumbPath, thumb, tw, th]() {
			char err[256] = "";
			bool ok = pshx_core_save_state(tmp.c_str(), err, sizeof(err));
			if (ok && std::rename(tmp.c_str(), path.c_str()) != 0) {
				std::snprintf(err, sizeof(err), "the state could not be put in place (%s)", std::strerror(errno));
				ok = false;
			}
			if (ok) {
				/* the picture of this state, or none (a state before's picture must not stay beside it) */
				if (thumb.empty() || !writeBmp(thumbPath, thumb.data(), tw, th, tw * 4)) {
					std::remove(thumbPath.c_str());
				}
			} else {
				std::remove(tmp.c_str());
				*why = err;
			}
			result->store(ok ? 1 : 2);
		}).detach();
	}

	/* The title started again with the state (hakuX loads a state as the game boots). */
	void quickLoad(const std::string &statePath, bool applying = false)
	{
		leaveAfterWrites(applying ? "applying the settings" : "loading the state", [this, statePath]() { quickLoadNow(statePath); },
			applying ? "Applying Settings" : "");
	}

	void quickLoadNow(const std::string &statePath)
	{
		relaunchAsked = true;
		std::vector<std::string> words = { "--boot", boot.image, "--hdd", boot.hdd, "--loadstate", statePath };
		if (!runKey.empty()) {
			words.push_back("--game");
			words.push_back(runKey);
		}
		std::vector<const char *> args;
		for (const std::string &w : words) {
			args.push_back(w.c_str());
		}
		args.push_back(nullptr);
		pshakux_log("quick menu: loading the state %s", statePath.c_str());
		quiesceForExit();
		const int r = pshakux_relaunch(args.data());
		pshakux_log("quick menu: the relaunch was refused (%#x)", static_cast<unsigned>(r));
		relaunchAsked = false;
		qm.busy.clear();   // ("Loading slot N" kept every button of the menu away)
		if (!qm.open && pshx_core_state() != PSHX_CORE_IDLE) {
			pshx_core_pause(false);   // (the exit's pause: the game goes on)
		}
		if (!qm.applyPath.empty() && statePath == qm.applyPath) {
			std::remove(qm.applyPath.c_str());   // (Apply's state, a whole one: no start reads it now)
			qm.applyPath.clear();
		}
		showToast("The console refused to start the game again.");
	}

	void quickRestart()
	{
		leaveAfterWrites("restarting the game", [this]() { quickRestartNow(); });
	}

	void quickRestartNow()
	{
		relaunchAsked = true;
		std::vector<std::string> words = { "--boot", boot.image, "--hdd", boot.hdd };
		if (!runKey.empty()) {
			words.push_back("--game");
			words.push_back(runKey);
		}
		std::vector<const char *> args;
		for (const std::string &w : words) {
			args.push_back(w.c_str());
		}
		args.push_back(nullptr);
		pshakux_log("quick menu: restarting the game");
		quiesceForExit();
		const int r = pshakux_relaunch(args.data());
		pshakux_log("quick menu: the relaunch was refused (%#x)", static_cast<unsigned>(r));
		relaunchAsked = false;
		qm.busy.clear();   // (the menu answers again)
		if (!qm.open && pshx_core_state() != PSHX_CORE_IDLE) {
			pshx_core_pause(false);   // (the exit's pause: the game goes on)
		}
		showToast("The console refused to start the game again.");
	}

	/* ---- 0.0.1: the updater (Crux2's, ps5_update.h) --------------------------------------------
	 * Asked at each start or from Settings > Updates; what it finds is answered here, a frame at a
	 * time, on the game list or in the settings (never over the notice, the splash or a game): a newer release
	 * is offered with its notes, its download shown, and once it is checked and unpacked it is put
	 * in place and OGBox closes. */

	void checkForUpdate()
	{
		OGBoxUpdate::Start();
		updateByHand = true;
		updateSeen = PS5Update::State::Idle;   // the same answer as before is answered again
		PS5Update::Check();
		showToast("Looking for a newer OGBox...");
	}

	static std::string updateLine()
	{
		const PS5Update::Status st = PS5Update::GetStatus();
		switch (st.state) {
		case PS5Update::State::Checking: return "asking GitHub";
		case PS5Update::State::UpToDate: return "this is the newest (" + std::string(pshakux_build_label()) + ")";
		case PS5Update::State::Available: return st.tag + " is out";
		case PS5Update::State::NoRelease: return "no release found";
		case PS5Update::State::Downloading:
			return st.total ? "downloading " + std::to_string(static_cast<int>(100.0 * static_cast<double>(st.done) /
				static_cast<double>(st.total))) + "%" : std::string("downloading");
		case PS5Update::State::Verifying: return st.rollback ? "checking the kept version" : "checking the download";
		case PS5Update::State::Ready: return "ready to install";
		case PS5Update::State::Installed: return st.rollback ? "gone back" : "installed";
		case PS5Update::State::Failed: return "did not work";
		default: return std::string("OGBox ") + pshakux_build_label();
		}
	}

	/* The release notes for the offer: from "Added" on when they have it (the notice and the
	 * warnings at their top are on GitHub), at most about 700 characters. */
	static std::string updateNotes(const std::string &notes)
	{
		std::string text = notes;
		const size_t added = text.find("Added");
		if (added != std::string::npos && added < 4000) {
			text = text.substr(added);
		}
		if (text.size() > 700) {
			size_t cut = text.rfind('\n', 700);
			text = text.substr(0, cut == std::string::npos || cut < 300 ? 700 : cut) + "\n...";
		}
		return text;
	}

	/* 1.0.4: the offer: Install, What's new (every newer release's notes, whole, scrolling), Skip this
	 * version (remembered: not offered at a start again, a newer one is), Not now. What's new comes back
	 * to it. */
	void offerUpdate()
	{
		const PS5Update::Status st = PS5Update::GetStatus();
		if (st.state != PS5Update::State::Available) {
			return;
		}
		std::vector<std::string> items{ "Install" };
		if (!st.notes.empty()) {
			items.push_back("What's new");
		}
		items.push_back("Skip this version");
		items.push_back("Not now");
		std::string text = updateNotes(st.notes);
		if (text.size() < st.notes.size()) {
			text += "\n(What's new shows all of it.)";
		}
		openPopup("OGBox " + st.tag + " is out", text +
			"\n\nDownload and install it? Your settings, the Xbox hard disk, states and games stay.",
			items, [this, items](int choice) {
				const std::string what = choice >= 0 && choice < static_cast<int>(items.size()) ? items[choice] : "Not now";
				if (what == "Install") {
					startUpdate();
				} else if (what == "What's new") {
					showUpdateNotes();
				} else if (what == "Skip this version") {
					const PS5Update::Status now = PS5Update::GetStatus();
					PS5Update::Skip();
					showToast("OGBox " + now.tag + " is skipped: a newer version will be offered. Settings > Updates "
						"can still install it.");
				}
			});
	}

	void startUpdate()
	{
		updateWanted = true;
		pshakux_log("update: the install was chosen");
		PS5Update::Download();
	}

	/* 1.0.4: What's new: the notes of every release newer than this one, newest first (ps5_update.h's
	 * notes), scrolled with the right stick; Install from here, or back to the offer */
	void showUpdateNotes()
	{
		const PS5Update::Status st = PS5Update::GetStatus();
		const std::string title = st.newer.size() > 1 ? "What's new in the " + std::to_string(st.newer.size()) +
			" newer releases" : "What's new in OGBox " + st.tag;
		pshakux_log("update: the notes of %zu newer releases are shown", st.newer.size());
		openPopup(title, "The right stick scrolls.\n\n" + st.notes, { "Install", "Go back" }, [this](int choice) {
			if (choice == 0) {
				startUpdate();
			} else {
				offerUpdate();
			}
		});
	}

	/* 1.0.4: Settings > Updates > Go back to <version>: the version kept from before the last update
	 * (ps5_update.h, the idea after ProsperoEden), asked first; it is checked, put back, and OGBox closes */
	void askRollBack()
	{
		const PS5Update::Status st = PS5Update::GetStatus();
		if (st.previous.empty()) {
			showToast("No earlier version of OGBox is kept.");
			return;
		}
		char size[32];
		std::snprintf(size, sizeof(size), "%.0f MB", static_cast<double>(st.previous_bytes) / 1e6);
		openPopup("Go back to OGBox " + st.previous_label + "?", "OGBox puts back the version it was before the last "
			"update, " + st.previous_label + " (kept in its folder, " + size + "), and then closes: start it again from the "
			"home screen. Your settings, the Xbox hard disk, states and games stay. The newer version is offered again; "
			"choose Skip this version to stay on this one.", { "Put back " + st.previous_label, "Keep this version" }, [this](int choice) {
				if (choice == 0) {
					rollbackWanted = true;
					updateSeen = PS5Update::State::Idle;   // (its answer is answered, whatever came before)
					pshakux_log("update: going back was chosen");
					PS5Update::RollBack();
				}
			});
	}

	static std::string previousSize(uint64_t bytes)
	{
		char size[32];
		std::snprintf(size, sizeof(size), "%.0f MB kept", static_cast<double>(bytes) / 1e6);
		return size;
	}

	void updateTick()
	{
		const PS5Update::Status st = PS5Update::GetStatus();
		if (st.state == PS5Update::State::Downloading || st.state == PS5Update::State::Verifying) {
			if (updateWanted) {
				toast = "Updating to OGBox " + st.tag + ": " + updateLine();   // kept up while it lasts
				toastUntil = now_seconds() + 1.0;
			} else if (rollbackWanted) {
				toast = "Going back to OGBox " + st.name + ": " + updateLine();
				toastUntil = now_seconds() + 1.0;
			}
		}
		if (st.state == updateSeen) {
			return;
		}
		/* answered on the game list or in the settings, with nothing else open */
		if ((screen != Screen::Library && screen != Screen::Settings) || pop.open || gp.open || !startPath.empty()) {
			return;
		}
		updateSeen = st.state;
		switch (st.state) {
		case PS5Update::State::Available:
			/* 1.0.4: a version skipped is offered only when asked for by hand */
			if (st.skipped && !updateByHand) {
				pshakux_log("update: %s is out, skipped (not offered)", st.tag.c_str());
				break;
			}
			pshakux_log("update: %s is offered", st.tag.c_str());
			updateByHand = false;
			offerUpdate();
			break;
		case PS5Update::State::UpToDate:
			if (updateByHand) {
				showToast("This is the newest OGBox (" + std::string(pshakux_build_label()) + ").");
			}
			updateByHand = false;
			break;
		case PS5Update::State::NoRelease:
		case PS5Update::State::Failed:
			if (rollbackWanted) {
				openPopup("Going back did not work", st.error + "\nOGBox is as it was.", { "OK" }, nullptr);
			} else if (updateWanted) {
				openPopup("The update did not work", st.error + "\nOGBox is as it was.", { "OK" }, nullptr);
			} else if (st.error == PS5Update::NO_CERTIFICATES_TEXT) {   // 1.1.9: said unasked too
				openPopup("A file of OGBox is missing or damaged", st.error + "\nYour games, settings and saves are not "
					"affected.", { "OK" }, nullptr);
			} else if (updateByHand) {
				showToast(st.error.empty() ? std::string("No release of OGBox was found.") : st.error);
			}
			updateWanted = updateByHand = rollbackWanted = false;
			break;
		case PS5Update::State::Installed:
			/* 1.0.4: gone back (RollBack, on its thread): OGBox closes as after an update */
			if (rollbackWanted) {
				pshakux_log("update: gone back to %s; OGBox closes", st.name.c_str());
				openPopup("OGBox went back to " + st.name, "The version before the last update is in place. OGBox will now "
					"close: start it again from the home screen.", { "Close OGBox" }, [this](int) {
						leaveAfterWrites("OGBox closes", [this]() {
							prefs.flush();
							quit = true;
						});
					});
				rollbackWanted = false;
			}
			break;
		case PS5Update::State::Ready:
			if (updateWanted) {
				if (PS5Update::Install()) {
					pshakux_log("update: installed; OGBox closes");
					openPopup("OGBox was updated", "The update is installed. OGBox will now close: start it again "
						"from the home screen.", { "Close OGBox" }, [this](int) {
							leaveAfterWrites("OGBox closes", [this]() {
								prefs.flush();   // settings not yet written (as every other way out)
								quit = true;
							});
						});
				} else {
					openPopup("The update was not installed", PS5Update::GetStatus().error + "\nOGBox is as it was.",
						{ "OK" }, nullptr);
				}
				updateWanted = false;
			}
			break;
		default:
			break;
		}
	}

	/* 1.0.4: OGBox stopped unexpectedly last time (ps5_crash.cpp): said once, on the game list, with nothing
	 * else open */
	void crashTick()
	{
		if (crashNotice.empty() || screen != Screen::Library || pop.open || gp.open || !startPath.empty()) {
			return;
		}
		pshakux_log("ogbox: the crash of the last time is said");
		openPopup("OGBox stopped unexpectedly", crashNotice, { "OK" }, nullptr);
		crashNotice.clear();
	}

	/* 1.0.2: the game fixes fetched at start: which games got fixes, once, when no other popup is up */
	bool fixesReady{ false };
	ogbox::fixes::Report fixesReport;
	void fixesTick()
	{
		if (!fixesReady) {
			fixesReady = ogbox::fixes::Poll(fixesReport);
			if (!fixesReady) {
				return;
			}
			if (fixesReport.fixed.empty()) {
				fixesReady = false;
				fixesReport = {};
				return;
			}
		}
		if (pop.open) {
			return;
		}
		/* one line a game, by its name in the game database (its title ID without one) */
		std::vector<std::pair<std::string, std::string>> games;
		for (const ogbox::fixes::Fixed &f : fixesReport.fixed) {
			const ogbox::DiscRecord *rec = f.titleId ? ogbox::GameDb::get().byTitle(f.titleId, std::string(), 0) : nullptr;
			std::string name = rec && !rec->name.empty() ? ogbox::shortName(rec->name) : f.key;
			std::string what;
			for (const std::string &w : f.what) {
				what += (what.empty() ? "" : ", ") + w;
			}
			bool merged = false;
			for (auto &g : games) {
				if (g.first == name) {
					g.second += ", " + what;
					merged = true;
				}
			}
			if (!merged) {
				games.emplace_back(name, what);
			}
		}
		std::string text;
		for (size_t i = 0; i < games.size() && i < 12; i++) {
			text += "\xE2\x80\xA2 " + games[i].first + ": " + games[i].second + "\n";
		}
		if (games.size() > 12) {
			text += "and " + std::to_string(games.size() - 12) + " more games\n";
		}
		pshakux_log("fixes: the notice: %zu games", games.size());
		openPopup("Game fixes downloaded", text + "They apply the next time each game starts.", { "OK" }, nullptr);
		fixesReady = false;
		fixesReport = {};
	}

	/* 1.0.3: "Download cheats" (Settings > Updates): xbased's trainers into the data folder's trainers,
	 * on a thread of its own; how far it is in a toast, what it did at the end; then the trainers are
	 * read again (the Mods screens show them) */
	bool cheatsAsked{ false }, cheatsRescan{ false }, cheatsRecount{ false };
	/* 1.0.4: the title IDs of the player's games, from what OGBox knows already (no disc read again, no
	 * folder listed for it): the certificates read this run (coverTitles, the selection's details, the
	 * game's page), Redump's record of each disc file name the game list listed this run or played
	 * (listedGames, played.txt; a name Redump hasn't adds nothing), and the Xbox hard disk's save folders
	 * (UDATA, TDATA: one folder each game that saved). Kept 3 seconds: the settings row counts them. */
	std::set<std::string> listedGames;   // the disc files' names the list showed this run
	std::set<std::string> yourCheatTitles;
	double yourCheatTitlesAt{ -10.0 };
	unsigned yourFromCert{ 0 }, yourFromName{ 0 }, yourFromHdd{ 0 };
	const std::set<std::string> &yourTitles()
	{
		const double t = now_seconds();
		if (t - yourCheatTitlesAt < 3.0) {
			return yourCheatTitles;
		}
		yourCheatTitlesAt = t;
		std::set<std::string> ids;
		const auto add = [&ids](uint32_t id, unsigned &from) {
			char text[16];
			std::snprintf(text, sizeof(text), "%08X", static_cast<unsigned>(id));
			if (id && ids.insert(text).second) {
				from++;
			}
		};
		yourFromCert = yourFromName = yourFromHdd = 0;
		for (const auto &kv : coverTitles) {
			add(kv.second.titleId, yourFromCert);
		}
		if (gp.info.ok) {
			add(gp.info.title_id, yourFromCert);
		}
		if (details) {
			std::lock_guard<std::mutex> lock(details->mutex);
			if (details->done && details->info.ok) {
				add(details->info.title_id, yourFromCert);
			}
		}
		std::set<std::string> names = listedGames;
		for (const LibraryEntry &e : entries) {
			if (e.kind == LibraryEntry::Image) {
				names.insert(e.name);
			}
		}
		for (const auto &played : ogbox::recentlyPlayed(1000)) {
			names.insert(baseName(played.second));
		}
		for (const std::string &name : names) {
			if (const ogbox::DiscRecord *rec = ogbox::GameDb::get().byFileName(name)) {
				add(rec->titleId, yourFromName);
			}
		}
		const std::string hdd = (boot.hdd.empty() ? ogbox::storagePath("hdd") : boot.hdd) + "/Partition1/";
		for (const char *area : { "UDATA", "TDATA", "udata", "tdata" }) {
			if (DIR *d = opendir((hdd + area).c_str())) {
				while (struct dirent *de = readdir(d)) {
					const std::string n = de->d_name;
					uint32_t id = 0;
					if (n.size() == 8 && n.find_first_not_of("0123456789abcdefABCDEF") == std::string::npos &&
						(id = static_cast<uint32_t>(std::strtoul(n.c_str(), nullptr, 16))) < 0xFFFE0000u) {
						add(id, yourFromHdd);   // (not the dashboard's own, FFFE0000 and up)
					}
				}
				closedir(d);
			}
		}
		if (ids != yourCheatTitles) {
			pshakux_log("cheats: %zu of your games known: %u by a certificate read, %u by a file name in Redump's list, %u by "
				"saves on the Xbox hard disk", ids.size(), yourFromCert, yourFromName, yourFromHdd);
		}
		yourCheatTitles = std::move(ids);
		return yourCheatTitles;
	}

	/* mine: only the player's games' (yourTitles), else every game's */
	void downloadCheats(bool mine)
	{
		unsigned done = 0, total = 0;
		if (cheatsAsked || ogbox::fixes::CheatsRunning(done, total)) {
			showToast("The cheats are being downloaded already.");
			return;
		}
		yourCheatTitlesAt = -10.0;   // (counted again now)
		const std::set<std::string> titles = mine ? yourTitles() : std::set<std::string>();
		if (mine && titles.empty()) {
			showToast("No games found yet: open the folders with your games first, or download all cheats.");
			return;
		}
		OGBoxUpdate::Start();   // (curl's set-up, once)
		const std::string trainers = ogbox::storagePath("trainers");
		mkdir(trainers.c_str(), 0777);
		if (!ogbox::fixes::StartCheats(std::string(pshakux_title_dir()) + "/gamedata/cheats-xbased.txt", trainers, titles)) {
			return;
		}
		cheatsAsked = true;
		pshakux_log("cheats: the download was asked for (%s), into %s",
			mine ? (std::to_string(titles.size()) + " games").c_str() : "every game", trainers.c_str());
		showToast(mine ? "Downloading the cheats for your games..." : "Downloading the cheats from xbased's repository...");
	}

	/* 1.0.4: a game's page (or its Mods screen) with no cheats folder in the data folder's trainers: that
	 * game's from xbased, quietly, once a game a run; the trainers read again when one came (no network:
	 * nothing said, the log has it) */
	std::set<uint32_t> gameCheatsTried;
	unsigned gameCheatsSeen{ 0 };
	void fetchGameCheats(uint32_t titleId)
	{
		if (!titleId || !library || !gameCheatsTried.insert(titleId).second) {
			return;
		}
		char id[16];
		std::snprintf(id, sizeof(id), "%08X", static_cast<unsigned>(titleId));
		const std::string trainers = ogbox::storagePath("trainers");
		if (isFolder(trainers + "/" + id)) {
			return;
		}
		OGBoxUpdate::Start();
		mkdir(trainers.c_str(), 0777);
		pshakux_log("cheats: %s has no cheats folder: its cheats looked for", id);
		ogbox::fixes::StartGameCheats(std::string(pshakux_title_dir()) + "/gamedata/cheats-xbased.txt", trainers, id);
	}

	std::string cheatsLine() const
	{
		unsigned done = 0, total = 0;
		if (ogbox::fixes::CheatsRunning(done, total)) {
			return total ? "downloading " + std::to_string(done) + " of " + std::to_string(total) : std::string("downloading");
		}
		return "xbased's trainers";
	}

	/* 1.0.4: the row "for your games": how many were found */
	std::string yourCheatsLine()
	{
		unsigned done = 0, total = 0;
		if (ogbox::fixes::CheatsRunning(done, total)) {
			return cheatsLine();
		}
		const size_t n = yourTitles().size();
		return n ? std::to_string(n) + (n == 1 ? " game found" : " games found") : std::string("no games found yet");
	}

	void cheatsTick()
	{
		if (ogbox::fixes::GameCheatsFetched() != gameCheatsSeen) {
			gameCheatsSeen = ogbox::fixes::GameCheatsFetched();
			cheatsRescan = true;   // (1.0.4: a game's page's own: its list and count shown again)
			cheatsRecount = true;
		}
		if (cheatsRescan && ogbox_trainers_state(nullptr, nullptr) != 1) {
			cheatsRescan = false;
			scanTrainers();   // (not while a scan runs: it would be skipped)
		} else if (cheatsRecount && !cheatsRescan && ogbox_trainers_state(nullptr, nullptr) == 2) {
			cheatsRecount = false;
			refreshDetailCounts();   // (the game's page's trainers count)
		}
		if (!cheatsAsked) {
			return;
		}
		unsigned done = 0, total = 0;
		if (ogbox::fixes::CheatsRunning(done, total)) {
			if (total) {
				toast = "Downloading cheats: " + std::to_string(done) + " of " + std::to_string(total);   // kept up while it lasts
				toastUntil = now_seconds() + 1.0;
			}
			return;
		}
		ogbox::fixes::CheatsReport r;
		if (!ogbox::fixes::PollCheats(r)) {
			return;
		}
		cheatsAsked = false;
		std::string text = std::to_string(r.fetched) + " downloaded, " + std::to_string(r.present) + " already there";
		if (r.kept) {
			text += ", " + std::to_string(r.kept) + " kept (a file of yours has the name)";
		}
		if (r.failed) {
			text += ", " + std::to_string(r.failed) + " failed";
		}
		text = r.listed || r.ok ? "Cheats: " + text + "." : std::string();
		if (!r.error.empty()) {
			text += (text.empty() ? "" : " ") + r.error;
		}
		if (!text.empty()) {
			showToast(text);
			toastUntil = now_seconds() + 6.0;
		}
		if (r.fetched) {
			cheatsRescan = true;
		}
	}

	/* 1.0.4: Settings > Advanced > Storage write test (platform/ps5_broker.h, a diagnostic): asked for
	 * once more, then on a thread of its own; how far it is in a popup (a toast once that is closed),
	 * what it found at the end. Every number goes into the boot log ("writetest:" lines). */
	bool writeTestAsked{ false }, writeTestShown{ false };
	static constexpr const char *kWriteTest = "Storage write test";
	void askWriteTest()
	{
		if (ogbox::broker::WriteTest::Get().State().running) {
			showToast("The storage write test is running already.");
			return;
		}
		/* 1.0.4: the console's own storage (/data), where the title's writes are held back, or the data
		 * folder when that is elsewhere (a USB drive: the owner's first run measured that one) */
		const std::string root = ogbox::storageRoot();
		const bool elsewhere = root.rfind("/data/", 0) != 0;
		std::vector<std::string> buttons = { "Console storage" };
		if (elsewhere) {
			buttons.push_back("Data folder");
		}
		buttons.push_back("Go back");
		openPopup(kWriteTest, std::string("It takes about 10 minutes, and writes and then deletes about 8 GiB in a writetest folder (it "
			"needs 10 GiB free there): Console storage is /data/ogbox/writetest") +
			(elsewhere ? ", Data folder is " + root + "/writetest" : std::string()) +
			". For part of it OGBox sends a helper of its own to the payload loader (port 9021). Stay in the menus while it runs: "
			"starting a game ends it. Every number goes into the boot log (ogbox-boot.log in OGBox's folder).", buttons,
			[this, elsewhere, root](int i) {
				if (i == 0) {
					startWriteTest("/data/ogbox/writetest");
				} else if (elsewhere && i == 1) {
					startWriteTest(root + "/writetest");
				}
			});
	}
	void startWriteTest(const std::string &dir)
	{
		const std::string elf = std::string(pshakux_title_dir()) + "/write-broker.elf";
		const ogbox::broker::Connector connect = [elf](std::string &why) { return ogbox::broker::Launch(elf, why); };
		const ogbox::broker::Log log = [](const std::string &line) { pshakux_log("%s", line.c_str()); };
		if (!ogbox::broker::WriteTest::Get().Start(dir, connect, ogbox::broker::Plan{}, log)) {
			showToast("The storage write test is running already.");
			return;
		}
		pshakux_log("writetest: asked for (Settings > Advanced): in %s, the broker %s", dir.c_str(), elf.c_str());
		writeTestAsked = writeTestShown = true;
		openPopup(kWriteTest, writeTestText(ogbox::broker::WriteTest::Get().State()), { "Hide (it goes on)" },
			[this](int) { writeTestShown = false; });
	}
	static std::string writeTestText(const ogbox::broker::WriteTest::Progress &s)
	{
		char took[64];
		std::snprintf(took, sizeof(took), "%.0f s of about 10 minutes", s.seconds);
		return s.phase + (s.detail.empty() ? std::string() : "\n" + s.detail) + "\n\n" + took;
	}
	std::string writeTestLine() const
	{
		const ogbox::broker::WriteTest::Progress s = ogbox::broker::WriteTest::Get().State();
		return s.running ? "running: " + s.phase : std::string("about 10 minutes");
	}
	void writeTestTick()
	{
		if (!writeTestAsked) {
			return;
		}
		const ogbox::broker::WriteTest::Progress s = ogbox::broker::WriteTest::Get().State();
		const bool ours = writeTestShown && pop.open && pop.title == kWriteTest;
		if (s.running) {
			if (ours) {
				pop.text = writeTestText(s);
			} else {
				toast = "Storage write test: " + s.phase;   // kept up while it lasts
				toastUntil = now_seconds() + 1.0;
			}
			return;
		}
		if (!s.done || (pop.open && !ours)) {
			return;   // (another popup first)
		}
		writeTestAsked = writeTestShown = false;
		pop.open = false;
		openPopup(s.ok ? "Storage write test: done" : "Storage write test: stopped", s.summary +
			"\nThe numbers are in the boot log (ogbox-boot.log, the \"writetest:\" lines).", { "OK" }, nullptr);
	}

	void showToast(const std::string &text)
	{
		toast = text;
		toastUntil = now_seconds() + 2.5;
	}

	/* Each frame in a game: the quick menu's button, and the menu's own when it is open. */
	void gameMenuControls()
	{
		const uint32_t pressed = menuPad.pressed, held = menuPad.held;
		const double now = now_seconds();
		const bool holdMode = prefs.global("quick_menu") == "options_hold";
		if (qm.open) {
			refreshApply();   // (Game Settings' "put back" and "reset section" change values without afterGameChange)
		}
		/* a save under way: its end */
		if (!qm.busy.empty() && qm.result && qm.result->load() != 0) {
			const bool ok = qm.result->load() == 1;
			const int slot = qm.busySlot;
			qm.busy.clear();
			qm.result.reset();   // (taken: a later "Loading" or "Restarting" is not this save's end again)
			if (qm.after == Quick::After::Apply) {
				if (ok) {
					quickLoad(qm.applyPath, true);
				} else {
					showToast("Not applied (" + *qm.why + "): restart the game to apply the changes");
				}
				return;
			}
			if (qm.after == Quick::After::Library) {
				if (!ok) {
					/* 1.0.4: said, and asked: it went back to the list as if it had saved */
					pshakux_log("quick menu: the state wasn't saved (%s)", qm.why->c_str());
					openPopup("Not saved", "Where you are couldn't be saved (" + *qm.why + "). Quit without saving?",
						{ "Quit without saving", "Go back" }, [this](int i) {
							if (i == 0) {
								qm.busy = "Back to the game list";
								relaunchToLibrary();
							}
						});
					return;
				}
				relaunchToLibrary();
				return;
			}
			if (ok) {
				quickClose();
			}
			/* (after the close, whose own word on waiting settings took this one's place) */
			showToast(ok ? (slot == ogbox::kQuitSlot ? std::string("Saved where you are") : "Saved to slot " + std::to_string(slot))
				: "Not saved: " + *qm.why);
		}
		if (!qm.pendingLoad.empty()) {
			const std::string path = qm.pendingLoad;
			qm.pendingLoad.clear();
			quickLoad(path);
			return;
		}
		if (qm.pendingRestart) {
			qm.pendingRestart = false;
			quickRestart();
			return;
		}
		/* 1.0.4: with Insignia no quick menu (it pauses the game, and the others online don't wait): OPTIONS is
		 * the Xbox's Start at once, and held a second and a half it goes back to the game list */
		if (runOnline && !qm.open && qm.sub == Quick::Sub::None) {
			if (pop.open) {
				popupInput(navPressed());
				return;
			}
			if ((held & PAD_OPTIONS) && !relaunchAsked) {
				if (qm.optionsSince < 0.0) {
					qm.optionsSince = now;
					qm.liveHint = false;
				} else if (!qm.liveHint && now - qm.optionsSince >= 0.5) {
					qm.liveHint = true;
					showToast("Keep holding OPTIONS to go back to the game list");
				} else if (now - qm.optionsSince >= 1.5) {
					qm.optionsSince = -1.0;
					pshakux_log("ogbox: Xbox Live (Insignia): OPTIONS held: back to the game list");
					showToast("Back to the game list");
					relaunchToLibrary();
				}
			} else {
				qm.optionsSince = -1.0;
			}
			return;
		}
		/* the button that opens it */
		if (!qm.open) {
			const std::string mode = prefs.global("quick_menu");
			if (mode == "combo" || mode == "touch_hold" || mode == "l3r3") {
				/* 0.0.6: a combination (OPTIONS is the Xbox's Start then): L1+L2+R1+R2+OPTIONS at once;
				 * the touch pad held half a second (a tap is Back); L3+R3 let go within a second (held
				 * longer, the screenshot) */
				const uint32_t shoulders = PAD_L1 | PAD_R1 | ogbox::src::l2 | ogbox::src::r2;
				uint32_t h = held;
				if (menuPad.l2 > 0.5f) {
					h |= ogbox::src::l2;
				}
				if (menuPad.r2 > 0.5f) {
					h |= ogbox::src::r2;
				}
				if (mode == "combo") {
					if ((h & shoulders) == shoulders && (pressed & PAD_OPTIONS)) {
						quickOpen();
					}
				} else if (mode == "touch_hold") {
					if (held & PAD_TOUCH_PAD) {
						if (qm.optionsSince < 0.0) {
							qm.optionsSince = now;
						} else if (qm.optionsSince > 0.0 && now - qm.optionsSince >= 0.5) {
							qm.optionsSince = 0.0;
							quickOpen();
						}
					} else {
						qm.optionsSince = -1.0;
					}
				} else {
					const uint32_t sticks = PAD_L3 | PAD_R3;
					if ((held & sticks) == sticks) {
						if (qm.optionsSince < 0.0) {
							qm.optionsSince = now;
						}
					} else {
						if (qm.optionsSince > 0.0 && now - qm.optionsSince < 1.0) {
							quickOpen();
						}
						qm.optionsSince = -1.0;
					}
				}
				return;
			}
			if (holdMode) {
				if (held & PAD_OPTIONS) {
					if (qm.optionsSince < 0.0) {
						qm.optionsSince = now;
					} else if (qm.optionsSince > 0.0 && now - qm.optionsSince >= 0.5) {
						qm.optionsSince = 0.0;   // (used: not a Start on release)
						quickOpen();
					}
				} else {
					if (qm.optionsSince > 0.0) {
						qm.startPulseUntil = now + 0.12;   // a short press: the Xbox's Start
					}
					qm.optionsSince = -1.0;
				}
			} else {
				/* OPTIONS acts when let go, so the press doesn't reach the menu */
				if (pressed & PAD_OPTIONS) {
					qm.optionsSince = now;
				}
				if (!(held & PAD_OPTIONS) && qm.optionsSince > 0.0) {
					qm.optionsSince = -1.0;
					quickOpen();
				}
			}
			return;
		}
		if (!qm.busy.empty()) {
			return;   // saving: no input
		}
		if (kb.isOpen()) {
			keyboardInput(navPressed());
			return;
		}
		if (pop.open) {
			popupInput(navPressed());
			return;
		}
		if (qm.sub == Quick::Sub::Settings) {
			settingsInput(navPressed());   // 0.0.3: CIRCLE from the sections back to the quick menu
			return;
		}
		if (qm.sub == Quick::Sub::Mods) {
			modsInput(navPressed());   // CIRCLE back to the quick menu
			return;
		}
		/* 0.0.7: editing the menu: CIRCLE, TRIANGLE or OPTIONS keep the layout and go back to the menu */
		/* the left stick and a direction held move the cursor too, as in every other menu (navPressed) */
		const uint32_t nav = navPressed();
		if (qm.edit) {
			if (pressed & PAD_OPTIONS) {
				quickEditSave();
				return;
			}
			quickEditInput(nav);
			return;
		}
		/* OPTIONS closes it when pressed in it; CIRCLE too */
		if (pressed & PAD_OPTIONS) {
			qm.optionsDown = true;
		}
		if ((qm.optionsDown && !(held & PAD_OPTIONS) && !(pressed & PAD_OPTIONS)) || (pressed & PAD_CIRCLE)) {
			qm.optionsDown = false;
			quickClose();
			return;
		}
		if (pressed & PAD_TRIANGLE) {
			quickEditOpen();
			return;
		}
		const std::vector<QuickEntry> entries = quickEntries();
		const int count = static_cast<int>(entries.size());
		qm.sel = std::max(0, std::min(qm.sel, count - 1));
		if (nav & PAD_UP) {
			qm.sel = (qm.sel + count - 1) % count;
		}
		if (nav & PAD_DOWN) {
			qm.sel = (qm.sel + 1) % count;
		}
		const QuickEntry &entry = entries[static_cast<size_t>(qm.sel)];
		const int action = entry.action;
		if (entry.opt) {
			if (nav & PAD_LEFT) {
				quickStepOption(*entry.opt, -1);
			} else if (nav & (PAD_RIGHT | PAD_CROSS)) {
				quickStepOption(*entry.opt, 1);
			}
			return;
		}
		if (action == QR_SAVE || action == QR_LOAD) {
			if (nav & PAD_LEFT) {
				qm.slot = qm.slot <= 1 ? ogbox::kStateSlots : qm.slot - 1;
			}
			if (nav & PAD_RIGHT) {
				qm.slot = qm.slot >= ogbox::kStateSlots ? 1 : qm.slot + 1;
			}
		}
		if (!(pressed & PAD_CROSS)) {
			return;
		}
		switch (action) {
		case QR_APPLY:
			quickApply();
			break;
		case QR_SAVELOG:   // 0.0.7: the log kept in memory, into ogbox-boot.log
			showToast(pshakux_log_keep("asked for in the quick menu") ? "The log is saved: ogbox-boot.log in OGBox's folder"
			                                                          : "The log is already being written: ogbox-boot.log");
			break;
		case QR_RESUME:
			quickClose();
			break;
		case QR_TEST:
		case QR_SERVICE:
			quickClose();   // the press comes as the game goes on, so the game sees it
			pshx_core_cabinet_press(action == QR_SERVICE ? 1 : 0);
			break;
		case QR_SAVE:
			if (runKey.empty()) {
				showToast(kNoTitleId);
			}
			quickSave(qm.slot, Quick::After::Resume);
			break;
		case QR_LOAD: {
			const ogbox::StateSlot st = ogbox::stateSlot(runKey, qm.slot);
			if (st.used) {
				qm.pendingLoad = st.path;
				qm.busy = "Loading slot " + std::to_string(qm.slot);
			} else {
				showToast("Slot " + std::to_string(qm.slot) + " is empty: LEFT and RIGHT choose another.");
			}
			break;
		}
		case QR_SETTINGS:
			if (runKey.empty()) {
				showToast(kNoTitleId);
			}
			if (!runKey.empty()) {
				openSettings(runKey, boot.image == "none" ? std::string("Xbox dashboard") : ogbox::shortName(baseName(boot.image)));
				qm.sub = Quick::Sub::Settings;
			}
			break;
		case QR_MODS:
			if (runKey.empty()) {
				showToast(kNoTitleId);
			} else if (insigniaOn(runKey)) {
				insigniaRefusal();   // 1.0.4
			} else {
				openMods(runKey, boot.image == "none" ? std::string("Xbox dashboard")
					: ogbox::shortName(baseName(boot.image)));   // (not the disc: the game reads it)
				qm.sub = Quick::Sub::Mods;
			}
			break;
		case QR_DRAWLOG:
			/* 0.0.2: for a problem report: what the GPU draws a few seconds after the game goes on
			 * (time to bring the problem on screen) goes into the boot log */
			pshx_core_drawlog(kDrawLogDraws, kDrawLogDelayMs);
			pshakux_log("quick menu: %d of the GPU's draws go into this log, from %u s after the game goes on "
			            "(a problem report)", kDrawLogDraws, kDrawLogDelayMs / 1000);
			quickClose();
			break;
		case QR_RESTART:
			/* asked as Quit is (it was "press again" within 4 s, a third way beside Quit's question and Apply's
			 * none); opens on "Go back", as every question whose answer can't be undone */
			openPopup("Restart the game", "The game starts again from its beginning. What it hasn't saved is lost." +
				std::string(qm.applyPending ? " The changed settings apply." : ""), { "Restart", "Go back" }, [this](int i) {
					if (i == 0) {
						qm.pendingRestart = true;
						qm.busy = "Restarting";
					}
				}, 1);
			break;
		case QR_QUIT:
			openPopup("Quit the game", "Save where you are, to go on from there next time?",
				{ "Quit, and save where I am", "Quit without saving", "Go back" }, [this](int i) {
					if (i == 0 && runKey.empty()) {
						/* no title ID to keep a state under (Save State is greyed out for it too) */
						showToast("Not saved: this game has no title ID to keep a state under. Quit without saving, or go back.");
					} else if (i == 0) {
						quickSave(ogbox::kQuitSlot, Quick::After::Library);
					} else if (i == 1) {
						qm.busy = "Back to the game list";
						relaunchToLibrary();
					}
				});
			break;
		}
	}

	/* The menu: a panel from the right over the dimmed game, the state slot's card beside it. */
	void drawQuickMenu()
	{
		ui::QuickView v;
		v.title = boot.image == "none" ? std::string("Xbox dashboard") : ogbox::shortName(baseName(boot.image));
		v.sub = runKey;
		{
			LibraryEntry fake{ LibraryEntry::Image, baseName(boot.image), boot.image, 0, std::string() };
			v.cover = uiCover(coverNames(fake));
		}
		const ogbox::StateSlot slot = ogbox::stateSlot(runKey, qm.slot);
		const std::vector<const ogbox::Option *> waiting = quickWaiting();
		const std::string slotText = "\xE2\x86\x90 slot " + std::to_string(qm.slot) + " \xE2\x86\x92";
		struct RowText {
			const char *key;
			std::string text, note;
			ui::Icon icon;
			bool dim;
		};
		const RowText rows[QR_COUNT] = {
			{ "resume", "Resume", "", ui::Icon::Play, false },
			{ "save", "Save State", slotText, ui::Icon::Save, runKey.empty() },
			{ "load", "Load State", slot.used ? slotText : "\xE2\x86\x90 slot " + std::to_string(qm.slot) + " is empty \xE2\x86\x92",
				ui::Icon::Load, !slot.used },
			{ "settings", "Game Settings", "", ui::Icon::Gear, runKey.empty() },
			{ "mods", "Game Patches", "next start", ui::Icon::Puzzle, runKey.empty() },
			{ "drawlog", "Log What the GPU Draws", "debugging only", ui::Icon::Info, false },
			{ "restart", "Restart the Game", "", ui::Icon::Restart, false },
			{ "quit", "Quit the Game", "", ui::Icon::Power, false },
			{ "savelog", "Save the Log", pshakux_log_in_memory() ? "for a problem report" : "being written", ui::Icon::Info, false },
		};
		/* 0.0.7: TRIANGLE: every entry, shown or not, to choose them and their order */
		auto entryRow = [&](const QuickEntry &e) {
			ui::ListRow r;
			r.key = e.id;
			if (e.action == QR_APPLY) {
				/* what waits, by name, and what the row does: where the game is is kept */
				r.title = waiting.size() > 1 ? "Apply " + std::to_string(waiting.size()) + " Changes Now" : "Apply Change Now";
				r.sub = waitingNames(waiting);
				r.right = "continues from here";
				r.icon = ui::Icon::Restart;
				r.accent = true;
			} else if (e.action == QR_TEST || e.action == QR_SERVICE) {
				r.title = e.action == QR_TEST ? "Press Test" : "Press Service";
				r.sub = e.action == QR_TEST ? "the cabinet's Test button: the arcade's setup menu" : "the cabinet's Service button";
				r.right = "resumes";
				r.icon = ui::Icon::Gear;
			} else if (e.opt) {
				r.title = e.opt->label;
				r.icon = ui::Icon::Gear;
				r.right = "\xE2\x86\x90 " + ogbox::Settings::label(*e.opt, prefs.value(e.opt->key)) + " \xE2\x86\x92";
				if (waitsForRestart(*e.opt)) {
					r.dot = ui::P().warn;   // its value waits for the game's next start (the Apply row names it)
				}
			} else if (e.action >= 0 && e.action < QR_COUNT) {
				const RowText &rt = rows[e.action];
				r.title = rt.text;
				r.right = rt.note;
				r.icon = rt.icon;
				r.dim = rt.dim;
				r.danger = e.action == QR_QUIT;
			}
			return r;
		};
		int action = -1;
		if (qm.edit) {
			v.status = "Editing the menu";
			for (const auto &it : qm.editList) {
				ui::ListRow r = entryRow(quickEntry(it.first));
				r.right.clear();
				r.danger = false;
				r.dim = false;
				r.accent = false;
				r.dot = 0;
				r.sub.clear();
				if (it.first == "apply") {
					continue;
				}
				r.toggle = it.second ? 1 : 0;
				if (it.first == "resume" || it.first == "quit") {
					r.right = "always shown";
					r.toggle = -1;
				}
				v.rows.push_back(r);
			}
			v.sel = std::max(0, std::min(qm.sel, static_cast<int>(v.rows.size()) - 1));
		} else {
			const std::vector<QuickEntry> entries = quickEntries();
			for (const QuickEntry &e : entries) {
				v.rows.push_back(entryRow(e));
			}
			v.sel = std::max(0, std::min(qm.sel, static_cast<int>(v.rows.size()) - 1));
			action = entries.empty() ? -1 : entries[static_cast<size_t>(v.sel)].action;
			if (!waiting.empty()) {
				v.status = waiting.size() == 1 ? "Paused \xC2\xB7 1 change waits" : "Paused \xC2\xB7 " + std::to_string(waiting.size()) + " changes wait";
			}
		}
		// the slot's card, beside the panel, for the state rows
		if (action == QR_SAVE || action == QR_LOAD) {
			const ogbox::StateSlot &st = slot;
			v.showSlot = true;
			if (st.used) {
				float tw = 0.0f, th = 0.0f;
				const ImTextureID img = fileImage(st.thumb, st.thumb + "#" + std::to_string(st.mtime), &tw, &th);
				if (img && tw > 0.0f && th > 0.0f) {
					v.slot.picture = ui::Tex{ img, tw, th };
				}
			}
			v.slot.pictureEmpty = st.used ? "(no picture)" : "Empty slot";
			v.slot.title = "Slot " + std::to_string(st.slot);
			v.slot.text = st.used ? "Saved " + ogbox::dateText(st.mtime) : std::string(action == QR_SAVE ? "Saving here keeps where you are now." : "");
		}
		v.busy = qm.busy;
		if (qm.edit) {
			v.footer = { { "X", "Show / hide" }, { "LR", "Move up / down" }, { "S", "Default order" }, { "T", "Done" } };
		} else {
			const bool optRow = !v.rows.empty() && v.rows[static_cast<size_t>(v.sel)].key.rfind("opt:", 0) == 0;
			v.footer = { { "X", "Choose" } };
			if (action == QR_SAVE || action == QR_LOAD) {
				v.footer.push_back({ "LR", "Slot" });
			} else if (optRow) {
				v.footer = { { "LR", "Change" } };
			}
			v.footer.push_back({ "T", "Edit menu" });
			v.footer.push_back({ "O", "Resume" });
		}
		const float appear = ui::appearing(static_cast<float>(std::min(1.0, (now_seconds() - qm.openedAt) / 0.18)));
		ImDrawList *dl = beginUiScreen("##quick", Ground::None);
		ui::drawQuickMenu(dl, ImVec2(static_cast<float>(width), static_cast<float>(height)), v, appear);
		endUiScreen();
	}

	/* ---- 0.1.53: a list of choices over the screen (confirmations, places, actions) ---------- */

	/* first: the choice chosen when it opens (1.0.4: "Go back" for one that can't be undone, as the choices
	 * read the same way everywhere: what it does first, "Go back" last) */
	void openPopup(const std::string &title, const std::string &text, const std::vector<std::string> &items,
		std::function<void(int)> pick, int first = 0)
	{
		pop.open = true;
		pop.title = title;
		pop.text = text;
		pop.items = items;
		pop.sel = std::max(0, std::min(first, static_cast<int>(items.size()) - 1));
		pop.pick = std::move(pick);
	}

	void popupInput(uint32_t pressed)
	{
		const int n = static_cast<int>(pop.items.size());
		if (pressed & PAD_UP) {
			pop.sel = (pop.sel + n - 1) % std::max(1, n);
		}
		if (pressed & PAD_DOWN) {
			pop.sel = (pop.sel + 1) % std::max(1, n);
		}
		if (pressed & (PAD_CROSS | PAD_CIRCLE)) {
			const int chosen = (pressed & PAD_CROSS) ? pop.sel : -1;
			pop.open = false;
			auto pick = std::move(pop.pick);
			pop.pick = nullptr;
			if (pick) {
				pick(chosen);
			}
		}
	}

	/* ---- 0.1.53: the game page (TRIANGLE on a disc) ---------------------------------------------
	 * A fixed panel in the middle of the screen, as PSFlyCast's and Crux2's: the cover, what is known
	 * of the disc, and Play, Load state, Game settings, Mods/patches/cheats and Saves along the foot,
	 * LEFT and RIGHT between them. It has the controller alone while it is open (the list stays where
	 * it was), and it is the game's whose page it is, not the list's selection. */


	void openGamePage(const LibraryEntry &e)
	{
		gp = GamePage{};
		gp.open = true;
		gp.path = e.path;
		gp.title = ogbox::shortName(e.name);
		gp.since = now_seconds();
		pshakux_log("library: the game page of %s", e.path.c_str());
	}

	/* Back from a screen the page opened: the page again. */
	void reopenGamePage()
	{
		if (gp.returnTo) {
			gp.returnTo = false;
			gp.open = true;
			gp.since = now_seconds();
			gp.savesKnown.clear();   // (saves brought in or deleted there: "Saves" or "Import Saves" looked at again)
			gp.insigniaKey = "-";    // 1.0.4: (its settings may have changed Insignia)
			gp.langKey = "-";
			heroLiveKey.clear();
			refreshDetailCounts();   // (and its own settings and patches on: Crux2 37502c4's "looks up again")
		}
	}

	/* The page's disc details, from the selection's reading when it is this disc's. */
	void gamePageInfo()
	{
		if (gp.info.ok || gp.path.empty()) {
			return;
		}
		/* 0.0.3: the page's own reading when the list's isn't this disc's (the page opened before the
		 * selection had rested, or while a folder was being listed: "reading..." stayed until the page
		 * was opened again), and again when a read failed (a share's hiccup), three times */
		if (!details || detailsPath != gp.path) {
			if (!listing) {
				startDetails(gp.path);
			}
			return;
		}
		bool failed = false;
		{
			std::lock_guard<std::mutex> lock(details->mutex);
			if (details->done) {
				gp.info = details->info;
				failed = !details->info.ok;
			}
		}
		if (gp.info.ok) {
			fetchGameCheats(gp.info.title_id);   // 1.0.4: its cheats, when it has none yet
		}
		if (failed && gp.readTries < 3 && now_seconds() - detailsSince > 1.5) {
			gp.readTries++;
			pshakux_log("library: %s's details unread: reading again (%d)", gp.path.c_str(), gp.readTries);
			startDetails(gp.path);
		}
	}

	std::vector<int> usedStateSlots(const std::string &key) const
	{
		std::vector<int> out;
		for (int i = 0; i <= ogbox::kStateSlots; i++) {
			if (ogbox::stateSlot(key, i).used) {
				out.push_back(i);
			}
		}
		std::sort(out.begin(), out.end(), [&](int a, int b) {
			return ogbox::stateSlot(key, a).mtime > ogbox::stateSlot(key, b).mtime;
		});
		return out;
	}

	/* ---- 0.0.8: the saves kept in sync with a share or a USB drive (ogbox_saves.h) ------------------
	 * The settings' save_sync (on or off) and save_sync_place (a place's path: the hard disk manager
	 * chooses it); a sync at each start into the game list, and the hard disk manager's Sync now. */
	struct SyncNews {
		std::mutex mutex;
		bool ready{ false }, quiet{ true };
		ogbox::SyncOutcome outcome;
	};
	std::shared_ptr<SyncNews> syncNews = std::make_shared<SyncNews>();
	/* 1.0.3: a listing of the place's saves or a deletion there, done (on the job's thread) */
	struct PlaceNews {
		std::mutex mutex;
		bool scanned{ false }, deleted{ false };
		ogbox::PlaceSaves saves;
		ogbox::DeletionOutcome deletion;
	};
	std::shared_ptr<PlaceNews> placeNews = std::make_shared<PlaceNews>();

	ogbox::SyncPlace syncPlace() const
	{
		const std::string path = prefs.global("save_sync_place");
		const std::string name = ogbox::syncPlaceName(path);
		return { name.empty() ? baseName(path) : name, path };
	}

	bool syncOn() const
	{
		return prefs.global("save_sync") == "1" && !prefs.global("save_sync_place").empty();
	}

	/* quiet: a toast only when saves were copied or something went wrong */
	void startSync(bool quiet)
	{
		if (!syncOn()) {
			if (!quiet) {
				showToast("Choose where the saves are kept in sync first (Keep saves in sync with...).");
			}
			return;
		}
		if (hddJob) {   // 1.0.4: not beside a copy or deletion of the hard disk screen's (hddRun)
			pshakux_log("save sync: not started (the hard disk screen's \"%s\" is under way)", hddJobWhat.c_str());
			if (!quiet) {
				showToast("Saves are being copied or deleted: sync them once that is done.");
			}
			return;
		}
		const ogbox::SyncPlace place = syncPlace();
		auto news = syncNews;
		const bool started = ogbox::startSaveSync(boot.hdd, place, [news, quiet](const ogbox::SyncOutcome &o) {
			std::lock_guard<std::mutex> lock(news->mutex);
			news->ready = true;
			news->quiet = quiet;
			news->outcome = o;
		});
		/* 1.0.3: refused while the data folder is moved: said so (it said a sync was under way) */
		const bool moving = !started && ogbox::StorageMove::get().progress().running;
		pshakux_log("save sync: %s with %s (%s)", started ? "started" : moving ? "not started (the data folder is being moved)" :
			"not started (one is under way)", place.name.c_str(), place.path.c_str());
		if (!quiet) {
			showToast(started ? "Syncing the saves with " + place.name + "..." :
				moving ? "The data folder is being moved: sync the saves once it is done." : "The saves are being synced already.");
		}
	}

	void saveSyncTick()
	{
		ogbox::SyncOutcome o;
		bool quiet = true;
		{
			std::lock_guard<std::mutex> lock(syncNews->mutex);
			if (!syncNews->ready) {
				return;
			}
			syncNews->ready = false;
			o = syncNews->outcome;
			quiet = syncNews->quiet;
		}
		if (!quiet || !o.listed || o.sent || o.brought || o.failed) {
			showToast(o.summary);
		}
		if (o.brought && screen == Screen::Hdd) {
			hddRescan();
		}
	}

	/* 1.0.3: the place's jobs' news (called each frame, with saveSyncTick) */
	void placeTick()
	{
		bool scanned = false, deleted = false;
		ogbox::PlaceSaves saves;
		ogbox::DeletionOutcome deletion;
		{
			std::lock_guard<std::mutex> lock(placeNews->mutex);
			scanned = placeNews->scanned;
			deleted = placeNews->deleted;
			if (scanned) {
				saves = std::move(placeNews->saves);
			}
			deletion = placeNews->deletion;
			placeNews->scanned = placeNews->deleted = false;
		}
		if (scanned) {
			hdd.placeBusy = false;
			hdd.placeListed = saves.listed;
			hdd.placeTitles = std::move(saves.titles);
			hdd.placeRows.clear();
			for (size_t t = 0; t < hdd.placeTitles.size(); t++) {
				hdd.placeRows.push_back({ static_cast<int>(t), -1 });
				for (size_t i = 0; i < hdd.placeTitles[t].saves.size(); i++) {
					hdd.placeRows.push_back({ static_cast<int>(t), static_cast<int>(i) });
				}
			}
			hdd.selS = std::min(hdd.selS, std::max(0, static_cast<int>(hdd.placeRows.size()) - 1));
			if (hdd.place && hdd.placeRows.empty()) {
				hdd.pane = 0;
			} else if (hdd.place && hdd.selT == HA_PLACE) {
				hdd.pane = 1;   // (as Bring saves in opens its list)
			}
			if (!saves.listed && hdd.place) {
				showToast(hdd.placeName + " did not answer: its saves can't be listed now.");
			}
		}
		if (deleted) {
			hdd.placeBusy = false;
			showToast(deletion.message);
			if (screen == Screen::Hdd) {
				hddRescan();
				if (hdd.place) {
					placeScan();
				}
			}
		}
	}

	/* The saves on the sync place listed again (in the background). */
	void placeScan()
	{
		const ogbox::SyncPlace place = syncPlace();
		auto news = placeNews;
		if (!ogbox::startPlaceScan(boot.hdd, place, [news](const ogbox::PlaceSaves &saves) {
				std::lock_guard<std::mutex> lock(news->mutex);
				news->scanned = true;
				news->saves = saves;
			})) {
			hdd.placeBusy = false;
			showToast("The saves are being synced with " + place.name + ": try again when it is done.");
			return;
		}
		hdd.placeBusy = true;
	}

	/* A save (folder "": a game's saves) deleted on the place, and on the console when here. */
	void placeDelete(const ogbox::SaveDeletion &what)
	{
		const ogbox::SyncPlace place = syncPlace();
		auto news = placeNews;
		if (!ogbox::startSaveDeletion(boot.hdd, place, what, [news](const ogbox::DeletionOutcome &o) {
				std::lock_guard<std::mutex> lock(news->mutex);
				news->deleted = true;
				news->deletion = o;
			})) {
			showToast("The saves are being synced with " + place.name + ": try again when it is done.");
			return;
		}
		hdd.placeBusy = true;
		showToast("Deleting " + what.label + (what.here ? " here and on " : " on ") + place.name + "...");
	}

	/* build IQ: Save textures' place (tex_save_place): "" this console's data folder, else a USB drive's
	 * root (/mnt/usbN; its OGBox folder). The core writes with plain files, so shares are not offered. */
	std::string texPlaceName(const std::string &path) const
	{
		if (path.empty()) {
			return "This console";
		}
		return (path.rfind("/mnt/usb", 0) == 0 ? "USB drive " + path.substr(8) : path) +
			(isMountPoint(path) ? std::string() : std::string(" (not plugged in)"));
	}

	void texPlaceMenu()
	{
		const std::string now = prefs.global("tex_save_place");
		std::vector<std::string> paths{ std::string() };
		for (int i = 0; i < 8; i++) {
			const std::string usb = "/mnt/usb" + std::to_string(i);
			if (isMountPoint(usb) || usb == now) {
				paths.push_back(usb);
			}
		}
		std::vector<std::string> names;
		for (const std::string &p : paths) {
			names.push_back(texPlaceName(p) + (p == now ? "  (now)" : ""));
		}
		const std::string body = "Where Save textures puts them: this console's data folder (textures/<title ID>/dump "
			"for the originals, saved-textures for the improved ones), or the same in a USB drive's OGBox folder, which "
			"spares the console's own storage. If the USB drive chosen is not plugged in when a game starts, nothing is "
			"saved." + std::string(paths.size() == 1 ? " No USB drive is plugged in now." : "");
		openPopup("Textures saved on", body, names, [this, paths](int i) {
			if (i < 0 || i >= static_cast<int>(paths.size())) {
				return;
			}
			const ogbox::Option *o = ogbox::option("tex_save_place");
			if (o) {
				setValue(*o, paths[static_cast<size_t>(i)]);
				pshakux_log("settings: tex_save_place = %s", paths[static_cast<size_t>(i)].c_str());
			}
		});
	}

	/* The hard disk manager's Keep saves in sync with...: a place (a share, a USB drive), Sync now,
	 * or off. */
	void hddSyncMenu()
	{
		const std::vector<ogbox::SyncPlace> places = ogbox::syncPlaces();
		const bool on = syncOn();
		const std::string now = prefs.global("save_sync_place");
		std::vector<std::string> names;
		std::vector<int> what;   // >= 0 a place, -1 Sync now, -2 Off
		if (on) {
			names.push_back("Sync now");
			what.push_back(-1);
		}
		for (size_t i = 0; i < places.size(); i++) {
			names.push_back(places[i].name + (on && places[i].path == now ? "  (now)" : ""));
			what.push_back(static_cast<int>(i));
		}
		if (on) {
			names.push_back("Off: no longer in sync");
			what.push_back(-2);
		}
		const std::string body = (on ? "Now with " + syncPlace().name + " (" + now + "/OGBox/Saves). " : std::string("Off now. ")) +
			"Every console that syncs with the same share has the same saves: when OGBox starts, after each game and with "
			"Sync now. A save changed on both sides: the newer is kept, the other put in OGBox/Saves/.older." +
			(places.empty() ? " No share is set up and no USB drive is plugged in: add a share in Settings, Network." : "");
		openPopup("Keep saves in sync with", body, names, [this, places, what](int i) {
			if (i < 0 || i >= static_cast<int>(what.size())) {
				return;
			}
			if (what[static_cast<size_t>(i)] == -1) {
				startSync(false);
			} else if (what[static_cast<size_t>(i)] == -2) {
				prefs.setGlobal("save_sync", "0");
				prefs.flush();
				showToast("The saves are no longer kept in sync (both sides keep what they have).");
			} else {
				const ogbox::SyncPlace &p = places[static_cast<size_t>(what[static_cast<size_t>(i)])];
				prefs.setGlobal("save_sync_place", p.path);
				prefs.setGlobal("save_sync", "1");
				prefs.flush();
				startSync(false);
			}
		});
	}

	/* ---- 0.1.53: the hard disk manager ----------------------------------------------------------
	 * The games' saves on the emulated Xbox hard disk, by game (Crux2's card manager's layout): copy a
	 * save out to the console's backups or a USB drive, move it there, delete it, bring saves in;
	 * delete a game's own data; empty the cache drives. 1.0.3: while the saves are kept in sync, a
	 * save (or a game's) deleted here and on the place, and the place's saves listed and deleted
	 * there (Saves on <place>), so the next sync doesn't bring them back. */

	enum HddAction { HA_SYNC, HA_PLACE, HA_IMPORT, HA_EXPORT_ALL, HA_CACHES, HA_COUNT };   // 0.0.8: HA_SYNC; 1.0.3: HA_PLACE

	/* 1.0.3: the manager's copies, moves and deletions on a thread of their own (a USB drive's or a
	 * share's copy of every save, the cache drives emptied, took the screen for their whole length):
	 * the screen says how far the job is and takes no button until it is done (as the data folder's
	 * move), then the result as before (hddDone). The job's thread touches nothing of the screen's. */
	struct HddJob {
		std::atomic<int> done{ 0 }, total{ 0 };
		std::atomic<bool> finished{ false };
		bool ok{ true };                      // (these three written by the job before finished)
		std::string yes, why;
		bool newCopies{ false };              // the copies to bring in, listed again after it
		std::vector<ogbox::SaveCopy> copies;
	};
	std::shared_ptr<HddJob> hddJob;
	std::string hddJobWhat;

	void hddRun(const std::string &what, int total, std::function<void(HddJob &)> work)
	{
		if (hddJob) {
			return;
		}
		if (ogbox::saveSyncRunning()) {
			/* 1.0.4: the sync copies the same saves both ways: a copy or deletion beside it could be undone
			 * by it, or copy half a save */
			pshakux_log("hard disk: %s: not started, the save sync is under way", what.c_str());
			showToast("The saves are being synced: try again when that is done.");
			return;
		}
		auto job = std::make_shared<HddJob>();
		job->total = total;
		hddJob = job;
		hddJobWhat = what;
		pshakux_log("hard disk: %s", what.c_str());
		try {
			std::thread([job, work]() {
				pshakux_thread_named("ogbox-hdd");
				work(*job);
				job->finished.store(true);
			}).detach();
		} catch (...) {   // (no thread: the job ends with a reason, the screen not left waiting, the title not ended)
			hddJob.reset();
			hddDone(false, "", "it could not be started");
		}
	}

	/* Each frame: a job's end (its result shown, the hard disk looked at again). */
	void hddJobTick()
	{
		if (!hddJob || !hddJob->finished.load()) {
			return;
		}
		const std::shared_ptr<HddJob> job = std::move(hddJob);
		hddJob.reset();
		if (job->newCopies) {
			hdd.copies = job->copies;
		}
		hddDone(job->ok, job->yes, job->why);
	}

	void openHdd(uint32_t onlyTitle)
	{
		hdd.back = screen == Screen::Hdd ? hdd.back : screen;
		hdd.onlyTitle = onlyTitle;
		hdd.pane = 0;
		hdd.selS = 0;
		hdd.importing = false;
		hdd.place = false;
		hddRescan();
		hdd.selT = HA_COUNT;
		for (size_t i = 0; i < hdd.titles.size(); i++) {
			if (hdd.titles[i].titleId == onlyTitle) {
				hdd.selT = HA_COUNT + static_cast<int>(i);
				hdd.pane = hdd.titles[i].saves.empty() ? 0 : 1;
			}
		}
		if (hdd.titles.empty()) {
			hdd.selT = HA_IMPORT;
		}
		screen = Screen::Hdd;
		screenSince = now_seconds();
		pshakux_log("hard disk: %zu games with saves or data (%s)", hdd.titles.size(), boot.hdd.c_str());
	}

	void hddRescan()
	{
		/* the game chosen stays chosen by its title ID (the list's order is the newest save first, and a
		 * game goes with its last save): gone, the games' pane is chosen again, not the next game's saves */
		const ogbox::HddTitle *was = hddTitle();
		const bool hadTitle = was != nullptr;
		const uint32_t wasId = was ? was->titleId : 0;
		hdd.titles = ogbox::hddScan(boot.hdd);
		hdd.cacheBytes = ogbox::hddCacheBytes(boot.hdd);
		hdd.usedBytes = ogbox::hddUsedBytes(boot.hdd);
		const int rows = HA_COUNT + static_cast<int>(hdd.titles.size());
		if (hadTitle) {
			bool found = false;
			for (size_t i = 0; i < hdd.titles.size() && !found; i++) {
				if (hdd.titles[i].titleId == wasId) {
					hdd.selT = HA_COUNT + static_cast<int>(i);
					found = true;
				}
			}
			if (!found && !hdd.importing && !hdd.place) {
				hdd.pane = 0;
				hdd.selS = 0;
			}
		}
		hdd.selT = std::min(hdd.selT, rows - 1);
		/* the right pane's choice within its list as it is now */
		int right = -1;
		if (hdd.importing) {
			right = 1 + static_cast<int>(hdd.copies.size());
		} else if (!hdd.place) {
			const ogbox::HddTitle *t = hddTitle();
			right = t ? static_cast<int>(t->saves.size()) : 0;
		}
		if (right >= 0) {
			hdd.selS = std::max(0, std::min(hdd.selS, right - 1));
		}
	}

	const ogbox::HddTitle *hddTitle() const
	{
		const int i = hdd.selT - HA_COUNT;
		return i >= 0 && i < static_cast<int>(hdd.titles.size()) ? &hdd.titles[static_cast<size_t>(i)] : nullptr;
	}

	/* A place to copy to (or bring in from), then what. */
	void hddPickPlace(const std::string &title, std::function<void(const ogbox::SavePlace &)> then)
	{
		const std::vector<ogbox::SavePlace> places = ogbox::savePlaces();
		std::vector<std::string> names;
		for (const ogbox::SavePlace &p : places) {
			names.push_back(p.name);
		}
		openPopup(title, "", names, [places, then](int i) {
			if (i >= 0 && i < static_cast<int>(places.size())) {
				then(places[static_cast<size_t>(i)]);
			}
		});
	}

	void hddDone(bool ok, const std::string &yes, const std::string &why)
	{
		showToast(ok ? yes : "Not done: " + why);
		pshakux_log("hard disk: %s%s%s", ok ? yes.c_str() : "failed", ok ? "" : ": ", ok ? "" : why.c_str());
		hddRescan();
	}

	void hddInput(uint32_t pressed)
	{
		hddJobTick();
		if (hddJob) {
			return;   // a copy or a deletion under way: the screen waits for it (its line at the foot)
		}
		if (pressed & PAD_CIRCLE) {
			if (hdd.importing || hdd.place) {
				hdd.importing = false;
				hdd.place = false;
				hdd.pane = 0;
			} else if (hdd.pane == 1) {
				hdd.pane = 0;
			} else {
				screen = hdd.back == Screen::Hdd ? Screen::Library : hdd.back;
				screenSince = now_seconds();
				if (screen == Screen::Library) {
					reopenGamePage();
				}
			}
			return;
		}
		const ogbox::HddTitle *t = hddTitle();
		if (hdd.pane == 0) {
			const int rows = HA_COUNT + static_cast<int>(hdd.titles.size());
			if (pressed & PAD_UP) {
				hdd.selT = (hdd.selT + rows - 1) % rows;
				hdd.selS = 0;
				hdd.place = false;
			}
			if (pressed & PAD_DOWN) {
				hdd.selT = (hdd.selT + 1) % rows;
				hdd.selS = 0;
				hdd.place = false;
			}
			if ((pressed & PAD_RIGHT) && hdd.selT == HA_PLACE && hdd.place && !hdd.placeRows.empty()) {
				hdd.pane = 1;
			}
			if ((pressed & PAD_RIGHT) && t && !t->saves.empty()) {
				hdd.pane = 1;
			}
			if ((pressed & PAD_TRIANGLE) && t) {
				const ogbox::HddTitle title = *t;
				openPopup(title.name, std::to_string(title.saves.size()) + " saves, " + ogbox::bytesText(title.bytes) +
					(title.dataBytes ? "; its own data " + ogbox::bytesText(title.dataBytes) : std::string()),
					{ "Copy all its saves to...", "Delete all its saves", "Delete its own data (its settings and caches)", "Go back" },
					[this, title](int i) {
						if (i == 0) {
							hddPickPlace("Copy to", [this, title](const ogbox::SavePlace &p) {
								hddRun("Copying " + title.name + "'s saves to " + p.name, static_cast<int>(title.saves.size()),
									[title, p](HddJob &job) {
										for (const ogbox::HddSave &s : title.saves) {
											job.ok = ogbox::hddExportSave(title, s, p.path, job.why) && job.ok;
											job.done++;
										}
										job.yes = std::to_string(title.saves.size()) + " saves copied to " + p.name;
									});
							});
						} else if (i == 1 && syncOn()) {
							/* 1.0.3: kept in sync: deleted only here, the place's copies come back at the next sync */
							const std::string place = syncPlace().name;
							openPopup("Delete all its saves?", title.name + ": every save on the hard disk goes. The saves are kept in sync with " +
								place + ": deleted only here, " + place + "'s copies come back at the next sync.",
								{ "Delete here and on " + place, "Delete only here", "Go back" }, [this, title](int j) {
									if (j == 0) {
										ogbox::SaveDeletion d;
										d.idText = title.idText;
										d.label = "all the saves of " + title.name;
										placeDelete(d);
									} else if (j == 1) {
										const std::string root = boot.hdd;
										hddRun("Deleting " + title.name + "'s saves", 0, [title, root](HddJob &job) {
											job.ok = ogbox::hddDeleteTitle(title, true, false, root, job.why);
											job.yes = "Its saves are deleted here";
										});
									}
								}, 2);
						} else if (i == 1 || i == 2) {
							openPopup(i == 1 ? "Delete all its saves?" : "Delete its own data?",
								title.name + (i == 1 ? ": every save on the hard disk goes." : ": its settings and caches go; the game makes them again."),
								{ "Delete", "Go back" }, [this, title, i](int j) {
									if (j == 0) {
										const std::string root = boot.hdd;
										hddRun(i == 1 ? "Deleting " + title.name + "'s saves" : "Deleting " + title.name + "'s own data", 0,
											[title, i, root](HddJob &job) {
												job.ok = ogbox::hddDeleteTitle(title, i == 1, i == 2, root, job.why);
												job.yes = i == 1 ? "Its saves are deleted" : "Its own data is deleted";
											});
									}
								}, 1);
						}
					});
			}
			if (!(pressed & PAD_CROSS)) {
				return;
			}
			if (hdd.selT == HA_SYNC) {
				hddSyncMenu();
			} else if (hdd.selT == HA_PLACE) {
				if (!syncOn()) {
					showToast("Choose where the saves are kept in sync first (Keep saves in sync with...).");
				} else if (hdd.place && !hdd.placeBusy && !hdd.placeRows.empty()) {
					hdd.pane = 1;
				} else if (!hdd.placeBusy) {
					hdd.place = true;
					hdd.placeName = syncPlace().name;
					hdd.placeListed = false;
					hdd.placeTitles.clear();
					hdd.placeRows.clear();
					hdd.selS = 0;
					placeScan();
				}
			} else if (hdd.selT == HA_IMPORT) {
				hddPickPlace("Bring saves in from", [this](const ogbox::SavePlace &p) {
					hdd.copies = ogbox::saveCopiesIn(p.path, boot.hdd);
					hdd.importPlace = p.path;
					hdd.importName = p.name;
					hdd.importing = true;
					hdd.pane = 1;
					hdd.selS = 0;
				});
			} else if (hdd.selT == HA_EXPORT_ALL) {
				hddPickPlace("Copy every save to", [this](const ogbox::SavePlace &p) {
					const std::vector<ogbox::HddTitle> titles = hdd.titles;
					int total = 0;
					for (const ogbox::HddTitle &title : titles) {
						total += static_cast<int>(title.saves.size());
					}
					hddRun("Copying every save to " + p.name, total, [titles, p](HddJob &job) {
						size_t n = 0;
						for (const ogbox::HddTitle &title : titles) {
							for (const ogbox::HddSave &s : title.saves) {
								job.ok = ogbox::hddExportSave(title, s, p.path, job.why) && job.ok;
								n++;
								job.done++;
							}
						}
						job.yes = std::to_string(n) + " saves copied to " + p.name;
					});
				});
			} else if (hdd.selT == HA_CACHES) {
				openPopup("Empty the cache drives?", "X:, Y: and Z: hold what games keep for later (" + ogbox::bytesText(hdd.cacheBytes) +
					"); they fill them again as they need.", { "Empty them", "Go back" }, [this](int i) {
						if (i == 0) {
							const std::string root = boot.hdd;
							hddRun("Emptying the cache drives", 0, [root](HddJob &job) {
								job.ok = ogbox::hddClearCaches(root, job.why);
								job.yes = "The cache drives are empty";
							});
						}
					}, 1);
			} else if (t && !t->saves.empty()) {
				hdd.pane = 1;
			}
			return;
		}
		// the right pane
		if (hdd.place) {
			hddPlaceInput(pressed);
			return;
		}
		if (hdd.importing) {
			const int rows = 1 + static_cast<int>(hdd.copies.size());
			if (pressed & PAD_UP) {
				hdd.selS = (hdd.selS + rows - 1) % rows;
			}
			if (pressed & PAD_DOWN) {
				hdd.selS = (hdd.selS + 1) % rows;
			}
			if (pressed & PAD_LEFT) {
				hdd.importing = false;
				hdd.pane = 0;
			}
			if (!(pressed & PAD_CROSS) || hdd.copies.empty()) {
				return;
			}
			if (hdd.selS == 0) {
				const std::vector<ogbox::SaveCopy> copies = hdd.copies;
				const std::string root = boot.hdd, from = hdd.importPlace;
				int total = 0;
				for (const ogbox::SaveCopy &c : copies) {
					total += c.onDisk ? 0 : 1;
				}
				hddRun("Bringing the saves in from " + hdd.importName, total, [copies, root, from](HddJob &job) {
					size_t n = 0, kept = 0, failed = 0;
					std::string why;
					for (const ogbox::SaveCopy &c : copies) {
						if (c.onDisk) {
							kept++;
							continue;
						}
						if (ogbox::hddImportSave(c, root, false, why)) {
							n++;
						} else {
							failed++;
							pshakux_log("hard disk: %s not brought in: %s", c.path.c_str(), why.c_str());
						}
						job.done++;
					}
					job.copies = ogbox::saveCopiesIn(from, root);
					job.newCopies = true;
					const std::string had = kept ? ", " + std::to_string(kept) + " the hard disk had already" : std::string();
					job.ok = failed == 0;
					job.yes = std::to_string(n) + " saves brought in" + had;
					job.why = std::to_string(failed) + (failed == 1 ? " save" : " saves") + " could not be brought in (" + why + "); " +
						std::to_string(n) + " were" + had;
				});
				return;
			}
			const ogbox::SaveCopy c = hdd.copies[static_cast<size_t>(hdd.selS - 1)];
			const auto bring = [this, c](bool overwrite) {
				const std::string root = boot.hdd, from = hdd.importPlace;
				hddRun("Bringing in " + c.name, 1, [c, overwrite, root, from](HddJob &job) {
					job.ok = ogbox::hddImportSave(c, root, overwrite, job.why);
					job.done++;
					job.copies = ogbox::saveCopiesIn(from, root);
					job.newCopies = true;
					job.yes = "Brought in: " + c.name;
				});
			};
			if (c.onDisk) {
				openPopup("Replace the save?", "The hard disk has \"" + c.folder + "\" of this game already.", { "Replace it", "Go back" },
					[bring](int i) {
						if (i == 0) {
							bring(true);
						}
					}, 1);
			} else {
				bring(false);
			}
			return;
		}
		if (!t) {
			hdd.pane = 0;
			return;
		}
		const int n = static_cast<int>(t->saves.size());
		if (pressed & PAD_LEFT) {
			hdd.pane = 0;
		}
		if ((pressed & PAD_UP) && n) {
			hdd.selS = (hdd.selS + n - 1) % n;
		}
		if ((pressed & PAD_DOWN) && n) {
			hdd.selS = (hdd.selS + 1) % n;
		}
		if (!(pressed & PAD_CROSS) || !n) {
			return;
		}
		const ogbox::HddTitle title = *t;
		const ogbox::HddSave save = t->saves[static_cast<size_t>(std::min(hdd.selS, n - 1))];
		openPopup(save.name, title.name + "   " + ogbox::dateText(save.mtime) + "   " + ogbox::bytesText(save.bytes),
			{ "Copy to...", "Move to...", "Delete", "Go back" }, [this, title, save](int i) {
				if (i == 0 || i == 1) {
					hddPickPlace(i == 0 ? "Copy to" : "Move to", [this, title, save, i](const ogbox::SavePlace &p) {
						hddRun((i == 0 ? "Copying " : "Moving ") + save.name + " to " + p.name, 1, [title, save, i, p](HddJob &job) {
							job.ok = ogbox::hddExportSave(title, save, p.path, job.why);
							if (job.ok && i == 1) {
								job.ok = ogbox::hddDeleteSave(save, job.why);
							}
							job.done++;
							job.yes = (i == 0 ? "Copied to " : "Moved to ") + p.name;
						});
					});
				} else if (i == 2 && syncOn()) {
					/* 1.0.3: kept in sync: deleted only here, the place's copy comes back at the next sync */
					const std::string place = syncPlace().name;
					openPopup("Delete the save?", save.name + " (" + title.name + "). The saves are kept in sync with " + place +
						": deleted only here, " + place + "'s copy comes back at the next sync.",
						{ "Delete here and on " + place, "Delete only here", "Go back" }, [this, title, save](int j) {
							if (j == 0) {
								ogbox::SaveDeletion d;
								d.idText = title.idText;
								d.folder = save.folder;
								d.label = save.name + " (" + title.name + ")";
								placeDelete(d);
							} else if (j == 1) {
								hddRun("Deleting " + save.name, 0, [save](HddJob &job) {
									job.ok = ogbox::hddDeleteSave(save, job.why);
									job.yes = "The save is deleted here";
								});
							}
						}, 2);
				} else if (i == 2) {
					openPopup("Delete the save?", save.name + " (" + title.name + ")", { "Delete", "Go back" }, [this, save](int j) {
						if (j == 0) {
							hddRun("Deleting " + save.name, 0, [save](HddJob &job) {
								job.ok = ogbox::hddDeleteSave(save, job.why);
								job.yes = "The save is deleted";
							});
						}
					}, 1);
				}
			});
	}

	/* 1.0.3: the right pane's saves on the sync place: a game's row deletes all its saves there, a
	 * save's row that save; one the console has too is deleted on both (deleted only there, the
	 * next sync would send it back). */
	void hddPlaceInput(uint32_t pressed)
	{
		const int n = static_cast<int>(hdd.placeRows.size());
		if (pressed & PAD_LEFT) {
			hdd.pane = 0;
		}
		if ((pressed & PAD_UP) && n) {
			hdd.selS = (hdd.selS + n - 1) % n;
		}
		if ((pressed & PAD_DOWN) && n) {
			hdd.selS = (hdd.selS + 1) % n;
		}
		if (!(pressed & PAD_CROSS) || !n || hdd.placeBusy) {
			return;
		}
		const auto [ti, si] = hdd.placeRows[static_cast<size_t>(std::min(hdd.selS, n - 1))];
		const ogbox::HddTitle title = hdd.placeTitles[static_cast<size_t>(ti)];
		const std::string place = hdd.placeName;
		ogbox::SaveDeletion d;
		d.idText = title.idText;
		d.there = true;
		std::string head, body, choice;
		if (si < 0) {
			d.here = title.alsoHere;
			d.label = "all the saves of " + title.name;
			head = title.name;
			body = std::to_string(title.saves.size()) + (title.saves.size() == 1 ? " save on " : " saves on ") + place + ", " +
				ogbox::bytesText(title.bytes) + " \xC2\xB7 " + title.idText;
			choice = d.here ? "Delete all its saves here and on " + place + "..." : "Delete all its saves on " + place + "...";
		} else {
			const ogbox::HddSave save = title.saves[static_cast<size_t>(si)];
			d.folder = save.folder;
			d.here = save.alsoHere;
			d.label = save.name + " (" + title.name + ")";
			head = save.name;
			body = title.name + "   " + ogbox::dateText(save.mtime) + "   " + ogbox::bytesText(save.bytes) + "   " + save.folder;
			choice = d.here ? "Delete it here and on " + place + "..." : "Delete it on " + place + "...";
		}
		if (d.here) {
			body += ". This console has it too: deleted only on " + place + ", it would be sent back at the next sync.";
		}
		openPopup(head, body, { choice, "Go back" }, [this, d, place](int i) {
			if (i != 0) {
				return;
			}
			openPopup(d.folder.empty() ? "Delete all its saves?" : "Delete the save?",
				d.label + (d.here ? ": deleted on this console and on " : ": deleted on ") + place + ". It can't be undone.",
				{ "Delete", "Go back" }, [this, d](int j) {
					if (j == 0) {
						placeDelete(d);
					}
				}, 1);
		});
	}

	void drawHdd()
	{
		using R = ui::ListRow;
		ui::ListScreenView v;
		v.head.logo = uiLogo();
		v.head.title = "Xbox hard disk";
		v.head.subtitle = "E: " + ogbox::bytesText(hdd.usedBytes) + " used \xC2\xB7 " + boot.hdd;
		v.twoLists = true;
		v.pane = hdd.pane;
		// the left: the actions, then the games
		{
			R r;
			r.key = "sync";   // 0.0.8
			r.title = "Keep saves in sync with\xE2\x80\xA6";
			r.right = syncOn() ? syncPlace().name + (ogbox::saveSyncRunning() ? " \xC2\xB7 syncing" : "") : "Off";
			r.icon = ui::Icon::Network;
			v.rows.push_back(r);
			r = {};
			r.key = "place";   // 1.0.3
			r.title = syncOn() ? "Saves on " + syncPlace().name + "\xE2\x80\xA6" : "Saves on the sync place\xE2\x80\xA6";
			r.right = syncOn() ? (hdd.place && hdd.placeBusy ? "listing" : "") : "Off";
			r.icon = ui::Icon::Server;
			v.rows.push_back(r);
			r = {};
			r.key = "import";
			r.title = "Bring saves in\xE2\x80\xA6";
			r.icon = ui::Icon::Load;
			v.rows.push_back(r);
			r = {};
			r.key = "export";
			r.title = "Copy every save out\xE2\x80\xA6";
			r.icon = ui::Icon::Save;
			v.rows.push_back(r);
			r = {};
			r.key = "caches";
			r.title = "Empty the cache drives (X, Y, Z)";
			r.right = ogbox::bytesText(hdd.cacheBytes);
			r.icon = ui::Icon::Trash;
			v.rows.push_back(r);
			r = {};
			r.kind = R::Kind::Section;
			r.key = "games";
			r.title = hdd.titles.empty() ? "No game has saved yet" : "Games";
			v.rows.push_back(r);
			for (const ogbox::HddTitle &t : hdd.titles) {
				r = {};
				r.key = t.idText;
				r.title = t.name;
				r.sub = std::to_string(t.saves.size()) + (t.saves.size() == 1 ? " save \xC2\xB7 " : " saves \xC2\xB7 ") + ogbox::bytesText(t.bytes) +
					" \xC2\xB7 " + t.idText;
				const int at = static_cast<int>(v.rows.size()) - (HA_COUNT + 1);   // its place among the games
				if (std::abs(at - (hdd.selT - HA_COUNT)) <= 12) {
					r.thumb = uiCover(ogbox::coverSources(std::string(), std::string(), t.titleId, 1));
				}
				r.thumbSlot = true;
				v.rows.push_back(r);
			}
		}
		// (the rows have the games' heading between the actions and the games)
		v.sel = hdd.selT < HA_COUNT ? hdd.selT : hdd.selT + 1;
		// the right: the saves of the game, or the copies to bring in, or what the action does
		const ogbox::HddTitle *t = hddTitle();
		if (hdd.place) {
			v.title2 = "On " + hdd.placeName + " \xC2\xB7 " + syncPlace().path + "/OGBox/Saves/UDATA";
			if (hdd.placeBusy && hdd.placeRows.empty()) {
				v.aside.text = "Listing the saves on " + hdd.placeName + "\xE2\x80\xA6";
			} else if (!hdd.placeListed && !hdd.placeBusy) {
				v.aside.text = hdd.placeName + " did not answer: its saves can't be listed now. Check the share in Settings, Network, "
					"then press X again.";
				v.aside.warn = true;
			} else if (hdd.placeRows.empty()) {
				v.aside.text = "No saves on " + hdd.placeName + ".";
			}
			for (const auto &[ti, si] : hdd.placeRows) {
				const ogbox::HddTitle &pt = hdd.placeTitles[static_cast<size_t>(ti)];
				R r;
				if (si < 0) {
					r.key = "t" + pt.idText;
					r.title = pt.name;
					r.sub = std::to_string(pt.saves.size()) + (pt.saves.size() == 1 ? " save \xC2\xB7 " : " saves \xC2\xB7 ") +
						ogbox::bytesText(pt.bytes) + " \xC2\xB7 " + pt.idText;
					r.icon = ui::Icon::Folder;
				} else {
					const ogbox::HddSave &sv = pt.saves[static_cast<size_t>(si)];
					r.key = pt.idText + "/" + sv.folder;
					r.title = sv.name;
					r.sub = ogbox::dateText(sv.mtime) + " \xC2\xB7 " + ogbox::bytesText(sv.bytes) + " \xC2\xB7 " + sv.folder;
					r.right = sv.alsoHere ? "also here" : "only there";
					r.indent = 1;
				}
				v.rows2.push_back(r);
			}
		} else if (hdd.importing) {
			v.title2 = "In " + hdd.importName + " \xC2\xB7 " + hdd.importPlace;
			if (hdd.copies.empty()) {
				v.aside.text = "No saves there. A save is a folder <title ID>/<save>, or UDATA/<title ID>/<save>.";
			} else {
				R r;
				r.key = "all";
				r.title = "Bring them all in";
				r.sub = "those the hard disk doesn't have";
				r.icon = ui::Icon::Load;
				r.accent = true;
				v.rows2.push_back(r);
				for (const ogbox::SaveCopy &c : hdd.copies) {
					r = {};
					r.key = c.folder + c.name;
					r.title = c.name;
					r.right = (c.onDisk ? std::string("on the hard disk \xC2\xB7 ") : std::string()) + ogbox::dateText(c.mtime);
					v.rows2.push_back(r);
				}
			}
		} else if (t) {
			v.title2 = "Saves of " + t->name;
			if (t->saves.empty()) {
				v.aside.text = "No saves: only its own data (TDATA: " + ogbox::bytesText(t->dataBytes) + "). TRIANGLE opens what can be "
					"done with it.";
			}
			for (const ogbox::HddSave &sv : t->saves) {
				R r;
				r.key = sv.folder;
				r.title = sv.name;
				r.sub = ogbox::dateText(sv.mtime) + " \xC2\xB7 " + ogbox::bytesText(sv.bytes) + " \xC2\xB7 " + sv.folder;
				v.rows2.push_back(r);
			}
			if (t->dataBytes && !t->saves.empty()) {
				R r;
				r.kind = R::Kind::Note;
				r.key = "tdata";
				r.title = "Its own data (TDATA): " + ogbox::bytesText(t->dataBytes);
				v.rows2.push_back(r);
			}
		} else {
			v.aside.text = hdd.selT == HA_SYNC ? "The saves kept the same both ways with OGBox/Saves on a network share or a USB "
				"drive, as Crux2 keeps its memory cards: every console syncing with the same share has the same saves. "
				"When OGBox starts, after each game, and with Sync now. A save changed on both sides: the newer is kept, "
				"the other put in OGBox/Saves/.older (on this console: backups/older saves). A save deleted on one side "
				"comes back from the other: delete it on both (Delete offers it)."
				: hdd.selT == HA_PLACE ? "The saves in OGBox/Saves/UDATA on the place the saves are kept in sync with, by game: "
				"delete a save, or all of a game's, there (and here, when this console has it too), so the next sync doesn't "
				"bring it back. Another console syncing with the same place sends its own copy back: delete it there too."
				: hdd.selT == HA_IMPORT ? "Saves copied out of OGBox, or from another Xbox or emulator, as folders <title ID>/<save> "
				"(or UDATA/<title ID>/<save>) in OGBox/saves on a USB drive, or in the data folder's backups/saves."
				: hdd.selT == HA_EXPORT_ALL ? "Every game's saves copied to the data folder's backups/saves, or to OGBox/saves on a USB drive."
				: "The games' cache drives. Emptying them is safe: games make what they need again (the first load after it is slower).";
		}
		v.sel2 = hdd.pane == 1 ? hdd.selS : -1;
		v.footer = hdd.pane == 0 ? std::vector<ui::Hint>{ { "UD", "Choose" }, { "X", "Open" }, { "T", "Copy, delete" }, { "O", "Back" } }
			: hdd.place ? std::vector<ui::Hint>{ { "UD", "Choose" }, { "X", "Delete" }, { "O", "Back" } }
			: std::vector<ui::Hint>{ { "UD", "Choose" }, { "X", "Choose this" }, { "O", "Back" } };
		if (hddJob) {
			/* a job under way: what it does and how far, and no buttons (as the data folder's Moving) */
			const int done = hddJob->done.load(), total = hddJob->total.load();
			v.footer.clear();
			v.footerRight = hddJobWhat + "\xE2\x80\xA6" + (total > 1 ? " " + std::to_string(std::min(done, total)) + " of " +
				std::to_string(total) : std::string());
		}
		bd.key = "hdd";
		bd.blur = ui::Tex{};
		bd.tint = 0;
		bd.focus = ImVec2(0.2f, 0.3f);
		bd.strength = 0.6f;
		ImDrawList *dl = beginUiScreen("##hdd");
		ui::drawListScreen(dl, ImVec2(static_cast<float>(width), static_cast<float>(height)), v);
		endUiScreen();
	}

	/* ---- 0.1.52: the themes -------------------------------------------------------------------- */

	/* The palette and ImGui's colours for Code (black and green, the rain) or Emerald (green light). */
	/* ==== OGBox 0.0.3: the front end's new look (src/ogbox_ui.cpp draws it; tests/ui shows it) ======
	 * The library is a home: the chosen game's details on the left with its buttons, the games as a
	 * row of covers that slides (the chosen one larger), the folders, the Xbox dashboard and the hard
	 * disk as cards below; the ground takes the chosen game's colours. The settings are in three
	 * layers (what you'd change, the Xbox, Advanced) and the rest beside them, with their words under
	 * the chosen row; Network edits the online play and the shares with an on-screen keyboard. The
	 * controller drives all of it directly (ImGui's navigation is not used here). */

	std::vector<std::unique_ptr<vks::Texture2D>> uiTextures;   // ogbox_ui's own (its light, its shade)
	bool uiReady{ false };
	struct BlurTex {
		CoverTex t;
		ImU32 tint{ 0 };
	};
	std::map<std::string, BlurTex> blurTex;   // the covers made tiny (the ground), by file
	ui::Backdrop bd;                           // the ground: the chosen game's
	ui::Keyboard kb;
	int lastGame{ -1 }, lastCard{ -1 };        // the rows' last choices (entry indices)
	bool preferGame{ true };                   // a new listing chooses its first game
	uint32_t padPrev{ 0 };                     // the directions held last frame (with the stick's)
	double repeatAt[4]{};                      // when each direction repeats next
	float trigPrevL{ 0.0f }, trigPrevR{ 0.0f };
	enum : uint32_t { VPAD_L2 = 0x40000000u, VPAD_R2 = 0x80000000u };
	// the settings
	int setNavSel{ 0 }, setRowSel{ 0 };
	bool setFocusNav{ true };
	struct RowAct {
		std::function<void()> press;         // CROSS
		std::function<void(int)> step;       // LEFT / RIGHT (L1 / R1: by 30 for a number)
		std::function<void()> reset;         // TRIANGLE
		std::function<void()> square;        // SQUARE (a share: test it)
		bool number{ false };
	};
	// the network shares
	ogbox::ShareFile shares;
	bool sharesRead{ false };
	struct ShareTest {
		std::mutex mutex;
		bool done{ false }, ok{ false };
		int items{ 0 };
		std::string error;
	};
	std::map<std::string, std::shared_ptr<ShareTest>> shareTests;   // by mount
	struct ShareForm {
		bool open{ false };
		int index{ -1 };                       // the share edited (-1 a new one)
		ogbox::Share s;
		int sel{ 0 };
		std::string status;
		bool bad{ false };
		std::shared_ptr<ShareTest> test;
		bool letGo{ false };                   // the edited share's mount let go by a save (formRemount)
		double since{ 0.0 };
		/* 0.0.3: the SMB servers on the network, looked for as the form opens (ogbox::findServers) */
		struct Found {
			std::mutex mutex;
			bool done{ false };
			std::vector<ogbox::FoundServer> servers;
		};
		std::shared_ptr<Found> found;
	} form;

	/* Once: ogbox_ui's scale, theme and how it makes images. */
	void uiInit()
	{
		if (uiReady) {
			return;
		}
		uiReady = true;
		ui::setScale(static_cast<float>(height) / 1080.0f);
		ui::setTheme(themeCode ? ui::Theme::Code : ui::Theme::Dark);
		ui::setTexMaker([this](const uint8_t *px, int w, int h) -> ui::Tex {
			auto t = std::make_unique<vks::Texture2D>();
			t->fromBuffer(const_cast<uint8_t *>(px), static_cast<VkDeviceSize>(w) * h * 4, VK_FORMAT_R8G8B8A8_UNORM,
				static_cast<uint32_t>(w), static_cast<uint32_t>(h), vulkanDevice, queue);
			const VkDescriptorSet set = ui.addTexture(t->sampler, t->view);
			if (set == VK_NULL_HANDLE) {
				t->destroy();
				return ui::Tex{};
			}
			uiTextures.push_back(std::move(t));
			return ui::Tex{ reinterpret_cast<ImTextureID>(set), static_cast<float>(w), static_cast<float>(h) };
		});
		pshakux_log("ogbox: the 0.0.3 menus (%s fonts)", ui::fontsLoaded() ? "their" : "the default");
	}

	ui::Tex uiCover(const std::vector<std::string> &names)
	{
		float w = 0.0f, h = 0.0f;
		const ImTextureID id = coverImage(names, &w, &h);
		return id ? ui::Tex{ id, w, h } : ui::Tex{};
	}

	/* A cover made tiny (12 x 16, drawn large: blurred) and its colour, for the ground. */
	ui::Tex uiBlur(const std::vector<std::string> &names, ImU32 *tint)
	{
		if (names.empty() || prefs.global("list_covers") == "0") {
			return {};
		}
		std::string path;
		if (ogbox::Covers::get().findAny(names, path) != ogbox::Covers::State::Ready) {
			return {};
		}
		auto it = blurTex.find(path);
		if (it == blurTex.end()) {
			if (coverUploads >= 2) {
				return {};
			}
			/* 0.0.4: decoded on the decoder's thread (its own request: the cover's picture is taken
			 * by the one who asked first) */
			Decoded d;
			const std::string bkey = path + "\x01" "blur";
			if (!coverDecoder.take(bkey, d)) {
				coverDecoder.request(bkey);
				return {};
			}
			coverUploads++;
			BlurTex b;
			const int iw = d.w, ih = d.h;
			stbi_uc *px = d.px;
			if (d.failed) {
				b.t.failed = true;
			} else {
				std::vector<uint8_t> tiny = ui::shrink(px, iw, ih, 12, 16);
				b.tint = ui::tintOf(px, iw, ih);
				stbi_image_free(px);
				b.t.tex.fromBuffer(tiny.data(), tiny.size(), VK_FORMAT_R8G8B8A8_UNORM, 12, 16, vulkanDevice, queue);
				b.t.set = ui.addTexture(b.t.tex.sampler, b.t.tex.view);
				b.t.w = 12;
				b.t.h = 16;
				if (b.t.set == VK_NULL_HANDLE) {
					b.t.tex.destroy();
					b.t.failed = true;
				}
			}
			b.t.used = framesDrawn;
			it = blurTex.emplace(path, std::move(b)).first;
			while (blurTex.size() > 6) {
				auto old = blurTex.end();
				for (auto c = blurTex.begin(); c != blurTex.end(); ++c) {
					if (c != it && (old == blurTex.end() || c->second.t.used < old->second.t.used)) {
						old = c;
					}
				}
				if (old == blurTex.end()) {
					break;
				}
				if (!old->second.t.failed) {
					coverRetired.emplace_back(framesDrawn + 4, std::move(old->second.t));
				}
				blurTex.erase(old);
			}
		}
		it->second.t.used = framesDrawn;
		if (tint) {
			*tint = it->second.tint;
		}
		if (it->second.t.failed || it->second.t.set == VK_NULL_HANDLE) {
			return {};
		}
		return ui::Tex{ reinterpret_cast<ImTextureID>(it->second.t.set), 12.0f, 16.0f };
	}

	ui::Tex uiLogo()
	{
		const ImTextureID id = logoImage();
		return id && logoHeight ? ui::Tex{ id, static_cast<float>(logoWidth), static_cast<float>(logoHeight) } : ui::Tex{};
	}

	/* This frame's presses with the D-pad's and the left stick's repeats (held 0.35 s, then every
	 * 0.07 s), and L2 / R2 as presses (VPAD_L2, VPAD_R2). */
	uint32_t navPressed()
	{
		static const uint32_t dirs[4] = { PAD_UP, PAD_DOWN, PAD_LEFT, PAD_RIGHT };
		uint32_t held = menuPad.held & (PAD_UP | PAD_DOWN | PAD_LEFT | PAD_RIGHT);
		if (menuPad.left_y < -0.6f) {
			held |= PAD_UP;
		} else if (menuPad.left_y > 0.6f) {
			held |= PAD_DOWN;
		}
		if (menuPad.left_x < -0.6f) {
			held |= PAD_LEFT;
		} else if (menuPad.left_x > 0.6f) {
			held |= PAD_RIGHT;
		}
		uint32_t out = menuPad.pressed & ~(PAD_UP | PAD_DOWN | PAD_LEFT | PAD_RIGHT);
		const double now = now_seconds();
		for (int i = 0; i < 4; i++) {
			const uint32_t d = dirs[i];
			if ((held & d) && !(padPrev & d)) {
				out |= d;
				repeatAt[i] = now + 0.35;
			} else if ((held & d) && now >= repeatAt[i]) {
				out |= d;
				repeatAt[i] = now + 0.07;
			}
		}
		padPrev = held;
		if (menuPad.l2 > 0.55f && trigPrevL <= 0.55f) {
			out |= VPAD_L2;
		}
		if (menuPad.r2 > 0.55f && trigPrevR <= 0.55f) {
			out |= VPAD_R2;
		}
		trigPrevL = menuPad.l2;
		trigPrevR = menuPad.r2;
		return out;
	}

	/* The on-screen keyboard has the controller (and a USB keyboard's typing) while it is open. */
	void keyboardInput(uint32_t p)
	{
		ui::Pad pad;
		pad.up = p & PAD_UP;
		pad.down = p & PAD_DOWN;
		pad.left = p & PAD_LEFT;
		pad.right = p & PAD_RIGHT;
		pad.cross = p & PAD_CROSS;
		pad.circle = p & PAD_CIRCLE;
		pad.square = p & PAD_SQUARE;
		pad.triangle = p & PAD_TRIANGLE;
		pad.l1 = p & PAD_L1;
		pad.r1 = p & PAD_R1;
		pad.l2 = p & VPAD_L2;
		pad.r2 = p & VPAD_R2;
		pad.options = p & PAD_OPTIONS;
		kb.input(pad, PS5Keyboard::Poll());
	}

	/* The screens' ground and a full-screen window to draw in; endUiScreen fades in from black.
	 * Full: the backdrop (the Code theme: the falling code); Dim: the paused game darkened; None:
	 * nothing (over a running game, the boot screen's logo). */
	enum class Ground { Full, Dim, None };
	ImDrawList *beginUiScreen(const char *name, Ground ground = Ground::Full)
	{
		const ImVec2 S(static_cast<float>(width), static_cast<float>(height));
		ImGui::SetNextWindowPos(ImVec2(0, 0), ImGuiCond_Always);
		ImGui::SetNextWindowSize(S, ImGuiCond_Always);
		ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0, 0, 0, 0));
		ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0, 0, 0, 0));
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
		/* no border: ImGui clips a window's drawing its border size in from each edge
		 * (InnerClipRect), and the theme's 1 left the screen's outer row and column of
		 * pixels out of the dimming and the panels: a thin bright line round the paused
		 * game (issue #48, 4D530064, at any internal resolution) */
		ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
		ImGui::Begin(name, nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
			ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus |
			ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoInputs);
		ImDrawList *dl = ImGui::GetWindowDrawList();
		if (ground == Ground::Full) {
			drawGround(dl, 1.0f);
		} else if (ground == Ground::Dim) {
			dl->AddRectFilled(ImVec2(0, 0), S, themeCode ? IM_COL32(0, 0, 0, 236) : ui::alpha(ui::P().bg, 0.93f));
		}
		return dl;
	}

	void drawGround(ImDrawList *dl, float strength)
	{
		const ImVec2 S(static_cast<float>(width), static_cast<float>(height));
		if (themeCode) {
			dl->AddRectFilled(ImVec2(0, 0), S, IM_COL32(0, 0, 0, 255));
			drawRain(dl, 0.32f);
		} else {
			ui::Backdrop b = bd;
			b.strength *= strength;
			ui::backdrop(dl, S, b);
		}
	}

	void endUiScreen()
	{
		float fade = 1.0f;
		if (fadeSince == -2.0) {
			fadeSince = now_seconds();
		}
		if (fadeSince >= 0.0) {
			const double t = (now_seconds() - fadeSince) / 0.8;
			fade = t >= 1.0 ? 1.0f : static_cast<float>(std::max(0.0, t * t * (3.0 - 2.0 * t)));
			if (t >= 1.0) {
				fadeSince = -1.0;
			}
		}
		fade = ui::appearing(fade);   // 1.0.4: Reduce motion: no fade from black
		if (fade < 1.0f) {
			ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(0, 0), ImVec2(static_cast<float>(width), static_cast<float>(height)),
				IM_COL32(0, 0, 0, static_cast<int>(255 * (1.0f - fade))));
		}
		ImGui::End();
		ImGui::PopStyleVar(2);
		ImGui::PopStyleColor(2);
	}

	// ---- the library's home ---------------------------------------------------------------------

	/* The entries in the covers' row (the games) and in the cards' row (the rest), as indices, and
	 * the games as the home shows them: made again only when the listing changes (a share's folder
	 * of 980 games looked each one up every frame: 5 fps). */
	struct HomeCache {
		const LibraryEntry *data{ nullptr };
		size_t n{ SIZE_MAX };
		int tab{ -1 };
		std::string folder, first, last;
		std::vector<int> games, cards;
		std::vector<ui::HomeGame> list;
		std::vector<int> recent;   // the Shelves view's "Recently played": indexes of games, the newest first
	} hc;
	int homeShelf{ -1 };   // the Shelves view: 0 Recently played, 1 All games (-1: a new list, not chosen yet)
	int homeRecentAt{ 0 };   // ... where its Recently played shelf was left

	/* Settings > Game list > View. */
	ui::HomeLayout homeLayout()
	{
		return ui::homeLayoutOf(prefs.global("home_layout"));
	}

	/* The Shelves view's shelf after the list or the choice changed. A new list starts on Recently
	 * played when it has one (as Crux2's does), on its newest game unless another than the list's
	 * first was already chosen; a game chosen that isn't on that shelf (a letter jumped to, the game
	 * come back to from the strip) is on All games. */
	void homeShelfCheck()
	{
		if (hc.recent.empty()) {
			homeShelf = 1;
			return;
		}
		const int g = homeGameAt(selected);
		if (g < 0) {
			return;   // (the strip has the controller)
		}
		const bool in = std::find(hc.recent.begin(), hc.recent.end(), g) != hc.recent.end();
		if (homeShelf < 0) {
			if (in) {
				homeShelf = 0;
			} else if (g == 0) {
				homeShelf = 0;
				selected = hc.games[static_cast<size_t>(hc.recent.front())];
				lastGame = selected;
			} else {
				homeShelf = 1;
			}
		} else if (homeShelf == 0 && !in) {
			homeShelf = 1;
		}
	}

	void homeCacheCheck()
	{
		const std::string first = entries.empty() ? std::string() : entries.front().path;
		const std::string last = entries.empty() ? std::string() : entries.back().path;
		/* (and each game where it was: a listing sorted again, by last played, can keep the size, the
		 * buffer and both ends, with its games in another order between them) */
		const auto sameOrder = [this]() {
			for (size_t g = 0; g < hc.games.size(); g++) {
				const size_t at = static_cast<size_t>(hc.games[g]);
				if (at >= entries.size() || entries[at].kind != LibraryEntry::Image || entries[at].path != hc.list[g].id) {
					return false;
				}
			}
			return true;
		};
		if (hc.n == entries.size() && hc.data == entries.data() && hc.tab == tab && hc.folder == folder && hc.first == first &&
			hc.last == last && sameOrder()) {
			return;
		}
		hc.n = entries.size();
		hc.data = entries.data();
		hc.tab = tab;
		hc.folder = folder;
		hc.first = first;
		hc.last = last;
		hc.games.clear();
		hc.cards.clear();
		hc.list.clear();
		hc.recent.clear();
		homeShelf = -1;
		homeRecentAt = 0;
		std::vector<std::pair<double, int>> played;
		for (size_t i = 0; i < entries.size(); i++) {
			const LibraryEntry &e = entries[i];
			if (e.kind != LibraryEntry::Image) {
				hc.cards.push_back(static_cast<int>(i));
				continue;
			}
			hc.games.push_back(static_cast<int>(i));
			ui::HomeGame g;
			g.id = e.path;
			g.title = ogbox::shortName(e.name);
			if (const ogbox::DiscRecord *rec = ogbox::GameDb::get().byFileName(e.name)) {
				g.genre = rec->region;
				g.sub = rec->region;
				g.languages = rec->languages;
			}
			g.size = e.note;
			g.tint = ui::tintFor(g.title);
			if (const double at = ogbox::playedAt(e.path); at > 0.0) {
				played.emplace_back(at, static_cast<int>(hc.list.size()));
			}
			hc.list.push_back(std::move(g));
		}
		/* the Shelves view's Recently played: this list's games that were played, the newest first,
		 * 24 at most (made here, with the list, not each frame) */
		std::sort(played.begin(), played.end(), [](const std::pair<double, int> &a, const std::pair<double, int> &b) {
			return a.first != b.first ? a.first > b.first : a.second < b.second;
		});
		for (size_t i = 0; i < played.size() && i < 24; i++) {
			hc.recent.push_back(played[i].second);
		}
		/* 0.0.3: every game's cover of the folder asked for now, in the list's order, not only those in
		 * sight (the home asked for a cover as it came on screen or was chosen) */
		if (prefs.global("list_covers") != "0" && !hc.games.empty()) {
			std::vector<std::vector<std::string>> all;
			all.reserve(hc.games.size());
			for (const int i : hc.games) {
				all.push_back(coverNames(entries[static_cast<size_t>(i)]));
			}
			/* 0.0.4: the first covers kept on the drive decoded now, before they come on screen */
			std::string path;
			for (size_t g = 0; g < all.size() && g < 24; g++) {
				if (ogbox::Covers::get().findAny(all[g], path) == ogbox::Covers::State::Ready) {
					coverDecoder.request(path);
				}
			}
			ogbox::Covers::get().want(std::move(all));
			/* 0.0.5: their descriptions too, after the covers' first round trips */
			std::vector<std::string> names;
			names.reserve(hc.games.size());
			for (const int i : hc.games) {
				names.push_back(ogbox::shortName(entries[static_cast<size_t>(i)].name));
			}
			ogbox::About::get().want(std::move(names));
		}
	}

	/* An entry's place in the covers' row (-1 not a game). */
	int homeGameAt(int entry) const
	{
		const auto it = std::lower_bound(hc.games.begin(), hc.games.end(), entry);
		return it != hc.games.end() && *it == entry ? static_cast<int>(it - hc.games.begin()) : -1;
	}

	/* The selection after a listing: the game last played here, else the first game, else the
	 * first card. */
	void homeSettle()
	{
		if (listing || entries.empty()) {
			return;   // (the listing to come chooses)
		}
		homeCacheCheck();
		const std::vector<int> &games = hc.games, &cards = hc.cards;
		if (selected >= 0 && selected < static_cast<int>(entries.size()) && !preferGame) {
			return;
		}
		if (selected >= 0 && selected < static_cast<int>(entries.size()) && entries[static_cast<size_t>(selected)].kind == LibraryEntry::Image) {
			preferGame = false;
			return;
		}
		if (!games.empty()) {
			selected = games.front();
		} else if (!cards.empty() && (selected < 0 || selected >= static_cast<int>(entries.size()))) {
			selected = cards.front();
		}
		preferGame = false;
	}

	/* What the buttons do on the home, in either layout (not the directions). */
	void homeActions(uint32_t p)
	{
		/* The touch pad's click goes through the views (Crux2's: the menus had no use for it; in a
		 * game it is Back or the quick menu's, never here). Not with OPTIONS held: the two together
		 * close OGBox. */
		if ((p & PAD_TOUCH_PAD) && !(menuPad.held & PAD_OPTIONS)) {
			const int next = (static_cast<int>(homeLayout()) + 1) % static_cast<int>(ui::HomeLayout::Count);
			prefs.setGlobal("home_layout", ui::homeLayoutKey(static_cast<ui::HomeLayout>(next)));
			prefs.flush();
			showToast(std::string("View: ") + ui::homeLayoutName(static_cast<ui::HomeLayout>(next)));
			return;
		}
		const LibraryEntry *e = selectedEntry();
		const bool onGame = e && e->kind == LibraryEntry::Image;
		if (p & PAD_CROSS) {
			if (e) {
				const LibraryEntry entry = *e;
				if (entry.kind == LibraryEntry::Image) {
					startGame(entry.path, homeKey(entry), 1);
				} else {
					activate(entry);
				}
			}
			return;
		}
		if ((p & PAD_SQUARE) && onGame) {
			startGame(e->path, homeKey(*e), 2);
			return;
		}
		if ((p & PAD_TRIANGLE) && onGame) {
			openGamePage(*e);
			return;
		}
		if (p & PAD_CIRCLE) {
			goUp();
			return;
		}
		if (p & PAD_OPTIONS) {
			openSettings(std::string(), std::string());
			return;
		}
		if (p & (PAD_L1 | PAD_R1)) {
			switchTab((p & PAD_R1) ? 1 : -1);
			return;
		}
		if ((p & (VPAD_L2 | VPAD_R2)) && onGame && homeLayout() == ui::HomeLayout::Shelves && homeShelf == 0 && !hc.recent.empty()) {
			/* the Shelves view's Recently played isn't in the names' order: six at a time (Crux2's) */
			const int n = static_cast<int>(hc.recent.size());
			const auto it = std::find(hc.recent.begin(), hc.recent.end(), homeGameAt(selected));
			const int at = it == hc.recent.end() ? 0 : static_cast<int>(it - hc.recent.begin());
			const int to = std::max(0, std::min(n - 1, at + ((p & VPAD_R2) ? 6 : -6)));
			if (to == at) {
				ui::listEdge();
			}
			selected = hc.games[static_cast<size_t>(hc.recent[static_cast<size_t>(to)])];
			lastGame = selected;
			homeRecentAt = to;
		} else if ((p & (VPAD_L2 | VPAD_R2)) && onGame) {
			jumpByLetter((p & VPAD_R2) ? 1 : -1);
			if (selected >= 0 && selected < static_cast<int>(entries.size()) && entries[static_cast<size_t>(selected)].kind == LibraryEntry::Image) {
				lastGame = selected;
			}
		}
	}

	/* The home's directions. The games: LEFT / RIGHT along the shelf (the list: UP / DOWN one, LEFT /
	 * RIGHT ten); UP from them (the list: from its first) to the strip over them, its folders and
	 * actions, where LEFT / RIGHT move and DOWN goes back to the game last chosen. The other views
	 * (Crux2's): one row of all the games (Flow, Showcase, Discs) as the shelf; one column (Table,
	 * Wheel) as the list; rows (Grid, Wall, Bookcase) LEFT / RIGHT in the row and UP / DOWN by a row
	 * (ui::homeColumns, as they are drawn), UP from the first row to the strip; Shelves LEFT / RIGHT
	 * along the shelf, UP / DOWN between Recently played and All games, UP from the upper one to the
	 * strip. */
	void homeInput(uint32_t p)
	{
		if (!startPath.empty()) {
			return;
		}
		homeCacheCheck();
		const ui::HomeLayout layout = homeLayout();
		if (layout == ui::HomeLayout::Shelves) {
			homeShelfCheck();
		}
		const bool list = layout == ui::HomeLayout::List || layout == ui::HomeLayout::Table || layout == ui::HomeLayout::Wheel;
		const int columns = ui::homeColumns(layout, static_cast<float>(width));
		const std::vector<int> &games = hc.games, &cards = hc.cards;
		const LibraryEntry *e = selectedEntry();
		const bool onGame = e && e->kind == LibraryEntry::Image;
		const auto choose = [&](int entry) {
			if (entry != selected) {
				selected = entry;
				(entries[static_cast<size_t>(entry)].kind == LibraryEntry::Image ? lastGame : lastCard) = entry;
			}
		};
		const auto toStrip = [&]() {
			lastGame = selected;
			choose(std::find(cards.begin(), cards.end(), lastCard) != cards.end() ? lastCard : cards.front());
		};
		if (onGame && layout == ui::HomeLayout::Shelves) {
			const int n = static_cast<int>(games.size());
			const int g = static_cast<int>(std::find(games.begin(), games.end(), selected) - games.begin());
			const bool recent = homeShelf == 0 && !hc.recent.empty();
			const int m = recent ? static_cast<int>(hc.recent.size()) : n;
			int at = g;
			if (recent) {
				at = static_cast<int>(std::find(hc.recent.begin(), hc.recent.end(), g) - hc.recent.begin());
				at = at >= m ? 0 : at;
				homeRecentAt = at;
			}
			const int to = std::max(0, std::min(m - 1, at + ((p & PAD_RIGHT) ? 1 : 0) - ((p & PAD_LEFT) ? 1 : 0)));
			if (((p & PAD_RIGHT) && at >= m - 1) || ((p & PAD_LEFT) && at == 0) || ((p & PAD_DOWN) && !recent) ||
				((p & PAD_UP) && (recent || hc.recent.empty()) && cards.empty())) {
				ui::listEdge();
			}
			if ((p & PAD_UP) && !recent && !hc.recent.empty()) {
				// to Recently played, where it was left
				homeShelf = 0;
				homeRecentAt = std::max(0, std::min(static_cast<int>(hc.recent.size()) - 1, homeRecentAt));
				choose(games[static_cast<size_t>(hc.recent[static_cast<size_t>(homeRecentAt)])]);
			} else if ((p & PAD_UP) && !cards.empty()) {
				toStrip();
			} else if ((p & PAD_DOWN) && recent) {
				homeShelf = 1;   // the same game, on All games
			} else if (to != at) {
				if (recent) {
					homeRecentAt = to;
				}
				choose(games[static_cast<size_t>(recent ? hc.recent[static_cast<size_t>(to)] : to)]);
			}
		} else if (onGame && columns > 1) {
			// rows of covers (Grid, Wall) or of books (Bookcase)
			const int n = static_cast<int>(games.size());
			const int at = static_cast<int>(std::find(games.begin(), games.end(), selected) - games.begin());
			int to = at;
			if ((p & PAD_LEFT) && at % columns > 0) {
				to--;
			} else if ((p & PAD_RIGHT) && at % columns < columns - 1 && at < n - 1) {
				to++;
			} else if (p & (PAD_LEFT | PAD_RIGHT)) {
				ui::listEdge();
			}
			if ((p & PAD_DOWN) && to + columns < n) {
				to += columns;
			} else if ((p & PAD_DOWN) && to / columns < (n - 1) / columns) {
				to = n - 1;   // (the last row is shorter: to its last game)
			} else if (p & PAD_DOWN) {
				ui::listEdge();
			}
			if ((p & PAD_UP) && to - columns >= 0) {
				to -= columns;
			} else if ((p & PAD_UP) && !cards.empty()) {
				toStrip();
				to = at;
			} else if (p & PAD_UP) {
				ui::listEdge();
			}
			if (to != at && selected == games[static_cast<size_t>(at)]) {
				choose(games[static_cast<size_t>(to)]);
			}
		} else if (onGame) {
			const int n = static_cast<int>(games.size());
			const int at = static_cast<int>(std::find(games.begin(), games.end(), selected) - games.begin());
			int to = at;
			if (list) {
				to += (p & PAD_DOWN) ? 1 : 0;
				to -= (p & PAD_UP) && at > 0 ? 1 : 0;
				to += (p & PAD_RIGHT) ? 10 : 0;
				to -= (p & PAD_LEFT) ? 10 : 0;
			} else {
				to += (p & PAD_RIGHT) ? 1 : 0;
				to -= (p & PAD_LEFT) ? 1 : 0;
			}
			if ((list && (((p & PAD_DOWN) && at >= n - 1) || ((p & PAD_UP) && at == 0 && cards.empty()))) ||
				((p & PAD_RIGHT) && at >= n - 1) || ((p & PAD_LEFT) && at == 0)) {
				ui::listEdge();   // 0.0.9: the list's end (Settings > Interface > Vibration)
			}
			to = std::max(0, std::min(n - 1, to));
			if ((p & PAD_UP) && (!list || at == 0) && !cards.empty()) {
				lastGame = selected;
				choose(std::find(cards.begin(), cards.end(), lastCard) != cards.end() ? lastCard : cards.front());
			} else if (to != at) {
				choose(games[static_cast<size_t>(to)]);
			}
		} else if (!cards.empty()) {
			const int n = static_cast<int>(cards.size());
			int at = static_cast<int>(std::find(cards.begin(), cards.end(), selected) - cards.begin());
			if (at >= n) {
				at = 0;
				choose(cards.front());
			}
			if ((p & PAD_LEFT) && at > 0) {
				choose(cards[static_cast<size_t>(at - 1)]);
			} else if (p & PAD_LEFT) {
				ui::listEdge();
			}
			if ((p & PAD_RIGHT) && at + 1 < n) {
				choose(cards[static_cast<size_t>(at + 1)]);
			} else if (p & PAD_RIGHT) {
				ui::listEdge();
			}
			if ((p & PAD_DOWN) && !games.empty()) {
				lastCard = selected;
				choose(std::find(games.begin(), games.end(), lastGame) != games.end() ? lastGame : games.front());
			}
		}
		homeActions(p);
	}

	/* A disc's title ID and version once its details are read ("" before). */
	std::string homeKey(const LibraryEntry &e)
	{
		if (details && detailsPath == e.path) {
			std::lock_guard<std::mutex> lock(details->mutex);
			if (details->done && details->info.ok) {
				return details->info.key;
			}
		}
		return std::string();
	}

	void drawHomeScreen()
	{
		ensureDetails();
		if (placesRead < 0.0 || now_seconds() - placesRead > 5.0) {
			const PlaceFilter f = placeFilter();
			places = listPlaces(&f);
			placesRead = now_seconds();
			const bool dash = dashboardPresent(boot.hdd.empty() ? ogbox::storagePath("hdd") : boot.hdd);
			const std::vector<int> t = tabsShown();
			if (std::find(t.begin(), t.end(), tab) == t.end()) {
				tab = TabInternal;
				openFolder(tabFolder[tab]);
			} else if (dash != haveDash && folder.empty() && !listing) {
				haveDash = dash;
				const LibraryEntry *cur = selectedEntry();
				openFolder(folder, cur ? cur->path : std::string());
			}
			haveDash = dash;
		}
		homeSettle();
		const ImVec2 S(static_cast<float>(width), static_cast<float>(height));
		ui::HomeView v;
		v.layout = homeLayout();
		v.list = v.layout == ui::HomeLayout::List;
		v.logo = uiLogo();
		for (const int t : tabsShown()) {
			v.tabs.push_back(tabName(t));   // 0.0.6: Internal (was "Games"), USB, Network
			if (t == tab) {
				v.tab = static_cast<int>(v.tabs.size()) - 1;
			}
		}
		{
			int mounted = 0;
			for (unsigned i = 0; ps5vfs_mount_point(i); i++) {
				mounted++;
			}
			if (mounted) {
				v.status.push_back({ std::to_string(mounted) + (mounted == 1 ? " share" : " shares"), ui::P().ok });
			}
			const time_t now = std::time(nullptr);
			struct tm lt {};
			localtime_r(&now, &lt);
			char clock[16];
			std::strftime(clock, sizeof(clock), "%H:%M", &lt);
			v.status.push_back({ clock, 0 });
		}
		{   /* 0.0.3: the covers downloading: how many of how many, a bar at the foot */
			unsigned done = 0, total = 0;
			ogbox::Covers::get().progress(done, total);
			if (total > 0 && done < total && prefs.global("list_covers") != "0") {
				v.coverProgress = static_cast<float>(done) / static_cast<float>(total);
				v.coverText = "Covers " + std::to_string(done) + " of " + std::to_string(total);
			}
		}
		homeCacheCheck();
		if (v.layout == ui::HomeLayout::Shelves) {
			homeShelfCheck();
			v.recent = hc.recent;   // (24 at most)
			v.shelf = homeShelf == 0 ? 0 : 1;
		} else if (v.layout == ui::HomeLayout::Table) {
			v.played = [this](size_t k) -> std::string {   // (asked for the rows in sight only)
				const double at = ogbox::playedAt(entries[static_cast<size_t>(hc.games[k])].path);
				return at > 0.0 ? ogbox::dateText(static_cast<int64_t>(at)) : std::string();
			};
		}
		const std::vector<int> &games = hc.games, &cards = hc.cards;
		v.gameSel = homeGameAt(selected);
		if (v.gameSel < 0 && !games.empty()) {
			const auto it = std::find(games.begin(), games.end(), lastGame);
			v.gameSel = it == games.end() ? 0 : static_cast<int>(it - games.begin());
		}
		v.cover = [this](size_t k) -> ui::Tex {
			const LibraryEntry &e = entries[static_cast<size_t>(hc.games[k])];
			OgboxGameInfo info{};
			const OgboxGameInfo *known = nullptr;
			if (details && detailsPath == e.path) {
				std::lock_guard<std::mutex> lock(details->mutex);
				if (details->done && details->info.ok) {
					info = details->info;
					known = &info;
				}
			}
			return uiCover(coverNames(e, known));
		};
		// the game shown: the selection's, or the row's last one while the cards have the controller
		const LibraryEntry *shown = v.gameSel >= 0 ? &entries[static_cast<size_t>(games[static_cast<size_t>(v.gameSel)])] : nullptr;
		const LibraryEntry *sel = selectedEntry();
		v.focusRow = sel && sel->kind == LibraryEntry::Image ? 0 : 1;
		if (shown) {
			bool done = false;
			OgboxGameInfo info{};
			int onCount = 0;
			if (details && detailsPath == shown->path) {
				std::lock_guard<std::mutex> lock(details->mutex);
				done = details->done;
				info = details->info;
				onCount = details->modsOn + details->patchesOn + details->cheatsOn + (details->trainerOn ? 1 : 0);
			}
			const ogbox::DiscRecord *rec = done && info.ok ? ogbox::GameDb::get().byTitle(info.title_id, shown->name, info.regions)
				: ogbox::GameDb::get().byFileName(shown->name);
			/* the file's name, as the list shows it: a certificate's title name is the game's own short
			 * label, not its name, and it replaced the name once the chosen game's disc was read */
			v.title = ogbox::shortName(shown->name);
			const ogbox::StateSlot left = done && info.ok ? ogbox::stateSlot(info.key, ogbox::kQuitSlot) : ogbox::StateSlot();
			const double played = ogbox::playedAt(shown->path);
			if (done && info.ok && heroLiveKey != info.key) {   // 1.0.4: with Insignia it starts afresh: not "Continue"
				heroLiveKey = info.key;
				heroLive = insigniaOn(heroLiveKey);
			}
			const bool live = done && info.ok && heroLive;
			v.kicker = left.used && !live ? "Continue" : played > 0.0 ? "Play again" : "Play";
			if (rec && !rec->region.empty()) {
				v.chips.push_back({ rec->region, 0 });
			}
			if (!shown->note.empty() && prefs.global("list_sizes") != "0") {
				v.chips.push_back({ shown->note, 0 });
			}
			if (onCount) {
				v.chips.push_back({ std::to_string(onCount) + (onCount == 1 ? " mod on" : " mods on"), 1 });
			}
			if (done && info.ok && v.chips.size() < 3) {
				v.chips.push_back({ info.key, 0 });
			}
			v.meta = left.used ? "Left off " + ogbox::dateText(left.mtime) + "." : played > 0.0 ?
				"Last played " + ogbox::dateText(static_cast<int64_t>(played)) + "." : "Not played yet.";
			if (folder.empty() && shown) {
				v.meta += " In " + parentOf(shown->path) + ".";
			}
			v.primary = left.used && !live ? "Continue" : "Play";
			if (left.used && !live) {
				v.secondary = "Start from the beginning";
			}
			if (live) {
				v.meta += " Xbox Live (Insignia) on: from the start.";   // 1.0.4
			}
			{   /* 0.0.5: its description (Wikipedia's), as the game page shows it */
				std::string text, article;
				if (prefs.global("list_covers") != "0" && ogbox::About::get().find(ogbox::shortName(shown->name), text, article)) {
					v.about = text;
					v.aboutSource = "From Wikipedia" + (article.empty() ? std::string() : ", \"" + article + "\"") + " \xC2\xB7 CC BY-SA 4.0";
				}
			}
			ImU32 tint = 0;
			const ui::Tex blur = uiBlur(coverNames(*shown, done && info.ok ? &info : nullptr), &tint);
			bd.key = shown->path;
			bd.blur = blur;
			bd.tint = tint ? tint : ui::tintFor(ogbox::shortName(shown->name));
			bd.focus = ImVec2(0.42f, 0.55f);
			bd.strength = 1.0f;
		} else {
			bd.key = folder;
			bd.blur = ui::Tex{};
			bd.tint = 0;
			bd.strength = 0.7f;
		}
		// the cards
		v.cardsTitle = folder.empty() ? (tab == TabUsb ? "USB drives" : tab == TabNetwork ? "Network shares" : "Places") : baseName(folder);
		v.cardsSub = folder;
		for (const int i : cards) {
			const LibraryEntry &e = entries[static_cast<size_t>(i)];
			ui::HomeCard c;
			switch (e.kind) {
			case LibraryEntry::Place:
				c.title = e.name.rfind("Network: ", 0) == 0 ? e.name.substr(9) : e.name;
				c.icon = e.path.rfind("/mnt/usb", 0) == 0 || e.path.rfind("/mnt/ext", 0) == 0 ? ui::Icon::Usb
					: e.path.rfind("/smb", 0) == 0 ? ui::Icon::Server : e.path == "/data" ? ui::Icon::Console : ui::Icon::Folder;
				break;
			case LibraryEntry::Folder:
				c.title = e.name;
				c.icon = ui::Icon::Folder;
				break;
			case LibraryEntry::Up:
				c.title = "Up";
				c.sub = parentOf(folder) == "/" || folder == e.path ? std::string("the places") : baseName(parentOf(folder));
				c.icon = ui::Icon::Up;
				break;
			case LibraryEntry::Dashboard:
				c.title = "Xbox dashboard";
				c.icon = ui::Icon::Dash;
				c.accent = true;
				break;
			case LibraryEntry::Drive:
				c.title = e.name;
				c.sub = e.note;
				c.icon = ui::Icon::Disc;
				break;
			case LibraryEntry::Hdd:
				c.title = "Xbox hard disk";
				c.icon = ui::Icon::Console;
				break;
			case LibraryEntry::AddShare:
				c.title = "Add a network share";
				c.icon = ui::Icon::Plus;
				c.dashed = true;
				break;
			default:
				c.title = e.name;
				break;
			}
			v.cards.push_back(c);
			if (i == selected) {
				v.cardSel = static_cast<int>(v.cards.size()) - 1;
			}
		}
		if (v.cardSel < 0 && !cards.empty()) {
			const auto it = std::find(cards.begin(), cards.end(), lastCard);
			v.cardSel = it == cards.end() ? 0 : static_cast<int>(it - cards.begin());
		}
		v.loading = listing != nullptr;
		v.error = listError;
		if (!listing && games.empty()) {
			v.empty = folder.empty() ? (tab == TabInternal ? "No game played yet. Choose a place above: your games' folders are there."
				: tab == TabUsb ? "No game from a USB drive played yet. Choose a drive above."
				: "No game from a share played yet. Choose a share above, or add one.")
				: "No Xbox games (.iso, .xiso, .chd, .cci, .cso, or a folder with a default.xbe) or Chihiro games (.gdi, .cue, .chd) in this folder.";
			if (folder.empty() && cards.empty()) {
				v.empty = tab == TabUsb ? "No USB drive is plugged in (or Settings > Game list hides them)."
					: tab == TabNetwork ? "No network share yet: add one in Settings > Network and shares."
					: "Nothing to show: Settings > Game list hides every place here.";
			}
		}
		if (jumpLetter && jumpSince >= 0.0 && now_seconds() - jumpSince < 0.7) {
			const float t = static_cast<float>(now_seconds() - jumpSince);
			v.jumpLetter = jumpLetter;
			v.jumpAlpha = t < 0.45f ? 1.0f : 1.0f - (t - 0.45f) / 0.25f;
		}
		if (v.focusRow == 0) {
			v.footer = { { "X", v.secondary.empty() ? "Play" : "Continue" } };
			if (!v.secondary.empty()) {
				v.footer.push_back({ "S", "From the start" });
			}
			v.footer.push_back({ "T", "Game Details" });
			v.footer.push_back({ "L2 R2", "A to Z" });
			v.footer.push_back({ "TP", "View" });
		} else {
			v.footer = { { "LR", "Choose" }, { "X", "Open" } };
			if (!games.empty()) {
				v.footer.push_back({ "D", "Games" });
			}
		}
		v.footer.push_back({ "OPT", "Settings" });
		v.footer.push_back({ "O", folder.empty() ? "Close OGBox" : "Back" });
		v.version = std::string("OGBox ") + pshakux_build_label();
		if (!startPath.empty()) {
			v.busy = "Starting " + (startPath == "none" ? std::string("the Xbox dashboard") : ogbox::shortName(baseName(startPath))) + "\xE2\x80\xA6";
		}
		ImDrawList *dl = beginUiScreen("##home");
		v.games.swap(hc.list);   // (the cache's, not copied each frame)
		ui::drawHome(dl, S, v);
		v.games.swap(hc.list);
		endUiScreen();
	}

	// ---- the settings -----------------------------------------------------------------------------

	enum SetPage { SP_PICTURE, SP_XBOX, SP_ADVANCED, SP_NETWORK, SP_LIST, SP_INTERFACE, SP_UPDATES, SP_ABOUT,
		SP_GAME_RESET, SP_CONTROLLER, SP_PERF, SP_EFFECTS };

	/* 1.0.4: Advanced shown when asked for (Interface > Show all settings), or when one of its settings is
	 * changed on this page's layer (so nothing changed is out of sight) */
	bool advancedShown() const
	{
		if (prefs.global("show_advanced") == "1") {
			return true;
		}
		for (const auto &grp : setGroups(SP_ADVANCED)) {
			for (const std::string &key : grp.second) {
				const ogbox::Option *o = ogbox::option(key);
				if (!o || (forGame && !o->perGame)) {
					continue;
				}
				const std::string v = forGame ? prefs.override_(o->key) : prefs.global(o->key);
				if (forGame ? !v.empty() : (!v.empty() && v != o->def)) {
					return true;
				}
			}
		}
		return false;
	}

	std::vector<int> setPages() const
	{
		std::vector<int> pages;
		if (forGame) {
			pages = { SP_PICTURE, SP_EFFECTS, SP_PERF, SP_CONTROLLER, SP_XBOX, SP_ADVANCED, SP_NETWORK, SP_GAME_RESET };   // 1.0.4: Insignia
			if (!library) {
				pages.erase(std::find(pages.begin(), pages.end(), SP_NETWORK));   // (Insignia: not in a run)
			}
		} else {
			/* 0.0.6: the data folder and the Xbox hard disk's place under About, its saves under XBOX */
			pages = { SP_PICTURE, SP_EFFECTS, SP_PERF, SP_CONTROLLER, SP_XBOX, SP_ADVANCED, SP_NETWORK, SP_LIST, SP_INTERFACE, SP_UPDATES,
				SP_ABOUT };
		}
		if (!advancedShown()) {
			pages.erase(std::find(pages.begin(), pages.end(), SP_ADVANCED));
		}
		return pages;
	}

	const char *setPageName(int page) const
	{
		if (forGame && page == SP_NETWORK) {
			return "Network";   // 1.0.4: a game's: Xbox Live through Insignia
		}
		switch (page) {
		case SP_PICTURE: return "Picture";
		case SP_EFFECTS: return "Textures and effects";   // 1.1.5
		case SP_PERF: return "Performance and sound";   // 1.0.4
		case SP_CONTROLLER: return "Controller";
		case SP_XBOX: return "XBOX";
		case SP_ADVANCED: return "Advanced";
		case SP_NETWORK: return "Network and shares";
		case SP_LIST: return "Game list";
		case SP_INTERFACE: return "Interface";
		case SP_UPDATES: return "Updates";
		case SP_ABOUT: return "About";
		default: return "Use Default";
		}
	}

	/* The options a page shows, in groups ("" no heading): the settings' own table (ogbox_settings.cpp
	 * layout()). An option it doesn't place shows under Advanced's "Other", so none is out of reach
	 * (tests/settings keeps that group empty). */
	static std::vector<std::pair<std::string, std::vector<std::string>>> setGroups(int page)
	{
		ogbox::Page lp;
		switch (page) {
		case SP_PICTURE: lp = ogbox::Page::Picture; break;
		case SP_EFFECTS: lp = ogbox::Page::Effects; break;
		case SP_PERF: lp = ogbox::Page::Performance; break;
		case SP_CONTROLLER: lp = ogbox::Page::Controller; break;
		case SP_XBOX: lp = ogbox::Page::Xbox; break;
		case SP_ADVANCED: lp = ogbox::Page::Advanced; break;
		case SP_NETWORK: lp = ogbox::Page::Network; break;
		case SP_LIST: lp = ogbox::Page::List; break;
		case SP_INTERFACE: lp = ogbox::Page::Interface; break;
		case SP_UPDATES: lp = ogbox::Page::Updates; break;
		default: return {};
		}
		std::vector<std::pair<std::string, std::vector<std::string>>> g;
		for (const ogbox::Group &grp : ogbox::layout()) {
			if (grp.page == lp) {
				g.push_back({ grp.name, std::vector<std::string>(grp.keys.begin(), grp.keys.end()) });
			}
		}
		if (page == SP_ADVANCED) {
			static const std::vector<std::string> other = [] {
				std::vector<std::string> keys;
				for (const ogbox::Option &o : ogbox::options()) {
					bool placed = ogbox::unlisted(o.key);
					for (const ogbox::Group &grp : ogbox::layout()) {
						for (const char *k : grp.keys) {
							placed = placed || std::strcmp(k, o.key) == 0;
						}
					}
					if (!placed) {
						keys.push_back(o.key);
					}
				}
				return keys;
			}();
			if (!other.empty()) {
				/* before Diagnostics, the page's last (the storage write test's row comes after it) */
				g.insert(g.empty() ? g.end() : g.end() - 1, { "Other", other });
			}
		}
		return g;
	}

	/* Settings > Controller as the run uses it (the game's own on top), at once. */
	void loadPadMap()
	{
		padMap = ogbox::padMapFrom([this](const char *key) { return prefs.value(key); });
		const std::string r = prefs.value("pad_rumble");
		rumblePercent = r.empty() ? 100 : std::max(0, std::min(100, std::atoi(r.c_str())));
		/* 1.0.8: the Xbox Communicator in every controller's slot A (the core plugs it in at the start,
		 * or now, as the game sees one plugged in); the microphones follow the players (feedControllers) */
		const bool comm = prefs.on("comm");
		headsetOnPad = prefs.value("comm_out") == "pad";
		const std::string mv = prefs.value("comm_volume");
		micPercent.store(mv.empty() ? 100 : std::max(0, std::min(400, std::atoi(mv.c_str()))));
		if (comm != commOn || !commSaid) {
			commOn = comm;
			commSaid = true;
			pshx_core_set_communicators(comm ? 0xFu : 0u);
			pshakux_log("ogbox: Xbox Communicator %s (microphone volume %d%%)", comm ? "on" : "off", micPercent.load());
		}
	}

	/* 1.1.3: a grain of a player's headset voice for their controller's speaker (padspk_set's thread);
	 * while their port is open the game's sound leaves the voice out, and takes it again when it closes
	 * or is refused, so it is heard somewhere either way. */
	static void headsetFromCore(int player, int16_t *samples, int count, void *)
	{
		pshx_core_headset_take(static_cast<unsigned>(player), samples, static_cast<unsigned>(count));
	}
	static void headsetPortState(int player, bool open, void *)
	{
		pshx_core_headset_on_pad(static_cast<unsigned>(player), open);
		pshakux_log("ogbox: player %d's headset sound on %s", player + 1, open ? "the controller speaker" : "the TV");
	}

	/* A player's microphone block for their Communicator, at the Microphone volume (mic_set's thread). */
	static void micToCore(int player, const int16_t *samples, int count, unsigned rate, void *user)
	{
		const int pct = static_cast<VulkanExample *>(user)->micPercent.load(std::memory_order_relaxed);
		int16_t out[512];
		count = std::min(count, 512);
		for (int i = 0; i < count; i++) {
			const int v = samples[i] * pct / 100;
			out[i] = static_cast<int16_t>(std::max(-32768, std::min(32767, v)));
		}
		pshx_core_mic(static_cast<unsigned>(player), out, static_cast<unsigned>(count), rate);
	}

	/* The presenter's own settings (the picture's shape, anti-aliasing, upscaling, the FPS counter): read at
	 * the start and, 0.0.7, again whenever one changes in a game (they take effect at once). */
	void readPictureSettings()
	{
		aspectMode = prefs.value("aspect");
		cropOn = prefs.on("crop_overscan");   // 0.1.59
		/* 0.1.58: "fxaa" is the anti-aliasing: 0 off, 1 FXAA (as before), smaa, ssaa; its MSAA is the core's */
		const std::string aa = ogbox::aaFilter(prefs.value("fxaa"));
		fxaaOn = aa == "1";
		smaaOn = aa == "smaa";
		ssaaOn = aa == "ssaa" || aa == "ssaa_smaa";
		ssaaSmaa = aa == "ssaa_smaa";   // 0.0.9
		ssaaSharp = prefs.value("ssaa_filter") == "sharp";
		crtMode = prefs.value("crt") == "strong" ? 2 : prefs.value("crt") == "light" ? 1 : 0;
		downValid = false;
		quincunxOn = aa == "quincunx";   // 0.0.9
		debandOn = prefs.value("deband") == "low" || prefs.value("deband") == "high";
		debandStep = (prefs.value("deband") == "high" ? 5.0f : 2.0f) / 255.0f;
		/* 0.0.9: Brightness, Contrast and Colour (adjust.frag's vec4) */
		const int brightness = std::atoi(prefs.value("pic_brightness").c_str());
		const int contrast = std::atoi(prefs.value("pic_contrast").c_str());
		const int colour = std::atoi(prefs.value("pic_colour").c_str());
		adjustOn = brightness != 0 || contrast != 0 || colour != 0;
		adjustParams[0] = std::pow(2.0f, -static_cast<float>(brightness) / 50.0f);
		adjustParams[1] = 1.0f + static_cast<float>(contrast) / 100.0f;
		adjustParams[2] = std::max(0.0f, 1.0f + static_cast<float>(colour) / 50.0f);
		postValid = false;
		sgsrOn = prefs.value("upscale") == "fsr" || prefs.value("upscale") == "sgsr";   // 0.0.6: FSR1 (EASU)
		sharpOn = prefs.value("upscale") == "sharp";
		/* FSR1's RCAS: AMD's stops (FsrRcasCon: 0 the sharpest, each stop half as sharp) */
		const std::string rcas = prefs.value("fsr_sharpness");
		rcasSharp = rcas == "off" ? 0.0f : std::exp2(-(rcas == "low" ? 2.0f : rcas == "high" ? 0.5f : 1.0f));
		showFps = prefs.value("show_fps") != "0";
		fpsCorner = prefs.value("show_fps");
	}

	/* 0.0.7: what a change in a running game does: the presenter's settings and frame generation at once;
	 * 1.1.5: most of the core's as the menu closes (sendCoreChanges); what the core (or the display) reads
	 * at its start waits for "Apply changes now" in the quick menu, which restarts the game from a state
	 * saved where it is. */
	void afterGameChange(const ogbox::Option &o)
	{
		if (library) {
			return;
		}
		const std::string k = o.key;
		if (k == "speed_limit" && pshx_core_set_speed(prefs.speedLimit())) {   // 1.0.4: the core takes it at once
			pshakux_log("settings: speed limit %u%% (0: unlimited), at once", prefs.speedLimit());
			return;
		}
		if (ogbox::pictureLive(k)) {
			const bool ssaaWas = ssaaOn, quincunxWas = quincunxOn;
			readPictureSettings();
			refreshFrameGen(k);
			(void)ssaaWas;
			(void)quincunxWas;
			refreshApply();   // (SSAA also raises the internal resolution, at the game's start)
			return;
		}
		const bool was = qm.applyPending;
		refreshApply();
		if (qm.applyPending && !was) {
			pshakux_log("settings: %s changes at the game's next start: the quick menu offers to apply it now", k.c_str());
		} else if (!qm.applyPending && was) {
			pshakux_log("settings: every setting is as the game started with: nothing to apply");
		}
	}

	/* 1.0.4: the page stays the one shown when Advanced comes or goes with a change (setPages): every
	 * change made from the settings screen goes through here (a value set, one or a section put back) */
	template <typename Change> void keepPage(Change change)
	{
		const std::vector<int> before = setPages();
		const int page = setNavSel >= 0 && setNavSel < static_cast<int>(before.size()) ? before[static_cast<size_t>(setNavSel)] : -1;
		change();
		const std::vector<int> after = setPages();
		if (after != before) {
			const auto it = std::find(after.begin(), after.end(), page);
			setNavSel = it != after.end() ? static_cast<int>(it - after.begin()) : std::min(setNavSel, static_cast<int>(after.size()) - 1);
		}
	}

	/* A value set from the settings, with what follows from it at once. */
	void setValue(const ogbox::Option &o, const std::string &next)
	{
		keepPage([&]() { setValueNow(o, next); });
	}

	/* The pages whose settings SQUARE puts back (the footer's "Reset section"). */
	static bool resettablePage(int page)
	{
		return page == SP_PICTURE || page == SP_EFFECTS || page == SP_PERF || page == SP_CONTROLLER || page == SP_XBOX || page == SP_ADVANCED ||
			page == SP_NETWORK || page == SP_LIST || page == SP_INTERFACE;
	}

	void setValueNow(const ogbox::Option &o, const std::string &next)
	{
		const std::string key = o.key;
		if (key == "pad_rumble") {   // 0.0.6: a short buzz at the new strength, as PSWin gives
			const float k = static_cast<float>(std::atoi(next.c_str())) / 100.0f;
			buzzLarge = 0.5f * k;
			buzzSmall = 0.12f * k;
			pad_vibrate(buzzLarge, buzzSmall);
			buzzUntil = now_seconds() + 0.18;
		}
		if (forGame) {
			const std::string own = prefs.override_(key);
			prefs.setOverride(key, next == prefs.global(key) && own.empty() ? std::string() : next);
			if (o.section == ogbox::Section::Controller) {
				loadPadMap();
			}
			afterGameChange(o);
			return;
		}
		prefs.setGlobal(key, next);
		afterGameChange(o);
		if (key == "high_res" && next == "1") {
			showToast("Internal resolutions above 6x unlocked. Performance may vary, and OGBox or the console may crash.");
		}
		if (key == "rain") {
			rainOn = next == "1";
		} else if (key == "text_size" || key == "high_contrast" || key == "reduce_motion") {
			applyAccess();
		} else if (key == "theme") {
			themeCode = next == "code";
		} else if (key == "show_fps") {
			showFps = next != "0";
			fpsCorner = next;
		} else if (o.section == ogbox::Section::Controller) {
			loadPadMap();
		}
		if (o.section == ogbox::Section::Library) {
			placesRead = -100.0;
			ogbox::Covers::get().enable(prefs.global("list_covers") != "0");
			ogbox::About::get().enable(prefs.global("list_covers") != "0");   // 0.0.3
			if (!listing && (folder.empty() || key == "list_sort")) {
				const LibraryEntry *cur = selectedEntry();
				openFolder(folder, cur ? cur->path : std::string());
			}
		}
	}

	void optionRow(const ogbox::Option &o, std::vector<ui::SetRow> &rows, std::vector<RowAct> &acts)
	{
		const std::string own = forGame ? prefs.override_(o.key) : std::string();
		const std::string v = forGame ? (own.empty() ? prefs.global(o.key) : own) : prefs.global(o.key);
		ui::SetRow r;
		RowAct a;
		r.key = o.key;
		r.name = o.label;
		r.desc = o.description;   // 0.0.6: no "takes effect" or "default" lines (TRIANGLE gives the default)
		r.changed = forGame ? !own.empty() : (!o.text && v != o.def) || (o.text && !v.empty());
		r.inherited = forGame && own.empty();
		const ogbox::Option *op = &o;
		if (std::string(o.key) == "tex_save_place") {
			/* build IQ: chosen from a list (texPlaceMenu), not typed */
			r.kind = ui::SetRow::Kind::Text;
			r.value = texPlaceName(v);
			r.placeholder = "This console";
			a.press = [this]() { texPlaceMenu(); };
		} else if (o.text) {
			r.kind = ui::SetRow::Kind::Text;
			r.value = v;
			r.placeholder = std::string(o.key) == "insignia_dns" ? "46.101.64.175 (Insignia's)" : std::string(o.key) == "lan_peers"
				? "addresses, by commas" : "an address";
			a.press = [this, op, v]() {
				kb.open(op->label, v, std::string(op->key) == "insignia_dns" ? "46.101.64.175" : "", ui::Keyboard::Kind::Address, false,
					[this, op](bool ok, const std::string &value) {
						if (ok) {
							setValue(*op, value);
							pshakux_log("settings: %s = %s", op->key, value.c_str());
						}
					});
			};
		} else if (o.choices.empty()) {
			r.kind = ui::SetRow::Kind::Number;
			r.value = ogbox::Settings::label(o, v) + (o.unit && *o.unit ? std::string(" ") + o.unit : std::string());
			a.number = true;
			a.step = [this, op, v](int by) { setValue(*op, ogbox::Settings::step(*op, v, by)); };
		} else if (o.choices.size() == 2 && std::string(o.choices[0].value) == "0" && std::string(o.choices[1].value) == "1") {
			r.kind = ui::SetRow::Kind::Toggle;
			r.on = v == "1";
			a.press = [this, op, v]() { setValue(*op, v == "1" ? "0" : "1"); };
			a.step = [this, op](int by) { setValue(*op, by > 0 ? "1" : "0"); };
		} else {
			r.kind = ui::SetRow::Kind::Choice;
			/* 0.0.9: Internal resolution stops at 6x unless Settings > Advanced unlocks 7x to 12x */
			const size_t shown = std::string(o.key) == "render_scale" && prefs.global("high_res") != "1"
				? std::min<size_t>(6, o.choices.size()) : o.choices.size();
			for (size_t ci = 0; ci < shown; ci++) {
				const ogbox::Choice &c = o.choices[ci];
				if (c.off) {
					r.offChoices.push_back(static_cast<int>(r.choices.size()));
				}
				r.choices.push_back(c.label);
				if (v == c.value) {
					r.choice = static_cast<int>(r.choices.size()) - 1;
				}
			}
			if (std::string(o.key) == "theme" && v == "emerald") {
				r.choice = 0;   // (0.0.2's Emerald: Dark now)
			}
			if (r.choice < 0 && shown < o.choices.size()) {
				r.choice = static_cast<int>(shown) - 1;   // (a 7x-12x kept from before, run at 6x now)
			}
			auto indexOf = [op, shown](const std::string &value) {
				int at = static_cast<int>(shown) - 1;
				for (size_t i = 0; i < shown; i++) {
					if (value == op->choices[i].value) {
						at = static_cast<int>(i);
					}
				}
				return at;
			};
			if (shown < o.choices.size()) {
				a.press = [this, op, v, shown, indexOf]() {
					setValue(*op, op->choices[static_cast<size_t>((indexOf(v) + 1) % static_cast<int>(shown))].value);
				};
			} else {
				a.press = [this, op, v]() { setValue(*op, ogbox::Settings::step(*op, v, 1)); };
			}
			a.step = [this, op, v, shown, indexOf](int by) {
				// no wrapping round at the ends: LEFT at the first stays
				const int to = std::max(0, std::min(static_cast<int>(shown) - 1, indexOf(v) + by));
				setValue(*op, op->choices[static_cast<size_t>(to)].value);
			};
		}
		a.reset = [this, op]() {
			if (forGame) {
				/* as a changed row: in a running game what follows from it now (afterGameChange) */
				keepPage([&]() {
					prefs.setOverride(op->key, std::string());
					if (op->section == ogbox::Section::Controller) {
						loadPadMap();
					}
					afterGameChange(*op);
				});
			} else {
				setValue(*op, op->def);
			}
		};
		rows.push_back(r);
		acts.push_back(a);
	}

	void groupRow(const std::string &name, std::vector<ui::SetRow> &rows, std::vector<RowAct> &acts)
	{
		ui::SetRow r;
		r.kind = ui::SetRow::Kind::Group;
		r.key = "g." + name;
		r.name = name;
		rows.push_back(r);
		acts.push_back(RowAct{});
	}

	void actionRow(const std::string &key, const std::string &name, const std::string &value, const std::string &desc,
		std::function<void()> press, std::vector<ui::SetRow> &rows, std::vector<RowAct> &acts, ui::Icon icon = ui::Icon::None)
	{
		ui::SetRow r;
		r.kind = press ? ui::SetRow::Kind::Action : ui::SetRow::Kind::Info;
		r.key = key;
		r.name = name;
		r.value = value;
		r.desc = desc;
		r.icon = icon;
		rows.push_back(r);
		RowAct a;
		a.press = std::move(press);
		acts.push_back(a);
	}

	/* The changelog the build put beside eboot.bin (docs/releases/CHANGELOG.md): "" when it isn't there. */
	std::string changelogText() const
	{
		std::ifstream in(getAssetPath() + "../CHANGELOG.md", std::ios::binary);
		std::stringstream all;
		all << in.rdbuf();
		return all.str();
	}

	/* What's new, as a page: the versions after `since` ("" every one) up to the one running. */
	void openNews(const std::string &since, Screen back)
	{
		const std::string running = pshakux_build_version();
		newsPage.news = ogbox::readNews(changelogText(), running, since);
		const ogbox::News &n = newsPage.news;
		newsPage.title = since.empty() ? "What's New" : "What's New Since " + since;
		newsPage.subtitle = since.empty() ? "Every version, newest first. This is " + std::string(pshakux_build_label()) + "."
			: n.versions.size() == 1 ? "OGBox " + running : std::to_string(n.versions.size()) + " versions, newest first";
		const std::string summary = ogbox::newsSummary(n);
		if (!summary.empty()) {
			newsPage.subtitle += "  \xE2\x80\x94  " + summary;
		}
		newsPage.back = back;
		newsPage.fresh = true;
		screen = Screen::News;
		screenSince = now_seconds();
		pshakux_log("what's new: shown (%zu version(s)%s%s, %zu lines)", n.versions.size(), since.empty() ? "" : " since ",
			since.c_str(), n.lines.size());
	}

	/* Once a start, at the game list: after an update (the version in news-seen.txt is older than this
	 * one), what changed since. A first start has nothing new; a console that had OGBox before this file
	 * was kept (its settings were there as this start began) is shown this version's changes. */
	void newsAfterUpdate()
	{
		if (newsPage.looked || pop.open || kb.isOpen() || !startPath.empty()) {
			return;   // (a game asked to start: the page waits for the list, next time)
		}
		newsPage.looked = true;
		const std::string running = pshakux_build_version();
		std::string seen;
		if (FILE *f = std::fopen(kNewsSeenFile, "r")) {
			char buf[64] = "";
			if (std::fgets(buf, sizeof(buf), f)) {
				seen = buf;
				seen.erase(seen.find_last_not_of(" \r\n") + 1);
			}
			std::fclose(f);
		}
		if (running.empty() || seen == running) {
			return;
		}
		if (FILE *f = std::fopen(kNewsSeenFile, "w")) {
			std::fputs(running.c_str(), f);
			std::fclose(f);
		}
		if (seen.empty() && !newsPage.hadBefore) {
			pshakux_log("what's new: a first start (%s): nothing to show", running.c_str());
			return;
		}
		if (seen.empty()) {
			/* a console that had OGBox before this file was kept: the version before this one, by the
			 * changelog (this version's changes alone) */
			const ogbox::News all = ogbox::readNews(changelogText(), running, "");
			if (all.versions.size() < 2 || ogbox::versionParts(all.versions[0]) != ogbox::versionParts(running)) {
				pshakux_log("what's new: no entry for %s in the changelog: nothing to show", running.c_str());
				return;
			}
			seen = all.versions[1];
		}
		if (ogbox::versionParts(seen).empty() || ogbox::versionParts(seen) >= ogbox::versionParts(running)) {
			pshakux_log("what's new: %s ran before this %s: nothing to show", seen.c_str(), running.c_str());
			return;
		}
		if (seen[0] == 'v' || seen[0] == 'V') {
			seen.erase(0, 1);
		}
		seen = seen.substr(0, seen.find(' '));   // ("1.1.0 - developer build": its number, for the page's title)
		if (ogbox::readNews(changelogText(), running, seen).lines.empty()) {
			pshakux_log("what's new: nothing listed after %s: nothing to show", seen.c_str());
			return;
		}
		openNews(seen, Screen::Library);
	}

	void drawNewsPage()
	{
		ui::NewsView v;
		v.head.logo = uiLogo();
		v.head.title = newsPage.title;
		v.head.subtitle = newsPage.subtitle;
		for (const ogbox::News::Line &l : newsPage.news.lines) {
			v.lines.push_back({ static_cast<int>(l.kind), l.text, l.section });
		}
		v.empty = "The list of changes (CHANGELOG.md) is missing from OGBox's folder. Install this version again to put it back "
			"(Settings > Updates).";
		/* UP and DOWN held, either stick; L1 / R1 a page; L2 / R2 the start and the end */
		if (menuPad.held & PAD_DOWN) {
			v.move += 0.7f;
		}
		if (menuPad.held & PAD_UP) {
			v.move -= 0.7f;
		}
		for (const float s : { menuPad.left_y, menuPad.right_y }) {
			if (std::fabs(s) > 0.2f) {
				v.move += s;
			}
		}
		v.move = std::max(-1.5f, std::min(1.5f, v.move));
		const uint32_t p = menuPad.pressed;
		v.page = (p & PAD_R1) ? 1 : (p & PAD_L1) ? -1 : menuPad.r2 > 0.55f ? 2 : menuPad.l2 > 0.55f ? -2 : 0;
		v.fresh = newsPage.fresh;
		newsPage.fresh = false;
		v.footer = { { "UD", "Scroll" }, { "L1", "Page up" }, { "R1", "Page down" }, { "O", "Back" } };
		v.footerRight = std::string("OGBox ") + pshakux_build_label();
		bd.key = "news";
		bd.blur = ui::Tex{};
		bd.tint = 0;
		bd.focus = ImVec2(0.2f, 0.3f);
		bd.strength = 0.6f;
		ImDrawList *dl = beginUiScreen("##news");
		ui::drawNews(dl, ImVec2(static_cast<float>(width), static_cast<float>(height)), v);
		endUiScreen();
	}

	/* In a game the page isn't there (the game's picture has the screen): the same lines as a popup's text. */
	std::string whatsNewText() const
	{
		const ogbox::News n = ogbox::readNews(changelogText(), pshakux_build_version(), "");
		std::string out;
		int versions = 0;
		for (const ogbox::News::Line &l : n.lines) {
			if (l.kind == ogbox::News::Kind::Version && ++versions > 1) {
				break;   // this version's
			}
			if (l.kind == ogbox::News::Kind::Version) {
				continue;
			}
			out += l.kind == ogbox::News::Kind::Bullet ? "\n\xE2\x80\xA2 " + l.text : (out.empty() ? "" : "\n\n") + l.text;
		}
		return out.empty() ? std::string("The list of changes (CHANGELOG.md) is missing from OGBox's folder.") : out;
	}

	/* 0.0.6: Settings > About's credits: who made what OGBox is built on. */
	static std::vector<std::pair<std::string, std::string>> credits()
	{
		return {
			{ "OGBox", "by Press5elect: the PS5 port, its menus, the logo and the native CPU backend." },
			{ "hakuX", "by rfandango and its contributors (GPL-3.0-or-later): the emulator. hakuX-lr's graphics, audio, disc and "
				"kernel work by PortareOS and its contributors." },
			{ "xemu", "The MCPX APU (LGPL-2.1-or-later), and raddad772's measurements of the Xbox's voice processor on a real "
				"console (xemu pull request #3105), by way of CallistoNTG's hakuX port." },
			{ "DSP56300", "Hatari's DSP56300 emulation (GPL-2.0-or-later), and its JIT." },
			{ "Cxbx-Reloaded", "The rules for which rdtsc instructions to patch (GPL-2.0-or-later)." },
			{ "nxdk", "The Xbox kernel's export table (CC0)." },
			{ "Mesa (RADV)", "The Vulkan driver (MIT and other permissive licences); its PS5 parts by Mihawk." },
			{ "PS5 Vulkan and the payload SDK", "Mihawk's PS5_Vulkan and platform layer; John Tornblom and ps5-payload-dev's SDK." },
			{ "FidelityFX FSR 1.0", "AMD's EASU upscaler and RCAS sharpening (MIT)." },
			{ "SMAA", "Jorge Jimenez, Jose I. Echevarria, Belen Masia, Fernando Navarro and Diego Gutierrez (MIT)." },
			{ "Dear ImGui", "Omar Cornut and contributors (MIT): the menus' drawing." },
			{ "Network shares", "libsmb2 and libnfs by Ronnie Sahlberg (LGPL-2.1-or-later)." },
			{ "Disc images", "libchdr (BSD-3-Clause), with the LZMA SDK, zstd and dr_flac." },
			{ "Covers and descriptions", "libretro's thumbnails, MobCat's box art (its scans and thumbnails) and database, and Wikipedia's articles (CC BY-SA 4.0)." },
			{ "Game data", "Redump's disc database (CC BY-SA 4.0); the patches' and trainers' authors are named beside each one." },
			{ "Everything else", "LEGAL.txt, NOTICE.txt and licenses/ in OGBox's folder name every part, its authors and its licence." },
		};
	}

	/* FQ: Settings > Network and shares: the Xbox dashboard (Xbox Live's account pages) and the steps to
	 * sign up for Insignia. OGBox includes no Xbox file: the dashboard is the player's own, copied from
	 * their Xbox to the hard disk's C: drive. 1.0.4: Insignia is a game's choice (Online mode gone): a
	 * game's page says what it turns off. */
	void insigniaRows(const std::string &hdd, std::vector<ui::SetRow> &rows, std::vector<RowAct> &acts)
	{
		if (forGame) {
			actionRow("ins_game", "With Insignia on", "no mods or cheats", "Insignia bans players whose games run with "
				"frame-rate patches, mods, cheats, trainers or a faster speed, and OGBox keeps them all off for a game on "
				"Insignia: its Game Patches screen doesn't open. Your choices there stay as they were and come back "
				"when Insignia is off.", nullptr, rows, acts, ui::Icon::Info);
			return;
		}
		/* 1.0.4: Insignia's own steps (insignia.live/connect, as for xemu), in one row: its popup has the six */
		const bool dash = dashboardPresent(hdd);
		actionRow("ins_guide", "Sign up for Insignia", "6 steps", "How to register this console with Insignia and get an "
			"Xbox Live account, step by step: press X to read them.",
			[this, hdd, dash]() {
				openPopup("Sign up for Insignia",
					"1. Start at insignia.live/connect (on a computer or phone). Choose Xbox Live, and for \"Which console "
					"or emulator will you use?\" choose Xemu (OGBox connects as it does).\n\n"
					"2. Get the Setup Assistant: the latest from github.com/insignia-live/setup-assistant-release/releases, "
					"Insignia-Setup.iso, or default.xbe in a folder of its own. Put it with your games.\n\n"
					"3. Register this console, once: on the Setup Assistant's page press Xbox Live to turn it on, start it, "
					"register the Xbox and wait for the message that it was registered.\n\n"
					"4. Test the connection: exit the Setup Assistant, turn Xbox dashboard on Insignia on, open the Xbox "
					"dashboard (Open the Xbox dashboard, here) and run the Connection Test in its Xbox Network Settings." +
					std::string(dash ? "" : " OGBox doesn't include the dashboard: copy xboxdash.xbe and its folders from your "
						"own Xbox's C: drive (dashboard 5960) to " + hdd + "/Partition2.") + "\n\n"
					"5. Your subscription: give your email address in step 6 of insignia.live/connect to get your "
					"subscription address, then make or recover your account in the dashboard's Xbox Live pages.\n\n"
					"6. Play: on a game's page press Xbox Live to turn it on, start the game and sign in from its Xbox Live "
					"menu. While it is on, its patches, mods, cheats and trainers stay off.",
					{ "OK" }, [](int) {});
			}, rows, acts, ui::Icon::Info);
		if (dash && library) {
			actionRow("dash_open", "Open the Xbox dashboard", "start", "Your Xbox dashboard from the hard disk's C: drive, with "
				"no disc: its Xbox Network Settings test the connection, its Xbox Live pages make or recover an account (with "
				"Xbox dashboard on Insignia on).",
				[this]() {
					if (!startPath.empty()) {
						return;
					}
					leaveSettings();   // the settings written first: the dashboard runs with this connection
					pshakux_log("settings: the Xbox dashboard asked for (Network and shares)");
					startGame("none", std::string(), 2);   // 1.0.4: with a game's checks
				}, rows, acts, ui::Icon::Dash);
		} else if (!dash) {
			actionRow("dash_open", "Open the Xbox dashboard", "not on the hard disk", "OGBox doesn't include the Xbox dashboard. "
				"Copy xboxdash.xbe and its folders from your own Xbox's C: drive (dashboard 5960) to " + hdd + "/Partition2; "
				"this entry starts it then.", nullptr, rows, acts, ui::Icon::Dash);
		}
	}

	/* 1.1.5: Quick setup, the picture's presets (ogbox_settings.cpp presets()). Its value is worked out from the
	 * settings, not kept: "Custom" when they are none of them. Chosen in a popup, so no stray LEFT or RIGHT
	 * replaces a player's own values. */
	std::string presetName(bool game) const
	{
		const int at = ogbox::presetOf([&](const char *k) { return game ? prefs.value(k) : prefs.global(k); });
		return at < 0 ? std::string("Custom") : std::string(ogbox::presets()[static_cast<size_t>(at)].name);
	}

	void presetRow(std::vector<ui::SetRow> &rows, std::vector<RowAct> &acts)
	{
		const std::string now = presetName(forGame);
		actionRow("preset", "Quick setup", now, "Sets the picture in one go: Original, Performance or Beautiful. Every setting can "
			"still be changed after it (it says Custom then).", [this, now]() {
				std::string text = "Replaces the settings for resolution, edges, sharpness, textures and shadows" +
					std::string(forGame ? " of this game" : "") + ". Now: " + now + ".";
				std::vector<std::string> items;
				int first = 0;
				for (const ogbox::Preset &p : ogbox::presets()) {
					text += "\n\n" + std::string(p.name) + ": " + p.text;
					first = now == p.name ? static_cast<int>(items.size()) : first;
					items.push_back(p.name);
				}
				if (forGame) {
					items.push_back("Default");
					text += "\n\nDefault: as Settings has them for every game.";
				}
				items.push_back("Go back");
				if (now == "Custom") {
					first = static_cast<int>(items.size()) - 1;
				}
				openPopup("Quick setup", text, items, [this](int i) { applyPreset(i); }, first);
			}, rows, acts, ui::Icon::Gear);
	}

	void applyPreset(int i)
	{
		const std::vector<ogbox::Preset> &all = ogbox::presets();
		const bool follow = forGame && i == static_cast<int>(all.size());
		if (i < 0 || (i >= static_cast<int>(all.size()) && !follow)) {
			return;
		}
		keepPage([&]() {
			for (const auto &v : all[follow ? 0 : static_cast<size_t>(i)].values) {   // (the same keys in each)
				const ogbox::Option *o = ogbox::option(v.first);
				if (!o) {
					continue;
				}
				if (!follow) {
					setValueNow(*o, v.second);
				} else if (!prefs.override_(o->key).empty()) {
					prefs.setOverride(o->key, std::string());
					afterGameChange(*o);
				}
			}
		});
		const std::string name = follow ? "Default" : all[static_cast<size_t>(i)].name;
		pshakux_log("settings: Quick setup: %s%s", name.c_str(), forGame ? " (this game)" : "");
		showToast("Quick setup: " + name);
	}

	/* The page's rows and what each does. */
	void settingsModel(int page, std::vector<ui::SetRow> &rows, std::vector<RowAct> &acts)
	{
		const std::string hdd = boot.hdd.empty() ? ogbox::storagePath("hdd") : boot.hdd;
		if (page == SP_PICTURE) {
			presetRow(rows, acts);
		}
		const bool showAll = prefs.global("show_advanced") == "1";
		int folded = 0, unfolded = 0;   // 1.1.5: the page's detailed settings not shown, and those shown on asking
		for (const auto &grp : setGroups(page)) {
			bool any = false;
			const auto heading = [&]() {
				if (!any && !grp.first.empty()) {
					groupRow(grp.first, rows, acts);
				}
				any = true;
			};
			for (const std::string &key : grp.second) {
				const ogbox::Option *o = ogbox::option(key);
				if (!o || (forGame && !o->perGame) || (key == "rain" && prefs.global("theme") != "code") ||
					(key == "insignia" && !forGame)) {   // 1.0.4: Insignia, a game's choice only
					continue;
				}
				/* the page's value of a key, as optionRow reads it */
				const auto pageValue = [this](const char *k) {
					const std::string own = forGame ? prefs.override_(k) : std::string();
					return own.empty() ? prefs.global(k) : own;
				};
				if (!ogbox::applies(key, pageValue)) {   // 1.0.4: only where it does something (its own setting first)
					continue;
				}
				if (ogbox::detail(key)) {
					const std::string own = forGame ? prefs.override_(key) : prefs.global(key);
					if (forGame ? own.empty() : own.empty() || own == o->def) {   // (a changed one shows anyway)
						if (!showAll) {
							folded++;
							continue;
						}
						unfolded++;
					}
				}
				heading();
				optionRow(*o, rows, acts);
			}
			/* the group's own actions, under its heading (which they bring when none of its options shows) */
			if (page == SP_PICTURE && grp.first == "HDR") {
				/* 0.0.9: the HDR test screen: in the library's settings (where its input is read: libraryInput),
				 * not a game's */
				if (library && !forGame && hdrPipeline != VK_NULL_HANDLE) {
					heading();
					actionRow("hdrcal", "Adjust HDR brightness", hdrOn ? "open" : "needs HDR on",
						"A test screen for your TV: its peak brightness for the highlights, then the white level.",
						[this]() { openHdrCal(); }, rows, acts, ui::Icon::Gear);
				}
			} else if (page == SP_NETWORK && grp.first == "Xbox Live") {
				heading();
				insigniaRows(hdd, rows, acts);   // FQ
			} else if (page == SP_XBOX && grp.first == "Xbox hard disk") {
				/* 0.0.6: the Xbox hard disk's saves here (its place: About); not in a running game's settings,
				 * where the manager can't be shown (the game has the hard disk; the game list's page has it) */
				if (library) {
					heading();
					actionRow("hdd", "Saves and caches", "open", "The games' saves on the Xbox hard disk: copy them to a "
						"USB drive or the console's backups, bring saves in, delete them; empty the cache drives.",
						[this]() { openHdd(0); }, rows, acts, ui::Icon::Console);
				}
			} else if (page == SP_ADVANCED && grp.first == "Diagnostics") {
				/* 1.0.4: the storage write test (platform/ps5_broker.h), in the game list's settings only (a game's
				 * start relaunches OGBox, which ends it) */
				if (library && !forGame) {
					heading();
					actionRow("writetest", "Storage write test", writeTestLine(), "Takes about 10 minutes; writes and then "
						"deletes about 8 GiB on the console's storage or in the data folder. It measures how fast OGBox, and "
						"a helper of its own sent to the payload loader, can write there; the numbers go into the boot log.",
						[this]() { askWriteTest(); }, rows, acts, ui::Icon::Gear);
				}
			}
		}
		if (folded || unfolded) {
			groupRow("More", rows, acts);
			actionRow("more", folded ? "Show " + std::to_string(folded) + (folded == 1 ? " more setting" : " more settings")
				: std::string("Show fewer settings"), "", folded ? "The detailed settings of every page, and the Advanced page. Most games "
				"never need them." : "Puts the detailed settings away again. One that is changed stays in sight.",
				[this, showAll]() {
					keepPage([&]() { prefs.setGlobal("show_advanced", showAll ? "0" : "1"); });
				}, rows, acts, ui::Icon::Gear);
		}
		switch (page) {
		case SP_NETWORK:
			if (!forGame) {
				shareRows(rows, acts);
			}
			break;
		case SP_LIST:
			if (!haveDash) {
				groupRow("The Xbox dashboard", rows, acts);
				actionRow("dash", "Not on the hard disk", "hidden", "OGBox doesn't include the Xbox dashboard. To use yours, put "
					"xboxdash.xbe (with its files) on the hard disk's C: drive, " + hdd + "/Partition2; its card shows then.",
					nullptr, rows, acts, ui::Icon::Dash);
			}
			break;
		case SP_UPDATES:
			actionRow("check", "Look for an update now", updateLine(), "Asks GitHub whether a newer OGBox is out and offers it with "
				"what is new. Nothing is downloaded without asking; your settings, the hard disk, states and games stay.",
				[this]() { checkForUpdate(); }, rows, acts, ui::Icon::Check);
			/* 1.0.4: the version before the last update, kept: put back (on the game list's settings only, as
			 * an update's install is answered there) */
			if (library) {
				const PS5Update::Status ps = PS5Update::GetStatus();
				if (!ps.previous.empty()) {
					actionRow("back", "Go back to " + ps.previous_label, previousSize(ps.previous_bytes), "Puts back the "
						"version OGBox was before the last update, kept in its folder (.previous) until the next update, and "
						"closes OGBox. Your settings, the Xbox hard disk, states and games stay.", [this]() { askRollBack(); },
						rows, acts, ui::Icon::Back);
				}
			}
			/* 1.0.3: the Xbox scene's trainers xbased keeps, downloaded only from here (ogbox_fixes_fetch.h); in
			 * the game list's settings (its ticks show how far it is) */
			if (library) {
				/* 1.0.4: the player's games' only first (yourTitles); every game's below */
				actionRow("cheats", "Download cheats for your games", yourCheatsLine(), "Downloads the cheat files (.etm and .xbtf "
					"trainers) of the games OGBox has seen: those in the folders the game list opened, played, or with saves on "
					"the Xbox hard disk. From xbased's repository on GitHub into " + ogbox::storagePath("trainers") + "; each game's "
					"appear on its Mods screen. They are third-party files, not part of OGBox, made by the Xbox scene's trainer "
					"makers: use them only with games you own. Files already there are kept as they are.",
					[this]() { downloadCheats(true); }, rows, acts, ui::Icon::Puzzle);
				unsigned at = 0, of = 0;
				actionRow("cheatsall", "Download all cheats", ogbox::fixes::CheatsRunning(at, of) ? cheatsLine() : "every game's", "Downloads every game's cheat files from xbased's "
					"repository, the same way. A game's page also downloads its own when it has none.",
					[this]() { downloadCheats(false); }, rows, acts, ui::Icon::Puzzle);
			}
			/* 0.0.6: this version's release notes (the README beside eboot.bin) */
			actionRow("news", "What's New?", "every version", "What was added, changed and fixed in each version, newest first.",
				[this]() {
					if (library) {
						openNews(std::string(), Screen::Settings);
					} else {
						openPopup(std::string("What's new in OGBox ") + pshakux_build_label(), "The right stick scrolls.\n\n" + whatsNewText(),
							{ "Close" }, [](int) {});
					}
				},
				rows, acts, ui::Icon::Info);
			break;
		case SP_ABOUT:
			/* 0.0.6: the version, where OGBox keeps its data and the Xbox hard disk, and the credits */
			actionRow("ver", "OGBox", pshakux_build_label(), "", nullptr, rows, acts);
			groupRow("Data folder", rows, acts);
			actionRow("root", "Now", ogbox::storageRoot(), "Where OGBox keeps the Xbox hard disk, the caches, the covers and the "
				"screenshots. A USB drive is recommended: the console slows a title's writes to its own storage down after a few GB, "
				"which slows games; on a USB drive it doesn't.", nullptr, rows, acts, ui::Icon::Folder);
			actionRow("free", "Free there", ogbox::freeSpaceText(ogbox::storageRoot()), "", nullptr, rows, acts);
			actionRow("move", "Choose another place", "moves them there", "Choose another folder or drive (a USB drive is "
				"recommended); OGBox moves its "
				"data there and keeps using it.", [this]() { openStorage(false); }, rows, acts, ui::Icon::Usb);
			actionRow("hddpath", "Xbox hard disk", hdd, "", nullptr, rows, acts, ui::Icon::Console);
			groupRow("Credits", rows, acts);
			for (const auto &c : credits()) {
				actionRow("cr." + c.first, c.first, "", c.second, nullptr, rows, acts);
			}
			break;
		case SP_GAME_RESET:
			actionRow("reset", "Set everything to Default", std::to_string(prefs.overrides()) + " changed",
				"Every setting of this game back to Default.", [this]() {
					/* the settings it had, then what follows from each in a running game (afterGameChange) */
					std::vector<const ogbox::Option *> had;
					for (const ogbox::Option &o : ogbox::options()) {
						if (!prefs.override_(o.key).empty()) {
							had.push_back(&o);
						}
					}
					prefs.clearOverrides();
					bool pad = false;
					for (const ogbox::Option *o : had) {
						pad = pad || o->section == ogbox::Section::Controller;
						afterGameChange(*o);
					}
					if (pad) {
						loadPadMap();
					}
					pshakux_log("settings: %s: every setting back to the app's", forGameKey.c_str());
					showToast("This game uses the Default settings again");
				}, rows, acts);
			break;
		default:
			break;
		}
	}

	std::string setPageSub(int page, ImU32 *dot, bool *warn)
	{
		const auto lab = [this](const char *key) {
			const ogbox::Option *o = ogbox::option(key);
			return o ? ogbox::Settings::label(*o, forGame ? prefs.value(key) : prefs.global(key)) : std::string();
		};
		switch (page) {
		case SP_PICTURE: return presetName(forGame);
		case SP_EFFECTS: {
			const std::string up = forGame ? prefs.value("tex_upscale") : prefs.global("tex_upscale");
			return up.empty() || up == "0" ? std::string() : "textures " + lab("tex_upscale");
		}
		case SP_PERF: return lab("speed_limit") + " \xC2\xB7 " + lab("audio_mixing");
		case SP_XBOX: return lab("language") + " \xC2\xB7 " + lab("av_pack");
		case SP_CONTROLLER: {
			int changed = 0;
			for (const ogbox::Option &o : ogbox::options()) {
				if (o.section == ogbox::Section::Controller) {
					const std::string v = forGame ? prefs.override_(o.key) : prefs.global(o.key);
					changed += forGame ? !v.empty() : v != o.def;
				}
			}
			return changed ? std::to_string(changed) + " changed" : std::string();
		}
		case SP_ADVANCED: *warn = true; return "experimental";
		case SP_NETWORK: {
			if (forGame) {   // 1.0.4: the game's Insignia
				const std::string own = prefs.override_("insignia");
				const bool on = (own.empty() ? prefs.global("insignia") : own) == "1";
				*dot = on ? ui::P().ok : 0;
				return on ? "Xbox Live: Insignia" : "Insignia off";
			}
			const std::string net = prefs.global("network");
			*dot = net.empty() || net == "0" || net == "off" ? 0 : ui::P().ok;
			const size_t n = shares.shares.size();
			return lab("network") + (n ? " \xC2\xB7 " + std::to_string(n) + (n == 1 ? " share" : " shares") : std::string());
		}
		case SP_LIST: return prefs.global("list_covers") == "0" ? "no covers" : "with covers";
		case SP_INTERFACE: return lab("theme");
		case SP_UPDATES: return updateLine();
		case SP_ABOUT: return pshakux_build_label();   // 0.0.6: the version only
		case SP_GAME_RESET: return std::to_string(prefs.overrides()) + " changed";
		default: return std::string();
		}
	}

	void openSettingsPage(int page)
	{
		const std::vector<int> pages = setPages();
		const auto it = std::find(pages.begin(), pages.end(), page);
		setNavSel = it == pages.end() ? 0 : static_cast<int>(it - pages.begin());
		setRowSel = 0;
		setFocusNav = false;
	}

	void leaveSettings()
	{
		kb.close(false);
		form.open = false;
		if (!library) {
			pshakux_log("quick menu: back from the game's settings");
			qm.sub = Quick::Sub::None;
			prefs.load(runKey);
			return;
		}
		prefs.flush();   // 0.0.7: written as the settings close
		screen = Screen::Library;
		screenSince = now_seconds();
		reopenGamePage();
	}

	void settingsInput(uint32_t p)
	{
		if (form.open) {
			formInput(p);
			return;
		}
		const std::vector<int> pages = setPages();
		setNavSel = std::max(0, std::min(static_cast<int>(pages.size()) - 1, setNavSel));
		const int page = pages[static_cast<size_t>(setNavSel)];
		if (page == SP_NETWORK) {
			readSharesOnce();
		}
		std::vector<ui::SetRow> rows;
		std::vector<RowAct> acts;
		settingsModel(page, rows, acts);
		const auto selectable = [&](int i) {
			return i >= 0 && i < static_cast<int>(rows.size()) && rows[static_cast<size_t>(i)].kind != ui::SetRow::Kind::Group;
		};
		if (setFocusNav) {
			const int n = static_cast<int>(pages.size());
			if (p & PAD_UP) {
				setNavSel = (setNavSel + n - 1) % n;
				setRowSel = 0;
			}
			if (p & PAD_DOWN) {
				setNavSel = (setNavSel + 1) % n;
				setRowSel = 0;
			}
			if (p & (PAD_CROSS | PAD_RIGHT)) {
				int first = 0;
				while (first < static_cast<int>(rows.size()) && !selectable(first)) {
					first++;
				}
				if (first < static_cast<int>(rows.size())) {
					setRowSel = first;
					setFocusNav = false;
				}
			}
			if (p & PAD_CIRCLE) {
				leaveSettings();
			}
			return;
		}
		if (!selectable(setRowSel)) {
			int first = 0;
			while (first < static_cast<int>(rows.size()) && !selectable(first)) {
				first++;
			}
			setRowSel = first;
		}
		if (p & PAD_UP) {
			int i = setRowSel - 1;
			while (i >= 0 && !selectable(i)) {
				i--;
			}
			if (i >= 0) {
				setRowSel = i;
			} else {
				ui::listEdge();
			}
		}
		if (p & PAD_DOWN) {
			int i = setRowSel + 1;
			while (i < static_cast<int>(rows.size()) && !selectable(i)) {
				i++;
			}
			if (i < static_cast<int>(rows.size())) {
				setRowSel = i;
			} else {
				ui::listEdge();
			}
		}
		if (p & PAD_CIRCLE) {
			setFocusNav = true;
			return;
		}
		if (p & PAD_SQUARE) {
			if (setRowSel < static_cast<int>(acts.size()) && acts[static_cast<size_t>(setRowSel)].square) {
				acts[static_cast<size_t>(setRowSel)].square();
			} else if (resettablePage(page)) {
				/* the settings' rows only: a share's TRIANGLE removes the share, not a setting */
				std::vector<std::function<void()>> resets;
				for (size_t k = 0; k < acts.size() && k < rows.size(); k++) {
					if (acts[k].reset && rows[k].kind != ui::SetRow::Kind::Share) {
						resets.push_back(acts[k].reset);
					}
				}
				openPopup("Reset " + std::string(setPageName(page)) + "?", forGame ? "This game's settings here are removed, and it uses "
					"Default again." : "Every setting here goes back to how OGBox comes.", { "Reset them", "Go back" }, [this, resets](int i) {
						if (i == 0) {
							for (const std::function<void()> &reset : resets) {
								reset();
							}
							showToast("Reset");
						}
					}, 1);
			}
			return;
		}
		if (setRowSel >= static_cast<int>(acts.size())) {
			return;
		}
		const RowAct &a = acts[static_cast<size_t>(setRowSel)];
		if ((p & PAD_LEFT) && a.step) {
			a.step(-1);
		} else if ((p & PAD_LEFT) && !a.step) {
			setFocusNav = true;
		}
		if ((p & PAD_RIGHT) && a.step) {
			a.step(1);
		}
		if (a.number && (p & (PAD_L1 | PAD_R1)) && a.step) {
			a.step((p & PAD_R1) ? 30 : -30);
		}
		if ((p & PAD_CROSS) && (a.press || a.step)) {
			if (a.press) {
				a.press();
			} else {
				a.step(1);
			}
		}
		if ((p & PAD_TRIANGLE) && a.reset) {
			a.reset();
		}
	}

	void drawSettingsScreen()
	{
		const std::vector<int> pages = setPages();
		setNavSel = std::max(0, std::min(static_cast<int>(pages.size()) - 1, setNavSel));
		const int page = pages[static_cast<size_t>(setNavSel)];
		if (!forGame) {
			readSharesOnce();
		}
		const ImVec2 S(static_cast<float>(width), static_cast<float>(height));
		ui::SettingsView v;
		v.logo = uiLogo();
		v.title = "Settings";
		v.subtitle = forGame ? forGameTitle + " \xC2\xB7 settings for this game" : std::string();
		v.right = forGame ? forGameKey : std::string();
		for (size_t i = 0; i < pages.size(); i++) {
			ui::SetNav n;
			n.name = setPageName(pages[i]);
			n.sub = setPageSub(pages[i], &n.dot, &n.warn);
			n.gapBefore = !forGame ? pages[i] == SP_NETWORK : pages[i] == SP_GAME_RESET;
			v.nav.push_back(n);
		}
		v.navSel = setNavSel;
		v.focusNav = setFocusNav;
		v.pageTitle = setPageName(page);
		if (page == SP_ADVANCED) {
			v.banner = "Experimental settings: they might crash the console.";
			v.bannerWarn = true;
		} else if (forGame && page != SP_GAME_RESET) {
			v.banner = "Only this game's: a setting marked \"Default\" follows Settings; TRIANGLE puts one back.";
		}
		std::vector<RowAct> acts;
		settingsModel(page, v.rows, acts);
		v.rowSel = setRowSel;
		if (page == SP_CONTROLLER) {
			/* 0.0.6: the buttons on the controller's picture instead of rows (still chosen with UP and DOWN) */
			for (int i = 0; i < static_cast<int>(ogbox::XboxControl::Count); i++) {
				const char *key = ogbox::padKey(static_cast<ogbox::XboxControl>(i));
				for (ui::SetRow &r : v.rows) {
					if (r.key == key) {
						r.hidden = true;
						ui::PadCallout c;
						c.key = key;
						c.name = ogbox::padLabel(static_cast<ogbox::XboxControl>(i));
						c.value = r.choice >= 0 && r.choice < static_cast<int>(r.choices.size()) ? r.choices[static_cast<size_t>(r.choice)] : r.value;
						c.changed = r.changed;
						v.pad.push_back(c);
					}
				}
			}
		}
		if (setFocusNav) {
			v.footer = { { "UD", "Choose" }, { "X", "Open" }, { "O", forGame && !library ? "Back to the game" : "Back" } };
		} else {
			const ui::SetRow *r = setRowSel >= 0 && setRowSel < static_cast<int>(v.rows.size()) ? &v.rows[static_cast<size_t>(setRowSel)] : nullptr;
			v.footer = { { "UD", "Choose" } };
			if (r && (r->kind == ui::SetRow::Kind::Choice || r->kind == ui::SetRow::Kind::Number || r->kind == ui::SetRow::Kind::Toggle)) {
				v.footer.push_back({ "LR", "Change" });
				v.footer.push_back({ "T", "Default" });
			} else if (r && r->kind == ui::SetRow::Kind::Text) {
				v.footer.push_back({ "X", "Type" });
				v.footer.push_back({ "T", "Clear" });
			} else if (r && r->kind == ui::SetRow::Kind::Share) {
				v.footer.push_back({ "X", "Edit" });
				v.footer.push_back({ "S", "Test" });
				v.footer.push_back({ "T", "Remove" });
			} else if (r && r->kind == ui::SetRow::Kind::Action) {
				v.footer.push_back({ "X", "Open" });
			}
			if (!(r && r->kind == ui::SetRow::Kind::Share) && resettablePage(page)) {
				v.footer.push_back({ "S", "Reset section" });
			}
			v.footer.push_back({ "O", "Sections" });
		}
		v.footerRight = std::string("OGBox ") + pshakux_build_label();
		bd.strength = std::min(bd.strength, 0.6f);
		// in a game: over the paused picture, darkened
		ImDrawList *dl = beginUiScreen(library ? "##settings" : "##gamesettings", library ? Ground::Full : Ground::Dim);
		ui::drawSettings(dl, S, v);
		if (form.open) {
			drawShareForm(dl, S);
		}
		endUiScreen();
	}

	// ---- the network shares (Settings > Network) --------------------------------------------------

	void readSharesOnce()
	{
		if (sharesRead) {
			return;
		}
		sharesRead = true;
		std::string why;
		if (!ogbox::readShares(kNetworkFile, shares, &why)) {
			pshakux_log("settings: %s cannot be read (%s): no shares", kNetworkFile, why.c_str());
		}
		// each share's mount, as startFileLayer made it
		std::vector<std::string> mounts;
		for (unsigned i = 0; ps5vfs_mount_point(i); i++) {
			mounts.push_back(ps5vfs_mount_point(i));
		}
		for (ogbox::Share &s : shares.shares) {
			for (const std::string &m : mounts) {
				if (m == "/smb/" + ogbox::shareMountName(s.name, {})) {
					s.mount = m;
				}
			}
			if (!s.mount.empty()) {
				testShare(s.mount);
			}
		}
	}

	std::vector<std::string> mountsTaken() const
	{
		std::vector<std::string> m;
		for (unsigned i = 0; ps5vfs_mount_point(i); i++) {
			m.push_back(ps5vfs_mount_point(i));
		}
		return m;
	}

	/* Lists a share's folder on a thread of its own: whether it answers, and how much is there. */
	std::shared_ptr<ShareTest> testShare(const std::string &mount)
	{
		auto t = std::make_shared<ShareTest>();
		shareTests[mount] = t;
		std::thread([t, mount]() {
			int items = 0;
			bool ok = false;
			std::string error;
			if (ps5vfs_dir *d = ps5vfs_opendir(mount.c_str())) {
				ps5vfs_dirent e;
				while (ps5vfs_readdir(d, &e) == 1) {
					items++;
				}
				ps5vfs_closedir(d);
				ok = true;
			} else {
				std::lock_guard<std::mutex> lock(g_vfsErrorMutex);
				error = g_vfsError.empty() ? std::string("it doesn't answer") : g_vfsError;
			}
			std::lock_guard<std::mutex> lock(t->mutex);
			t->ok = ok;
			t->items = items;
			t->error = error;
			t->done = true;
		}).detach();
		return t;
	}

	void shareRows(std::vector<ui::SetRow> &rows, std::vector<RowAct> &acts)
	{
		groupRow("Network shares", rows, acts);
		for (size_t i = 0; i < shares.shares.size(); i++) {
			const ogbox::Share &s = shares.shares[i];
			ui::SetRow r;
			r.kind = ui::SetRow::Kind::Share;
			r.key = "share." + s.name;
			r.name = s.name;
			r.desc = ogbox::shareAddress(s) + (!s.nfs && !s.user.empty() ? " \xC2\xB7 as " + s.user : std::string());
			r.icon = ui::Icon::Server;
			const auto it = shareTests.find(s.mount);
			if (s.mount.empty()) {
				r.value = "not connected";
				r.dot = ui::P().warn;
			} else if (it == shareTests.end()) {
				r.value = "connected";
				r.dot = ui::P().ok;
			} else {
				std::lock_guard<std::mutex> lock(it->second->mutex);
				if (!it->second->done) {
					r.value = "connecting\xE2\x80\xA6";
				} else if (it->second->ok) {
					r.value = "connected \xC2\xB7 " + std::to_string(it->second->items) + " items";
					r.dot = ui::P().ok;
				} else {
					r.value = "not reachable";
					r.dot = ui::P().warn;
				}
			}
			rows.push_back(r);
			RowAct a;
			a.press = [this, i]() { openShareForm(static_cast<int>(i)); };
			a.square = [this, i]() {
				ogbox::Share &sh = shares.shares[i];
				if (sh.mount.empty()) {
					std::string why;
					if (!ogbox::mountShare(sh, shares, mountsTaken(), &why)) {
						showToast(sh.name + ": " + why);
						return;
					}
				}
				testShare(sh.mount);
			};
			a.reset = [this, i]() {
				const std::string name = shares.shares[i].name;
				openPopup("Remove " + name + "?", "It goes from the list and from " + std::string(kNetworkFile) + "; the files on the "
					"server stay.", { "Remove it", "Go back" }, [this, i](int k) {
						if (k == 0 && i < shares.shares.size()) {
							ogbox::unmountShare(shares.shares[i]);
							const std::string name2 = shares.shares[i].name;
							shares.shares.erase(shares.shares.begin() + static_cast<long>(i));
							saveShares();
							showToast(name2 + " removed");
							setRowSel = std::max(0, setRowSel - 1);
						}
					}, 1);
			};
			acts.push_back(a);
		}
		actionRow("addshare", "Add a network share", "SMB or NFS", "Games on a NAS or a PC: they show in the library's Network tab. "
			"Saved to " + std::string(kNetworkFile) + ".", [this]() { openShareForm(-1); }, rows, acts, ui::Icon::Plus);
	}

	void saveShares()
	{
		std::string why;
		if (!ogbox::writeShares(kNetworkFile, shares, &why)) {
			showToast(std::string(kNetworkFile) + " cannot be written: " + why);
			pshakux_log("settings: %s cannot be written: %s", kNetworkFile, why.c_str());
		} else {
			pshakux_log("settings: %s: %zu shares", kNetworkFile, shares.shares.size());
		}
		placesRead = -100.0;
		if (library && folder.empty() && !listing) {
			openFolder(folder);
		}
	}

	void openShareForm(int index)
	{
		readSharesOnce();
		form = ShareForm{};
		form.open = true;
		form.index = index;
		form.since = now_seconds();
		{
			auto found = std::make_shared<ShareForm::Found>();
			form.found = found;
			std::thread([found]() {
				pshakux_thread_named("ogbox-servers");
				std::vector<ogbox::FoundServer> list = ogbox::findServers();
				pshakux_log("settings: %zu SMB servers on the network", list.size());
				for (const auto &f : list) {
					pshakux_log("settings:   %s %s", f.ip.c_str(), f.name.c_str());
				}
				std::lock_guard<std::mutex> lock(found->mutex);
				found->servers = std::move(list);
				found->done = true;
			}).detach();
		}
		if (index >= 0 && index < static_cast<int>(shares.shares.size())) {
			form.s = shares.shares[static_cast<size_t>(index)];
		}
		pshakux_log("settings: %s a network share", index < 0 ? "adding" : "editing");
	}

	enum FormRow { FR_NAME, FR_PROTOCOL, FR_HOST, FR_PATH, FR_USER, FR_PASSWORD, FR_SAVE, FR_SAVE_ANYWAY };

	std::vector<int> formRows() const
	{
		std::vector<int> r = { FR_NAME, FR_PROTOCOL, FR_HOST, FR_PATH };
		if (!form.s.nfs) {
			r.push_back(FR_USER);
			r.push_back(FR_PASSWORD);
		}
		r.push_back(FR_SAVE);
		if (form.bad) {
			r.push_back(FR_SAVE_ANYWAY);
		}
		return r;
	}

	void formInput(uint32_t p)
	{
		if (form.test) {
			/* connecting: CIRCLE stops waiting for the answer (a server that is down takes the SMB
			 * timeout, twice for a guest); the share is let go and the form stays, as after no answer */
			if (p & PAD_CIRCLE) {
				form.test.reset();
				ogbox::unmountShare(form.s);
				form.status = "Stopped before " + form.s.host + " answered: not saved. Try again, or save it as it is.";
				form.bad = true;
				pshakux_log("settings: the share test was stopped (CIRCLE)");
			}
			return;
		}
		const std::vector<int> rows = formRows();
		const int n = static_cast<int>(rows.size());
		form.sel = std::max(0, std::min(n - 1, form.sel));
		if (p & PAD_UP) {
			if (form.sel == 0) {
				ui::listEdge();
			}
			form.sel = std::max(0, form.sel - 1);
		}
		if (p & PAD_DOWN) {
			if (form.sel >= n - 1) {
				ui::listEdge();
			}
			form.sel = std::min(n - 1, form.sel + 1);
		}
		if (p & PAD_CIRCLE) {
			form.open = false;
			formRemount();
			return;
		}
		const int row = rows[static_cast<size_t>(form.sel)];
		if (row == FR_PROTOCOL && (p & (PAD_LEFT | PAD_RIGHT | PAD_CROSS))) {
			form.s.nfs = (p & PAD_LEFT) ? false : (p & PAD_RIGHT) ? true : !form.s.nfs;
			return;
		}
		if (!(p & PAD_CROSS)) {
			if ((p & PAD_TRIANGLE) && (row == FR_NAME || row == FR_HOST || row == FR_PATH || row == FR_USER || row == FR_PASSWORD)) {
				formField(row) = std::string();
			}
			return;
		}
		switch (row) {
		case FR_NAME:
			kb.open("Name", form.s.name, ogbox::shareDefaultName(form.s), ui::Keyboard::Kind::Text, false,
				[this](bool ok, const std::string &v) { if (ok) { form.s.name = v; } });
			break;
		case FR_HOST: {
			/* 0.0.3: the servers found on the network to choose from, else typed */
			const auto typed = [this]() {
				kb.open("Server", form.s.host, "192.168.1.10 or a name", ui::Keyboard::Kind::Address, false,
					[this](bool ok, const std::string &v) { if (ok) { form.s.host = v; } });
			};
			std::vector<ogbox::FoundServer> list;
			bool done = false;
			if (form.found) {
				std::lock_guard<std::mutex> lock(form.found->mutex);
				done = form.found->done;
				list = form.found->servers;
			}
			if (form.s.nfs || list.empty()) {
				if (!form.s.nfs && !done) {
					form.status = "Still looking for servers on the network\xE2\x80\xA6 type one, or try again in a moment.";
				}
				typed();
				break;
			}
			std::vector<std::string> items;
			for (const auto &f : list) {
				items.push_back(f.name.empty() ? f.ip : f.name + "   " + f.ip);
			}
			items.push_back("Type an address");
			openPopup("Servers on the network", "These answer on the SMB port. Choose one, or type an address.", items,
				[this, list, typed](int i) {
					if (i >= 0 && i < static_cast<int>(list.size())) {
						form.s.host = list[static_cast<size_t>(i)].ip;
					} else if (i == static_cast<int>(list.size())) {
						typed();
					}
				});
			break;
		}
		case FR_PATH:
			kb.open(form.s.nfs ? "Export and folder" : "Share and folder", form.s.path, form.s.nfs ? "/volume1/games/xbox" : "games/xbox",
				ui::Keyboard::Kind::Address, false, [this](bool ok, const std::string &v) { if (ok) { form.s.path = v; } });
			break;
		case FR_USER:
			kb.open("User", form.s.user, "empty: a guest share", ui::Keyboard::Kind::Text, false,
				[this](bool ok, const std::string &v) { if (ok) { form.s.user = v; } });
			break;
		case FR_PASSWORD:
			kb.open("Password", form.s.password, "", ui::Keyboard::Kind::Text, true,
				[this](bool ok, const std::string &v) { if (ok) { form.s.password = v; } });
			break;
		case FR_SAVE:
			formSave(true);
			break;
		case FR_SAVE_ANYWAY:
			formSave(false);
			break;
		default:
			break;
		}
	}

	std::string &formField(int row)
	{
		switch (row) {
		case FR_NAME: return form.s.name;
		case FR_HOST: return form.s.host;
		case FR_PATH: return form.s.path;
		case FR_USER: return form.s.user;
		default: return form.s.password;
		}
	}

	/* Mounts the form's share (its old mount let go) and lists it; saved once it answers, or at
	 * once without connecting. */
	void formSave(bool connect)
	{
		ogbox::Share &s = form.s;
		const auto strip = [](std::string &t) {
			while (!t.empty() && (t.back() == ' ' || t.back() == '/')) {
				t.pop_back();
			}
			while (!t.empty() && t[0] == ' ') {
				t.erase(0, 1);
			}
		};
		strip(s.host);
		if (s.host.rfind("smb://", 0) == 0 || s.host.rfind("nfs://", 0) == 0) {
			s.host.erase(0, 6);
		}
		if (!s.nfs) {
			while (!s.path.empty() && s.path[0] == '/') {
				s.path.erase(0, 1);
			}
		} else if (!s.path.empty() && s.path[0] != '/') {
			s.path = "/" + s.path;
		}
		if (s.host.empty() || s.path.empty()) {
			form.status = s.host.empty() ? "The server is missing." : s.nfs ? "The export and folder are missing." : "The share and folder are missing.";
			form.bad = false;
			return;
		}
		if (s.name.empty()) {
			s.name = ogbox::shareDefaultName(s);
		}
		if (form.index >= 0 && form.index < static_cast<int>(shares.shares.size())) {
			ogbox::Share &old = shares.shares[static_cast<size_t>(form.index)];
			form.letGo = form.letGo || !old.mount.empty();
			ogbox::unmountShare(old);
		}
		s.mount.clear();
		std::string why;
		if (!ogbox::mountShare(s, shares, mountsTaken(), &why)) {
			form.status = "Not added: " + why + ".";
			form.bad = true;
			return;
		}
		if (!connect) {
			formCommit();
			return;
		}
		form.status = "Connecting to " + s.host + "\xE2\x80\xA6";
		form.bad = false;
		form.test = testShare(s.mount);
	}

	/* The form cancelled: the share edited, when a save that didn't finish let its mount go, mounted
	 * again as it was (its games were gone from the Network tab until OGBox started again). */
	void formRemount()
	{
		if (!form.letGo || form.index < 0 || form.index >= static_cast<int>(shares.shares.size())) {
			return;
		}
		form.letGo = false;
		ogbox::Share &sh = shares.shares[static_cast<size_t>(form.index)];
		if (!sh.mount.empty()) {
			return;
		}
		std::string why;
		if (ogbox::mountShare(sh, shares, mountsTaken(), &why)) {
			testShare(sh.mount);
			pshakux_log("settings: %s mounted again as it was (the edit cancelled)", sh.mount.c_str());
		} else {
			pshakux_log("settings: %s can't be mounted again: %s", sh.name.c_str(), why.c_str());
		}
		placesRead = -100.0;
	}

	void formCommit()
	{
		const std::string name = form.s.name;
		if (form.index >= 0 && form.index < static_cast<int>(shares.shares.size())) {
			shares.shares[static_cast<size_t>(form.index)] = form.s;
		} else {
			shares.shares.push_back(form.s);
		}
		form.open = false;
		saveShares();
		g_networkStatus = std::to_string(shares.shares.size()) + " share(s) from " + kNetworkFile;
		showToast(name + " saved: it's in the library's Network tab");
	}

	/* Each frame while connecting: the test's answer. */
	void formTick()
	{
		if (!form.test) {
			return;
		}
		bool done, ok;
		int items;
		std::string error;
		{
			std::lock_guard<std::mutex> lock(form.test->mutex);
			done = form.test->done;
			ok = form.test->ok;
			items = form.test->items;
			error = form.test->error;
		}
		if (!done) {
			return;
		}
		form.test.reset();
		if (ok) {
			pshakux_log("settings: share %s answers (%d items)", form.s.mount.c_str(), items);
			formCommit();
		} else {
			form.status = "No answer: " + error + ". Check the server, the share and the account, or save it as it is.";
			form.bad = true;
			ogbox::unmountShare(form.s);
		}
	}

	void drawShareForm(ImDrawList *dl, ImVec2 S)
	{
		formTick();
		if (!form.open) {
			return;
		}
		ui::FormView f;
		f.title = form.index < 0 ? "Add a network share" : "Edit " + form.s.name;
		const std::vector<int> rows = formRows();
		for (const int r : rows) {
			ui::SetRow row;
			row.key = "f" + std::to_string(r);
			switch (r) {
			case FR_NAME:
				row.kind = ui::SetRow::Kind::Text;
				row.name = "Name";
				row.value = form.s.name;
				row.placeholder = ogbox::shareDefaultName(form.s).empty() ? "how the library shows it" : ogbox::shareDefaultName(form.s);
				break;
			case FR_PROTOCOL:
				row.name = "Protocol";
				row.choices = { "SMB", "NFS" };
				row.choice = form.s.nfs ? 1 : 0;
				break;
			case FR_HOST:
				row.kind = ui::SetRow::Kind::Text;
				row.name = "Server";
				row.value = form.s.host;
				row.placeholder = "192.168.1.10";
				break;
			case FR_PATH:
				row.kind = ui::SetRow::Kind::Text;
				row.name = form.s.nfs ? "Export and folder" : "Share and folder";
				row.value = form.s.path;
				row.placeholder = form.s.nfs ? "/volume1/games/xbox" : "games/xbox";
				break;
			case FR_USER:
				row.kind = ui::SetRow::Kind::Text;
				row.name = "User";
				row.value = form.s.user;
				row.placeholder = "empty: a guest share";
				break;
			case FR_PASSWORD:
				row.kind = ui::SetRow::Kind::Text;
				row.name = "Password";
				row.value = form.s.password;
				row.password = true;
				row.placeholder = "stays on the console";
				break;
			case FR_SAVE:
				row.kind = ui::SetRow::Kind::Action;
				row.name = form.bad ? "Try again" : "Connect and save";
				row.icon = ui::Icon::Check;
				break;
			default:
				row.kind = ui::SetRow::Kind::Action;
				row.name = "Save without connecting";
				row.warn = true;
				break;
			}
			f.rows.push_back(row);
		}
		f.sel = form.sel;
		f.status = form.status;
		f.statusBad = form.bad;
		f.busy = form.test != nullptr;
		f.note = "Saved to " + std::string(kNetworkFile) + "; the password stays on the console. X types, TRIANGLE clears, CIRCLE cancels.";
		const float appear = ui::appearing(static_cast<float>(std::min(1.0, (now_seconds() - form.since) / 0.25)));
		ui::drawForm(dl, S, f, appear);
	}

	// ---- the game page ----------------------------------------------------------------------------

	enum GameAct { GA_PLAY, GA_FRESH, GA_STATES, GA_SETTINGS, GA_MODS, GA_LIVE, GA_SAVES, GA_LANG };

	/* 0.0.6: whether the game has saves on the Xbox hard disk (E:\UDATA\<title ID>), looked at once a page */
	bool gameHasSaves()
	{
		if (!gp.info.ok) {
			return false;
		}
		if (gp.savesKnown != gp.path) {
			gp.savesKnown = gp.path;
			const std::string hddRoot = boot.hdd.empty() ? ogbox::storagePath("hdd") : boot.hdd;
			gp.hasSaves = false;
			gp.savesTitle = gp.info.title_id;
			/* each name by its letters, case aside, as the hard disk manager finds them: a save brought
			 * in keeps its folder's spelling ("4D530039"), and the console's own storage tells cases apart */
			const auto child = [](const std::string &dir, const char *name) {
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
			};
			/* the disc's title ID, then its certificate's alternate ones: a disc whose default.xbe only
			 * starts the game's own XBE keeps its saves under that XBE's title ID (55530041's under
			 * 55530038), and the page said "Import Saves" with them there. A save is a folder, as the
			 * hard disk manager counts them (TitleMeta.xbx, TitleImage.xbx, SaveImage.xbx are not). */
			std::vector<uint32_t> ids{ gp.info.title_id };
			ids.insert(ids.end(), gp.info.alt_ids, gp.info.alt_ids + std::min(gp.info.n_alt, 16u));
			const std::string udata = child(child(hddRoot, "Partition1"), "UDATA");
			for (uint32_t tid : ids) {
				char id[16];
				std::snprintf(id, sizeof(id), "%08x", static_cast<unsigned>(tid));
				const std::string dir = child(udata, id);
				if (DIR *d = opendir(dir.c_str())) {
					while (struct dirent *e = readdir(d)) {
						if (e->d_name[0] != '.' && isFolder(dir + "/" + e->d_name)) {
							gp.hasSaves = true;
							break;
						}
					}
					closedir(d);
				}
				if (gp.hasSaves) {
					gp.savesTitle = tid;
					break;
				}
			}
			std::string looked;
			for (uint32_t tid : ids) {
				char id[16];
				std::snprintf(id, sizeof(id), "%s%08X", looked.empty() ? "" : ", ", static_cast<unsigned>(tid));
				looked += id;
			}
			if (gp.hasSaves) {
				pshakux_log("game page: saves under UDATA\\%08X (looked under %s)", static_cast<unsigned>(gp.savesTitle), looked.c_str());
			} else {
				pshakux_log("game page: no saves under %s", looked.c_str());
			}
		}
		return gp.hasSaves;
	}

	std::vector<int> gameActs() const
	{
		std::vector<int> a = { GA_PLAY };
		/* 1.0.4: with Insignia no save state: Play is from the start, and where you left off without it stays */
		const bool live = gp.insignia && gp.insigniaKey == gp.info.key;
		if (gp.info.ok && !live && ogbox::stateSlot(gp.info.key, ogbox::kQuitSlot).used) {
			a.push_back(GA_FRESH);
		}
		if (gp.info.ok) {
			if (!live) {
				a.push_back(GA_STATES);   // 0.0.6: Load State always (it says when there is none)
			}
			a.push_back(GA_SETTINGS);
			a.push_back(GA_LANG);   // the game's language, from those its disc has
			a.push_back(GA_MODS);
			a.push_back(GA_LIVE);   // 1.0.4: Xbox Live through Insignia, on or off here
			a.push_back(GA_SAVES);
		}
		return a;
	}

	/* The game page's Language: "language"'s values (en .. pt) this game's disc has, by the Redump
	 * database's list ("En,Fr,De"; languages the Xbox has no setting for left out); every one where
	 * the database lists none. */
	std::vector<std::string> gameLanguages() const
	{
		static const char *const kCodes[] = { "en", "ja", "de", "fr", "es", "it", "ko", "zh", "pt" };
		std::vector<std::string> out;
		const ogbox::DiscRecord *rec = gp.info.ok ? ogbox::GameDb::get().byTitle(gp.info.title_id, baseName(gp.path), gp.info.regions)
			: nullptr;
		if (rec) {
			size_t a = 0;
			while (a <= rec->languages.size()) {
				const size_t b = std::min(rec->languages.find(',', a), rec->languages.size());
				std::string c = rec->languages.substr(a, b - a);
				for (char &ch : c) {
					ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
				}
				for (const char *k : kCodes) {
					if (c == k && std::find(out.begin(), out.end(), c) == out.end()) {
						out.push_back(c);
					}
				}
				a = b + 1;
			}
		}
		if (out.empty()) {
			out.assign(std::begin(kCodes), std::end(kCodes));
		}
		return out;
	}

	/* A "language" value's name ("auto": the PS5's language it stands for). */
	static std::string languageName(const std::string &code)
	{
		static const char *const kCodes[] = { "en", "ja", "de", "fr", "es", "it", "ko", "zh", "pt" };
		static const char *const kNames[] = { "English", "Japanese", "Deutsch", "Fran\xC3\xA7" "ais", "Espa\xC3\xB1ol",
			"Italiano", "Korean", "Chinese", "Portugu\xC3\xAAs" };
		if (code == "auto") {
			return std::string("Auto (") + kNames[ogbox::Settings::systemLanguage() - 1] + ")";
		}
		for (int i = 0; i < 9; i++) {
			if (code == kCodes[i]) {
				return kNames[i];
			}
		}
		return code;
	}

	/* X on Language: the next of Auto and the disc's languages, kept as the game's own setting. */
	void stepGameLanguage()
	{
		if (!gp.info.ok || !gp.info.key[0]) {
			return;
		}
		const std::string key = gp.info.key;
		ogbox::Settings s;
		s.load(key);
		std::vector<std::string> cycle = { "auto" };
		for (const std::string &c : gameLanguages()) {
			cycle.push_back(c);
		}
		const std::string cur = s.value("language");
		auto at = std::find(cycle.begin(), cycle.end(), cur);
		const std::string next = at == cycle.end() || at + 1 == cycle.end() ? cycle.front() : *(at + 1);
		s.setOverride("language", next == s.global("language") ? std::string() : next);
		s.flush();
		if (prefs.game() == key) {
			prefs.load(key);
		}
		refreshDetailCounts();
		gp.langKey = "-";   // (the row's words read again)
		pshakux_log("library: %s: language %s from its page", key.c_str(), next.c_str());
	}

	void gamePageInsignia()
	{
		if (gp.insigniaKey != gp.info.key) {   // 1.0.4: once per key, not each frame
			gp.insigniaKey = gp.info.key;
			gp.insignia = insigniaOn(gp.insigniaKey);
		}
	}

	void gamePageInputNew(uint32_t p)
	{
		gamePageInfo();
		gamePageInsignia();
		if (gp.states) {
			const std::vector<int> slots = usedStateSlots(gp.info.key);
			const int n = static_cast<int>(slots.size());
			if ((p & PAD_LEFT) && n) {
				gp.stateSel = std::max(0, gp.stateSel - 1);
			}
			if ((p & PAD_RIGHT) && n) {
				gp.stateSel = std::min(n - 1, gp.stateSel + 1);
			}
			if (p & (PAD_CIRCLE | PAD_UP)) {
				gp.states = false;
			} else if ((p & PAD_TRIANGLE) && n) {
				/* 0.0.9: a state deleted, "Where I left off" among them (the cache copies it alone used go
				 * at the next save, which sweeps those no state uses) */
				const ogbox::StateSlot st = ogbox::stateSlot(gp.info.key, slots[static_cast<size_t>(std::min(gp.stateSel, n - 1))]);
				const std::string name = st.slot == ogbox::kQuitSlot ? std::string("Where you left off") : "Slot " + std::to_string(st.slot);
				openPopup("Delete this state?", name + ", saved " + ogbox::dateText(st.mtime) + ".", { "Delete", "Go back" },
					[this, st, name](int i) {
						if (i != 0) {
							return;
						}
						/* the button chosen stays chosen ("From the start" goes with "Where I left off") */
						const std::vector<int> before = gameActs();
						const int was = gp.pill >= 0 && gp.pill < static_cast<int>(before.size()) ? before[static_cast<size_t>(gp.pill)] : GA_PLAY;
						const bool ok = std::remove(st.path.c_str()) == 0;
						std::remove(st.thumb.c_str());
						std::remove((st.path + ".insignia").c_str());   // 1.0.4
						pshakux_log("library: the state %s %s", st.path.c_str(), ok ? "deleted" : "could not be deleted");
						showToast(ok ? name + " deleted" : "The state could not be deleted");
						const int left = static_cast<int>(usedStateSlots(gp.info.key).size());
						gp.stateSel = std::max(0, std::min(gp.stateSel, left - 1));
						if (!left) {
							gp.states = false;
						}
						const std::vector<int> after = gameActs();
						const auto at = std::find(after.begin(), after.end(), was);
						if (at != after.end()) {
							gp.pill = static_cast<int>(at - after.begin());
						}
					}, 1);
			} else if ((p & PAD_CROSS) && n && startPath.empty()) {
				const ogbox::StateSlot st = ogbox::stateSlot(gp.info.key, slots[static_cast<size_t>(std::min(gp.stateSel, n - 1))]);
				if (insigniaOn(gp.info.key)) {   // 1.0.4: no state with Insignia (the row isn't there: for sure)
					gp.states = false;
					return;
				}
				startState = st.path;
				startPath = gp.path;
				startDelay = 2;
				gp.open = false;
				pshakux_log("library: starting %s with the state %s", gp.path.c_str(), st.path.c_str());
			}
			return;
		}
		const std::vector<int> acts = gameActs();
		const int n = static_cast<int>(acts.size());
		gp.pill = std::max(0, std::min(n - 1, gp.pill));
		if (p & PAD_LEFT) {
			gp.pill = std::max(0, gp.pill - 1);
		}
		if (p & PAD_RIGHT) {
			gp.pill = std::min(n - 1, gp.pill + 1);
		}
		/* DOWN: the save states under the buttons, when there are */
		if ((p & PAD_DOWN) && gp.info.ok && !usedStateSlots(gp.info.key).empty()) {
			gp.states = true;
			gp.stateSel = 0;
			return;
		}
		if (p & (PAD_CIRCLE | PAD_TRIANGLE)) {
			gp.open = false;
			return;
		}
		if (!(p & PAD_CROSS)) {
			return;
		}
		const std::string title = gp.title;   // the list's name, not the certificate's label
		switch (acts[static_cast<size_t>(gp.pill)]) {
		case GA_PLAY:
			startGame(gp.path, gp.info.ok ? std::string(gp.info.key) : std::string(), 1);
			break;
		case GA_FRESH:
			startGame(gp.path, gp.info.key, 2);
			break;
		case GA_STATES:
			if (usedStateSlots(gp.info.key).empty()) {
				showToast("No save state for this game yet: the quick menu's Save State makes one");
				break;
			}
			gp.states = true;
			gp.stateSel = 0;
			break;
		case GA_SETTINGS:
			gp.open = false;
			gp.returnTo = true;
			openSettings(gp.info.key, title);
			break;
		case GA_MODS:
			if (insigniaOn(gp.info.key)) {
				insigniaRefusal();   // 1.0.4
				break;
			}
			gp.open = false;
			gp.returnTo = true;
			openMods(gp.info.key, title, gp.path);
			break;
		case GA_LIVE:
			toggleInsignia();
			break;
		case GA_LANG:
			stepGameLanguage();
			break;
		case GA_SAVES:
			gp.open = false;
			gp.returnTo = true;
			openHdd(gameHasSaves() ? gp.savesTitle : gp.info.title_id);   // where its saves are
			break;
		}
	}

	/* 1.0.4: the game page's Xbox Live: the game's "insignia" (Settings > Network of the game) turned
	 * on or off, written at once; its Game Patches row follows. The patches', mods' and cheats' own
	 * choices are not touched: with it off they are what they were. */
	void toggleInsignia()
	{
		if (!gp.info.ok || !gp.info.key[0]) {
			return;
		}
		const std::string key = gp.info.key;
		ogbox::Settings s;
		s.load(key);
		const bool on = !s.online();
		s.setOverride("insignia", on ? "1" : std::string());
		if (!on && s.online()) {
			s.setOverride("insignia", "0");   // (settings.txt's own "insignia = 1": off for this game all the same)
		}
		s.flush();
		if (prefs.game() == key) {
			prefs.load(key);
		}
		gp.insigniaKey = "-";   // (read again: the page's rows)
		gp.langKey = "-";
		heroLiveKey.clear();
		gamePageInsignia();
		{
			const std::vector<int> acts = gameActs();   // (Load State comes and goes with it: the button stays chosen)
			const auto at = std::find(acts.begin(), acts.end(), static_cast<int>(GA_LIVE));
			if (at != acts.end()) {
				gp.pill = static_cast<int>(at - acts.begin());
			}
		}
		refreshDetailCounts();
		pshakux_log("library: %s: Xbox Live (Insignia) %s from its page", key.c_str(), on ? "on" : "off");
		if (on) {
			openPopup("Xbox Live (Insignia) on", "This game connects to Xbox Live through Insignia. While it is on, its "
				"patches, mods, cheats and trainers are off, so nobody plays online with an advantage. There are no save "
				"states and no quick menu, as an online game can't pause: hold OPTIONS to go back to the game list. "
				"Press Xbox Live again to turn it off: everything comes back as you left it.",
				{ "OK" }, [](int) {});
		} else {
			showToast("Xbox Live (Insignia) off: patches, mods and cheats are back as you left them.");
		}
	}

	void drawGamePageNew()
	{
		gamePageInfo();
		gamePageInsignia();
		const ImVec2 S(static_cast<float>(width), static_cast<float>(height));
		ui::GameView v;
		const std::string base = baseName(gp.path);
		v.title = gp.title;   // the list's name, not the certificate's label
		v.coverTitle = v.title;
		v.tint = ui::tintFor(gp.title);
		LibraryEntry fake{ LibraryEntry::Image, base, gp.path, 0, std::string() };
		v.cover = uiCover(coverNames(fake, gp.info.ok ? &gp.info : nullptr));
		const ogbox::DiscRecord *rec = gp.info.ok ? ogbox::GameDb::get().byTitle(gp.info.title_id, base, gp.info.regions)
			: ogbox::GameDb::get().byFileName(base);
		if (rec && !rec->region.empty()) {
			v.chips.push_back({ rec->region, 0 });
		}
		if (rec && !rec->languages.empty()) {
			v.chips.push_back({ rec->languages, 0 });
		}
		int onCount = 0, own = 0, extras = 0;
		if (details && detailsPath == gp.path) {
			std::lock_guard<std::mutex> lock(details->mutex);
			onCount = details->modsOn + details->patchesOn + details->cheatsOn + (details->trainerOn ? 1 : 0);
			own = details->overrides;
			extras = details->mods + details->patches + details->cheats + details->trainers;
		}
		const double played = ogbox::playedAt(gp.path);
		v.facts.push_back({ "Last played", played > 0.0 ? ogbox::dateText(static_cast<int64_t>(played)) : std::string("never") });
		v.facts.push_back({ "Title ID", gp.info.ok ? std::string(gp.info.key)
			: gp.readTries >= 3 ? std::string("unreadable") : std::string("reading\xE2\x80\xA6") });
		v.facts.push_back({ "Serial", rec ? rec->serial : std::string("-") });
		v.facts.push_back({ "File", base });
		{   /* 0.0.3: the game's description (Wikipedia's), when kept; asked for the first time here */
			std::string text, article;
			if (prefs.global("list_covers") != "0" && ogbox::About::get().find(gp.title, text, article)) {
				v.about = text;
				v.aboutSource = "From Wikipedia" + (article.empty() ? std::string() : ", \"" + article + "\"") + " \xC2\xB7 CC BY-SA 4.0";
			}
		}
		const std::vector<int> slots = gp.info.ok ? usedStateSlots(gp.info.key) : std::vector<int>();
		for (size_t i = 0; i < slots.size(); i++) {
			const ogbox::StateSlot st = ogbox::stateSlot(gp.info.key, slots[i]);
			ui::GameState s;
			s.label = (st.slot == ogbox::kQuitSlot ? std::string("Where you left off") : "Slot " + std::to_string(st.slot)) + " \xC2\xB7 " +
				ogbox::dateText(st.mtime);
			float tw = 0.0f, th = 0.0f;
			const ImTextureID img = fileImage(st.thumb, st.thumb + "#" + std::to_string(st.mtime), &tw, &th);
			if (img) {
				s.picture = ui::Tex{ img, tw, th };
			}
			s.left = st.slot == ogbox::kQuitSlot;
			v.states.push_back(s);
		}
		v.stateSel = gp.states ? gp.stateSel : -1;
		const std::vector<int> acts = gameActs();
		const ogbox::StateSlot left = gp.info.ok ? ogbox::stateSlot(gp.info.key, ogbox::kQuitSlot) : ogbox::StateSlot();
		for (const int a : acts) {
			switch (a) {
			case GA_PLAY:
				if (gp.insignia) {   // 1.0.4
					v.actions.push_back({ "Play", "On Xbox Live, from the start", ui::Icon::Play });
					break;
				}
				v.actions.push_back({ left.used ? "Continue" : "Play", left.used ? "Where you left off, " + ogbox::dateText(left.mtime) : "",
					ui::Icon::Play });
				break;
			case GA_FRESH: v.actions.push_back({ "From the start", "Start the game afresh; where you left off is kept", ui::Icon::Restart }); break;
			case GA_STATES:
				v.actions.push_back({ "Load State", slots.empty() ? std::string("None saved yet")
					: std::to_string(slots.size()) + " saved: choose one to start from it", ui::Icon::Load });
				break;
			case GA_SETTINGS:
				v.actions.push_back({ "Settings", own ? std::to_string(own) + " changed for this game" : "As in Settings", ui::Icon::Gear });
				break;
			case GA_MODS:
				if (gp.insignia) {   // 1.0.4
					v.actions.push_back({ "Game Patches", "Off: Xbox Live (Insignia) is on", ui::Icon::Puzzle });
					break;
				}
				v.actions.push_back({ "Game Patches", extras ? std::to_string(extras) + " patches, mods, cheats and trainers for it" +
					(onCount ? ", " + std::to_string(onCount) + " on" : std::string()) : std::string("None known for it"), ui::Icon::Puzzle });
				break;
			case GA_LIVE:
				v.actions.push_back({ gp.insignia ? "Xbox Live: On" : "Xbox Live: Off", gp.insignia ? "Insignia on: no patches, mods or cheats. X turns it off"
					: "Insignia off. X turns it on: the game plays online, with no patches, mods or cheats", ui::Icon::Network });
				break;
			case GA_LANG: {
				/* once per key, not each frame (the game's settings read from the drive and the disc's
				 * languages worked out, every frame the page was open) */
				if (gp.langKey != gp.info.key) {
					gp.langKey = gp.info.key;
					ogbox::Settings s;
					s.load(gp.info.key);
					gp.langName = languageName(s.value("language"));
					gp.langList.clear();
					for (const std::string &c : gameLanguages()) {
						gp.langList += (gp.langList.empty() ? "" : ", ") + languageName(c);
					}
				}
				v.actions.push_back({ "Language: " + gp.langName, "X for the next: Auto, " + gp.langList, ui::Icon::Info });
				break;
			}
			case GA_SAVES:
				/* 0.0.6: Import Saves while it has none on the Xbox hard disk */
				v.actions.push_back({ gameHasSaves() ? "Saves" : "Import Saves", "", ui::Icon::Save });
				break;
			}
		}
		v.actionSel = gp.pill;
		v.footer = gp.states ? std::vector<ui::Hint>{ { "LR", "Choose" }, { "X", "Load" }, { "T", "Delete" }, { "O", "Back" } }
			: std::vector<ui::Hint>{ { "LR", "Choose" }, { "X", "Open" }, { "O", "Back" } };
		if (!gp.states && !slots.empty()) {
			v.footer.insert(v.footer.begin() + 2, { "D", "Load State" });
		}
		const float appear = ui::appearing(static_cast<float>(std::min(1.0, (now_seconds() - gp.since) / 0.25)));
		ImDrawList *dl = beginUiScreen("##gamepage");
		ui::drawGamePage(dl, S, v, appear);
		endUiScreen();
	}

	// ---- popups, the toast and the keyboard, over everything ----------------------------------------

	void drawOverlays()
	{
		ImDrawList *dl = ImGui::GetOverlayDrawList();
		const ImVec2 S(static_cast<float>(width), static_cast<float>(height));
		if (hdrCal.open) {
			drawHdrCal(dl, S);   // 0.0.9
		}
		static double popSince = 0.0;
		static bool popWas = false;
		if (pop.open && !popWas) {
			popSince = now_seconds();
		}
		popWas = pop.open;
		if (pop.open) {
			ui::PopupView v;
			v.title = pop.title;
			v.text = pop.text;
			v.items = pop.items;
			v.sel = pop.sel;
			ui::drawPopup(dl, S, v, ui::appearing(static_cast<float>(std::min(1.0, (now_seconds() - popSince) / 0.2))));
		}
		if (kb.isOpen()) {
			kb.draw(dl, S, PS5Keyboard::IsConnected());
		}
		if (!toast.empty() && now_seconds() < toastUntil) {
			ui::drawToast(dl, S, toast, static_cast<float>(std::min(1.0, (toastUntil - now_seconds()) / 0.4)));
		}
		if (leave.active) {   // 0.0.9: an exit waiting for the disk
			PshxWrites w;
			pshx_core_writes(&w);
			ui::WriteBarView v;
			leaveView(&v, w, ogbox::saveSyncRunning());
			ui::drawWriteBar(dl, S, v, static_cast<float>(std::min(1.0, (now_seconds() - leave.since) / 0.25)));
		}
	}

	/* 0.0.3: the look (Settings > Interface > Theme): Dark, or Code (black and green, the falling code
	 * behind every screen). 0.1.52's Emerald is gone (shown as Dark). */
	void applyTheme(bool code)
	{
		themeApplied = code ? 1 : 0;
		ui::setTheme(code ? ui::Theme::Code : ui::Theme::Dark);
		pshakux_log("ogbox: theme %s", code ? "Code" : "Dark");
	}

	/* 1.0.4: Settings > Interface > Accessibility (idea after ProsperoEden): Larger text, High contrast,
	 * Reduce motion, for every screen (ogbox_ui.h's Access); before the menus' fonts are baked, so they
	 * are baked at the text's size */
	void applyAccess()
	{
		ui::Access a;
		const std::string t = prefs.global("text_size");
		a.text = t == "larger" ? 1.3f : t == "large" ? 1.15f : 1.0f;
		a.contrast = prefs.global("high_contrast") == "1";
		a.still = prefs.global("reduce_motion") == "1";
		ui::setAccess(a);
	}

	/* OGBox's logo (Press5elect's, assets/ogbox-logo.png) as an image ImGui draws, once. */
	ImTextureID logoImage()
	{
		if (!logoTried) {
			logoTried = true;
			/* 0.0.6: read again from its file: the boot screen's copy is let go once it is shown (the
			 * menus that came after it had no logo) */
			const std::string path = getAssetPath() + "ogbox-logo.png";
			int w = 0, h = 0, n = 0;
			stbi_uc *pixels = stbi_load(path.c_str(), &w, &h, &n, STBI_rgb_alpha);
			if (pixels && w > 0 && h > 0) {
				logoWidth = static_cast<uint32_t>(w);
				logoHeight = static_cast<uint32_t>(h);
				logoTex.fromBuffer(pixels, static_cast<VkDeviceSize>(size_t(w) * size_t(h) * 4), VK_FORMAT_R8G8B8A8_UNORM,
					logoWidth, logoHeight, vulkanDevice, queue);
				logoSet = ui.addTexture(logoTex.sampler, logoTex.view);
			} else {
				pshakux_log("ui: no logo for the menus (%s: %s)", path.c_str(), pixels ? "empty" : stbi_failure_reason());
			}
			if (pixels) {
				stbi_image_free(pixels);
			}
		}
		return logoSet ? reinterpret_cast<ImTextureID>(logoSet) : nullptr;
	}
};

VULKAN_EXAMPLE_MAIN()
