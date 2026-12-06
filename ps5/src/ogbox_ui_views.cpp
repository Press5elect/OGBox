/*
 * OGBox - hakuX for PS5
 * Copyright (C) 2026 Press5elect
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Additional terms (GPL-3.0 section 7(b)): keep the attribution "OGBox by Press5elect"; see NOTICE.
 *
 * The game list's other views. They are Crux2's library views (github.com/Press5elect/Crux2 f0efa95,
 * ps5/frontend/bigpicture/bp_library.cpp, GPL-3.0-or-later, by the same author, itself from
 * PSFlyCast's shell/ps5/bigpicture.cpp, GPL-2.0-or-later, used under GPL-3.0), drawn with OGBox's
 * pieces and from what OGBox knows of a game. For what is Crux2's here, Crux2's own additional term
 * (GPL-3.0 section 7(b)): keep the attribution "Crux2 by Press5elect"; see NOTICE.
 *
 *   Shelves   the chosen game large, and under it the games played last and all of them, in rows
 *   Grid      every cover, eight to a row
 *   Flow      the covers in one row, the chosen one facing, the others turned aside
 *   Bookcase  the games as books on shelves, their backs out; the chosen one pulled out
 *   Table     a row for each game, with what is known of it in columns
 *   Showcase  the chosen game's cover and details, a strip of the covers along the bottom
 *   Wheel     the names on a wheel at the right, the chosen game at the left
 *   Wall      every cover, small and close together; the chosen one stands out of it
 *   Discs     the games' discs in a row, the chosen one large and turning
 *
 * Every view keeps the head, the strip of places and folders and the foot of the home
 * (ogbox_ui_home.cpp), and draws only the games in sight: a share can hold a thousand, and a cover
 * asked for is a cover kept (the title keeps 48: no view shows more than 40 at once).
 */
#include "ogbox_ui.h"
#include "ogbox_ui_internal.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace ui {

using detail::imageFill;
using detail::ring;

// ---- the views' names, and how many games a row holds ------------------------------------------------

namespace {

const char *const kLayoutKeys[] = { "covers", "list", "shelves", "grid", "flow", "bookcase", "table", "showcase", "wheel", "wall",
	"discs" };
const char *const kLayoutNames[] = { "Covers", "List", "Shelves", "Grid", "Flow", "Bookcase", "Table", "Showcase", "Wheel", "Wall",
	"Discs" };

constexpr float kShape = 1.4f;   // a cover: taller than wide (as the shelf's and the list's)
/* Grid: Crux2's eight. Wall: ten where Crux2 has twelve: twelve are five rows of covers in sight
 * while it scrolls, sixty, more than the title keeps (48); ten are at most forty. */
constexpr int kGridColumns = 8, kWallColumns = 10;
// the bookcase: a book's height, the width of its back, the room between two, and between two shelves
constexpr float kBookH = 236.0f, kSpineW = 48.0f, kSpineGap = 6.0f, kBookRowGap = 62.0f;

float bookCoverW()
{
	return std::round(kBookH / kShape);
}

} // namespace

const char *homeLayoutKey(HomeLayout l)
{
	const int i = static_cast<int>(l);
	return kLayoutKeys[i >= 0 && i < static_cast<int>(HomeLayout::Count) ? i : 0];
}

const char *homeLayoutName(HomeLayout l)
{
	const int i = static_cast<int>(l);
	return kLayoutNames[i >= 0 && i < static_cast<int>(HomeLayout::Count) ? i : 0];
}

HomeLayout homeLayoutOf(const std::string &key)
{
	for (int i = 0; i < static_cast<int>(HomeLayout::Count); i++) {
		if (key == kLayoutKeys[i]) {
			return static_cast<HomeLayout>(i);
		}
	}
	return HomeLayout::Covers;
}

int homeColumns(HomeLayout l, float screenW)
{
	switch (l) {
	case HomeLayout::Grid: return kGridColumns;
	case HomeLayout::Wall: return kWallColumns;
	case HomeLayout::Bookcase: {
		// the backs side by side between the margins, with room for the one pulled out
		const float w = (K() > 0.0f ? screenW / K() : screenW) - 2.0f * grid::margin;
		return std::max(4, static_cast<int>((w - (bookCoverW() - kSpineW)) / (kSpineW + kSpineGap)));
	}
	default: return 1;
	}
}

