/*
 * OGBox - hakuX for PS5
 * Copyright (C) 2026 Press5elect
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Additional terms (GPL-3.0 section 7(b)): keep the attribution "OGBox by Press5elect"; see NOTICE.
 *
 * The other screens: the list screens (a game's mods, the data folder, the Xbox hard disk), the quick
 * menu over a paused game, the notice before the first start, the boot screen, what shows over a
 * running game, and the popups and toasts over everything.
 */
#include "ogbox_ui.h"
#include "ogbox_ui_internal.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace ui {

using detail::imageFill;

// ---- a screen of rows --------------------------------------------------------------------------------

void drawListScreen(ImDrawList *dl, ImVec2 S, const ListScreenView &v)
{
	const Palette &p = P();
	const float L = px(grid::margin), R = S.x - L;
	head(dl, S, v.head);
	float y = px(grid::top);
	const float bottom = px(grid::bottom);
	const bool side = v.twoLists || !v.aside.title.empty() || !v.aside.text.empty() || v.aside.picture || !v.aside.facts.empty();
	const float split = v.twoLists ? L + (R - L) * 0.44f : R - px(560.0f);
	const float listR = side ? split - px(36.0f) : R;
	if (!v.intro.empty()) {
		y += paragraph(dl, F::Body, px(19.0f), ImVec2(L, y), v.introWarn ? p.warnText : p.textDim, v.intro, listR - L, 4) + px(22.0f);
	}
	if (v.progress >= 0.0f) {
		progress(dl, ImVec2(L, y), ImVec2(listR, y + px(8.0f)), v.progress);
		y += px(22.0f);
		if (!v.progressText.empty()) {
			textFit(dl, F::Small, px(16.0f), ImVec2(L, y), p.textFaint, v.progressText, listR - L);
			y += px(36.0f);
		}
	}
	const float msgH = v.message.empty() ? 0.0f : paragraph(nullptr, F::Body, px(17.5f), ImVec2(0, 0), 0, v.message, listR - L - px(40.0f), 3) +
		px(28.0f);
	if (!v.title1.empty()) {
		label(dl, px(13.0f), ImVec2(L + px(22.0f), y + px(4.0f)), p.textFaint, v.title1);
		y += px(34.0f);
	}
	drawList(dl, ImVec2(L, y), ImVec2(listR, bottom - msgH), v.rows, v.sel, v.pane == 0, "ls." + v.head.title + v.title1);
	if (!v.message.empty()) {
		const float my = bottom - msgH + px(12.0f);
		icon(dl, v.messageBad ? Icon::Warn : Icon::Check, ImVec2(L + px(14.0f), my + px(12.0f)), px(22.0f), v.messageBad ? p.fail : p.accent);
		paragraph(dl, F::Body, px(17.5f), ImVec2(L + px(40.0f), my), v.messageBad ? p.fail : p.textDim, v.message, listR - L - px(40.0f), 3);
	}
	if (v.twoLists) {
		float y2 = px(grid::top);
		if (!v.title2.empty()) {
			label(dl, px(13.0f), ImVec2(split + px(22.0f), y2 + px(4.0f)), p.textFaint, v.title2);
			y2 += px(34.0f);
		}
		if (v.rows2.empty() && !v.aside.text.empty()) {
			scrollParagraph(dl, F::Body, px(18.0f), ImVec2(split + px(22.0f), y2 + px(8.0f)), p.textDim, v.aside.text, R - split - px(56.0f),
				bottom - y2 - px(24.0f), "aside." + v.head.title, 1.4f);
		} else {
			drawList(dl, ImVec2(split, y2), ImVec2(R, bottom), v.rows2, v.sel2, v.pane == 1, "ls2." + v.head.title + v.title2);
		}
		if (v.pane == 0) {
			dl->AddRectFilled(ImVec2(split - px(18.0f), px(grid::top)), ImVec2(split - px(16.0f), bottom), IM_COL32(255, 255, 255, 18));
		}
	} else if (side) {
		static std::string shown;
		float &appear = value("ls.aside", 1.0f);
		const std::string key = v.aside.title + "\x01" + v.aside.text.substr(0, 40);
		if (key != shown) {
			shown = key;
			appear = 0.4f;
		}
		appear = approach(appear, 1.0f, 12.0f);
		drawAside(dl, ImVec2(split, px(grid::top)), ImVec2(R, bottom), v.aside, appear);
	}
	footer(dl, S, v.footer, v.footerRight);
}

// ---- the quick menu ----------------------------------------------------------------------------------

