// OGBox - original Xbox discs in a disc drive (ps5_drive.h).
// SPDX-FileCopyrightText: 2026 Press5elect
// SPDX-License-Identifier: GPL-3.0-or-later
// Additional terms (GPL-3.0 section 7(b)): keep the attribution "OGBox by Press5elect"; see NOTICE.

#include "ps5_drive.h"

#include "ps5_bootlog.h"

#include <algorithm>
#include <atomic>
#include <cerrno>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <thread>
#include <unordered_map>

#include <dirent.h>
#include <fcntl.h>
#include <unistd.h>

#if defined(__PROSPERO__) || defined(__FreeBSD__)
#include <sys/cdio.h>
#include <sys/disk.h>
#include <sys/ioctl.h>
#include <cam/cam.h>
#include <cam/cam_ccb.h>
#include <cam/scsi/scsi_all.h>
#include <cam/scsi/scsi_pass.h>
#define OGBOX_DRIVE_CONSOLE 1
#endif

namespace ogbox::drive
{
namespace
{
constexpr char kMagic[] = "MICROSOFT*XBOX*MEDIA";
constexpr uint32_t kBlockSectors = 32;                    // a read's size: two of a DVD's 16-sector groups
constexpr size_t kBlock = size_t{ kBlockSectors } * kSector;
constexpr size_t kBlocks = 768;                           // 48 MiB kept
constexpr uint64_t kDvdBytes = 8700000000ull;             // more than a DVD holds: a Blu-ray, no Xbox disc
constexpr uint64_t kAhead = 24;                           // 1.5 MiB read ahead of a file read in order

bool volumeAt(const uint8_t *sector)
{
	return std::memcmp(sector, kMagic, 20) == 0 && std::memcmp(sector + 0x7EC, kMagic, 20) == 0;
}

/* READ(10) of the disc's sectors through the pass-through node. A drive tells once of a disc changed or
 * a drive reset (UNIT ATTENTION) and can need a moment to spin up (NOT READY, becoming ready). */
Sense readCommand(Node &node, uint32_t sector, void *out, uint32_t sectors)
{
	const uint8_t cdb[10] = { 0x28, 0, static_cast<uint8_t>(sector >> 24), static_cast<uint8_t>(sector >> 16),
		static_cast<uint8_t>(sector >> 8), static_cast<uint8_t>(sector), 0, static_cast<uint8_t>(sectors >> 8),
		static_cast<uint8_t>(sectors), 0 };
	Sense s;
	for (int attempt = 0; attempt < 8; attempt++) {
		s = node.command(cdb, sizeof(cdb), out, size_t{ sectors } * kSector);
		if (s.sent && !s.ok && s.key == 6) {
			continue;
		}
		if (s.sent && !s.ok && s.key == 2 && s.asc == 4 && s.ascq == 1) {
			std::this_thread::sleep_for(std::chrono::milliseconds(500));
			continue;
		}
		break;
	}
	return s;
}

/* Kreon's "set lock state": 0 locked, 1 the game's part alone, 2 the whole disc. */
Sense kreonState(Node &node, uint8_t state)
{
	const uint8_t cdb[10] = { 0xFF, 0x08, 0x01, 0x11, state, 0, 0, 0, 0, 0 };
	Sense s;
	for (int attempt = 0; attempt < 3; attempt++) {
		s = node.command(cdb, sizeof(cdb), nullptr, 0);
		if (!(s.sent && !s.ok && s.key == 6)) {
			break;
		}
	}
	return s;
}

std::string trimmed(const uint8_t *text, size_t size)
{
	std::string out;
	for (size_t i = 0; i < size && text[i]; i++) {
		out.push_back(text[i] >= 0x20 && text[i] < 0x7F ? static_cast<char>(text[i]) : ' ');
	}
	while (!out.empty() && out.back() == ' ') {
		out.pop_back();
	}
	return out;
}

/* A drive's firmware by its INQUIRY: Kreon's says so in the vendor's bytes, OmniDrive's in reserved ones. */
void inquire(Node &node, Volume &v)
{
	uint8_t b[96] = {};
	const uint8_t cdb[6] = { 0x12, 0, 0, 0, sizeof(b), 0 };
	Sense s = node.command(cdb, sizeof(cdb), b, sizeof(b));
	if (!s.ok) {
		v.log += "; INQUIRY: " + s.text();
		return;
	}
	v.model = trimmed(b + 8, 8) + " " + trimmed(b + 16, 16) + " " + trimmed(b + 32, 4);
	if (std::memcmp(b + 36, "KREON", 5) == 0) {
		v.firmware = "Kreon";
	} else if (std::memcmp(b + 74, "OmniDrive", 9) == 0) {
		v.firmware = "OmniDrive";
	}
	v.log += "; " + v.model + (v.firmware.empty() ? "" : " (" + v.firmware + ")");
}
} // namespace

std::string Sense::text() const
{
	char b[96];
	if (!sent) {
		std::snprintf(b, sizeof(b), "not sent (errno %d, %s)", error, std::strerror(error));
	} else if (ok) {
		return "ok";
	} else {
		std::snprintf(b, sizeof(b), "refused (sense %x/%02x/%02x)", key, asc, ascq);
	}
	return b;
}

Volume findVolume(Node &node)
{
	Volume v;
	v.mediaBytes = node.mediaSize();
	std::vector<uint8_t> sector(kSector);
	if (!node.read(16ull * kSector, sector.data(), kSector)) {
		v.log = "sector 16: " + std::string(std::strerror(errno));
		return v;
	}
	v.media = true;
	v.log = std::to_string(v.mediaBytes / kSector) + " sectors";
	/* the kernel's node: a burned disc (the game's part alone, or a whole image), a Kreon drive already
	 * told (its state outlives the title that set it) */
	for (const uint64_t part : { uint64_t{ 0 }, kGamePart }) {
		if (v.mediaBytes && part + 33ull * kSector > v.mediaBytes) {
			continue;
		}
		if (node.read(part + 32ull * kSector, sector.data(), kSector) && volumeAt(sector.data())) {
			v.way = Way::Node;
			v.part = part;
			/* (a whole disc's size the same however it is read: a saved state asks for the same) */
			v.size = part || !v.mediaBytes ? kDiscSectors * kSector : v.mediaBytes;
			v.log += "; the game's part at sector " + std::to_string(part / kSector);
			return v;
		}
	}
	if (!node.hasCommands()) {
		v.log += "; no commands to the drive: " + node.note();
		return v;
	}
	inquire(node, v);
	const auto found = [&](Way way, uint64_t part) {
		const Sense s = readCommand(node, static_cast<uint32_t>(part / kSector) + 32, sector.data(), 1);
		v.log += "; sector " + std::to_string(part / kSector + 32) + ": " + s.text();
		if (!s.ok || !volumeAt(sector.data())) {
			return false;
		}
		v.way = way;
		v.part = part;
		v.size = kDiscSectors * kSector;
		v.log += ", the game's part";
		return true;
	};
	if (v.firmware == "Kreon") {
		/* the whole disc first (the sectors as an image's); some of its versions know only the other */
		for (const uint8_t state : { uint8_t{ 2 }, uint8_t{ 1 } }) {
			const Sense s = kreonState(node, state);
			v.log += "; state " + std::to_string(state) + ": " + s.text();
			if (s.ok && found(Way::Kreon, state == 2 ? kGamePart : 0)) {
				return v;
			}
		}
		return v;
	}
	found(Way::Commands, kGamePart);
	return v;
}

// ---- a disc's reading: whole blocks, kept, and read ahead of a file read in order -----------------

namespace
{
std::mutex g_openerMutex;
Opener g_opener;
std::string g_folder = "/dev";
std::unique_ptr<Node> openConsoleNode(const std::string &device, int &error);

std::unique_ptr<Node> openNode(const std::string &device, int &error)
{
	Opener opener;
	{
		std::lock_guard<std::mutex> lock(g_openerMutex);
		opener = g_opener;
	}
	return opener ? opener(device, error) : openConsoleNode(device, error);
}

class Disc
{
public:
	Disc(std::string device, std::unique_ptr<Node> node, Volume volume)
		: m_device(std::move(device)), m_node(std::move(node)), m_volume(std::move(volume))
	{
		m_tag.resize(kSector);
		if (!rawRead(m_volume.part / kSector + 32, m_tag.data(), 1)) {
			m_tag.clear();
		}
		m_ahead = std::thread([this]() { readAhead(); });
	}