namespace {

// ---- what the views share --------------------------------------------------------------------------

/* A frame of a view: where it draws, the games, the chosen one, and whether the games have the
 * controller (else the strip over them has). */
struct Ctx {
	ImDrawList *dl;
	ImVec2 S;
	const HomeView &v;
	float L, R, top, bottom;
	int n, sel;
	bool on;
	float rf;   // the games' focus, 0..1 (it fades as the strip takes the controller)
	float a;    // the chosen game's details coming in, 0..1
};

float clampf(float x, float lo, float hi)
{
	return std::max(lo, std::min(hi, x));
}

const HomeGame &gameAt(const Ctx &c, int i)
{
	return c.v.games[static_cast<size_t>(i)];
}

Tex coverOf(const Ctx &c, int i)
{
	return c.v.cover ? c.v.cover(static_cast<size_t>(i)) : Tex{};
}

/* A colour for a game where no cover gives one (a book's back, a disc, a cover turned aside):
 * from its name. */
ImU32 titleColour(const std::string &title, float saturation, float val)
{
	unsigned hash = 2166136261u;
	for (const char ch : title) {
		hash = (hash ^ static_cast<unsigned char>(ch)) * 16777619u;
	}
	float r, g, b;
	ImGui::ColorConvertHSVtoRGB(static_cast<float>(hash % 360) / 360.0f, saturation, val, r, g, b);
	return ImGui::ColorConvertFloat4ToU32(ImVec4(r, g, b, 1.0f));
}

/* The accent's outline around what has the controller. */
void focusRing(ImDrawList *dl, ImVec2 p0, ImVec2 p1, float r, float amount)
{
	if (amount <= 0.01f) {
		return;
	}
	ring(dl, p0, p1, r, px(6.0f), alpha(P().accent, amount), px(3.0f));
	if (access().contrast) {
		ring(dl, p0, p1, r, px(10.0f), IM_COL32(255, 255, 255, static_cast<int>(216 * amount)), std::max(1.5f, px(2.0f)));
	}
}

/* One line with its middle at cx, cut to maxW. */
void centred(ImDrawList *dl, F f, float size, float cx, float y, ImU32 col, const std::string &s, float maxW)
{
	const float w = std::min(maxW, measure(f, size, s.c_str()).x);
	textFit(dl, f, size, ImVec2(cx - w * 0.5f, y), col, s, maxW);
}

/* The chosen game's chips as one line of words. */
std::string factsLine(const HomeView &v)
{
	std::string s;
	for (const auto &chip : v.chips) {
		s += (s.empty() ? "" : "   \xC2\xB7   ") + chip.first;
	}
	return s;
}

std::string whereText(const Ctx &c)
{
	return std::to_string(c.sel + 1) + " of " + std::to_string(c.n);
}

/* "3 of 140", its right end at x. */
void whereRight(const Ctx &c, float x, float y)
{
	if (c.n < 2) {
		return;
	}
	const std::string s = whereText(c);
	const ImVec2 ts = measure(F::Small, px(15.0f), s.c_str());
	text(c.dl, F::Small, px(15.0f), ImVec2(x - ts.x, y), P().textFaint, s.c_str());
}

/* The rows of a view scrolled so that the chosen one's is in the middle (key names the scroll). */
float rowScroll(const std::string &key, float focusRow, float rows, float visibleRows, float slack)
{
	float &scroll = value(key, 0.0f);
	const float target = clampf(focusRow - (visibleRows - 1.0f) * 0.5f, 0.0f, std::max(0.0f, rows - visibleRows + slack));
	if (std::fabs(target - scroll) > visibleRows * 3.0f) {
		scroll = target;   // (a long jump: there at once)
	}
	scroll = approach(scroll, target, 14.0f);
	return scroll;
}

/* A place in a row or a column that follows the chosen one (key names it). */
float follow(const std::string &key, float want, float far, float rate)
{
	float &at = value(key, want);
	at = std::fabs(at - want) > far ? want : approach(at, want, rate);
	return at;
}

/* Where the focus is on its way from cover to cover in a view of rows: its column and row. */
void travel(const std::string &key, int columns, int sel, float &column, float &row)
{
	column = follow(key + ".c", static_cast<float>(sel % columns), static_cast<float>(columns), 20.0f);
	row = follow(key + ".r", static_cast<float>(sel / columns), 3.0f, 20.0f);
}

/* More below: the view's foot fades into the ground. */
void fadeFoot(const Ctx &c, float h)
{
	c.dl->AddRectFilledMultiColor(ImVec2(0, c.bottom - h), ImVec2(c.S.x, c.bottom), alpha(P().bg, 0.0f), alpha(P().bg, 0.0f),
		alpha(P().bg, 0.85f), alpha(P().bg, 0.85f));
}

/* Over the grid and the bookcase: the chosen game's name and chips, a line on where it was left,
 * and where in the list it is. Its height. */
float gameHeader(const Ctx &c)
{
	const Palette &p = P();
	const HomeView &v = c.v;
	if (!v.title.empty()) {
		textFit(c.dl, F::Title, px(36.0f), ImVec2(c.L, c.top + px(8.0f) * (1.0f - c.a)), alpha(p.text, c.a), v.title, c.R - c.L - px(240.0f));
		const float cw = px(820.0f);
		chipRow(c.dl, ImVec2(c.L, c.top + px(58.0f)), v.chips, cw, c.a);
		if (!v.meta.empty()) {
			const float mw = std::min(c.R - c.L - cw - px(40.0f), measure(F::Small, px(16.0f), v.meta.c_str()).x);
			textFit(c.dl, F::Small, px(16.0f), ImVec2(c.R - mw, c.top + px(64.0f)), alpha(p.textDim, c.a), v.meta, mw);
		}
	}
	whereRight(c, c.R, c.top + px(14.0f));
	return px(104.0f);
}

// ---- Shelves: the chosen game large, the games played last and all of them in rows under it -------------

void drawShelves(const Ctx &c)
{
	const Palette &p = P();
	const HomeView &v = c.v;
	ImDrawList *dl = c.dl;
	// the chosen game: what it is, its name, chips, a line, its buttons; its description at the right
	if (!v.title.empty()) {
		const float x = c.L, w = px(900.0f);
		float y = c.top + px(12.0f) * (1.0f - c.a);
		if (!v.kicker.empty()) {
			label(dl, px(14.0f), ImVec2(x, y), alpha(p.accent, c.a), v.kicker);
		}
		y += px(30.0f);
		textFit(dl, F::Display, px(50.0f), ImVec2(x, y), alpha(p.text, c.a), v.title, w);
		y += px(66.0f);
		const float ch = chipRow(dl, ImVec2(x, y), v.chips, w, c.a);
		y += ch > 0.0f ? ch + px(14.0f) : 0.0f;
		if (!v.meta.empty()) {
			textFit(dl, F::Body, px(18.0f), ImVec2(x, y), alpha(p.textDim, c.a), v.meta, w);
			y += px(36.0f);
		}
		y = std::min(y, c.top + px(194.0f));   // (larger text: the buttons stay over the shelves)
		if (!v.primary.empty()) {
			const Button b{ v.primary, v.primaryKey, Icon::None, true };
			const float bw = button(dl, ImVec2(x, y), b, 0.0f, c.a * (c.on ? 1.0f : 0.75f));
			if (!v.secondary.empty()) {
				const Button b2{ v.secondary, v.secondaryKey, Icon::None, false };
				button(dl, ImVec2(x + bw + px(14.0f), y), b2, 0.0f, c.a);
			}
		}
		if (!v.about.empty()) {
			const float ax = px(1090.0f), aw = c.R - ax, ay = c.top + px(4.0f) + px(12.0f) * (1.0f - c.a);
			label(dl, px(13.0f), ImVec2(ax, ay), alpha(p.textFaint, c.a), "About");
			const float h = scrollParagraph(dl, F::Body, px(18.0f), ImVec2(ax, ay + px(30.0f)), alpha(p.textDim, c.a), v.about, aw - px(16.0f),
				px(18.0f) * 1.45f * 5.0f, "home.about.shelves", 1.45f);
			if (!v.aboutSource.empty()) {
				textFit(dl, F::Small, px(13.5f), ImVec2(ax, ay + px(30.0f) + h + px(12.0f)), alpha(p.textFaint, c.a), v.aboutSource, aw);
			}
		}
	}

	// the shelves: the one with the controller at the top, the next showing under it
	struct Shelf {
		const char *name;
		bool recent;
		int count;
	};
	std::vector<Shelf> shelves;
	if (!v.recent.empty()) {
		shelves.push_back({ "Recently played", true, static_cast<int>(v.recent.size()) });
	}
	shelves.push_back({ "All games", false, c.n });
	const int cur = v.recent.empty() ? 0 : std::max(0, std::min(1, v.shelf));
	const float cardW = px(170.0f), cardH = std::round(cardW * kShape), gap = px(24.0f);
	const float shelfH = cardH + px(94.0f);
	const float shelvesTop = c.top + px(262.0f);
	const float anim = follow("hv.shelf", static_cast<float>(cur), 4.0f, 12.0f);
	dl->PushClipRect(ImVec2(0, shelvesTop - px(10.0f)), ImVec2(c.S.x, c.bottom), true);
	for (int si = 0; si < static_cast<int>(shelves.size()); si++) {
		const Shelf &sh = shelves[static_cast<size_t>(si)];
		const float y = shelvesTop + (static_cast<float>(si) - anim) * shelfH;
		if (y >= c.bottom || y + shelfH <= shelvesTop - px(10.0f)) {
			continue;
		}
		const bool onShelf = si == cur;
		const float nw = measure(F::Heading, px(20.0f), sh.name).x;
		text(dl, F::Heading, px(20.0f), ImVec2(c.L, y), onShelf ? p.text : p.textFaint, sh.name);
		text(dl, F::Small, px(16.0f), ImVec2(c.L + nw + px(14.0f), y + px(4.0f)), p.textFaint, std::to_string(sh.count).c_str());
		const auto gameOf = [&](int i) { return sh.recent ? v.recent[static_cast<size_t>(i)] : i; };
		// where the shelf's focus is: the chosen game's place on the one with the controller, else where it was left
		float &kept = value(std::string("hv.shf.") + (sh.recent ? "r" : "a"), 0.0f);
		if (onShelf) {
			int at = c.sel;
			if (sh.recent) {
				const auto it = std::find(v.recent.begin(), v.recent.end(), c.sel);
				at = it == v.recent.end() ? 0 : static_cast<int>(it - v.recent.begin());
			}
			kept = static_cast<float>(at);
		}
		const int focus = std::max(0, std::min(sh.count - 1, static_cast<int>(kept)));
		// the chosen card near the left third
		const float step = cardW + gap;
		const float visible = std::max(1.0f, (c.S.x - c.L) / step);
		float &scroll = value(std::string("hv.shs.") + (sh.recent ? "r" : "a"), 0.0f);
		const float target = clampf(static_cast<float>(focus) - 1.0f, 0.0f, std::max(0.0f, static_cast<float>(sh.count) - visible + 0.6f));
		if (std::fabs(target - scroll) > visible * 3.0f) {
			scroll = target;
		}
		scroll = approach(scroll, target, 12.0f);
		const float focusAt = follow(std::string("hv.shfa.") + (sh.recent ? "r" : "a"), static_cast<float>(focus), 6.0f, 18.0f);
		const int i0 = std::max(0, static_cast<int>(std::floor(scroll)) - 1);
		const int i1 = std::min(sh.count - 1, static_cast<int>(std::ceil(scroll + visible)));
		for (int i = i0; i <= i1; i++) {
			const float x = c.L + (static_cast<float>(i) - scroll) * step;
			if (x >= c.S.x || x + cardW <= 0.0f) {
				continue;
			}
			const int gi = gameOf(i);
			if (gi < 0 || gi >= c.n) {
				continue;
			}
			const float near = onShelf ? clampf(1.0f - std::fabs(static_cast<float>(i) - focusAt), 0.0f, 1.0f) : 0.0f;
			const float grow = px(16.0f) * near, growH = grow * kShape;
			const ImVec2 q0(x - grow * 0.5f, y + px(54.0f) - growH * 0.5f), q1(q0.x + cardW + grow, q0.y + cardH + growH);
			detail::drawCover(dl, gameAt(c, gi), coverOf(c, gi), q0, q1, near, 1.0f, false);
			if (!onShelf) {
				dl->AddRectFilled(q0, q1, IM_COL32(0, 0, 0, 90), px(10.0f));
			}
			focusRing(dl, q0, q1, px(10.0f), near * c.rf);
		}
	}
	dl->PopClipRect();
	if (cur + 1 < static_cast<int>(shelves.size())) {
		fadeFoot(c, px(70.0f));
	}
}

// ---- Grid: every game's cover, eight to a row ---------------------------------------------------------

void drawGrid(const Ctx &c)
{
	ImDrawList *dl = c.dl;
	const int columns = homeColumns(HomeLayout::Grid, c.S.x);
	const float gridTop = c.top + gameHeader(c) + px(14.0f);
	const float gap = px(24.0f);
	const float cardW = (c.R - c.L - gap * static_cast<float>(columns - 1)) / static_cast<float>(columns);
	const float cardH = std::round(cardW * kShape);
	const float viewH = c.bottom - gridTop, rowH = cardH + gap, visibleRows = viewH / rowH;
	const int rows = (c.n + columns - 1) / columns;
	const float scroll = rowScroll("hv.grid", static_cast<float>(c.sel / columns), static_cast<float>(rows), visibleRows, 0.1f);
	float ringColumn, ringRow;
	travel("hv.grid", columns, c.sel, ringColumn, ringRow);
	const float clipTop = gridTop - px(14.0f);
	dl->PushClipRect(ImVec2(0, clipTop), ImVec2(c.S.x, c.bottom), true);
	const int r0 = std::max(0, static_cast<int>(std::floor(scroll)) - 1);
	const int r1 = std::min(rows - 1, static_cast<int>(std::ceil(scroll + visibleRows)));
	for (int row = r0; row <= r1; row++) {
		const float y = gridTop + (static_cast<float>(row) - scroll) * rowH;
		if (y >= c.bottom || y + cardH <= gridTop) {
			continue;   // (only the rows in sight ask for their covers)
		}
		for (int column = 0; column < columns; column++) {
			const int i = row * columns + column;
			if (i >= c.n) {
				break;
			}
			const float x = c.L + static_cast<float>(column) * (cardW + gap);
			// lifted by how near the travelling focus is
			const float near = clampf(1.0f - std::fabs(static_cast<float>(column) - ringColumn), 0.0f, 1.0f) *
				clampf(1.0f - std::fabs(static_cast<float>(row) - ringRow), 0.0f, 1.0f);
			const float grow = px(14.0f) * near, growH = grow * kShape;
			const ImVec2 q0(x - grow * 0.5f, y - growH * 0.5f), q1(q0.x + cardW + grow, q0.y + cardH + growH);
			detail::drawCover(dl, gameAt(c, i), coverOf(c, i), q0, q1, near, 1.0f, false);
			focusRing(dl, q0, q1, px(10.0f), near * c.rf);
		}
	}
	dl->PopClipRect();
	if (scroll + visibleRows < static_cast<float>(rows) - 0.05f) {
		fadeFoot(c, px(50.0f));
	}
}

// ---- Flow: the covers in a row, the chosen one facing, the others turned aside ----------------------------

void drawFlow(const Ctx &c)
{
	const Palette &p = P();
	ImDrawList *dl = c.dl;
	const float flowAt = follow("hv.flow", static_cast<float>(c.sel), 12.0f, 11.0f);
	const float mid = c.S.x * 0.5f, ch = px(456.0f), cw = std::round(ch / kShape), cy = c.top + px(14.0f) + ch * 0.5f;
	/* A cover turned aside is narrower and a little smaller; the first of them stands clear of the
	 * one that faces, the others overlap behind it. */
	const float sideW = cw * 0.44f, first = cw * 0.5f + px(80.0f) + sideW * 0.5f, spacing = px(114.0f);
	const int reach = static_cast<int>((c.S.x * 0.5f - first) / spacing) + 3;
	const int lo = std::max(0, static_cast<int>(std::floor(flowAt)) - reach), hi = std::min(c.n - 1, static_cast<int>(std::ceil(flowAt)) + reach);
	std::vector<int> order;
	for (int i = lo; i <= hi; i++) {
		order.push_back(i);
	}
	// the farthest first: each one nearer is drawn over them
	std::sort(order.begin(), order.end(), [flowAt](int a, int b) {
		return std::fabs(static_cast<float>(a) - flowAt) > std::fabs(static_cast<float>(b) - flowAt);
	});
	for (const int i : order) {
		const float d = static_cast<float>(i) - flowAt, away = std::fabs(d), a = std::min(away, 1.0f), side = d < 0.0f ? -1.0f : 1.0f;
		const float x = mid + side * (a * first + std::max(0.0f, away - 1.0f) * spacing);
		const float h = ch * (1.0f - 0.24f * a), w = cw + (sideW - cw) * a;
		if (x - w * 0.5f >= c.S.x || x + w * 0.5f <= 0.0f) {
			continue;
		}
		const float farH = h * (1.0f - 0.15f * a);
		const float lit = 1.0f - a * (0.36f + std::min(0.30f, 0.07f * std::max(0.0f, away - 1.0f)));
		const float leftH = side < 0.0f ? farH : h, rightH = side < 0.0f ? h : farH;
		const ImVec2 tl(x - w * 0.5f, cy - leftH * 0.5f), tr(x + w * 0.5f, cy - rightH * 0.5f), br(x + w * 0.5f, cy + rightH * 0.5f),
			bl(x - w * 0.5f, cy + leftH * 0.5f);
		const HomeGame &g = gameAt(c, i);
		const ImVec2 drop(px(7.0f), px(14.0f));
		dl->AddQuadFilled(ImVec2(tl.x + drop.x, tl.y + drop.y), ImVec2(tr.x + drop.x, tr.y + drop.y), ImVec2(br.x + drop.x, br.y + drop.y),
			ImVec2(bl.x + drop.x, bl.y + drop.y), IM_COL32(0, 0, 0, 95));
		const Tex cover = coverOf(c, i);
		if (cover) {
			// the part of the picture that fills a cover's shape, its middle kept
			ImVec2 uv0(0, 0), uv1(1, 1);
			const float ia = cover.w / cover.h, ba = cw / ch;
			if (ia > ba) {
				uv0.x = (1.0f - ba / ia) * 0.5f;
				uv1.x = 1.0f - uv0.x;
			} else {
				uv0.y = (1.0f - ia / ba) * 0.5f;
				uv1.y = 1.0f - uv0.y;
			}
			const int k = static_cast<int>(255.0f * lit);
			dl->AddImageQuad(cover.id, tl, tr, br, bl, uv0, ImVec2(uv1.x, uv0.y), uv1, ImVec2(uv0.x, uv1.y), IM_COL32(k, k, k, 255));
		} else if (a < 0.3f) {
			// (nearly) facing: the face a game without a cover has everywhere, with its name
			detail::drawCover(dl, g, Tex{}, ImVec2(x - w * 0.5f, cy - h * 0.5f), ImVec2(x + w * 0.5f, cy + h * 0.5f), 1.0f, 1.0f, false);
		} else {
			dl->AddQuadFilled(tl, tr, br, bl, mix(IM_COL32(0, 0, 0, 255), mix(p.surface2, titleColour(g.title, 0.55f, 0.42f), 0.75f), lit));
		}
		if (a < 0.98f && c.rf > 0.01f) {
			const float o = px(4.0f);
			dl->AddQuad(ImVec2(tl.x - o, tl.y - o), ImVec2(tr.x + o, tr.y - o), ImVec2(br.x + o, br.y + o), ImVec2(bl.x - o, bl.y + o),
				alpha(p.accent, (1.0f - a) * c.rf), px(3.0f));
		}
	}
	// what faces, said under it
	if (!c.v.title.empty()) {
		const float ty = cy + ch * 0.5f + px(30.0f);
		centred(dl, F::Title, px(40.0f), mid, ty, alpha(p.text, c.a), c.v.title, c.S.x * 0.72f);
		centred(dl, F::Body, px(19.0f), mid, ty + px(58.0f), alpha(p.textDim, c.a), factsLine(c.v), c.S.x * 0.72f);
	}
	// where in the row this is: a line, and a mark on it
	if (c.n > 1) {
		const float lw = c.S.x * 0.36f, lx = mid - lw * 0.5f, ly = c.bottom - px(16.0f), mw = px(56.0f);
		dl->AddRectFilled(ImVec2(lx, ly), ImVec2(lx + lw, ly + px(4.0f)), IM_COL32(255, 255, 255, 30), px(2.0f));
		const float at = clampf(flowAt / static_cast<float>(c.n - 1), 0.0f, 1.0f);
		dl->AddRectFilled(ImVec2(lx + (lw - mw) * at, ly - px(2.0f)), ImVec2(lx + (lw - mw) * at + mw, ly + px(6.0f)), p.accent, px(4.0f));
		const std::string where = whereText(c);
		const ImVec2 ws = measure(F::Small, px(15.0f), where.c_str());
		text(dl, F::Small, px(15.0f), ImVec2(lx + lw + px(24.0f), ly + px(2.0f) - ws.y * 0.5f), p.textFaint, where.c_str());
	}
}

// ---- Bookcase: the games as books on shelves, their backs out; the chosen one pulled out -------------------

/* One line cut to maxW, turned a quarter with its middle at (cx, cy): it reads from the bottom up. */
void textTurned(ImDrawList *dl, F f, float size, float cx, float cy, ImU32 col, const std::string &s, float maxW)
{
	/* (Written in the middle of the clip rectangle, then turned and put in its place: ImGui leaves
	 * out the letters that are outside the rectangle at the moment they are written.) */
	const ImVec2 lo = dl->GetClipRectMin(), hi = dl->GetClipRectMax();
	const float h = measure(f, size, "Ag").y;
	const float w = std::min(maxW, measure(f, size, s.c_str()).x);
	const float ax = std::round((lo.x + hi.x) * 0.5f), ay = std::round((lo.y + hi.y) * 0.5f);
	const int from = dl->VtxBuffer.Size;
	textFit(dl, f, size, ImVec2(ax - std::round(w * 0.5f), ay - std::round(h * 0.5f)), col, s, maxW);
	const float qx = std::round(cx), qy = std::round(cy);
	for (int i = from; i < dl->VtxBuffer.Size; i++) {
		ImDrawVert &vt = dl->VtxBuffer[i];
		const float dx = vt.pos.x - ax, dy = vt.pos.y - ay;
		vt.pos.x = qx + dy;
		vt.pos.y = qy - dx;
	}
}

/* A book's back: the game's colour (from its name: the covers of a shelf of backs would be more
 * than the title keeps), lit from the left, a band near each end, its name up its length. */
void bookSpine(ImDrawList *dl, const HomeGame &g, float x, float y, float w, float h)
{
	const ImU32 base = titleColour(g.title, 0.50f, 0.36f);
	dl->AddRectFilled(ImVec2(x, y), ImVec2(x + w, y + h), base, px(4.0f));
	dl->AddRectFilledMultiColor(ImVec2(x, y + px(2.0f)), ImVec2(x + w * 0.3f, y + h - px(2.0f)), IM_COL32(255, 255, 255, 34),
		IM_COL32(255, 255, 255, 0), IM_COL32(255, 255, 255, 0), IM_COL32(255, 255, 255, 34));
	dl->AddRectFilledMultiColor(ImVec2(x + w * 0.62f, y + px(2.0f)), ImVec2(x + w, y + h - px(2.0f)), IM_COL32(0, 0, 0, 0),
		IM_COL32(0, 0, 0, 100), IM_COL32(0, 0, 0, 100), IM_COL32(0, 0, 0, 0));
	const ImU32 band = alpha(mix(base, IM_COL32(255, 255, 255, 255), 0.55f), 0.9f);
	dl->AddRectFilled(ImVec2(x, y + px(12.0f)), ImVec2(x + w, y + px(16.0f)), band);
	dl->AddRectFilled(ImVec2(x, y + h - px(16.0f)), ImVec2(x + w, y + h - px(12.0f)), band);
	textTurned(dl, F::Heading, px(17.0f), x + w * 0.5f, y + h * 0.5f, IM_COL32(255, 255, 255, 236), g.title, h - px(56.0f));
}

void drawBookcase(const Ctx &c)
{
	const Palette &p = P();
	ImDrawList *dl = c.dl;
	const int columns = homeColumns(HomeLayout::Bookcase, c.S.x);
	const float bookH = px(kBookH), spineW = px(kSpineW), spineGap = px(kSpineGap), coverW = px(bookCoverW());
	const float caseTop = c.top + gameHeader(c) + px(36.0f), rowH = bookH + px(kBookRowGap), viewH = c.bottom - caseTop;
	const int rows = (c.n + columns - 1) / columns, focusRow = c.sel / columns;
	const float visibleRows = viewH / rowH;
	const float scroll = rowScroll("hv.book", static_cast<float>(focusRow), static_cast<float>(rows), visibleRows, 0.0f);
	float ringColumn, ringRow;
	travel("hv.book", columns, c.sel, ringColumn, ringRow);
	const float clipTop = caseTop - px(34.0f);
	dl->PushClipRect(ImVec2(0, clipTop), ImVec2(c.S.x, c.bottom), true);
	const int r0 = std::max(0, static_cast<int>(std::floor(scroll)) - 1);
	const int r1 = std::min(rows - 1, static_cast<int>(std::ceil(scroll + visibleRows)));
	for (int row = r0; row <= r1; row++) {
		const float y = caseTop + (static_cast<float>(row) - scroll) * rowH;
		if (y >= c.bottom || y + rowH <= clipTop) {
			continue;
		}
		// the board the books stand on, its lit edge, and its shadow on the wall behind
		const float bx0 = c.L - px(32.0f), bx1 = c.R + px(32.0f), by = y + bookH;
		dl->AddRectFilled(ImVec2(bx0, by), ImVec2(bx1, by + px(14.0f)), p.surfaceHi, px(5.0f));
		dl->AddRectFilled(ImVec2(bx0 + px(4.0f), by), ImVec2(bx1 - px(4.0f), by + px(3.0f)), IM_COL32(255, 255, 255, 28), px(2.0f));
		dl->AddRectFilledMultiColor(ImVec2(bx0, by + px(14.0f)), ImVec2(bx1, by + px(40.0f)), IM_COL32(0, 0, 0, 95), IM_COL32(0, 0, 0, 95),
			IM_COL32(0, 0, 0, 0), IM_COL32(0, 0, 0, 0));
		float x = c.L;
		for (int column = 0; column < columns; column++) {
			const int i = row * columns + column;
			if (i >= c.n) {
				break;
			}
			const float near = clampf(1.0f - std::fabs(static_cast<float>(column) - ringColumn), 0.0f, 1.0f) *
				clampf(1.0f - std::fabs(static_cast<float>(row) - ringRow), 0.0f, 1.0f);
			const float w = spineW + (coverW - spineW) * near;
			if (near > 0.5f) {
				// pulled out: its front, standing a little higher than the others
				const float up = px(20.0f) * near;
				const ImVec2 q0(x, y - up), q1(x + w, y - up + bookH);
				detail::drawCover(dl, gameAt(c, i), coverOf(c, i), q0, q1, near, 1.0f, false);
				focusRing(dl, q0, q1, px(10.0f), near * c.rf);
			} else {
				bookSpine(dl, gameAt(c, i), x, y, w, bookH);
			}
			x += w + spineGap;
		}
	}
	dl->PopClipRect();
	if (scroll + visibleRows < static_cast<float>(rows) - 0.05f) {
		fadeFoot(c, px(50.0f));
	}
}

// ---- Table: a row for each game, with what is known of it in columns ---------------------------------------

void drawTable(const Ctx &c)
{
	const Palette &p = P();
	ImDrawList *dl = c.dl;
	const float x0 = c.L, w = c.R - c.L, headH = px(46.0f), rowH = px(56.0f);
	const float viewTop = c.top + headH, viewH = c.bottom - px(10.0f) - viewTop;
	const float visibleRows = viewH / rowH;
	float &scroll = value("hv.table", 0.0f);
	{
		const float target = clampf(static_cast<float>(c.sel) - (visibleRows - 1.0f) * 0.5f, 0.0f,
			std::max(0.0f, static_cast<float>(c.n) - visibleRows));
		if (std::fabs(target - scroll) > visibleRows * 3.0f) {
			scroll = target;
		}
		scroll = approach(scroll, target, 16.0f);
	}
	panel(dl, ImVec2(x0 - px(16.0f), c.top - px(10.0f)), ImVec2(x0 + w + px(16.0f), c.bottom), px(grid::rLarge), alpha(p.surface, 0.62f));
	// the columns after the name (Crux2's, without what OGBox doesn't keep: how well a game runs, how long it was played)
	struct Column {
		const char *name;
		float width;
	};
	static const Column columns[] = { { "Region", 190.0f }, { "Languages", 300.0f }, { "Last played", 270.0f }, { "Size", 150.0f } };
	float fixed = 0.0f;
	for (const Column &col : columns) {
		fixed += px(col.width);
	}
	const float titleX = x0 + px(64.0f), titleW = w - fixed - px(64.0f) - px(24.0f);
	const float hy = c.top + px(8.0f);
	text(dl, F::Small, px(15.0f), ImVec2(titleX, hy), p.textFaint, "Name");
	{
		float x = x0 + w - fixed;
		for (const Column &col : columns) {
			textFit(dl, F::Small, px(15.0f), ImVec2(x, hy), p.textFaint, col.name, px(col.width) - px(16.0f));
			x += px(col.width);
		}
	}
	dl->AddRectFilled(ImVec2(x0, c.top + headH - px(8.0f)), ImVec2(x0 + w, c.top + headH - px(6.0f)), p.border);

	dl->PushClipRect(ImVec2(x0 - px(16.0f), viewTop), ImVec2(x0 + w + px(16.0f), viewTop + viewH), true);
	{   // the highlight slides from row to row
		const float at = follow("hv.table.row", static_cast<float>(c.sel), 6.0f, 22.0f);
		const ImVec2 h0(x0, viewTop + (at - scroll) * rowH + px(2.0f)), h1(x0 + w, h0.y + rowH - px(4.0f));
		if (c.on) {
			focusBox(dl, h0, h1, px(grid::rMid), 1.0f);
		} else {
			dl->AddRectFilled(h0, h1, IM_COL32(255, 255, 255, 16), px(grid::rMid));
		}
	}
	const int i0 = std::max(0, static_cast<int>(std::floor(scroll)) - 1);
	const int i1 = std::min(c.n - 1, static_cast<int>(std::ceil(scroll + visibleRows)));
	for (int i = i0; i <= i1; i++) {
		const float y = viewTop + (static_cast<float>(i) - scroll) * rowH;
		if (y >= viewTop + viewH || y + rowH <= viewTop) {
			continue;
		}
		const HomeGame &g = gameAt(c, i);
		const bool chosen = i == c.sel;
		const ImU32 main = chosen ? p.text : p.textDim, side = chosen ? p.text : p.textFaint;
		const float th = rowH - px(14.0f), tw = std::round(th / kShape);
		const ImVec2 t0(x0 + px(16.0f), y + px(7.0f)), t1(t0.x + tw, t0.y + th);
		const Tex cover = coverOf(c, i);
		if (cover) {
			imageFill(dl, cover, t0, t1, px(4.0f));
		} else {
			dl->AddRectFilled(t0, t1, g.tint ? g.tint : tintFor(g.title), px(4.0f));
		}
		const float fs = px(20.0f), ty = y + (rowH - measure(F::Heading, fs, "Ag").y) * 0.5f;
		textFit(dl, F::Heading, fs, ImVec2(titleX, ty), main, g.title, titleW);
		float x = x0 + w - fixed;
		const float cs = px(17.0f), cy = y + (rowH - measure(F::Body, cs, "Ag").y) * 0.5f;
		const auto cell = [&](const std::string &s, float width) {
			if (s.empty()) {
				text(dl, F::Body, cs, ImVec2(x, cy), alpha(side, 0.5f), "\xE2\x80\x94");
			} else {
				textFit(dl, F::Body, cs, ImVec2(x, cy), side, s, px(width) - px(16.0f));
			}
			x += px(width);
		};
		cell(g.sub, columns[0].width);
		cell(g.languages, columns[1].width);
		cell(c.v.played ? c.v.played(static_cast<size_t>(i)) : std::string(), columns[2].width);
		cell(g.size, columns[3].width);
	}
	dl->PopClipRect();
	if (static_cast<float>(c.n) > visibleRows) {
		const float total = static_cast<float>(c.n) * rowH;
		const float bh = std::max(px(40.0f), viewH * viewH / total);
		const float by = viewTop + (viewH - bh) * clampf(scroll * rowH / std::max(1.0f, total - viewH), 0.0f, 1.0f);
		dl->AddRectFilled(ImVec2(x0 + w + px(4.0f), by), ImVec2(x0 + w + px(8.0f), by + bh), IM_COL32(255, 255, 255, 46), px(2.0f));
	}
}

// ---- Showcase: the chosen game's cover and details, a strip of the covers along the bottom -----------------

/* The chosen game's description from (x, y) in width w, in the height h at most. */
void aboutBlock(const Ctx &c, float x, float y, float w, float h, const char *key)
{
	const Palette &p = P();
	if (c.v.about.empty()) {
		return;
	}
	const float lh = px(17.5f) * 1.45f;
	const int lines = static_cast<int>((h - px(28.0f) - px(34.0f)) / (lh * access().text));
	if (lines < 2 || w < px(240.0f)) {
		return;
	}
	label(c.dl, px(13.0f), ImVec2(x, y), alpha(p.textFaint, c.a), "About");
	const float used = scrollParagraph(c.dl, F::Body, px(17.5f), ImVec2(x, y + px(28.0f)), alpha(p.textDim, c.a), c.v.about, w - px(16.0f),
		lh * static_cast<float>(lines), key, 1.45f);
	if (!c.v.aboutSource.empty()) {
		textFit(c.dl, F::Small, px(13.5f), ImVec2(x, y + px(28.0f) + used + px(10.0f)), alpha(p.textFaint, c.a), c.v.aboutSource, w);
	}
}

void drawShowcase(const Ctx &c)
{
	ImDrawList *dl = c.dl;
	const float stripH = px(168.0f), stripW = std::round(stripH / kShape), stripGap = px(16.0f), stripY = c.bottom - stripH - px(6.0f);
	if (c.sel >= 0 && !c.v.title.empty()) {
		const float coverH = stripY - c.top - px(70.0f), coverW = std::round(coverH / kShape);
		const ImVec2 q0(c.L, c.top + px(12.0f) * (1.0f - c.a)), q1(q0.x + coverW, q0.y + coverH);
		detail::drawCover(dl, gameAt(c, c.sel), coverOf(c, c.sel), q0, q1, 1.0f, c.a, true);
		const float tx = q1.x + px(56.0f), ax = px(1330.0f);
		const bool about = !c.v.about.empty();
		detail::homeHero(dl, c.v, tx, c.top + px(4.0f), (about ? ax - px(56.0f) : c.R) - tx, c.a, px(54.0f), 2, c.on);
		aboutBlock(c, ax, c.top + px(8.0f), c.R - ax, coverH - px(8.0f), "home.about.showcase");
	}
	// the strip: the focus travels along it, which moves only to keep it in sight
	const float at = static_cast<float>(c.sel);
	const float stripAt = follow("hv.strip.at", at, 8.0f, 16.0f);
	const float step = stripW + stripGap;
	const float shown = (c.R - c.L) / step;
	float &scroll = value("hv.strip", 0.0f);
	const float want = clampf(at - 2.0f, 0.0f, std::max(0.0f, static_cast<float>(c.n) - shown + 0.2f));
	scroll = std::fabs(want - scroll) > shown * 3.0f ? want : approach(scroll, want, 12.0f);
	dl->PushClipRect(ImVec2(c.L - px(32.0f), stripY - px(36.0f)), ImVec2(c.R + px(32.0f), c.bottom + px(8.0f)), true);
	const int i0 = std::max(0, static_cast<int>(scroll) - 1), i1 = std::min(c.n - 1, static_cast<int>(scroll + shown) + 1);
	for (int i = i0; i <= i1; i++) {
		const float x = c.L + (static_cast<float>(i) - scroll) * step;
		const float near = clampf(1.0f - std::fabs(static_cast<float>(i) - stripAt), 0.0f, 1.0f);
		const float up = px(18.0f) * near;
		const ImVec2 q0(x, stripY - up), q1(x + stripW, stripY - up + stripH);
		detail::drawCover(dl, gameAt(c, i), coverOf(c, i), q0, q1, near, 1.0f, false);
		if (near < 0.98f) {
			dl->AddRectFilled(q0, q1, IM_COL32(0, 0, 0, static_cast<int>(80.0f * (1.0f - near))), px(10.0f));
		}
		focusRing(dl, q0, q1, px(10.0f), near * c.rf);
	}
	dl->PopClipRect();
	whereRight(c, c.R, stripY - px(52.0f));
}

// ---- Wheel: the names on a wheel at the right that turns past the focus, the chosen game at the left --------

void drawWheel(const Ctx &c)
{
	const Palette &p = P();
	ImDrawList *dl = c.dl;
	const float wheelX = c.S.x * 0.6f, wheelR = c.R + px(32.0f), wheelTop = c.top - px(10.0f);
	const float cy = c.top + (c.bottom - c.top) * 0.5f, rowH = px(66.0f);
	if (c.sel >= 0 && !c.v.title.empty()) {
		const float coverH = px(330.0f), coverW = std::round(coverH / kShape);
		const ImVec2 q0(c.L, c.top + px(12.0f) * (1.0f - c.a)), q1(q0.x + coverW, q0.y + coverH);
		detail::drawCover(dl, gameAt(c, c.sel), coverOf(c, c.sel), q0, q1, 1.0f, c.a, true);
		const float tx = q1.x + px(40.0f);
		detail::homeHero(dl, c.v, tx, c.top, wheelX - px(56.0f) - tx, c.a, px(44.0f), 2, c.on);
		const float ay = c.top + coverH + px(34.0f);
		aboutBlock(c, c.L, ay, wheelX - px(56.0f) - c.L, c.bottom - ay, "home.about.wheel");
	}
	// darker under the wheel, so that its names read over the ground
	panel(dl, ImVec2(wheelX, wheelTop), ImVec2(wheelR, c.bottom), px(grid::rLarge), IM_COL32(0, 0, 0, 96));
	const float wheelAt = follow("hv.wheel", static_cast<float>(c.sel), 9.0f, 13.0f);
	// the focus's place: a band across the wheel
	const ImVec2 b0(wheelX + px(12.0f), cy - rowH * 0.5f), b1(wheelR - px(12.0f), cy + rowH * 0.5f);
	if (c.on) {
		dl->AddRectFilled(b0, b1, p.accent, px(14.0f));
	} else {
		dl->AddRectFilled(b0, b1, IM_COL32(255, 255, 255, 26), px(14.0f));
	}
	dl->PushClipRect(ImVec2(wheelX, wheelTop), ImVec2(wheelR, c.bottom), true);
	const int reach = static_cast<int>((c.bottom - c.top) * 0.5f / (rowH * 0.8f)) + 2;
	const int i0 = std::max(0, static_cast<int>(wheelAt) - reach), i1 = std::min(c.n - 1, static_cast<int>(wheelAt) + reach);
	for (int i = i0; i <= i1; i++) {
		const float d = static_cast<float>(i) - wheelAt, ad = std::fabs(d);
		// on a wheel: the farther from the focus, the smaller, the fainter, and the farther right
		const float size = px(std::max(18.0f, 29.0f - 2.6f * ad));
		const float y = cy + d * rowH * (1.0f - 0.035f * std::min(ad, 6.0f));
		const float x = wheelX + px(40.0f) + px(26.0f) * (1.0f - std::cos(std::min(ad, 6.0f) * 0.26f)) * 4.0f;
		const float fade = clampf(1.0f - 0.15f * ad, access().contrast ? 0.45f : 0.15f, 1.0f);
		const bool chosen = ad < 0.5f;
		const F f = chosen ? F::Title : F::Body;
		const float h = measure(f, size, "Ag").y;
		const ImU32 col = chosen ? (c.on ? p.accentInk : p.text) : alpha(p.textDim, fade);
		textFit(dl, f, size, ImVec2(x, y - h * 0.5f), col, gameAt(c, i).title, wheelR - px(36.0f) - x);
	}
	dl->PopClipRect();
	whereRight(c, wheelX - px(24.0f), c.bottom - px(22.0f));
}

// ---- Wall: every cover, small and close together; the chosen one stands out of it -------------------------

void drawWall(const Ctx &c)
{
	const Palette &p = P();
	ImDrawList *dl = c.dl;
	const int columns = homeColumns(HomeLayout::Wall, c.S.x);
	const float x0 = px(64.0f), x1 = c.S.x - px(64.0f), gap = px(10.0f);
	const float cardW = (x1 - x0 - gap * static_cast<float>(columns - 1)) / static_cast<float>(columns), cardH = std::round(cardW * kShape);
	const float top = c.top, viewH = c.bottom - px(58.0f) - top;
	const int rows = (c.n + columns - 1) / columns;
	const float rowH = cardH + gap, visibleRows = viewH / rowH;
	const float scroll = rowScroll("hv.wall", static_cast<float>(c.sel / columns), static_cast<float>(rows), visibleRows, 0.1f);
	float ringColumn, ringRow;
	travel("hv.wall", columns, c.sel, ringColumn, ringRow);
	const float clipTop = top - px(14.0f), clipBottom = top + viewH + px(8.0f);
	dl->PushClipRect(ImVec2(0, clipTop), ImVec2(c.S.x, clipBottom), true);
	float fx = -1.0f, fy = 0.0f, fnear = 0.0f;
	const int r0 = std::max(0, static_cast<int>(std::floor(scroll)) - 1);
	const int r1 = std::min(rows - 1, static_cast<int>(std::ceil(scroll + visibleRows)));
	for (int row = r0; row <= r1; row++) {
		const float y = top + (static_cast<float>(row) - scroll) * rowH;
		if (y >= top + viewH || y + cardH <= top) {
			continue;   // (only the rows in sight ask for their covers: four of ten at most)
		}
		for (int column = 0; column < columns; column++) {
			const int i = row * columns + column;
			if (i >= c.n) {
				break;
			}
			const float x = x0 + static_cast<float>(column) * (cardW + gap);
			const float near = clampf(1.0f - std::fabs(static_cast<float>(column) - ringColumn), 0.0f, 1.0f) *
				clampf(1.0f - std::fabs(static_cast<float>(row) - ringRow), 0.0f, 1.0f);
			if (near > 0.5f && i == c.sel) {
				fx = x;
				fy = y;
				fnear = near;
				continue;   // drawn last, over its neighbours
			}
			const ImVec2 q0(x, y), q1(x + cardW, y + cardH);
			detail::drawCover(dl, gameAt(c, i), coverOf(c, i), q0, q1, 0.0f, 1.0f, false);
			dl->AddRectFilled(q0, q1, IM_COL32(0, 0, 0, 70), px(10.0f));
		}
	}
	if (fx >= 0.0f) {
		// half as large again, from its middle, kept on the screen
		const float k = 1.0f + 0.5f * fnear, w = cardW * k, h = cardH * k;
		const float x = clampf(fx - (w - cardW) * 0.5f, px(40.0f), c.S.x - px(40.0f) - w);
		const float y = std::max(clipTop + px(10.0f), std::min(clipBottom - px(10.0f) - h, fy - (h - cardH) * 0.5f));
		const ImVec2 q0(x, y), q1(x + w, y + h);
		detail::drawCover(dl, gameAt(c, c.sel), coverOf(c, c.sel), q0, q1, 1.0f, 1.0f, false);
		focusRing(dl, q0, q1, px(10.0f), c.rf);
	}
	dl->PopClipRect();
	// the chosen game, said under the wall
	if (!c.v.title.empty()) {
		const float y = c.bottom - px(38.0f);
		const float tw = textFit(dl, F::Heading, px(26.0f), ImVec2(x0, y), alpha(p.text, c.a), c.v.title, c.S.x * 0.5f);
		const std::string facts = factsLine(c.v);
		if (!facts.empty()) {
			textFit(dl, F::Body, px(18.0f), ImVec2(x0 + tw + px(28.0f), y + px(7.0f)), alpha(p.textDim, c.a), facts,
				x1 - x0 - tw - px(28.0f) - px(200.0f));
		}
	}
	whereRight(c, x1, c.bottom - px(30.0f));
}

// ---- Discs: the games' discs in a row, the chosen one large and turning ------------------------------------

/* A soft dark round under a disc. */
void discShadow(ImDrawList *dl, ImVec2 centre, float r, float a)
{
	const Tex g = glow();
	if (g) {
		dl->AddImage(g.id, ImVec2(centre.x - r * 1.35f, centre.y - r * 1.35f), ImVec2(centre.x + r * 1.35f, centre.y + r * 1.35f), ImVec2(0, 0),
			ImVec2(1, 1), IM_COL32(0, 0, 0, static_cast<int>(200 * a)));
	}
}

/* How many sides a disc's circles are drawn with: the large one's more (a row of discs is the most
 * the menus draw; the overlay's indexes are 16 bits). */
int discSides(float r)
{
	return r > px(150.0f) ? 96 : 40;
}

/* The clear hub, its ring and the hole. */
void discHub(ImDrawList *dl, ImVec2 centre, float r, float a)
{
	const int n = discSides(r) / 2;
	dl->AddCircleFilled(centre, r * 0.33f, IM_COL32(214, 220, 232, static_cast<int>(235 * a)), n);
	dl->AddCircleFilled(centre, r * 0.245f, IM_COL32(176, 184, 198, static_cast<int>(200 * a)), n);
	if (r > px(150.0f)) {
		dl->AddCircle(centre, r * 0.33f, IM_COL32(255, 255, 255, static_cast<int>(90 * a)), n, std::max(1.0f, px(1.5f)));
		dl->AddCircle(centre, r * 0.245f, IM_COL32(255, 255, 255, static_cast<int>(70 * a)), n, std::max(1.0f, px(1.5f)));
	}
	dl->AddCircleFilled(centre, r * 0.15f, IM_COL32(8, 12, 20, static_cast<int>(240 * a)), n);
}

/* The disc from its printed side: the cover on it as its label, turned by spin, with the hub over it. */
void labelDisc(ImDrawList *dl, const Tex &cover, ImVec2 centre, float r, float spin, float a)
{
	discShadow(dl, ImVec2(centre.x + r * 0.05f, centre.y + r * 0.10f), r, a);
	// the rim: the bare disc's edge
	const int sides = discSides(r);
	dl->AddCircleFilled(centre, r, IM_COL32(206, 210, 218, static_cast<int>(255 * a)), sides);
	// the label: the middle square of the cover, as a circle, turned
	const float lr = r * 0.975f;
	ImVec2 uv0(0, 0), uv1(1, 1);
	if (cover.w > cover.h) {
		const float k = cover.h / cover.w;
		uv0.x = (1.0f - k) * 0.5f;
		uv1.x = uv0.x + k;
	} else {
		const float k = cover.w / cover.h;
		uv0.y = (1.0f - k) * 0.5f;
		uv1.y = uv0.y + k;
	}
	/* (a fan of its own: ImGui's rounded image has twelve corners at this size, and the turn is in
	 * the places, not the picture's) */
	const int steps = sides;
	const ImU32 col = IM_COL32(255, 255, 255, static_cast<int>(255 * a));
	const ImVec2 uvc((uv0.x + uv1.x) * 0.5f, (uv0.y + uv1.y) * 0.5f), uvr((uv1.x - uv0.x) * 0.5f, (uv1.y - uv0.y) * 0.5f);
	dl->PushTextureID(cover.id);
	dl->PrimReserve(steps * 3, steps + 1);
	const ImDrawIdx base = static_cast<ImDrawIdx>(dl->_VtxCurrentIdx);
	dl->PrimWriteVtx(centre, uvc, col);
	for (int i = 0; i < steps; i++) {
		const float t = static_cast<float>(i) * 6.2831853f / static_cast<float>(steps);
		dl->PrimWriteVtx(ImVec2(centre.x + std::cos(t + spin) * lr, centre.y + std::sin(t + spin) * lr),
			ImVec2(uvc.x + std::cos(t) * uvr.x, uvc.y + std::sin(t) * uvr.y), col);
	}
	for (int i = 0; i < steps; i++) {
		dl->PrimWriteIdx(base);
		dl->PrimWriteIdx(static_cast<ImDrawIdx>(base + 1 + i));
		dl->PrimWriteIdx(static_cast<ImDrawIdx>(base + 1 + (i + 1) % steps));
	}
	dl->PopTextureID();
	// a light that stays where it is while the disc turns: a gloss across its upper left
	for (int i = 0; i < 6 && r > px(150.0f); i++) {
		dl->PathArcTo(centre, lr - px(6.0f) - static_cast<float>(i) * px(3.0f), -2.6f, -1.2f, 24);
		dl->PathStroke(IM_COL32(255, 255, 255, static_cast<int>(static_cast<float>(14 - i * 2) * a)), false, px(3.0f));
	}
	dl->AddCircle(centre, lr, IM_COL32(255, 255, 255, static_cast<int>(60 * a)), sides, std::max(1.0f, px(1.5f)));
	discHub(dl, centre, r, a);
}

void drawDiscs(const Ctx &c)
{
	const Palette &p = P();
	ImDrawList *dl = c.dl;
	const float discsAt = follow("hv.discs", static_cast<float>(c.sel), 10.0f, 11.0f);
	const float mid = c.S.x * 0.5f;
	const float bigR = px(196.0f), smallR = px(94.0f), first = bigR + px(40.0f) + smallR, spacing = smallR * 2.0f + px(24.0f);
	const float cy = c.top + px(16.0f) + bigR;
	const int reach = static_cast<int>((c.S.x * 0.5f - first) / spacing) + 3;
	std::vector<int> order;
	for (int i = std::max(0, static_cast<int>(std::floor(discsAt)) - reach); i <= std::min(c.n - 1, static_cast<int>(std::ceil(discsAt)) + reach); i++) {
		order.push_back(i);
	}
	std::sort(order.begin(), order.end(), [discsAt](int a, int b) {
		return std::fabs(static_cast<float>(a) - discsAt) > std::fabs(static_cast<float>(b) - discsAt);
	});
	const float t = static_cast<float>(std::fmod(now(), 3600.0));
	for (const int i : order) {
		const float d = static_cast<float>(i) - discsAt, away = std::fabs(d), a = std::min(away, 1.0f), side = d < 0.0f ? -1.0f : 1.0f;
		const float x = mid + side * (a * first + std::max(0.0f, away - 1.0f) * spacing);
		const float r = bigR + (smallR - bigR) * a;
		if (x - r * 1.4f >= c.S.x || x + r * 1.4f <= 0.0f) {
			continue;
		}
		const float fade = clampf(1.0f - 0.12f * std::max(0.0f, away - 1.0f), 0.25f, 1.0f);
		const HomeGame &g = gameAt(c, i);
		// the chosen disc turns as in a drive; the others, slowly; still with Reduce motion
		const float spin = access().still ? 0.0f : (a < 0.5f ? t * 3.15f : t * 0.28f + static_cast<float>(i) * 0.35f);
		const ImVec2 centre(x, cy);
		const Tex cover = coverOf(c, i);
		if (cover) {
			labelDisc(dl, cover, centre, r, spin, fade * (1.0f - 0.3f * a));
		} else {
			discShadow(dl, ImVec2(x + r * 0.05f, cy + r * 0.1f), r, fade);
			dl->AddCircleFilled(centre, r, alpha(titleColour(g.title, 0.5f, 0.45f), fade), discSides(r));
			dl->AddCircle(centre, r * 0.975f, IM_COL32(255, 255, 255, static_cast<int>(40 * fade)), discSides(r), std::max(1.0f, px(1.5f)));
			discHub(dl, centre, r, fade);
		}
		if (a < 0.5f && c.rf > 0.01f) {
			dl->AddCircle(centre, r + px(8.0f), alpha(p.accent, (1.0f - 2.0f * a) * c.rf), 96, px(4.0f));
		}
	}
	if (!c.v.title.empty()) {
		const float ty = cy + bigR + px(32.0f);
		centred(dl, F::Title, px(40.0f), mid, ty, alpha(p.text, c.a), c.v.title, c.S.x * 0.72f);
		centred(dl, F::Body, px(19.0f), mid, ty + px(58.0f), alpha(p.textDim, c.a), factsLine(c.v), c.S.x * 0.72f);
	}
	if (c.n > 1) {
		const std::string where = whereText(c);
		const ImVec2 ws = measure(F::Small, px(15.0f), where.c_str());
		text(dl, F::Small, px(15.0f), ImVec2(mid - ws.x * 0.5f, c.bottom - px(24.0f)), p.textFaint, where.c_str());
	}
}

} // namespace