void drawQuickMenu(ImDrawList *dl, ImVec2 S, const QuickView &v, float appear)
{
	const Palette &p = P();
	const float a = easeOut(appear);
	dl->AddRectFilled(ImVec2(0, 0), S, IM_COL32(0, 0, 0, static_cast<int>(140 * a)));
	const float pw = px(620.0f);
	const float x0 = S.x - pw * a, x1 = x0 + pw;
	dl->AddRectFilledMultiColor(ImVec2(x0 - px(60.0f), 0), ImVec2(x0, S.y), 0, IM_COL32(0, 0, 0, static_cast<int>(110 * a)),
		IM_COL32(0, 0, 0, static_cast<int>(110 * a)), 0);
	dl->AddRectFilled(ImVec2(x0, 0), ImVec2(x1, S.y), alpha(p.surface, 0.97f));
	dl->AddLine(ImVec2(x0, 0), ImVec2(x0, S.y), p.border, px(1.5f));
	const float pad = px(44.0f);
	// the game: its cover, its name, paused
	float y = px(56.0f);
	const float ch = px(132.0f), cw = ch / 1.4f;
	{
		HomeGame g;
		g.title = v.title;
		detail::drawCover(dl, g, v.cover, ImVec2(x0 + pad, y), ImVec2(x0 + pad + cw, y + ch), 0.0f, a, false);
	}
	const float tx = x0 + pad + cw + px(24.0f), tw = x1 - pad - tx;
	label(dl, px(13.0f), ImVec2(tx, y + px(6.0f)), alpha(p.accent, a), v.status);
	paragraph(dl, F::Title, px(26.0f), ImVec2(tx, y + px(32.0f)), alpha(p.text, a), v.title, tw, 2, 1.1f);
	textFit(dl, F::Small, px(15.0f), ImVec2(tx, y + ch - px(20.0f)), alpha(p.textFaint, a), v.sub, tw);
	y += ch + px(32.0f);
	const float footY = S.y - px(92.0f);
	drawList(dl, ImVec2(x0 + px(20.0f), y), ImVec2(x1 - px(20.0f), footY - px(12.0f)), v.rows, v.sel, true, "qm", appear);
	float hx = x0 + pad;
	for (const Hint &h : v.footer) {
		hx += hint(dl, ImVec2(hx, footY + px(30.0f)), h, alpha(p.textFaint, a)) + px(24.0f);
	}
	// the slot's card beside the panel
	if (v.showSlot) {
		float &sa = value("qm.slot", 0.0f);
		sa = approach(sa, 1.0f, 14.0f);
		const float w = px(480.0f), h = w * 9.0f / 16.0f + px(150.0f);
		const ImVec2 s0(x0 - px(32.0f) - w + px(20.0f) * (1.0f - sa), std::max(px(60.0f), (S.y - h) * 0.5f)), s1(s0.x + w, s0.y + h);
		shadow(dl, s0, s1, px(grid::rLarge), px(40.0f), 0.6f * sa * a);
		panel(dl, s0, s1, px(grid::rLarge), alpha(p.surface, 0.98f * sa * a), alpha(p.border, sa * a));
		Aside slot = v.slot;
		drawAside(dl, s0, s1, slot, sa * a);
	} else {
		value("qm.slot", 0.0f) = 0.0f;
	}
	busy(dl, S, v.busy);
}

// ---- What's new -----------------------------------------------------------------------------------