	~Disc()
	{
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			m_stop = true;
		}
		m_wake.notify_all();
		m_ahead.join();
	}

	uint64_t size() const { return m_volume.size; }

	ssize_t read(void *out, size_t length, uint64_t offset)
	{
		if (offset >= m_volume.size) {
			return 0;
		}
		length = static_cast<size_t>(std::min<uint64_t>(length, m_volume.size - offset));
		uint8_t *to = static_cast<uint8_t *>(out);
		size_t done = 0;
		while (done < length) {
			const uint64_t at = offset + done, block = at / kBlock;
			const size_t in = static_cast<size_t>(at % kBlock);
			const size_t n = std::min(length - done, kBlock - in);
			if (!copyKept(block, in, to + done, n)) {
				m_waiting.fetch_add(1);
				const bool ok = fetch(block, in, to + done, n);
				m_waiting.fetch_sub(1);
				if (!ok) {
					if (done > 0) {
						break;   // (what was read; the next call tells of the failure)
					}
					errno = EIO;
					return -1;
				}
			}
			done += n;
			inOrder(block);
		}
		return static_cast<ssize_t>(done);
	}

	bool kept(uint64_t offset, size_t length)
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		for (uint64_t block = offset / kBlock; length > 0 && block <= (offset + length - 1) / kBlock; block++) {
			if (!m_kept.count(block)) {
				return false;
			}
		}
		return true;
	}

private:
	struct Kept
	{
		std::vector<uint8_t> bytes;
		uint64_t used = 0;
	};

