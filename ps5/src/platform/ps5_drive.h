// OGBox - original Xbox discs in a disc drive: the console's own and USB ones.
// SPDX-FileCopyrightText: 2026 Press5elect
// SPDX-License-Identifier: GPL-3.0-or-later
// Additional terms (GPL-3.0 section 7(b)): keep the attribution "OGBox by Press5elect"; see NOTICE.
//
// An original Xbox disc is a DVD with two parts. Its lead-in, which every DVD drive believes, tells of a
// short DVD-Video part only; the game's part begins at sector 198144 and is told of in a place only an
// Xbox's drive looks at. So:
//   - a drive with Kreon's firmware gives the game's part once it is told to (one command);
//   - a drive with the OmniDrive firmware gives it when it is asked for those sectors, past the size it
//     tells: the kernel's own node (/dev/cdN) refuses such a read before the drive hears of it, a SCSI
//     command through the drive's pass-through node (/dev/passN) does not;
//   - any other drive refuses the sectors. It is asked once, with an ordinary read, and not more.
// A disc burned from an Xbox image is an ordinary DVD: every drive reads all of it.
//
// The watching thread (the game list's) is after Crux2's (ps5_disc.cpp, by Press5elect). Everything
// but the console's node (the end of ps5_drive.cpp) runs on a PC: tests/drive.

#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include <sys/types.h>

namespace ogbox::drive
{
constexpr uint32_t kSector = 2048;
constexpr uint64_t kGamePart = 198144ull * kSector;   // where an Xbox disc's game part begins
constexpr uint64_t kDiscSectors = 3820880;            // a whole Xbox disc, both layers

/* What a SCSI command came to. */
struct Sense
{
	bool sent = false;    // the drive has answered (else `error`: the kernel's errno)
	bool ok = false;
	int error = 0;
	uint8_t key = 0, asc = 0, ascq = 0;
	std::string text() const;
};

/* A drive's nodes, opened. Not for two threads at once. */
class Node
{
public:
	virtual ~Node() = default;
	virtual uint64_t mediaSize() = 0;                                // bytes; 0: no disc, or not told
	virtual bool read(uint64_t offset, void *out, size_t size) = 0;  // whole sectors, the kernel's node; errno
	virtual bool hasCommands() = 0;                                  // a pass-through node is there
	virtual Sense command(const uint8_t *cdb, size_t cdbSize, void *in, size_t inSize) = 0;
	virtual std::string note() const { return {}; }                  // for the log: why no commands
};
using Opener = std::function<std::unique_ptr<Node>(const std::string &device, int &error)>;
/* Drives other than the console's (the PC test), and the folder they are listed from. */
void setOpener(Opener opener, std::string folder);

/* How a disc's game part is read. */
enum class Way { None, Node, Kreon, Commands };

struct Volume
{
	bool media = false;       // a disc is in and its first sectors are read
	Way way = Way::None;      // None: no Xbox file system found
	uint64_t part = 0;        // where it begins
	uint64_t size = 0;        // bytes: what the disc's file is said to be
	uint64_t mediaBytes = 0;  // what the drive says
	std::string firmware;     // "Kreon", "OmniDrive", "" (another, or not known)
	std::string model;        // "HL-DT-ST BD-RE BU40N 1.00"
	std::string log;          // what was tried, for the boot log
};
/* Looks for the Xbox file system on the disc of an opened drive. */
Volume findVolume(Node &node);

// ---- a disc read as an image file: ps5_vfs.cpp's pread and fstat ask here for its descriptors

/* "/disc/cd1/Name of the game.iso": the drive /dev/cd1's disc, by the name it is shown by. */
std::string discPath(const std::string &device, const std::string &name);
bool isDiscPath(const std::string &path);
std::string deviceOf(const std::string &path);   // "/dev/cd1", "" for no disc path

/* A descriptor for the disc, or -1 with errno. The drive named is tried first, then the others (a USB
 * drive can come back under another number). */
int openDisc(const std::string &path);
bool closeDisc(int fd);                          // false: not one of these
bool isOpenDisc(int fd);
ssize_t readDisc(int fd, void *out, size_t size, uint64_t offset);
uint64_t discSize(int fd);
bool discKept(int fd, uint64_t offset, size_t size);   // in memory: a read of it doesn't wait for the drive

// ---- the game list's watcher

struct State
{
	std::string device;       // "/dev/cd1"
	bool own = false;         // cd0: the console's own, on a console that has one
	bool present = false;     // a disc that can be read is in
	bool xbox = false;        // ... and it is an Xbox game that can be played
	std::string name, path;   // its name and its path (discPath)
	std::string note;         // why it can't be played, in a sentence or two ("": a Blu-ray, not worth a word)
};
/* name: the game's name of the disc at this path ("" none: not an Xbox game). Called on the watching
 * thread, the disc being readable. Start again after stop is fine. */
void startWatching(std::function<std::string(const std::string &path)> name);
void stopWatching();
std::vector<State> drives();
unsigned generation();        // goes up when drives() would answer differently
bool eject(const std::string &device, std::string &error);
} // namespace ogbox::drive

extern "C" {
/* For C, and ps5_vfs.cpp: 1 when path is a disc's / fd is an opened disc's. */
int ogbox_drive_path(const char *path);
int ogbox_drive_open(const char *path);
int ogbox_drive_close(int fd);
int ogbox_drive_has(int fd);
ssize_t ogbox_drive_pread(int fd, void *out, size_t size, off_t offset);
uint64_t ogbox_drive_size(int fd);
int ogbox_drive_kept(int fd, uint64_t offset, uint32_t size);
}