void drawNews(ImDrawList *dl, ImVec2 S, const NewsView &v)
{
	const Palette &p = P();
	head(dl, S, v.head);
	const float x0 = px(grid::margin), x1 = S.x - px(grid::margin), top = px(grid::top), bottom = px(grid::bottom);
	panel(dl, ImVec2(x0, top), ImVec2(x1, bottom), px(grid::rLarge), alpha(p.surface, 0.92f), p.border);
	const float inset = px(28.0f), y0 = top + inset, y1 = bottom - inset;
	const float tx = x0 + px(48.0f), bulletX = tx + px(34.0f), tw = x1 - px(64.0f) - bulletX;
	const float bodyFs = px(21.0f), noteFs = px(19.0f), gap = 1.4f;
	const ImU32 sectionCol[4] = { p.accent, p.ok, p.textDim, p.warn };   // (Added, Changed, Fixed each its own)
	/* heights first, so the page knows how far it scrolls */
	const auto wrapped = [gap](F f, float fs, const std::string &s, float w) {
		return paragraph(nullptr, f, fs, ImVec2(0, 0), 0, s, w, 99, gap);   // (no list: measured only)
	};
	std::vector<float> heights(v.lines.size());
	float total = 0.0f;
	for (size_t i = 0; i < v.lines.size(); i++) {
		const NewsLine &l = v.lines[i];
		float h = 0.0f;
		switch (l.kind) {
		case 0: h = (i == 0 ? 0.0f : px(34.0f)) + std::max(px(56.0f), measure(F::Title, px(30.0f), "Ag").y + px(18.0f)); break;
		case 1: h = std::max(px(42.0f), textSize(px(15.0f)) * 1.3f + px(22.0f)); break;
		case 2: h = wrapped(F::Body, bodyFs, l.text, tw) + px(8.0f); break;
		default: h = wrapped(F::Body, noteFs, l.text, tw + px(34.0f)) + px(12.0f); break;
		}
		heights[i] = h;
		total += h;
	}
	const float viewH = y1 - y0, most = std::max(0.0f, total - viewH);
	float &target = value("news.target", 0.0f), &scroll = value("news.scroll", 0.0f);
	if (v.fresh) {
		target = scroll = 0.0f;
	}
	target += v.move * px(1300.0f) * dt();
	if (v.page == 1 || v.page == -1) {
		target += static_cast<float>(v.page) * viewH * 0.85f;
	} else if (v.page) {
		target = v.page < 0 ? 0.0f : most;
	}
	target = std::max(0.0f, std::min(most, target));
	scroll = v.fresh ? target : approach(scroll, target, 18.0f);
	if (most > 0.0f) {
		const float bx = x1 - px(20.0f), barH = std::max(viewH * viewH / total, px(40.0f));
		const float by = y0 + (viewH - barH) * (scroll / most);
		dl->AddRectFilled(ImVec2(bx - px(6.0f), y0), ImVec2(bx, y1), alpha(p.textFaint, 0.25f), px(3.0f));
		dl->AddRectFilled(ImVec2(bx - px(6.0f), by), ImVec2(bx, by + barH), p.accent, px(3.0f));
	}
	dl->PushClipRect(ImVec2(x0, y0), ImVec2(x1 - px(30.0f), y1), true);
	if (v.lines.empty()) {
		paragraph(dl, F::Body, bodyFs, ImVec2(tx, y0 + px(12.0f)), p.textDim, v.empty, x1 - x0 - px(96.0f), 6, gap);
	}
	float y = y0 - scroll;
	for (size_t i = 0; i < v.lines.size(); i++) {
		const NewsLine &l = v.lines[i];
		const float h = heights[i];
		if (y + h >= y0 && y <= y1) {
			const ImU32 sc = sectionCol[l.section >= 0 && l.section < 4 ? l.section : 0];
			switch (l.kind) {
			case 0: {
				const float ly = y + (i == 0 ? 0.0f : px(34.0f));
				if (i != 0) {
					dl->AddLine(ImVec2(tx, y + px(12.0f)), ImVec2(x1 - px(72.0f), y + px(12.0f)), alpha(p.textFaint, 0.35f), px(1.0f));
				}
				text(dl, F::Title, px(30.0f), ImVec2(tx, ly), p.text, l.text.c_str());
				break;
			}
			case 1:
				dl->AddRectFilled(ImVec2(tx, y + px(12.0f)), ImVec2(tx + px(5.0f), y + px(30.0f)), sc, px(2.5f));
				label(dl, px(15.0f), ImVec2(tx + px(18.0f), y + px(13.0f)), sc, l.text);
				break;
			case 2:
				dl->AddCircleFilled(ImVec2(tx + px(16.0f), y + measure(F::Body, bodyFs, "Ag").y * gap * 0.5f), px(3.5f), sc, 12);
				paragraph(dl, F::Body, bodyFs, ImVec2(bulletX, y), p.text, l.text, tw, 99, gap);
				break;
			default:
				paragraph(dl, F::Body, noteFs, ImVec2(tx, y + px(2.0f)), p.textDim, l.text, tw + px(34.0f), 99, gap);
				break;
			}
		}
		y += h;
	}
	dl->PopClipRect();
	footer(dl, S, v.footer, v.footerRight);
}

// ---- the notice --------------------------------------------------------------------------------------

void drawNotice(ImDrawList *dl, ImVec2 S, const NoticeView &v)
{
	const Palette &p = P();
	float &appear = value("notice.appear", 0.0f);
	appear = approach(appear, 1.0f, 4.0f);
	const float a = smooth(appear);
	const float w = std::min(S.x - px(2.0f * grid::margin), px(880.0f));
	const float x = (S.x - w) * 0.5f;
	float y = px(190.0f) + px(16.0f) * (1.0f - a);
	// a warning sign in a soft circle
	dl->AddCircleFilled(ImVec2(x + px(34.0f), y + px(34.0f)), px(34.0f), alpha(p.warnSoft, a), 40);
	icon(dl, Icon::Warn, ImVec2(x + px(34.0f), y + px(32.0f)), px(36.0f), alpha(p.warn, a));
	y += px(98.0f);
	if (!v.kicker.empty()) {
		label(dl, px(14.0f), ImVec2(x, y), alpha(p.warn, a), v.kicker);
		y += px(32.0f);
	}
	y += paragraph(dl, F::Display, px(52.0f), ImVec2(x, y), alpha(p.text, a), v.title, w, 2, 1.05f) + px(12.0f);
	if (!v.subtitle.empty()) {
		y += paragraph(dl, F::Body, px(18.0f), ImVec2(x, y), alpha(p.textFaint, a), v.subtitle, w, 1) + px(34.0f);
	}
	if (!v.lead.empty()) {
		y += paragraph(dl, F::Body, px(22.0f), ImVec2(x, y), alpha(p.text, a), v.lead, w, 4, 1.4f) + px(22.0f);
	}
	for (const std::string &s : v.paragraphs) {
		y += paragraph(dl, F::Body, px(19.0f), ImVec2(x, y), alpha(p.textDim, a), s, w, 5, 1.45f) + px(18.0f);
	}
	if (!v.fine.empty()) {
		y += px(6.0f);
		y += paragraph(dl, F::Small, px(16.5f), ImVec2(x, y), alpha(p.textFaint, a), v.fine, w, 3, 1.4f) + px(36.0f);
	}
	if (v.canContinue) {
		float &b = value("notice.button", 0.0f);
		b = approach(b, 1.0f, 8.0f);
		button(dl, ImVec2(x, y), Button{ "Continue", "X", Icon::None, true }, 0.0f, a * b);
	}
}