	bool copyKept(uint64_t block, size_t in, uint8_t *out, size_t n)
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		const auto it = m_kept.find(block);
		if (it == m_kept.end() || in + n > it->second.bytes.size()) {
			return false;
		}
		it->second.used = ++m_clock;
		std::memcpy(out, it->second.bytes.data() + in, n);
		return true;
	}

	void keep(uint64_t block, std::vector<uint8_t> bytes)
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		if (m_kept.size() >= kBlocks && !m_kept.count(block)) {
			auto oldest = m_kept.begin();
			for (auto it = m_kept.begin(); it != m_kept.end(); ++it) {
				if (it->second.used < oldest->second.used) {
					oldest = it;
				}
			}
			m_kept.erase(oldest);
		}
		Kept &k = m_kept[block];
		k.bytes = std::move(bytes);
		k.used = ++m_clock;
	}

	uint32_t blockSectors(uint64_t block) const
	{
		const uint64_t sectors = m_volume.size / kSector, first = block * kBlockSectors;
		return first >= sectors ? 0 : static_cast<uint32_t>(std::min<uint64_t>(kBlockSectors, sectors - first));
	}

	/* The sectors from the drive, no more. m_io held, but in the constructor. */
	bool rawRead(uint64_t sector, uint8_t *out, uint32_t sectors)
	{
		if (!m_node) {
			m_failed = "the drive is gone";
			return false;
		}
		if (m_volume.way == Way::Node) {
			if (m_node->read(sector * kSector, out, size_t{ sectors } * kSector)) {
				return true;
			}
			m_failed = std::strerror(errno);
			m_lost = errno == ENXIO || errno == ENODEV || errno == EBADF || errno == EBUSY || m_node->mediaSize() == 0 ||
				m_node->mediaSize() < m_volume.mediaBytes;   // (a Kreon drive that was reset is locked again)
			return false;
		}
		Sense s = readCommand(*m_node, static_cast<uint32_t>(sector), out, sectors);
		if (!s.ok && s.sent && s.key == 5 && m_volume.way == Way::Kreon) {
			/* a drive that was reset is locked again */
			if (kreonState(*m_node, m_volume.part ? 2 : 1).ok) {
				s = readCommand(*m_node, static_cast<uint32_t>(sector), out, sectors);
			}
		}
		if (!s.ok) {
			m_failed = s.text();
			m_lost = !s.sent || s.key == 2;
		}
		return s.ok;
	}

	/* The disc or the USB drive was taken out and is back: opened again, if it is the same disc. */
	bool comeBack()
	{
		const auto now = std::chrono::steady_clock::now();
		if (now - m_tried < std::chrono::seconds(1)) {
			return false;
		}
		m_tried = now;
		m_node.reset();
		int error = 0;
		std::unique_ptr<Node> node = openNode(m_device, error);
		if (!node) {
			return false;
		}
		const Volume v = findVolume(*node);
		if (v.way == Way::None) {
			m_node = std::move(node);   // (kept: asked again later)
			return false;
		}
		m_node = std::move(node);
		if (v.part != m_volume.part) {
			pshakux_log("disc: %s: another disc is in the drive", m_device.c_str());
			m_node.reset();
			return false;
		}
		m_volume.way = v.way;
		m_volume.mediaBytes = v.mediaBytes;
		std::vector<uint8_t> tag(kSector);
		if (!rawRead(v.part / kSector + 32, tag.data(), 1) || (!m_tag.empty() && tag != m_tag)) {
			pshakux_log("disc: %s: another disc is in the drive: put the game's back", m_device.c_str());
			m_node.reset();
			return false;
		}
		pshakux_log("disc: %s: the disc is back", m_device.c_str());
		m_lost = false;
		return true;
	}

	/* A block that isn't kept, from the drive; its part [in, in + n) to `out`. */
	bool fetch(uint64_t block, size_t in, uint8_t *out, size_t n)
	{
		std::lock_guard<std::mutex> io(m_io);
		if (copyKept(block, in, out, n)) {
			return true;   // (read ahead meanwhile)
		}
		const uint32_t sectors = blockSectors(block);
		const uint64_t first = block * kBlockSectors;
		if (in + n > size_t{ sectors } * kSector) {
			return false;
		}
		if (m_lost && !comeBack()) {
			return false;
		}
		std::vector<uint8_t> bytes(size_t{ sectors } * kSector);
		if (rawRead(first, bytes.data(), sectors)) {
			std::memcpy(out, bytes.data() + in, n);
			keep(block, std::move(bytes));
			return true;
		}
		if (m_lost) {
			tellFailure(first, sectors);
			return false;
		}
		/* A scratch, or one of the places of an Xbox disc that can't be read (its protection's), which no
		 * game asks for: the sectors asked for alone, each twice. */
		const uint32_t from = static_cast<uint32_t>(in / kSector), to = static_cast<uint32_t>((in + n + kSector - 1) / kSector);
		for (uint32_t s = from; s < to; s++) {
			uint8_t *const at = bytes.data() + size_t{ s } * kSector;
			if (!rawRead(first + s, at, 1) && !rawRead(first + s, at, 1)) {
				tellFailure(first + s, 1);
				return false;
			}
		}
		std::memcpy(out, bytes.data() + in, n);
		return true;
	}

	void tellFailure(uint64_t sector, uint32_t sectors)
	{
		if (m_told++ < 20) {
			pshakux_log("disc: %s: sector %llu (%u) can't be read: %s%s", m_device.c_str(), static_cast<unsigned long long>(sector),
				sectors, m_failed.c_str(), m_lost ? " (the disc or the drive is gone)" : "");
		}
	}

	void inOrder(uint64_t block)
	{
		bool ask = false;
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			if (block == m_last + 1) {
				m_next = std::max(m_next, block + 1);
				if (m_next > block + kAhead) {
					m_next = block + 1;   // (elsewhere before)
				}
				m_until = block + 1 + kAhead;
				ask = true;
			} else if (block != m_last) {
				m_until = 0;   // (another place: the drive's head is not sent back)
				m_next = 0;
			}
			m_last = block;
		}
		if (ask) {
			m_wake.notify_one();
		}
	}

	void readAhead()
	{
		std::unique_lock<std::mutex> lock(m_mutex);
		while (!m_stop) {
			while (m_next < m_until && m_kept.count(m_next)) {
				m_next++;
			}
			if (m_next >= m_until) {
				m_wake.wait(lock);
				continue;
			}
			if (m_waiting.load() > 0) {
				m_wake.wait_for(lock, std::chrono::milliseconds(2));   // the game's own reads first
				continue;
			}
			const uint64_t block = m_next;
			lock.unlock();
			bool ok = false;
			{
				std::lock_guard<std::mutex> io(m_io);
				const uint32_t sectors = blockSectors(block);
				std::vector<uint8_t> bytes(size_t{ sectors } * kSector);
				ok = sectors > 0 && !m_lost && rawRead(block * kBlockSectors, bytes.data(), sectors);
				if (ok) {
					keep(block, std::move(bytes));
				}
			}
			lock.lock();
			if (!ok) {
				m_until = 0;   // (told of when the game asks for it itself)
			} else if (m_next == block) {
				m_next++;
			}
		}
	}

	const std::string m_device;
	std::unique_ptr<Node> m_node;
	Volume m_volume;                   // (its way and mediaBytes under m_io; the rest never changes)
	std::vector<uint8_t> m_tag;        // the volume's first sector: this disc and no other
	std::mutex m_io;                   // the drive: m_node, m_lost, m_failed, m_told, m_tried
	bool m_lost = false;
	std::string m_failed;
	unsigned m_told = 0;
	std::chrono::steady_clock::time_point m_tried{};
	std::mutex m_mutex;                // the rest (taken with m_io held, never the other way)
	std::condition_variable m_wake;
	std::unordered_map<uint64_t, Kept> m_kept;
	uint64_t m_clock = 0, m_last = ~uint64_t{ 0 } - 1, m_next = 0, m_until = 0;
	bool m_stop = false;
	std::atomic<int> m_waiting{ 0 };
	std::thread m_ahead;
};

