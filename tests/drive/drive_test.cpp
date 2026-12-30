// OGBox - the PC test of original Xbox discs in a disc drive (ps5/src/platform/ps5_drive.cpp), with
// drives made here: an ordinary one, one with Kreon's firmware, one with OmniDrive's, a burned disc, a
// drive without a pass-through node; reads of any place and size, a scratch, a drive that was reset, a
// disc taken out and put back, another disc; and what the game list is told.
// SPDX-FileCopyrightText: 2026 Press5elect
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ps5_drive.h"

#include <atomic>
#include <cerrno>
#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <random>
#include <set>
#include <thread>

#include <sys/stat.h>
#include <unistd.h>

using namespace ogbox::drive;

extern "C" void pshakux_log(const char *format, ...)
{
	va_list args;
	va_start(args, format);
	std::printf("  log: ");
	std::vprintf(format, args);
	std::printf("\n");
	va_end(args);
}

static int g_failed = 0;
#define CHECK(x) \
	do { \
		if (!(x)) { \
			std::printf("FAILED %s:%d: %s\n", __FILE__, __LINE__, #x); \
			g_failed++; \
		} \
	} while (0)

namespace
{
constexpr uint32_t kGame = 198144;
constexpr uint32_t kVideo = 6992;   // the video part's sectors, about what a real disc tells

/* A drive and its disc; its state outlives the nodes opened on it, as a real one's does. */
struct Mock
{
	enum Kind { Ordinary, Kreon, Omni } kind = Ordinary;
	bool in = true, pass = true;
	bool burned = false;         // the game's part alone on an ordinary DVD
	bool oldKreon = false;       // knows state 1 only
	int state = 0;               // Kreon's
	bool attention = true;       // told once
	uint8_t seed = 1;
	std::set<uint32_t> bad;      // sectors (the whole disc's numbers)
	std::atomic<int> commands{ 0 }, reads{ 0 }, vendor{ 0 };
	std::mutex mutex;

	uint32_t told() const
	{
		return !in ? 0 : burned ? static_cast<uint32_t>(kDiscSectors) - kGame : kind == Kreon && state == 2 ? static_cast<uint32_t>(kDiscSectors)
			: kind == Kreon && state == 1 ? static_cast<uint32_t>(kDiscSectors) - kGame : kVideo;
	}
	/* a sector's bytes, by its number in the game's part (or the video part's, from the top) */
	static void fill(uint8_t *out, uint32_t whole, uint8_t seed)
	{
		for (uint32_t i = 0; i < kSector; i++) {
			out[i] = static_cast<uint8_t>(whole * 7 + (whole >> 8) + i * 3 + seed);
		}
		if (whole == kGame + 32) {
			std::memcpy(out, "MICROSOFT*XBOX*MEDIA", 20);
			std::memcpy(out + 0x7EC, "MICROSOFT*XBOX*MEDIA", 20);
		}
	}
	bool sector(uint32_t lba, uint8_t *out)
	{
		const uint32_t whole = burned || (kind == Kreon && state == 1) ? lba + kGame : lba;
		if (bad.count(whole)) {
			return false;
		}
		fill(out, whole, seed);
		return true;
	}
};

class MockNode : public Node
{
public:
	explicit MockNode(Mock &m) : m(m) {}
	uint64_t mediaSize() override
	{
		std::lock_guard<std::mutex> lock(m.mutex);
		return uint64_t{ m.told() } * kSector;
	}
	bool read(uint64_t offset, void *out, size_t size) override
	{
		std::lock_guard<std::mutex> lock(m.mutex);
		m.reads++;
		CHECK(offset % kSector == 0 && size % kSector == 0);
		if (!m.in) {
			errno = ENXIO;
			return false;
		}
		if (offset + size > uint64_t{ m.told() } * kSector) {
			errno = EIO;
			return false;
		}
		for (size_t i = 0; i < size / kSector; i++) {
			if (!m.sector(static_cast<uint32_t>(offset / kSector + i), static_cast<uint8_t *>(out) + i * kSector)) {
				errno = EIO;
				return false;
			}
		}
		return true;
	}
	bool hasCommands() override { return m.pass; }
	std::string note() const override { return "no pass-through node (test)"; }
	Sense command(const uint8_t *cdb, size_t, void *in, size_t inSize) override
	{
		std::lock_guard<std::mutex> lock(m.mutex);
		m.commands++;
		Sense s;
		s.sent = true;
		uint8_t *const out = static_cast<uint8_t *>(in);
		const auto refuse = [&](uint8_t key, uint8_t asc, uint8_t ascq) {
			s.key = key, s.asc = asc, s.ascq = ascq;
			return s;
		};
		if (cdb[0] == 0x12) {
			std::memset(out, 0, inSize);
			out[0] = 5;
			std::memcpy(out + 8, "TESTCORPDVD-ROM TEST    1.00", 28);
			if (m.kind == Mock::Kreon) {
				std::memcpy(out + 36, "KREON V1.00", 11);
			} else if (m.kind == Mock::Omni) {
				std::memcpy(out + 74, "OmniDrive\1\0\0", 12);
			}
			s.ok = true;
			return s;
		}
		if (m.attention) {
			m.attention = false;
			return refuse(6, 0x28, 0);
		}
		if (!m.in) {
			return refuse(2, 0x3A, 0);
		}
		if (cdb[0] == 0xFF) {
			m.vendor++;
			CHECK(m.kind == Mock::Kreon);   // the vendor's command is for no other drive
			if (cdb[1] != 8 || cdb[2] != 1 || cdb[3] != 0x11 || (m.oldKreon && cdb[4] == 2)) {
				return refuse(5, 0x24, 0);
			}
			m.state = cdb[4];
			s.ok = true;
			return s;
		}
		if (cdb[0] != 0x28) {
			return refuse(5, 0x20, 0);
		}
		const uint32_t lba = uint32_t{ cdb[2] } << 24 | uint32_t{ cdb[3] } << 16 | uint32_t{ cdb[4] } << 8 | cdb[5];
		const uint32_t n = uint32_t{ cdb[7] } << 8 | cdb[8];
		CHECK(inSize == size_t{ n } * kSector);
		const uint32_t end = m.kind == Mock::Omni ? static_cast<uint32_t>(kDiscSectors) : m.told();
		if (lba + n > end) {
			return refuse(5, 0x21, 0);
		}
		for (uint32_t i = 0; i < n; i++) {
			if (!m.sector(lba + i, out + size_t{ i } * kSector)) {
				return refuse(3, 0x11, 0);
			}
		}
		s.ok = true;
		return s;
	}

private:
	Mock &m;
};

/* Reads at places of the game's part (bytes from its start) against what the disc holds. */
bool readsRight(int fd, uint64_t part, uint8_t seed, uint64_t at, size_t size)
{
	std::vector<uint8_t> got(size, 0xEE), want(size), sector(kSector);
	if (readDisc(fd, got.data(), size, part + at) != static_cast<ssize_t>(size)) {
		return false;
	}
	for (size_t i = 0; i < size;) {
		const uint64_t pos = at + i;
		Mock::fill(sector.data(), kGame + static_cast<uint32_t>(pos / kSector), seed);
		const size_t in = static_cast<size_t>(pos % kSector), n = std::min<size_t>(kSector - in, size - i);
		std::memcpy(want.data() + i, sector.data() + in, n);
		i += n;
	}
	return got == want;
}

void setDrives(const std::string &folder, std::vector<Mock *> mocks)
{
	for (size_t i = 0; i < 4; i++) {
		const std::string p = folder + "/cd" + std::to_string(i);
		if (i < mocks.size() && mocks[i]) {
			std::fclose(std::fopen(p.c_str(), "w"));
		} else {
			unlink(p.c_str());
		}
	}
	setOpener([mocks](const std::string &device, int &error) -> std::unique_ptr<Node> {
		const size_t i = static_cast<size_t>(device.back() - '0');
		if (i >= mocks.size() || !mocks[i]) {
			error = ENOENT;
			return nullptr;
		}
		return std::make_unique<MockNode>(*mocks[i]);
	}, folder);
}

void findTests()
{
	const auto look = [](Mock &m) {
		MockNode n(m);
		Volume v = findVolume(n);
		std::printf("  %s\n", v.log.c_str());
		return v;
	};
	std::printf("an ordinary drive\n");
	{
		Mock m;
		const Volume v = look(m);
		CHECK(v.media && v.way == Way::None && v.firmware.empty() && v.model == "TESTCORP DVD-ROM TEST 1.00");
		CHECK(m.vendor == 0);
	}
	std::printf("a drive without a pass-through node\n");
	{
		Mock m;
		m.kind = Mock::Omni;
		m.pass = false;
		const Volume v = look(m);
		CHECK(v.media && v.way == Way::None && m.commands == 0);
	}
	std::printf("a burned disc: no command sent\n");
	{
		Mock m;
		m.burned = true;
		const Volume v = look(m);
		CHECK(v.way == Way::Node && v.part == 0 && v.size == (kDiscSectors - kGame) * kSector && m.commands == 0);
	}
	std::printf("Kreon\n");
	{
		Mock m;
		m.kind = Mock::Kreon;
		Volume v = look(m);
		CHECK(v.way == Way::Kreon && v.part == kGamePart && v.size == kDiscSectors * kSector && m.state == 2);
		v = look(m);   // told already
		CHECK(v.way == Way::Node && v.part == kGamePart);
	}
	std::printf("Kreon, state 1 only\n");
	{
		Mock m;
		m.kind = Mock::Kreon;
		m.oldKreon = true;
		const Volume v = look(m);
		CHECK(v.way == Way::Kreon && v.part == 0 && m.state == 1);
	}
	std::printf("OmniDrive\n");
	{
		Mock m;
		m.kind = Mock::Omni;
		const Volume v = look(m);
		CHECK(v.way == Way::Commands && v.part == kGamePart && m.vendor == 0);
	}
	std::printf("no disc\n");
	{
		Mock m;
		m.in = false;
		CHECK(!look(m).media);
	}
}

void readTests(const std::string &folder)
{
	for (const Mock::Kind kind : { Mock::Ordinary, Mock::Kreon, Mock::Omni }) {
		std::printf("reads, drive kind %d\n", kind);
		Mock m;
		m.kind = kind;
		m.burned = kind == Mock::Ordinary;
		Mock other;   // cd0: an ordinary drive with an original disc
		setDrives(folder, { &other, &m });
		const std::string path = discPath(folder + "/cd1", "A Game: Part/2");
		CHECK(path == "/disc/cd1/A Game: Part-2.iso" && isDiscPath(path));
		int fd = openDisc(path);
		CHECK(fd >= 0 && isOpenDisc(fd));
		const uint64_t part = m.burned ? 0 : kGamePart;
		CHECK(discSize(fd) == (m.burned ? kDiscSectors - kGame : kDiscSectors) * kSector);
		CHECK(readsRight(fd, part, 1, 32 * 2048, 2048));
		CHECK(readsRight(fd, part, 1, 5, 1));
		CHECK(discKept(fd, part + 5, 60000) && !discKept(fd, part + 5, 140000));
		CHECK(readsRight(fd, part, 1, 65530, 200000));
		std::mt19937_64 rng(42);
		const uint64_t length = discSize(fd) - part;
		for (int i = 0; i < 400; i++) {
			const size_t size = 1 + rng() % 300000;
			CHECK(readsRight(fd, part, 1, rng() % (length - size), size));
		}
		/* in order: read ahead, each block once from the drive */
		const int before = m.reads + m.commands;
		for (uint64_t at = 3000000000ull; at < 3000000000ull + (64 << 20); at += 32768) {
			CHECK(readsRight(fd, part, 1, at, 32768));
		}
		const int asked = m.reads + m.commands - before;
		std::printf("  64 MiB in order: %d reads of the drive\n", asked);
		CHECK(asked < 1024 + 40);
		/* the end */
		uint8_t b[64];
		CHECK(readDisc(fd, b, 64, discSize(fd) - 10) == 10 && readDisc(fd, b, 64, discSize(fd)) == 0);
		/* a place that can't be read: its neighbours can, it alone fails, and only there */
		{
			std::lock_guard<std::mutex> lock(m.mutex);
			m.bad.insert(kGame + 1000005);
		}
		CHECK(readsRight(fd, part, 1, 1000004ull * 2048, 2048) && readsRight(fd, part, 1, 1000006ull * 2048, 2048));
		CHECK(readDisc(fd, b, 64, part + 1000005ull * 2048) == -1 && errno == EIO);
		/* threads */
		std::vector<std::thread> threads;
		std::atomic<int> wrong{ 0 };
		for (int t = 0; t < 4; t++) {
			threads.emplace_back([&, t]() {
				std::mt19937_64 r(t);
				for (int i = 0; i < 150; i++) {
					const uint64_t at = i % 3 ? uint64_t(t) * 500000000ull + uint64_t(i) * 40000 : r() % 1900000000ull;
					wrong += !readsRight(fd, part, 1, at, 40000);
				}
			});
		}
		for (std::thread &t : threads) {
			t.join();
		}
		CHECK(wrong == 0);
		/* a Kreon drive that was reset is locked again */
		if (kind == Mock::Kreon) {
			{
				std::lock_guard<std::mutex> lock(m.mutex);
				m.state = 0;
				m.attention = true;
			}
			CHECK(readsRight(fd, part, 1, 3500000000ull, 5000));
			CHECK(closeDisc(fd));
			fd = openDisc(path);   // told already: read by the kernel's node; and reset while it is
			CHECK(readsRight(fd, part, 1, 3500000000ull, 5000));
			{
				std::lock_guard<std::mutex> lock(m.mutex);
				m.state = 0;
			}
			(void)readDisc(fd, b, 64, part + 3600000000ull);
			CHECK(readsRight(fd, part, 1, 3600000000ull, 5000));
		}
		/* taken out: kept blocks answer, the rest fails; another disc is refused; back: goes on */
		CHECK(readsRight(fd, part, 1, 100, 100));
		{
			std::lock_guard<std::mutex> lock(m.mutex);
			m.in = false;
		}
		CHECK(readsRight(fd, part, 1, 100, 100));
		CHECK(readDisc(fd, b, 64, part + 3700000000ull) == -1 && errno == EIO);
		{
			std::lock_guard<std::mutex> lock(m.mutex);
			m.in = true, m.attention = true, m.state = 0, m.seed = 9;
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(1100));
		CHECK(readDisc(fd, b, 64, part + 3700000000ull) == -1);
		{
			std::lock_guard<std::mutex> lock(m.mutex);
			m.seed = 1;
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(1100));
		CHECK(readsRight(fd, part, 1, 3700000000ull, 64));
		CHECK(closeDisc(fd) && !closeDisc(fd) && !isOpenDisc(fd));
		CHECK(readDisc(fd, b, 1, 0) == -1);
		/* under another number: found all the same */
		setDrives(folder, { &other, nullptr, &m });
		fd = openDisc(path);
		CHECK(fd >= 0 && readsRight(fd, part, 1, 777, 777));
		closeDisc(fd);
		setDrives(folder, { &other });
		CHECK(openDisc(path) == -1);
	}
	CHECK(!isDiscPath("/data/ogbox/x.iso") && !isDiscPath("/disc/pass0/x.iso") && !isDiscPath("/disc/") && !isDiscPath(""));
	CHECK(deviceOf("/disc/cd12/x/default.iso") == folder + "/cd12");
}

template<typename F>
bool within(double seconds, F f)
{
	const auto until = std::chrono::steady_clock::now() + std::chrono::duration<double>(seconds);
	while (std::chrono::steady_clock::now() < until) {
		if (f()) {
			return true;
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(20));
	}
	return false;
}

void watchTests(const std::string &folder)
{
	std::printf("the watcher\n");
	Mock own, usb;
	usb.kind = Mock::Kreon;
	usb.in = false;
	setDrives(folder, { &own, &usb });
	std::atomic<int> named{ 0 };
	startWatching([&](const std::string &path) {
		named++;
		const int fd = openDisc(path);
		const bool ok = readsRight(fd, kGamePart, usb.seed, 0, 4096);
		closeDisc(fd);
		return ok ? std::string("Test Game") : std::string();
	});
	CHECK(within(3, []() { const auto d = drives(); return d.size() == 2 && d[0].present; }));
	std::vector<State> d = drives();
	CHECK(d[0].own && !d[0].xbox && d[0].note.find("console's own drive") != std::string::npos);
	CHECK(!d[1].own && !d[1].present && d[1].note.empty());
	{
		std::lock_guard<std::mutex> lock(usb.mutex);
		usb.in = true;
	}
	CHECK(within(4, []() { const auto s = drives(); return s.size() == 2 && s[1].xbox; }));
	d = drives();
	CHECK(d[1].name == "Test Game" && d[1].path == "/disc/cd1/Test Game.iso");
	const unsigned g = generation();
	std::this_thread::sleep_for(std::chrono::milliseconds(4500));
	CHECK(generation() == g && named == 1);   // a disc that stays is read once
	{
		std::lock_guard<std::mutex> lock(usb.mutex);
		usb.in = false;
	}
	CHECK(within(4, []() { return !drives()[1].present; }));
	stopWatching();
	CHECK(drives().empty());
	stopWatching();
}
} // namespace

int main(int, char **argv)
{
	const std::string folder = argv[1];
	mkdir(folder.c_str(), 0755);
	findTests();
	readTests(folder);
	watchTests(folder);
	std::printf(g_failed ? "drive tests: %d FAILED\n" : "drive tests: all passed\n", g_failed);
	return g_failed ? 1 : 0;
}