// ---- the boot screen ---------------------------------------------------------------------------------

void drawBoot(ImDrawList *dl, ImVec2 S, const BootView &v)
{
	/* 0.0.7: only the byline (v.right) under the logo, its opacity v.progress, its letters spaced */
	const Palette &p = P();
	if (v.right.empty() || v.progress <= 0.0f) {
		return;
	}
	const float fs = px(26.0f), gap = px(5.0f);
	float w = 0.0f;
	for (const char *c = v.right.c_str(); *c; c++) {
		w += measure(F::Body, fs, c, c + 1).x + gap;
	}
	w -= gap;
	const float top = v.logoBox.w > 0.0f ? v.logoBox.y + v.logoBox.w + px(28.0f) : S.y * 0.7f;
	float x = (S.x - w) * 0.5f;
	const float rise = (1.0f - v.progress) * px(10.0f);
	for (const char *c = v.right.c_str(); *c; c++) {
		text(dl, F::Body, fs, ImVec2(x, top + rise), alpha(p.textDim, v.progress), c, c + 1);
		x += measure(F::Body, fs, c, c + 1).x + gap;
	}
}

// ---- a game's start: the loading screen (1.0.4) ------------------------------------------------------

void drawLoading(ImDrawList *dl, ImVec2 S, const LoadingView &v)
{
	const Palette &p = P();
	float &appear = value("load.appear", 0.0f);
	appear = approach(appear, 1.0f, 6.0f);
	const float a = smooth(appear), rise = (1.0f - a) * px(14.0f);
	const float W = std::min(px(760.0f), S.x - px(grid::margin) * 2.0f), x0 = (S.x - W) * 0.5f, x1 = x0 + W;
	// from the foot up: the room for the words (kept, so nothing moves when they come), the bar, the steps
	const float rowH = std::max(px(46.0f), textSize(px(20.0f)) * 1.9f);
	const float noteFs = px(18.0f), noteH = textSize(noteFs) * 1.4f * 3.0f;
	const float stepsH = rowH * static_cast<float>(v.steps.size());
	const float stepsTop = px(grid::bottom) - noteH - px(20.0f) - px(8.0f) - px(26.0f) - stepsH + rise;
	// the name and the line under it
	const float tfs = detail::fitSize(F::Display, v.title, W, px(48.0f), px(32.0f), 2);
	const float titleH = paragraph(nullptr, F::Display, tfs, ImVec2(0, 0), 0, v.title, W, 2, 1.05f);
	const float subFs = px(16.0f), subH = v.sub.empty() ? 0.0f : textSize(subFs) * 1.2f + px(10.0f);
	const float titleTop = stepsTop - px(40.0f) - subH - titleH;
	// the cover in the room above, at its shape
	const float coverBottom = titleTop - px(30.0f);
	const float coverH = std::max(px(120.0f), std::min(px(400.0f), coverBottom - px(90.0f)));
	const float coverW = v.cover ? coverH * std::max(0.55f, std::min(1.2f, v.cover.w / v.cover.h)) : coverH / 1.4f;
	const ImVec2 c0((S.x - coverW) * 0.5f, coverBottom - coverH), c1(c0.x + coverW, coverBottom);
	HomeGame g;
	g.title = v.title;
	g.tint = v.tint;
	detail::drawCover(dl, g, v.cover, c0, c1, 0.6f, a, true);
	// the name, each line in the middle
	{
		float y = titleTop;
		const std::string &s = v.title;
		const float tw = measure(F::Display, tfs, s.c_str()).x;
		if (tw <= W) {
			text(dl, F::Display, tfs, ImVec2((S.x - tw) * 0.5f, y), alpha(p.text, a), s.c_str());
		} else {
			// two lines: split at the space nearest the middle that fits both
			size_t best = std::string::npos;
			float bestD = 1e9f;
			for (size_t i = s.find(' '); i != std::string::npos; i = s.find(' ', i + 1)) {
				const float l = measure(F::Display, tfs, s.c_str(), s.c_str() + i).x;
				const float r = measure(F::Display, tfs, s.c_str() + i + 1).x;
				const float d = std::fabs(l - r);
				if (l <= W && r <= W && d < bestD) {
					best = i;
					bestD = d;
				}
			}
			if (best == std::string::npos) {
				paragraph(dl, F::Display, tfs, ImVec2(x0, y), alpha(p.text, a), s, W, 2, 1.05f);
			} else {
				const std::string l1 = s.substr(0, best), l2 = s.substr(best + 1);
				text(dl, F::Display, tfs, ImVec2((S.x - measure(F::Display, tfs, l1.c_str()).x) * 0.5f, y), alpha(p.text, a), l1.c_str());
				const float y2 = y + textSize(tfs) * 1.05f;
				textFit(dl, F::Display, tfs, ImVec2((S.x - std::min(W, measure(F::Display, tfs, l2.c_str()).x)) * 0.5f, y2), alpha(p.text, a), l2, W);
			}
		}
		if (!v.sub.empty()) {
			const float sw = std::min(W, measure(F::Small, subFs, v.sub.c_str()).x);
			textFit(dl, F::Small, subFs, ImVec2((S.x - sw) * 0.5f, titleTop + titleH + px(10.0f)), alpha(p.textFaint, a), v.sub, W);
		}
	}
	// the steps
	float y = stepsTop;
	const float nfs = px(20.0f), dfs = px(16.0f);
	for (const LoadStep &st : v.steps) {
		const bool active = st.state == LoadStep::State::Active, done = st.state == LoadStep::State::Done;
		const bool failed = st.state == LoadStep::State::Failed;
		const ImVec2 r0(x0 - px(16.0f), y + px(3.0f)), r1(x1 + px(16.0f), y + rowH - px(3.0f));
		if (active || failed) {
			dl->AddRectFilled(r0, r1, alpha(failed ? p.warnSoft : p.surfaceHi, a), px(grid::rMid));
		}
		const float cy = y + rowH * 0.5f;
		const ImVec2 ic(x0 + px(12.0f), cy);
		if (done) {
			icon(dl, Icon::Check, ic, px(22.0f), alpha(p.accent, a));
		} else if (active) {
			spinner(dl, ic, px(9.0f), alpha(p.accent, a));
		} else if (failed) {
			icon(dl, Icon::Warn, ic, px(24.0f), alpha(p.fail, a));
		} else {
			dl->AddCircle(ic, px(5.0f), alpha(p.textFaint, a), 16, std::max(1.0f, px(1.5f)));
		}
		const ImU32 nameCol = failed ? p.fail : active ? p.text : done ? p.textDim : p.textFaint;
		const float nx = x0 + px(44.0f);
		const float nh = measure(F::Body, nfs, "Ag").y;
		std::string right = st.detail;
		if (active && st.seconds >= kLoadLong) {
			right += (right.empty() ? "" : "  \xC2\xB7  ") + std::to_string(static_cast<int>(st.seconds)) + " s";
		}
		float rw = 0.0f;
		if (!right.empty()) {
			rw = std::min(W * 0.5f, measure(F::Small, dfs, right.c_str()).x);
			const float dh = measure(F::Small, dfs, "Ag").y;
			textFit(dl, F::Small, dfs, ImVec2(x1 - rw, cy - dh * 0.5f), alpha(active ? p.textDim : p.textFaint, a), right, rw + px(1.0f));
		}
		const bool bar = active && st.progress >= 0.0f;   // (the name a little higher over its bar)
		textFit(dl, F::Body, nfs, ImVec2(nx, cy - nh * 0.5f - (bar ? px(4.0f) : 0.0f)), alpha(nameCol, a), st.name, x1 - nx - rw - px(20.0f));
		if (bar) {
			progress(dl, ImVec2(nx, r1.y - px(7.0f)), ImVec2(x1, r1.y - px(3.5f)), st.progress);
		}
		y += rowH;
	}
	// all of them
	y += px(26.0f);
	progress(dl, ImVec2(x0, y), ImVec2(x1, y + px(8.0f)), v.progress, alpha(p.accent, a));
	y += px(8.0f) + px(20.0f);
	if (!v.note.empty()) {
		float nx = x0;
		if (v.noteBad) {
			icon(dl, Icon::Warn, ImVec2(x0 + px(12.0f), y + textSize(noteFs) * 0.6f), px(22.0f), alpha(p.fail, a));
			nx += px(36.0f);
		}
		paragraph(dl, F::Body, noteFs, ImVec2(nx, y), alpha(v.noteBad ? p.fail : p.textDim, a), v.note, x1 - nx, 3, 1.4f);
	}
	footer(dl, S, v.footer);
}