std::mutex g_discsMutex;
std::unordered_map<int, std::shared_ptr<Disc>> &g_discs = *new std::unordered_map<int, std::shared_ptr<Disc>>;   // (never destroyed)
std::atomic<int> g_discCount{ 0 };

std::shared_ptr<Disc> discOf(int fd)
{
	if (fd < 0 || g_discCount.load(std::memory_order_acquire) == 0) {
		return nullptr;
	}
	std::lock_guard<std::mutex> lock(g_discsMutex);
	const auto it = g_discs.find(fd);
	return it == g_discs.end() ? nullptr : it->second;
}

/* "cd0", "cd12": FreeBSD's cd(4) nodes. The number, or -1. */
int driveNumber(const std::string &name)
{
	if (name.size() < 3 || name.size() > 5 || name.compare(0, 2, "cd") != 0 ||
		!std::all_of(name.begin() + 2, name.end(), [](char c) { return c >= '0' && c <= '9'; })) {
		return -1;
	}
	return std::atoi(name.c_str() + 2);
}

/* The drives there are, the console's own first. passes: the pass-through nodes' names, for the log. */
std::vector<std::string> listDrives(std::string *passes = nullptr, int *error = nullptr)
{
	std::string folder;
	{
		std::lock_guard<std::mutex> lock(g_openerMutex);
		folder = g_folder;
	}
	std::vector<std::pair<int, std::string>> found;
	DIR *const d = opendir(folder.c_str());
	if (!d) {
		if (error) {
			*error = errno;
		}
		return {};
	}
	while (const dirent *const e = readdir(d)) {
		const std::string name = e->d_name;
		if (const int n = driveNumber(name); n >= 0) {
			found.emplace_back(n, folder + "/" + name);
		} else if (passes && (name.rfind("pass", 0) == 0 || name.rfind("xpt", 0) == 0)) {
			*passes += " " + name;
		}
	}
	closedir(d);
	std::sort(found.begin(), found.end());
	std::vector<std::string> out;
	for (auto &f : found) {
		out.push_back(std::move(f.second));
	}
	return out;
}
} // namespace

