// OGBox - the PC test of the shader caches' files through the write broker (hakux-native
// hw/xbox/hle/vk/cachewrite.c, StartShaderHelper in ps5/src/platform/ps5_wbremote.cpp): the real
// broker on a socketpair, the real client, whole files and appends; the broker dying part-way.
// SPDX-FileCopyrightText: 2026 Press5elect
// SPDX-License-Identifier: GPL-3.0-or-later
// Additional terms (GPL-3.0 section 7(b)): keep the attribution "OGBox by Press5elect"; see NOTICE.
#include "platform/ps5_broker.h"
#include "platform/ps5_wbremote.h"
#include "../../ps5/broker/server.hpp"

extern "C"
{
#include "hw/xbox/hle/vk/cachewrite.h"
}

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <pthread.h>
#include <string>
#include <sys/socket.h>
#include <sys/stat.h>
#include <thread>
#include <unistd.h>
#include <vector>

static int g_failed = 0;
extern "C" void nc_log(const char*, const char*, ...) {}
extern "C" void hle_log(const char*, const char* fmt, ...)
{
	va_list ap;
	va_start(ap, fmt);
	fprintf(stderr, "  ");
	vfprintf(stderr, fmt, ap);
	fprintf(stderr, "\n");
	va_end(ap);
}
extern "C" void hle_cache_failed(const char*, const char*) { __atomic_add_fetch(&g_failed, 1, __ATOMIC_SEQ_CST); }
extern "C" void hle_thread_create(void*, const char*, void* (*fn)(void*), void* arg, int)
{
	std::thread([fn, arg] { fn(arg); }).detach();
}

int main(int, char** argv)
{
	const std::string root = argv[1];
	const std::string dir = root + "/data/ogbox/cache";
	if (system(("mkdir -p '" + dir + "'").c_str()) != 0)
		return 2;
	std::string why;
	if (ogbox::broker::StartShaderHelper(root + "/mnt/usb0/cache", [](std::string&) { return -1; }, why, root))
		return fprintf(stderr, "FAIL: used for a USB folder\n"), 1;
	uint64_t sent = 0;
	for (int round = 0; round < 30; round++)
	{
		const unsigned die = round % 3 == 2 ? 2 + round : 0;
		const bool on = ogbox::broker::StartShaderHelper(dir, [&](std::string&) {
			int s[2];
			if (socketpair(AF_UNIX, SOCK_STREAM, 0, s) != 0)
				return -1;
			std::thread([s1 = s[1], root, die]() {
				::broker::ServerOptions o;
				o.root = root.c_str();
				o.message_ms = 10000;
				o.die_after = die;
				::broker::serve(s1, s1, o);
				shutdown(s1, SHUT_RDWR);
				close(s1);
			}).detach();
			return s[0];
		}, why, root);
		if (!on)
			return fprintf(stderr, "FAIL: not started: %s\n", why.c_str()), 1;
		std::vector<std::string> want(4);
		for (int i = 0; i < 60; i++)
		{
			const int f = rand() % 4;
			const bool append = f < 2 && !want[f].empty();
			const std::string d(1 + rand() % 70000, static_cast<char>('a' + rand() % 26));
			void* p = malloc(d.size());
			std::memcpy(p, d.data(), d.size());
			want[f] = append ? want[f] + d : d;
			hle_cache_write((dir + "/" + std::to_string(f)).c_str(), p, d.size(), append);
			sent++;
		}
		if (!hle_cache_flush(60000))
			return fprintf(stderr, "FAIL: not written\n"), 1;
		for (int f = 0; f < 4; f++)
		{
			std::string got(want[f].size() + 1, 0);
			FILE* in = fopen((dir + "/" + std::to_string(f)).c_str(), "rb");
			got.resize(in ? fread(got.data(), 1, got.size(), in) : 0);
			if (in)
				fclose(in);
			if (got != want[f])
				return fprintf(stderr, "FAIL: round %d file %d: %zu bytes, %zu wanted\n", round, f, got.size(), want[f].size()), 1;
		}
	}
	HleCacheWriteStats st;
	hle_cache_write_stats(&st);
	if (st.failed || st.dropped || st.files != sent || st.remote_files < sent / 2 || st.remote_files == sent || g_failed)
		return fprintf(stderr, "FAIL: %llu of %llu files, %llu by the broker, %llu failed\n", (unsigned long long)st.files,
			(unsigned long long)sent, (unsigned long long)st.remote_files, (unsigned long long)st.failed), 1;
	fprintf(stderr, "shadercache: ok (%llu files, %llu by the broker, dying part-way in every third round)\n",
		(unsigned long long)st.files, (unsigned long long)st.remote_files);
	fflush(stderr);
	_exit(0);
}