// ---- over a running game -----------------------------------------------------------------------------

void drawHud(ImDrawList *dl, ImVec2 S, const HudView &v)
{
	const Palette &p = P();
	const float m = px(28.0f);
	float ry = m;
	if (v.showFps) {
		const std::string n = std::to_string(static_cast<int>(std::lround(v.fps)));
		char ms[64];
		if (v.shownFps > 0.5f) {
			std::snprintf(ms, sizeof(ms), "FPS  >  %d with frame generation", static_cast<int>(std::lround(v.shownFps)));
		} else {
			std::snprintf(ms, sizeof(ms), "FPS  %.1f ms", v.fps > 0.5f ? 1000.0f / v.fps : 0.0f);
		}
		const float nfs = px(30.0f), sfs = px(15.0f);
		const float nw = measure(F::Title, nfs, n.c_str()).x, sw = measure(F::Small, sfs, ms).x;
		const float w = px(20.0f) + nw + px(12.0f) + sw + px(20.0f), h = px(52.0f);
		const bool right = v.fpsCorner == 1 || v.fpsCorner == 3, low = v.fpsCorner >= 2;
		/* (the status panel has the top left while it shows: the counter goes under it) */
		const float fy = low ? S.y - m - h : ry;
		const ImVec2 p0(right ? S.x - m - w : m, fy), p1(p0.x + w, fy + h);
		panel(dl, p0, p1, px(grid::rMid), IM_COL32(0, 0, 0, 180), IM_COL32(255, 255, 255, 24));
		text(dl, F::Title, nfs, ImVec2(p0.x + px(20.0f), p0.y + (h - measure(F::Title, nfs, "0").y) * 0.5f), p.accent, n.c_str());
		text(dl, F::Small, sfs, ImVec2(p0.x + px(20.0f) + nw + px(12.0f), p0.y + (h - measure(F::Small, sfs, "A").y) * 0.5f + px(2.0f)),
			p.textDim, ms);
		if (v.fpsCorner == 1) {
			ry += h + px(12.0f);   // the LED under it
		}
	}
	if (v.showLed) {
		const float la = v.ledAlpha;
		const float rad = px(14.0f), fs = px(16.0f);
		const std::string s = "LED  " + v.ledText;
		const ImVec2 ts = measure(F::Small, fs, s.c_str());
		const float w = px(20.0f) + ts.x + px(18.0f) + rad * 2.0f + px(16.0f), h = px(52.0f);
		const ImVec2 p0(S.x - m - w, ry), p1(S.x - m, ry + h);
		panel(dl, p0, p1, px(grid::rMid), alpha(IM_COL32(0, 0, 0, 180), la), alpha(IM_COL32(255, 255, 255, 24), la));
		text(dl, F::Small, fs, ImVec2(p0.x + px(20.0f), p0.y + (h - ts.y) * 0.5f), alpha(p.textDim, la), s.c_str());
		const ImVec2 c(p1.x - px(16.0f) - rad, p0.y + h * 0.5f);
		if (v.ledColour) {
			dl->AddCircleFilled(c, rad * 1.7f, alpha(v.ledColour, 0.25f * la), 32);
		}
		dl->AddCircleFilled(c, rad, alpha(v.ledColour ? v.ledColour : IM_COL32(40, 40, 40, 255), la), 32);
		dl->AddCircle(c, rad, alpha(IM_COL32(255, 255, 255, 128), la), 32, px(1.5f));
	}
	if (v.showStatus) {
		const float pad = px(26.0f);
		// as wide as its words, within half the screen
		float inner = std::max(measure(F::Title, px(22.0f), v.statusTitle.c_str()).x, px(420.0f));
		for (const auto &l : v.statusLines) {
			inner = std::max(inner, px(90.0f) + measure(F::Body, px(18.0f), l.second.c_str()).x);
		}
		const float w = std::min(S.x * 0.5f, inner + pad * 2.0f);
		const float noteH = v.note.empty() ? 0.0f : paragraph(nullptr, F::Body, px(17.0f), ImVec2(0, 0), 0, v.note, w - pad * 2.0f, 6) + px(10.0f);
		float h = pad * 2.0f + px(34.0f);
		const float lineH = px(30.0f);
		h += lineH * static_cast<float>(v.statusLines.size());
		const float probH = v.problem.empty() ? 0.0f : paragraph(nullptr, F::Body, px(18.0f), ImVec2(0, 0), 0, v.problem, w - pad * 2.0f, 6) + px(12.0f);
		h += probH + noteH + (v.waiting ? lineH : 0.0f) + (v.statusHints.empty() ? 0.0f : px(48.0f));
		const ImVec2 p0(m, m), p1(m + w, m + h);
		panel(dl, p0, p1, px(grid::rLarge), IM_COL32(0, 0, 0, 200), IM_COL32(255, 255, 255, 26));
		float y = p0.y + pad;
		text(dl, F::Title, px(22.0f), ImVec2(p0.x + pad, y), p.text, v.statusTitle.c_str());
		y += px(40.0f);
		if (!v.problem.empty()) {
			y += paragraph(dl, F::Body, px(18.0f), ImVec2(p0.x + pad, y), p.fail, v.problem, w - pad * 2.0f, 6) + px(12.0f);
		}
		for (size_t i = 0; i < v.statusLines.size(); i++) {
			const auto &l = v.statusLines[i];
			label(dl, px(12.5f), ImVec2(p0.x + pad, y + px(5.0f)), p.textFaint, l.first);
			textFit(dl, F::Body, px(18.0f), ImVec2(p0.x + pad + px(90.0f), y), static_cast<int>(i) == v.badLine ? p.fail : p.textDim, l.second,
				w - pad * 2.0f - px(90.0f));
			y += lineH;
		}
		if (!v.note.empty()) {
			y += paragraph(dl, F::Body, px(17.0f), ImVec2(p0.x + pad, y + px(2.0f)), p.textDim, v.note, w - pad * 2.0f, 6) + px(10.0f);
		}
		if (v.waiting) {
			spinner(dl, ImVec2(p0.x + pad + px(10.0f), y + px(11.0f)), px(9.0f), p.accent);
			text(dl, F::Body, px(17.0f), ImVec2(p0.x + pad + px(32.0f), y), p.textFaint, "Waiting for the game's first frame");
			y += lineH;
		}
		float hx = p0.x + pad;
		for (const Hint &hn : v.statusHints) {
			hx += hint(dl, ImVec2(hx, y + px(12.0f)), hn, p.textFaint) + px(20.0f);
		}
	}
}