void setOpener(Opener opener, std::string folder)
{
	std::lock_guard<std::mutex> lock(g_openerMutex);
	g_opener = std::move(opener);
	g_folder = std::move(folder);
}

std::string discPath(const std::string &device, const std::string &name)
{
	const size_t slash = device.rfind('/');
	std::string file;
	for (const char c : name) {
		file.push_back(c == '/' || static_cast<unsigned char>(c) < 0x20 ? '-' : c);
	}
	return "/disc/" + device.substr(slash == std::string::npos ? 0 : slash + 1) + "/" + (file.empty() ? "Xbox disc" : file) + ".iso";
}

bool isDiscPath(const std::string &path)
{
	return !deviceOf(path).empty();
}

std::string deviceOf(const std::string &path)
{
	if (path.rfind("/disc/", 0) != 0) {
		return {};
	}
	const std::string name = path.substr(6, path.find('/', 6) == std::string::npos ? std::string::npos : path.find('/', 6) - 6);
	if (driveNumber(name) < 0) {
		return {};
	}
	std::lock_guard<std::mutex> lock(g_openerMutex);
	return g_folder + "/" + name;
}

int openDisc(const std::string &path)
{
	const std::string wanted = deviceOf(path);
	if (wanted.empty()) {
		errno = ENOENT;
		return -1;
	}
	std::vector<std::string> devices = listDrives();
	std::stable_partition(devices.begin(), devices.end(), [&](const std::string &d) { return d == wanted; });
	int error = devices.empty() ? ENXIO : 0;
	for (const std::string &device : devices) {
		int e = 0;
		std::unique_ptr<Node> node = openNode(device, e);
		if (!node) {
			error = error ? error : e;
			continue;
		}
		Volume v = findVolume(*node);
		if (v.way == Way::None) {
			error = v.media ? EINVAL : ENXIO;
			continue;
		}
		/* a descriptor of its own to stand for it, so that no other file gets its number */
		const int fd = open("/dev/null", O_RDONLY | O_CLOEXEC);
		if (fd < 0) {
			return -1;
		}
		pshakux_log("disc: %s: read as %s (descriptor %d): %s", device.c_str(), path.c_str(), fd, v.log.c_str());
		auto disc = std::make_shared<Disc>(device, std::move(node), std::move(v));
		std::lock_guard<std::mutex> lock(g_discsMutex);
		g_discs[fd] = std::move(disc);
		g_discCount.fetch_add(1, std::memory_order_release);
		return fd;
	}
	errno = error ? error : ENXIO;
	return -1;
}

bool closeDisc(int fd)
{
	std::shared_ptr<Disc> disc;
	{
		std::lock_guard<std::mutex> lock(g_discsMutex);
		const auto it = g_discs.find(fd);
		if (it == g_discs.end()) {
			return false;
		}
		disc = std::move(it->second);
		g_discs.erase(it);
		g_discCount.fetch_sub(1, std::memory_order_release);
	}
	close(fd);
	return true;
}

bool isOpenDisc(int fd)
{
	return discOf(fd) != nullptr;
}

ssize_t readDisc(int fd, void *out, size_t size, uint64_t offset)
{
	const std::shared_ptr<Disc> disc = discOf(fd);
	if (!disc) {
		errno = EBADF;
		return -1;
	}
	return disc->read(out, size, offset);
}

uint64_t discSize(int fd)
{
	const std::shared_ptr<Disc> disc = discOf(fd);
	return disc ? disc->size() : 0;
}

bool discKept(int fd, uint64_t offset, size_t size)
{
	const std::shared_ptr<Disc> disc = discOf(fd);
	return !disc || disc->kept(offset, size);
}

