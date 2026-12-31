/*
 * OGBox - hakuX for PS5
 * Copyright (C) 2026 Press5elect
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Additional terms (GPL-3.0 section 7(b)): keep the attribution "OGBox by Press5elect"; see NOTICE.
 *
 * OGBox 1.0.4: the two devices' frame handoff without the wait, the title's side. The HLE GPU's
 * copy of its display slot into one of the title's staging buffers is submitted
 * (pshx_core_take_start) and the pass goes on; a later pass reads its fence (pshx_core_take_poll,
 * no wait) and, once it is done, that staging buffer is the picture the upload, frame generation
 * and a screenshot take. Until then the screen keeps the picture it has (no upload).
 *
 * Copies in flight (1.1.9): up to kTakeCopies, picked up in the order they were started. A copy queues
 * behind the work the HLE GPU has been given, so on a busy one it is done two passes later; with one at a
 * time (1.0.4) every other pass then started none, and every other game frame was never shown (JV's log:
 * 113 frames a second made, 60 shown). Two done in one pass are shown in two, not the older one lost: the
 * newer waits (ready) for the next pass. Never more than one waits, so a frame is at most a refresh older
 * for it; while a copy is done by the next pass, as on a GPU with time to spare, none ever waits.
 *
 * Staging buffers: kTakeStaging. A new copy may not go into the shown picture's buffer, the one the other
 * slot's frame (still on the GPU) reads, or one in flight or waiting; with fewer, a busy GPU left none free
 * every other pass (FF's log, with the two of the slots: 920-970 of 1200 a 10 s shown at 2x, 680 at 4x).
 * The first free one is taken, so the later ones are only ever made while copies queue up.
 *
 * A staging buffer the HLE GPU writes is the copy's alone: not read, written or freed by the title. A
 * new copy goes into one that is neither the shown picture's (the CPU reads that one: a screenshot, a
 * save state's picture, the frame kept for the next XBE) nor read by a title frame still on the GPU
 * (its slot's fence: readBy). The pass's own slot has had its fence waited (prepareFrame) before it asks.
 */
#ifndef OGBOX_TAKE_H
#define OGBOX_TAKE_H

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

namespace ogbox {

/* the copies in flight and waiting to be shown (the core takes as many: present_host.h PSHX_TAKE_COPIES) */
constexpr size_t kTakeCopies = 3;
/* the staging buffers they go into: those, the shown picture's and the other frame slot's, so one is always free */
constexpr size_t kTakeStaging = kTakeCopies + 2;

/* The answers of pshx_core_take_start / pshx_core_take_poll (core/ogbox_core.h's PSHX_CORE_TAKE_*). */
enum TakeAnswer { kTakeNone, kTakeStarted, kTakePending, kTakeDone, kTakeFailed };

template <size_t N, size_t Copies = kTakeCopies>
class TakeAsync {
public:
	struct Copy {
		int target{ -1 };            // the staging buffer the HLE GPU is writing
		uint64_t startedPass{ 0 };
		double startedAt{ 0.0 };
	};
	std::array<Copy, Copies> copies;   // in flight, oldest first
	size_t inFlight{ 0 };
	int ready{ -1 };               // a staging buffer whose copy is done, shown by the next pass; -1: none
	std::array<int, N> readBy;     // the frame slot whose submitted frame reads staging i; -1: none on the GPU
	/* the figures since the last line (clear()): copies started; picked up in the pass that started them,
	 * the next one, or later; passes that kept the previous picture because the copy wasn't done; passes
	 * no staging buffer was free to start one; copies lost (the GPU lost); done copies never shown (a newer
	 * one was done); the oldest copy picked up */
	uint64_t started{ 0 }, samePass{ 0 }, nextPass{ 0 }, laterPass{ 0 }, keptOld{ 0 }, noBuffer{ 0 }, failed{ 0 },
		dropped{ 0 };
	double ageWorstMs{ 0.0 };
	uint64_t ageWorstPasses{ 0 };

	TakeAsync() { readBy.fill(-1); }

	void clear()
	{
		started = samePass = nextPass = laterPass = keptOld = noBuffer = failed = dropped = 0;
		ageWorstMs = 0.0;
		ageWorstPasses = 0;
	}