// ---- a choice over a screen, and a message -----------------------------------------------------------

bool wayBack(const std::string &choice)
{
	return choice == "Go back" || choice == "Not now" || choice == "Keep this version";
}

void drawPopup(ImDrawList *dl, ImVec2 S, const PopupView &v, float appear)
{
	const Palette &p = P();
	const float a = easeOut(appear);
	dl->AddRectFilled(ImVec2(0, 0), S, IM_COL32(0, 0, 0, static_cast<int>(150 * a)));
	const float w = px(720.0f);
	const float tw = w - px(80.0f);
	/* 1.0.4: the rows of many choices made smaller to stay on the screen, the title and choices fitted to
	 * the panel (a long one ran past its edge) */
	const float rowsMax = std::max(px(36.0f) * static_cast<float>(v.items.size()), S.y - px(420.0f));
	const float rh = std::min(px(60.0f), rowsMax / static_cast<float>(std::max<size_t>(1, v.items.size())));
	/* 1.1.5: the way back apart from the choices that do something */
	const int back = v.items.size() > 1 && wayBack(v.items.back()) ? static_cast<int>(v.items.size()) - 1 : -1;
	const float backGap = back >= 0 ? px(18.0f) : 0.0f;
	const float textMax = std::max(px(120.0f), S.y - px(340.0f) - backGap - rh * static_cast<float>(v.items.size()));
	const float textH = v.text.empty() ? 0.0f
		: scrollParagraph(nullptr, F::Body, px(18.5f), ImVec2(0, 0), 0, v.text, tw, textMax, "popup." + v.title) + px(24.0f);
	const float h = px(100.0f) + textH + rh * static_cast<float>(v.items.size()) + backGap + px(80.0f);
	const ImVec2 p0((S.x - w) * 0.5f, (S.y - h) * 0.5f + px(24.0f) * (1.0f - a)), p1(p0.x + w, p0.y + h);
	shadow(dl, p0, p1, px(grid::rLarge), px(50.0f), 0.7f * a);
	panel(dl, p0, p1, px(grid::rLarge), alpha(p.surface, a), alpha(p.border, a));
	textFit(dl, F::Title, px(28.0f), ImVec2(p0.x + px(40.0f), p0.y + px(36.0f)), alpha(p.text, a), v.title, tw);
	float y = p0.y + px(96.0f);
	if (!v.text.empty()) {
		scrollParagraph(dl, F::Body, px(18.5f), ImVec2(p0.x + px(40.0f), y), alpha(p.textDim, a), v.text, tw, textMax, "popup." + v.title);
		y += textH;
	}
	float &hy = value("popup.y", y);
	const float want = y + static_cast<float>(std::max(0, v.sel)) * rh + (v.sel == back ? backGap : 0.0f);
	if (appear < 0.2f) {
		hy = want;
	}
	hy = approach(hy, want, 22.0f);
	focusBox(dl, ImVec2(p0.x + px(24.0f), hy), ImVec2(p1.x - px(24.0f), hy + rh - px(6.0f)), px(grid::rMid), a);
	for (size_t i = 0; i < v.items.size(); i++) {
		const bool on = static_cast<int>(i) == v.sel, isBack = static_cast<int>(i) == back;
		const float iy = y + static_cast<float>(i) * rh + (isBack ? backGap : 0.0f);
		const float fs = std::min(px(20.0f), rh * 0.36f);
		if (isBack) {
			const float ly = iy - px(3.0f) - backGap * 0.5f, bs = fs * 0.9f;
			dl->AddRectFilled(ImVec2(p0.x + px(40.0f), ly), ImVec2(p1.x - px(40.0f), ly + std::max(1.0f, px(1.5f))), alpha(p.border, a));
			const ImU32 col = alpha(on ? p.text : p.textFaint, a);
			icon(dl, Icon::Back, ImVec2(p0.x + px(56.0f), iy + (rh - px(6.0f)) * 0.5f), px(20.0f), col);
			textFit(dl, F::Body, bs, ImVec2(p0.x + px(80.0f), iy + (rh - px(6.0f) - measure(F::Body, bs, "Ag").y) * 0.5f), col, v.items[i],
				w - px(126.0f));
			continue;
		}
		textFit(dl, F::Heading, fs, ImVec2(p0.x + px(46.0f), iy + (rh - px(6.0f) - measure(F::Heading, fs, "Ag").y) * 0.5f),
			alpha(on ? p.text : p.textDim, a), v.items[i], w - px(92.0f));
	}
	float hx = p0.x + px(40.0f);
	for (const Hint &hn : std::vector<Hint>{ { "X", "Choose" }, { "O", "Back" } }) {
		hx += hint(dl, ImVec2(hx, p1.y - px(56.0f)), hn, alpha(p.textFaint, a)) + px(28.0f);
	}
}