// ---- the watcher ----------------------------------------------------------------------------------

namespace
{
struct Watched
{
	State state;
	uint64_t mediaBytes = 0;
	bool known = false;       // this disc was read: not again until it is another
	int openError = -1;       // what the log last said about opening it
	int failures = 0;         // looks in a row at a disc whose name could not be read
};

std::mutex g_watchMutex;
/* (never destroyed: the title can end with the thread still waiting on a drive) */
std::condition_variable &g_watchWake = *new std::condition_variable;
std::thread &g_watch = *new std::thread;
bool g_watchStop = false, g_watchKick = false;
std::vector<State> g_states;
std::atomic<unsigned> g_generation{ 0 };
std::mutex g_lookMutex;       // a look under way (eject waits for it)

/* The console locks a USB drive's tray when it finds a disc it does not play, and its button then does
 * nothing: unlocked, and with `open` opened. */
int release(const std::string &device, bool open, const char *&step)
{
	step = "open";
#ifdef OGBOX_DRIVE_CONSOLE
	const int fd = ::open(device.c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
	if (fd < 0) {
		return errno;
	}
	int error = 0;
	step = "unlock";
	if (ioctl(fd, CDIOCALLOW) != 0) {
		error = errno;
	} else if (open) {
		step = "eject";
		error = ioctl(fd, CDIOCEJECT) != 0 ? errno : 0;
	}
	close(fd);
	return error;
#else
	(void)device;
	(void)open;
	return ENOTTY;
#endif
}

void look(Watched &w, const std::function<std::string(const std::string &)> &name)
{
	State s;
	s.device = w.state.device;
	s.own = w.state.own;
	int error = 0;
	std::unique_ptr<Node> node = openNode(s.device, error);
	if (!node) {
		if (error != w.openError) {
			pshakux_log("disc: %s does not open: %s", s.device.c_str(), std::strerror(error));
			w.openError = error;
		}
		w.known = false;
		w.mediaBytes = 0;
		w.state = s;
		return;
	}
	w.openError = 0;
	const uint64_t bytes = node->mediaSize();
	if (bytes == 0) {
		w.known = false;
		w.mediaBytes = 0;
		w.state = s;
		return;
	}
	if (w.known && bytes == w.mediaBytes) {
		return;
	}
	if (bytes > kDvdBytes) {
		w.known = true;     // (a PS4 or PS5 game, a film: nothing asked of the drive)
		w.mediaBytes = bytes;
		s.present = true;
		w.state = s;
		return;
	}
	const Volume v = findVolume(*node);
	const uint64_t after = node->mediaSize();   // (a Kreon drive's disc grows when it is unlocked)
	node.reset();
	if (!v.media) {
		pshakux_log("disc: %s: a disc that can't be read (%s)", s.device.c_str(), v.log.c_str());
		w.known = ++w.failures >= 5;            // a disc just put in needs a moment
		w.mediaBytes = after;
		w.state = s;
		if (w.known) {
			w.state.note = "The disc in the drive can't be read. It may be scratched, or not a DVD.";
		}
		return;
	}
	s.present = true;
	if (v.way != Way::None) {
		s.name = name(discPath(s.device, ""));
		s.xbox = !s.name.empty();
		s.path = s.xbox ? discPath(s.device, s.name) : std::string();
		if (!s.xbox && ++w.failures < 3) {
			w.known = false;
			return;                             // (looked at again: the read may have failed)
		}
		if (!s.xbox) {
			s.note = "This disc has an Xbox file system, but no Xbox game was found on it.";
		}
	} else if (v.firmware == "Kreon" || v.firmware == "OmniDrive") {
		s.note = "No Xbox game was found on the disc in this drive (" + v.firmware + " firmware).";
	} else {
		s.note = std::string("No Xbox game can be read from this disc. If it is an original Xbox disc: ") +
			(s.own ? "the console's own drive" : "this drive") + " reads only the short video part of it, as most DVD drives do. "
			"A USB drive with Kreon or OmniDrive firmware reads the game too.";
	}
	pshakux_log("disc: %s: %s (%s)", s.device.c_str(), s.xbox ? s.name.c_str() : "no Xbox game", v.log.c_str());
	w.known = true;
	w.failures = 0;
	w.mediaBytes = after;
	w.state = s;
}

bool same(const State &a, const State &b)
{
	return a.device == b.device && a.own == b.own && a.present == b.present && a.xbox == b.xbox && a.name == b.name &&
		a.path == b.path && a.note == b.note;
}

void watch(std::function<std::string(const std::string &)> name)
{
	std::vector<Watched> all;
	std::string said = "-";
	std::unique_lock<std::mutex> lock(g_watchMutex);
	while (!g_watchStop) {
		const bool again = g_watchKick;
		g_watchKick = false;
		lock.unlock();
		std::string passes;
		int error = 0;
		const std::vector<std::string> devices = listDrives(&passes, &error);
		std::string names;
		for (const std::string &d : devices) {
			names += " " + d.substr(d.rfind('/') + 1);
		}
		if (names + "|" + passes != said) {
			said = names + "|" + passes;
			pshakux_log("disc: drives:%s; pass-through nodes:%s%s%s", names.empty() ? " none" : names.c_str(),
				passes.empty() ? " none" : passes.c_str(), error ? "; the device folder can't be listed: " : "", error ? std::strerror(error) : "");
		}
		std::vector<Watched> now;
		for (const std::string &d : devices) {
			const auto old = std::find_if(all.begin(), all.end(), [&](const Watched &w) { return w.state.device == d; });
			if (old != all.end()) {
				now.push_back(std::move(*old));
				continue;
			}
			Watched w;
			w.state.device = d;
			w.state.own = d.substr(d.rfind('/') + 1) == "cd0";
			const char *step = "";
			if (const int e = release(d, false, step); e != 0 && e != ENOTTY) {
				pshakux_log("disc: %s: its tray stays as the console has it (%s: %s)", d.c_str(), step, std::strerror(e));
			}
			now.push_back(std::move(w));
		}
		all = std::move(now);
		{
			std::lock_guard<std::mutex> looking(g_lookMutex);
			for (Watched &w : all) {
				if (again) {
					w.known = false;
				}
				look(w, name);
			}
		}
		lock.lock();
		bool changed = all.size() != g_states.size();
		for (size_t i = 0; !changed && i < all.size(); i++) {
			changed = !same(all[i].state, g_states[i]);
		}
		if (changed) {
			g_states.clear();
			for (const Watched &w : all) {
				g_states.push_back(w.state);
			}
			g_generation.fetch_add(1);
		}
		g_watchWake.wait_for(lock, std::chrono::seconds(2), []() { return g_watchStop || g_watchKick; });
	}
}
} // namespace

void startWatching(std::function<std::string(const std::string &)> name)
{
	std::lock_guard<std::mutex> lock(g_watchMutex);
	if (g_watch.joinable()) {
		return;
	}
	g_watchStop = false;
	g_watchKick = false;
	g_watch = std::thread(watch, std::move(name));
}

void stopWatching()
{
	std::thread t;
	{
		std::lock_guard<std::mutex> lock(g_watchMutex);
		g_watchStop = true;
		t = std::move(g_watch);
	}
	g_watchWake.notify_all();
	if (t.joinable()) {
		t.join();
	}
	std::lock_guard<std::mutex> lock(g_watchMutex);
	if (!g_states.empty()) {
		g_states.clear();
		g_generation.fetch_add(1);
	}
}

std::vector<State> drives()
{
	std::lock_guard<std::mutex> lock(g_watchMutex);
	return g_states;
}

unsigned generation()
{
	return g_generation.load();
}

bool eject(const std::string &device, std::string &error)
{
	const char *step = "";
	int e;
	{
		std::lock_guard<std::mutex> looking(g_lookMutex);
		e = release(device, true, step);
	}
	pshakux_log("disc: %s: eject: %s%s%s", device.c_str(), e ? step : "ok", e ? ": " : "", e ? std::strerror(e) : "");
	{
		std::lock_guard<std::mutex> lock(g_watchMutex);
		g_watchKick = true;
	}
	g_watchWake.notify_all();
	if (e) {
		error = std::string("The drive didn't open its tray (") + std::strerror(e) + ").";
	}
	return e == 0;
}

// ---- the console's nodes ----------------------------------------------------------------------------

namespace
{
#ifdef OGBOX_DRIVE_CONSOLE
class ConsoleNode : public Node
{
public:
	explicit ConsoleNode(int fd) : m_fd(fd) {}
	~ConsoleNode() override
	{
		close(m_fd);
		if (m_pass >= 0) {
			close(m_pass);
		}
	}