// ---- a view's frame: the head, the strip, the view, the foot ---------------------------------------------

void detail::drawHomeView(ImDrawList *dl, ImVec2 S, const HomeView &v)
{
	const float L = px(grid::margin);
	homeHead(dl, S, v);
	const float stripY = px(150.0f);
	const float sh = homeStrip(dl, S, v, stripY);
	const int n = static_cast<int>(v.games.size());
	const int sel = n ? std::max(0, std::min(n - 1, v.gameSel)) : -1;
	const bool on = v.focusRow == 0;
	float &rf = value("homeview.focus", on ? 1.0f : 0.0f);
	rf = approach(rf, on ? 1.0f : 0.0f, 10.0f);
	// the chosen game's words come in again with each game
	static std::string shownId;
	float &appear = value("homeview.detail", 0.0f);
	const std::string selId = sel >= 0 ? v.games[static_cast<size_t>(sel)].id : std::string();
	if (selId != shownId) {
		shownId = selId;
		appear = 0.0f;
	}
	appear = approach(appear, 1.0f, 10.0f);
	const Ctx c{ dl, S, v, L, S.x - L, stripY + (sh > 0.0f ? sh + px(36.0f) : 0.0f), px(grid::bottom), n, sel, on, rf, smooth(appear) };
	if (n == 0) {
		homeEmpty(dl, v, ImVec2(L, c.top + px(20.0f)), px(1100.0f));
	} else {
		switch (v.layout) {
		case HomeLayout::Shelves: drawShelves(c); break;
		case HomeLayout::Grid: drawGrid(c); break;
		case HomeLayout::Flow: drawFlow(c); break;
		case HomeLayout::Bookcase: drawBookcase(c); break;
		case HomeLayout::Table: drawTable(c); break;
		case HomeLayout::Showcase: drawShowcase(c); break;
		case HomeLayout::Wheel: drawWheel(c); break;
		case HomeLayout::Wall: drawWall(c); break;
		case HomeLayout::Discs: drawDiscs(c); break;
		default: break;
		}
	}
	if (v.jumpLetter && v.jumpAlpha > 0.0f) {
		jumpLetter(dl, ImVec2(S.x * 0.5f, (c.top + c.bottom) * 0.5f), v.jumpLetter, v.jumpAlpha);
	}
	homeFoot(dl, S, v);
	busy(dl, S, v.busy);
}

} // namespace ui