void drawToast(ImDrawList *dl, ImVec2 S, const std::string &s, float a)
{
	if (s.empty() || a <= 0.0f) {
		return;
	}
	const Palette &p = P();
	const float fs = px(18.0f);
	const float maxW = std::min(S.x - px(200.0f), px(1100.0f));
	const float th = paragraph(nullptr, F::Body, fs, ImVec2(0, 0), 0, s, maxW, 3);
	const float tw = std::min(maxW, measure(F::Body, fs, s.c_str()).x);
	const float w = tw + px(68.0f), h = th + px(36.0f);
	const float y = px(40.0f) - px(20.0f) * (1.0f - easeOut(std::min(1.0f, a * 2.0f)));
	const ImVec2 p0((S.x - w) * 0.5f, y), p1(p0.x + w, y + h);
	shadow(dl, p0, p1, h * 0.5f, px(30.0f), 0.6f * a);
	panel(dl, p0, p1, std::min(h * 0.5f, px(24.0f)), alpha(p.surface2, a), alpha(p.border, a));
	dl->AddCircleFilled(ImVec2(p0.x + px(28.0f), p0.y + h * 0.5f), px(5.0f), alpha(p.accent, a), 10);
	paragraph(dl, F::Body, fs, ImVec2(p0.x + px(46.0f), p0.y + px(17.0f)), alpha(p.text, a), s, maxW, 3);
}