	uint64_t mediaSize() override
	{
		off_t bytes = 0;
		return ioctl(m_fd, DIOCGMEDIASIZE, &bytes) == 0 && bytes >= static_cast<off_t>(kSector) ? static_cast<uint64_t>(bytes) : 0;
	}

	bool read(uint64_t offset, void *out, size_t size) override
	{
		uint8_t *to = static_cast<uint8_t *>(out);
		while (size > 0) {
			const ssize_t n = pread(m_fd, to, size, static_cast<off_t>(offset));
			if (n < 0 && errno == EINTR) {
				continue;
			}
			if (n <= 0) {
				errno = n < 0 ? errno : EIO;
				return false;
			}
			to += n;
			offset += static_cast<uint64_t>(n);
			size -= static_cast<size_t>(n);
		}
		return true;
	}

	/* the pass-through node of this very drive: the kernel names it */
	bool hasCommands() override
	{
		if (m_asked) {
			return m_pass >= 0;
		}
		m_asked = true;
		union ccb ccb;
		std::memset(&ccb, 0, sizeof(ccb));
		ccb.ccb_h.func_code = XPT_GDEVLIST;
		if (ioctl(m_fd, CAMGETPASSTHRU, &ccb) != 0) {
			m_note = std::string("no pass-through node (") + std::strerror(errno) + ")";
			return false;
		}
		char path[48];
		std::snprintf(path, sizeof(path), "/dev/%.16s%u", ccb.cgdl.periph_name, ccb.cgdl.unit_number);
		m_pass = open(path, O_RDWR | O_CLOEXEC);
		if (m_pass < 0) {
			m_note = std::string(path) + ": " + std::strerror(errno);
		}
		return m_pass >= 0;
	}