	/* staging i is read by the frame recorded now on frame slot `slot` (its upload, frame generation's push) */
	void reading(size_t i, int slot)
	{
		if (i < N) {
			readBy[i] = slot;
		}
	}

	/* a staging buffer a copy writes, or whose picture isn't shown yet */
	bool busy() const { return inFlight > 0 || ready >= 0; }
	bool taken(int i) const
	{
		for (size_t k = 0; k < inFlight; k++) {
			if (copies[k].target == i) {
				return true;
			}
		}
		return i == ready;
	}

	/* A staging buffer a new copy may write, or -1: not `keep` (the shown picture's), none in flight or
	 * waiting, and no title frame on the GPU reading it. slotNow: this pass's slot (its fence waited this
	 * pass); done(slot): that slot's fence reads signalled (no wait). */
	template <class Done>
	int pick(int keep, int slotNow, Done done)
	{
		for (size_t i = 0; i < N; i++) {
			const int k = static_cast<int>(i);
			if (k == keep || taken(k)) {
				continue;
			}
			if (readBy[i] >= 0 && readBy[i] != slotNow && !done(readBy[i])) {
				continue;
			}
			readBy[i] = -1;
			return k;
		}
		return -1;
	}

	/* One pass (passNo: its number, now: seconds). poll(i): pshx_core_take_poll's answer for the oldest copy,
	 * which writes staging i; start(i): the copy into staging i (made large enough first) started,
	 * pshx_core_take_start's answer; done(slot) as pick's. keep: the shown picture's staging buffer (-1:
	 * none). The staging buffer that now holds a new picture, or -1. */
	template <class Poll, class Start, class Done>
	int pass(uint64_t passNo, double now, int keep, int slotNow, Poll poll, Start start, Done done)
	{
		/* this slot's fence is waited: what its earlier frames read is free (the other slot's entries are then its
		 * latest frame's alone, at most one buffer) */
		for (auto &r : readBy) {
			if (r == slotNow) {
				r = -1;
			}
		}
		const bool waiting = busy();
		int got = ready;
		ready = -1;
		collect(passNo, now, got, poll);
		if (got < 0 && waiting && inFlight) {
			keptOld++;   // none of them done: the picture stays
		}
		if (inFlight + (ready >= 0 ? 1 : 0) >= Copies) {
			return got;
		}
		const int t = pick(got >= 0 ? got : keep, slotNow, done);
		if (t < 0) {
			noBuffer++;
			return got;
		}
		if (start(static_cast<size_t>(t)) != kTakeStarted) {
			return got;
		}
		copies[inFlight++] = Copy{ t, passNo, now };
		started++;
		if (got < 0 && inFlight == 1) {
			collect(passNo, now, got, poll);   // (done already: the HLE GPU's queue was idle)
		}
		return got;
	}

private:
	/* the copies done by now: the first into got when it is free, one more waits (ready); of more than those
	 * the oldest go */
	template <class Poll>
	void collect(uint64_t passNo, double now, int &got, Poll poll)
	{
		while (inFlight) {
			const Copy c = copies[0];
			const int r = poll(static_cast<size_t>(c.target));
			if (r == kTakePending) {
				return;
			}
			if (r == kTakeNone) {
				inFlight = 0;   // the core has none (made again): what these held is lost
				return;
			}
			for (size_t k = 1; k < inFlight; k++) {
				copies[k - 1] = copies[k];
			}
			inFlight--;
			if (r != kTakeDone) {
				failed++;
				continue;
			}
			const uint64_t passes = passNo - c.startedPass;
			(passes == 0 ? samePass : passes == 1 ? nextPass : laterPass)++;
			ageWorstMs = std::max(ageWorstMs, (now - c.startedAt) * 1000.0);
			ageWorstPasses = std::max(ageWorstPasses, passes);
			if (got < 0) {
				got = c.target;
			} else {
				if (ready >= 0) {
					got = ready;
					dropped++;
				}
				ready = c.target;
			}
		}
	}
};

}  // namespace ogbox

#endif