void drawWriteBar(ImDrawList *dl, ImVec2 S, const WriteBarView &v, float appear)
{
	const float a = std::max(0.0f, std::min(1.0f, appear));
	if (a <= 0.0f) {
		return;
	}
	const Palette &p = P();
	const float margin = px(48.0f), h = px(118.0f);
	const float rise = px(24.0f) * (1.0f - easeOut(a));
	const ImVec2 p0(margin, S.y - margin - h + rise), p1(S.x - margin, S.y - margin + rise);
	shadow(dl, p0, p1, px(grid::rLarge), px(40.0f), 0.6f * a);
	panel(dl, p0, p1, px(grid::rLarge), alpha(p.surface2, a), alpha(p.border, a));
	const float x = p0.x + px(36.0f), w = p1.x - p0.x - px(72.0f);
	float hintW = 0.0f;
	const Hint skip{ "O", "Leave now" };
	if (v.canSkip) {
		hintW = hint(nullptr, ImVec2(0, 0), skip, 0, true);
		hint(dl, ImVec2(p1.x - px(36.0f) - hintW, p0.y + px(26.0f)), skip, alpha(p.textFaint, a));
	}
	textFit(dl, F::Heading, px(21.0f), ImVec2(x, p0.y + px(22.0f)), alpha(p.text, a), v.title,
		w - hintW - (hintW > 0.0f ? px(24.0f) : 0.0f));
	textFit(dl, F::Body, px(17.0f), ImVec2(x, p0.y + px(54.0f)), alpha(p.textDim, a), v.detail, w);
	/* the bar: its track, and what is done (or, with no end known, a stretch that goes along it) */
	const float by = p0.y + h - px(28.0f), bh = px(6.0f);
	dl->AddRectFilled(ImVec2(x, by), ImVec2(x + w, by + bh), alpha(p.border, a), bh * 0.5f);
	float f0 = 0.0f, f1 = 0.0f;
	if (v.fraction >= 0.0f) {
		f1 = std::min(1.0f, v.fraction);
	} else {
		const float t = static_cast<float>(std::fmod(ImGui::GetTime(), 1.6) / 1.6);
		f0 = std::max(0.0f, t * 1.3f - 0.3f);
		f1 = std::min(1.0f, t * 1.3f);
	}
	if (f1 > f0) {
		dl->AddRectFilled(ImVec2(x + w * f0, by), ImVec2(x + w * f1, by + bh), alpha(p.accent, a), bh * 0.5f);
	}
}

} // namespace ui