	Sense command(const uint8_t *cdb, size_t cdbSize, void *in, size_t inSize) override
	{
		Sense s;
		if (!hasCommands() || cdbSize > IOCDBLEN) {
			s.error = ENXIO;
			return s;
		}
		union ccb ccb;
		std::memset(&ccb, 0, sizeof(ccb));
		ccb.ccb_h.func_code = XPT_SCSI_IO;
		ccb.ccb_h.flags = (inSize ? CAM_DIR_IN : CAM_DIR_NONE) | CAM_DEV_QFRZDIS;
		ccb.ccb_h.timeout = 30000;   // ms (a drive spinning up)
		ccb.csio.data_ptr = static_cast<uint8_t *>(in);
		ccb.csio.dxfer_len = static_cast<uint32_t>(inSize);
		ccb.csio.sense_len = SSD_FULL_SIZE;
		ccb.csio.cdb_len = static_cast<uint8_t>(cdbSize);
		std::memcpy(ccb.csio.cdb_io.cdb_bytes, cdb, cdbSize);
		if (ioctl(m_pass, CAMIOCOMMAND, &ccb) != 0) {
			s.error = errno;
			return s;
		}
		const uint32_t status = ccb.ccb_h.status & CAM_STATUS_MASK;
		if (status == CAM_REQ_CMP) {
			s.sent = true;
			/* (less than was asked for isn't a read; INQUIRY answers with what it has) */
			s.ok = ccb.csio.resid == 0 || cdb[0] == 0x12;
			return s;
		}
		if (status != CAM_SCSI_STATUS_ERROR) {
			s.error = status == CAM_CMD_TIMEOUT ? ETIMEDOUT : status == CAM_DEV_NOT_THERE || status == CAM_SEL_TIMEOUT ? ENXIO : EIO;
			return s;
		}
		s.sent = true;
		if (ccb.ccb_h.status & CAM_AUTOSNS_VALID) {
			const uint8_t *const b = reinterpret_cast<const uint8_t *>(&ccb.csio.sense_data);
			if ((b[0] & 0x7F) >= 0x72) {
				s.key = b[1] & 15, s.asc = b[2], s.ascq = b[3];
			} else {
				s.key = b[2] & 15, s.asc = b[12], s.ascq = b[13];
			}
		}
		return s;
	}

	std::string note() const override { return m_note; }

private:
	int m_fd, m_pass = -1;
	bool m_asked = false;
	std::string m_note;
};

std::unique_ptr<Node> openConsoleNode(const std::string &device, int &error)
{
	/* (O_NONBLOCK: a drive's node opens with it when the drive is empty too) */
	const int fd = open(device.c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
	if (fd < 0) {
		error = errno;
		return nullptr;
	}
	return std::make_unique<ConsoleNode>(fd);
}
#else
std::unique_ptr<Node> openConsoleNode(const std::string &, int &error)
{
	error = ENXIO;
	return nullptr;
}
#endif
} // namespace
} // namespace ogbox::drive

extern "C" int ogbox_drive_path(const char *path) { return path && ogbox::drive::isDiscPath(path) ? 1 : 0; }
extern "C" int ogbox_drive_open(const char *path) { return ogbox::drive::openDisc(path); }
extern "C" int ogbox_drive_close(int fd) { return ogbox::drive::closeDisc(fd) ? 1 : 0; }
extern "C" int ogbox_drive_has(int fd) { return ogbox::drive::isOpenDisc(fd) ? 1 : 0; }
extern "C" ssize_t ogbox_drive_pread(int fd, void *out, size_t size, off_t offset)
{
	return ogbox::drive::readDisc(fd, out, size, static_cast<uint64_t>(offset));
}
extern "C" uint64_t ogbox_drive_size(int fd) { return ogbox::drive::discSize(fd); }
extern "C" int ogbox_drive_kept(int fd, uint64_t offset, uint32_t size) { return ogbox::drive::discKept(fd, offset, size) ? 1 : 0; }
