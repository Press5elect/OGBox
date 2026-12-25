/*
 * OGBox - hakuX for PS5
 * Copyright (C) 2026 Press5elect
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * tests/ui: every menu screen drawn on a computer, to look at before a build goes to the console.
 * ImGui's draw lists are rasterized here in software (textured, coloured triangles, clip rectangles,
 * alpha blending) into raw RGBA files; run-ui-tests.sh turns them into PNGs.
 */
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <memory>
#include <map>
#include <string>
#include <vector>

#include "imgui.h"
#include "ogbox_settings.h"
#include "ogbox_ui.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

namespace {

struct Image {
	int w{ 0 }, h{ 0 };
	std::vector<uint8_t> px;   // RGBA
};
std::vector<std::unique_ptr<Image>> g_images;

ui::Tex make(const uint8_t *rgba, int w, int h)
{
	auto im = std::make_unique<Image>();
	im->w = w;
	im->h = h;
	im->px.assign(rgba, rgba + static_cast<size_t>(w * h * 4));
	ui::Tex t{ im.get(), static_cast<float>(w), static_cast<float>(h) };
	g_images.push_back(std::move(im));
	return t;
}

ui::Tex loadPng(const std::string &path)
{
	int w, h, n;
	uint8_t *d = stbi_load(path.c_str(), &w, &h, &n, 4);
	if (!d) {
		return {};
	}
	ui::Tex t = make(d, w, h);
	stbi_image_free(d);
	return t;
}

struct Canvas {
	int w, h;
	std::vector<float> c;   // RGB, linear 0..1 (sRGB values, blended as ImGui's backend does)
	Canvas(int w_, int h_) : w(w_), h(h_), c(static_cast<size_t>(w_ * h_ * 3), 0.0f) {}
};

void sample(const Image *im, float u, float v, float out[4])
{
	if (!im) {
		out[0] = out[1] = out[2] = out[3] = 1.0f;
		return;
	}
	// bilinear, clamped
	const float x = u * im->w - 0.5f, y = v * im->h - 0.5f;
	const int x0 = static_cast<int>(std::floor(x)), y0 = static_cast<int>(std::floor(y));
	const float fx = x - x0, fy = y - y0;
	float acc[4]{};
	for (int j = 0; j < 2; j++) {
		for (int i = 0; i < 2; i++) {
			const int xx = std::max(0, std::min(im->w - 1, x0 + i)), yy = std::max(0, std::min(im->h - 1, y0 + j));
			const float wgt = (i ? fx : 1.0f - fx) * (j ? fy : 1.0f - fy);
			const uint8_t *p = &im->px[static_cast<size_t>((yy * im->w + xx) * 4)];
			for (int k = 0; k < 4; k++) {
				acc[k] += p[k] / 255.0f * wgt;
			}
		}
	}
	std::memcpy(out, acc, sizeof acc);
}

void triangle(Canvas &cv, const ImDrawVert &a, const ImDrawVert &b, const ImDrawVert &c, const Image *tex, const ImVec4 &clip)
{
	const float minx = std::max(clip.x, std::min({ a.pos.x, b.pos.x, c.pos.x }));
	const float maxx = std::min(clip.z, std::max({ a.pos.x, b.pos.x, c.pos.x }));
	const float miny = std::max(clip.y, std::min({ a.pos.y, b.pos.y, c.pos.y }));
	const float maxy = std::min(clip.w, std::max({ a.pos.y, b.pos.y, c.pos.y }));
	const int x0 = std::max(0, static_cast<int>(std::floor(minx))), x1 = std::min(cv.w - 1, static_cast<int>(std::ceil(maxx)));
	const int y0 = std::max(0, static_cast<int>(std::floor(miny))), y1 = std::min(cv.h - 1, static_cast<int>(std::ceil(maxy)));
	const float area = (b.pos.x - a.pos.x) * (c.pos.y - a.pos.y) - (b.pos.y - a.pos.y) * (c.pos.x - a.pos.x);
	if (std::fabs(area) < 1e-6f) {
		return;
	}
	const auto col = [](ImU32 v, int s) { return static_cast<float>((v >> s) & 0xFF) / 255.0f; };
	for (int y = y0; y <= y1; y++) {
		const float py = y + 0.5f;
		if (py < clip.y || py >= clip.w) {
			continue;
		}
		for (int x = x0; x <= x1; x++) {
			const float pxx = x + 0.5f;
			if (pxx < clip.x || pxx >= clip.z) {
				continue;
			}
			float w0 = ((b.pos.x - pxx) * (c.pos.y - py) - (b.pos.y - py) * (c.pos.x - pxx)) / area;
			float w1 = ((c.pos.x - pxx) * (a.pos.y - py) - (c.pos.y - py) * (a.pos.x - pxx)) / area;
			float w2 = 1.0f - w0 - w1;
			if (w0 < 0 || w1 < 0 || w2 < 0) {
				continue;
			}
			const float u = a.uv.x * w0 + b.uv.x * w1 + c.uv.x * w2;
			const float v = a.uv.y * w0 + b.uv.y * w1 + c.uv.y * w2;
			float t[4];
			sample(tex, u, v, t);
			float s[4];
			for (int k = 0; k < 4; k++) {
				const int sh = k * 8;
				s[k] = (col(a.col, sh) * w0 + col(b.col, sh) * w1 + col(c.col, sh) * w2) * t[k];
			}
			float *d = &cv.c[static_cast<size_t>((y * cv.w + x) * 3)];
			for (int k = 0; k < 3; k++) {
				d[k] = s[k] * s[3] + d[k] * (1.0f - s[3]);
			}
		}
	}
}

void render(Canvas &cv, ImDrawData *dd)
{
	for (int n = 0; n < dd->CmdListsCount; n++) {
		const ImDrawList *l = dd->CmdLists[n];
		const ImDrawIdx *idx = l->IdxBuffer.Data;
		for (const ImDrawCmd &cmd : l->CmdBuffer) {
			if (cmd.UserCallback) {
				cmd.UserCallback(l, &cmd);
			} else {
				const Image *tex = static_cast<const Image *>(cmd.TextureId);
				for (unsigned i = 0; i + 2 < cmd.ElemCount + 0u; i += 3) {
					triangle(cv, l->VtxBuffer[idx[i]], l->VtxBuffer[idx[i + 1]], l->VtxBuffer[idx[i + 2]], tex, cmd.ClipRect);
				}
			}
			idx += cmd.ElemCount;
		}
	}
}

/* 1.1.5: words cut off by the screen's edge (a hint under a button at the right ran off it): a glyph of the
 * fonts' texture that reaches the last few pixels, right or bottom, and isn't cut by a list's own edge.
 * How many. */
int offScreen(const ImDrawData *dd, ImTextureID fonts, float w, float h)
{
	const float mx = w * 0.004f, my = h * 0.004f;
	int found = 0;
	for (int n = 0; n < dd->CmdListsCount; n++) {
		const ImDrawList *l = dd->CmdLists[n];
		const ImDrawIdx *idx = l->IdxBuffer.Data;
		for (const ImDrawCmd &cmd : l->CmdBuffer) {
			for (unsigned i = 0; !cmd.UserCallback && cmd.TextureId == fonts && i + 2 < cmd.ElemCount; i += 3) {
				const ImDrawVert &a = l->VtxBuffer[idx[i]], &b = l->VtxBuffer[idx[i + 1]], &c = l->VtxBuffer[idx[i + 2]];
				if ((a.uv.x == b.uv.x && a.uv.y == b.uv.y) || (a.col >> 24) < 24 ||
					(a.uv.x == b.uv.x && b.uv.x == c.uv.x) || (a.uv.y == b.uv.y && b.uv.y == c.uv.y)) {
					continue;   // (a plain shape, or as good as unseen)
				}
				const float x1 = std::min(cmd.ClipRect.z, std::max({ a.pos.x, b.pos.x, c.pos.x }));
				const float y1 = std::min(cmd.ClipRect.w, std::max({ a.pos.y, b.pos.y, c.pos.y }));
				const float x0 = std::max(cmd.ClipRect.x, std::min({ a.pos.x, b.pos.x, c.pos.x }));
				const float y0 = std::max(cmd.ClipRect.y, std::min({ a.pos.y, b.pos.y, c.pos.y }));
				found += x0 < x1 && y0 < y1 && x0 < w && y0 < h && (x1 > w - mx || y1 > h - my);
			}
			idx += cmd.ElemCount;
		}
	}
	return found;
}

void save(const Canvas &cv, const std::string &path)
{
	FILE *f = std::fopen(path.c_str(), "wb");
	if (!f) {
		return;
	}
	std::fprintf(f, "P6\n%d %d\n255\n", cv.w, cv.h);
	std::vector<uint8_t> row(static_cast<size_t>(cv.w * 3));
	for (int y = 0; y < cv.h; y++) {
		for (int x = 0; x < cv.w * 3; x++) {
			row[static_cast<size_t>(x)] = static_cast<uint8_t>(std::lround(std::max(0.0f, std::min(1.0f, cv.c[static_cast<size_t>(y * cv.w * 3 + x)])) * 255.0f));
		}
		std::fwrite(row.data(), 1, row.size(), f);
	}
	std::fclose(f);
}

// a made-up cover: a gradient with shapes (no game art in the repository)
ui::Tex fakeCover(uint32_t seed, int w = 240, int h = 336)
{
	std::vector<uint8_t> px(static_cast<size_t>(w * h * 4));
	const float hue = static_cast<float>(seed % 360);
	const auto hsv = [](float hdeg, float s, float v, float out[3]) {
		const float c = v * s, x = c * (1 - std::fabs(std::fmod(hdeg / 60.0f, 2.0f) - 1)), m = v - c;
		float r = 0, g = 0, b = 0;
		const int i = static_cast<int>(hdeg / 60.0f) % 6;
		if (i == 0) { r = c; g = x; } else if (i == 1) { r = x; g = c; } else if (i == 2) { g = c; b = x; }
		else if (i == 3) { g = x; b = c; } else if (i == 4) { r = x; b = c; } else { r = c; b = x; }
		out[0] = r + m; out[1] = g + m; out[2] = b + m;
	};
	for (int y = 0; y < h; y++) {
		for (int x = 0; x < w; x++) {
			float c[3];
			const float t = static_cast<float>(y) / h;
			hsv(std::fmod(hue + t * 40.0f, 360.0f), 0.7f, 0.25f + 0.55f * (1.0f - t), c);
			const float dx = x - w * 0.6f, dy = y - h * 0.38f;
			if (dx * dx + dy * dy < (w * 0.28f) * (w * 0.28f)) {
				hsv(std::fmod(hue + 180.0f, 360.0f), 0.5f, 0.9f, c);
			}
			uint8_t *p = &px[static_cast<size_t>((y * w + x) * 4)];
			p[0] = static_cast<uint8_t>(c[0] * 255); p[1] = static_cast<uint8_t>(c[1] * 255); p[2] = static_cast<uint8_t>(c[2] * 255); p[3] = 255;
		}
	}
	return make(px.data(), w, h);
}

struct Frame {
	std::string name;
	std::function<void(ImDrawList *, ImVec2)> draw;
	/* 1.0.4: drawn with Settings > Interface's accessibility, the theme, at 1080 lines instead of 2160 */
	ui::Access access{};
	ui::Theme theme{ ui::Theme::Dark };
	bool hd{ false };
};

} // namespace

/* what ogbox_settings.cpp calls of the console and the core */
extern "C" {
void pshakux_log(const char *, ...) {}
int sceSystemServiceParamGetInt(int, int *) { return -1; }
int ogbox_patches_need_128(const char *) { return 0; }
}

int main(int argc, char **argv)
{
	const std::string root = argc > 1 ? argv[1] : ".";
	const std::string out = argc > 2 ? argv[2] : ".";
	const int W = 3840, H = 2160;
	ImGui::CreateContext();
	ImGuiIO &io = ImGui::GetIO();
	io.IniFilename = nullptr;
	ImGui::GetStyle().Colors[ImGuiCol_WindowBg] = ImVec4(0, 0, 0, 0);
	io.DisplaySize = ImVec2(static_cast<float>(W), static_cast<float>(H));
	ui::setScale(H / 1080.0f);
	{
		const std::string inter = root + "/ps5/assets/fonts/Inter-Medium.ttf";
		io.Fonts->AddFontFromFileTTF(inter.c_str(), 17.0f * 2.5f);   // the overlay's Fonts[0], as on the console
	}
	if (!ui::loadFonts(io.Fonts, root + "/ps5/assets/fonts")) {
		std::fprintf(stderr, "fonts missing\n");
		return 1;
	}
	unsigned char *fp;
	int fw, fh;
	io.Fonts->GetTexDataAsRGBA32(&fp, &fw, &fh);
	std::printf("font atlas %d x %d\n", fw, fh);
	io.Fonts->TexID = make(fp, fw, fh).id;
	ui::setTexMaker(make);
	const ui::Tex logo = loadPng(root + "/ps5/art/ogbox-logo.png");

	// the games: made-up names, made-up covers (two without one, as a library has)
	const char *names[] = { "Hollow Harbor", "Neon Drift Racing", "Starfall Tactics", "Brick & Mortar", "Ironclad Legion",
		"The Lantern Keeper", "Polar Rally 2", "Skyline Couriers", "Quiet Machines", "Deep Blue Salvage" };
	std::vector<ui::HomeGame> games;
	std::vector<ui::Tex> covers, blurs;
	for (int i = 0; i < 10; i++) {
		ui::HomeGame g;
		g.id = std::string("/games/") + names[i];
		g.title = names[i];
		g.genre = i % 3 == 0 ? "Action" : i % 3 == 1 ? "Racing" : "Strategy";
		const bool has = i != 1 && i != 4;
		covers.push_back(has ? fakeCover(static_cast<uint32_t>(i * 47 + 20)) : ui::Tex{});
		if (has) {
			const Image *im = static_cast<const Image *>(covers.back().id);
			g.tint = ui::tintOf(im->px.data(), im->w, im->h);
			const auto tiny = ui::shrink(im->px.data(), im->w, im->h, 12, 16);
			blurs.push_back(make(tiny.data(), 12, 16));
		} else {
			g.tint = ui::tintFor(g.title);
			blurs.push_back({});
		}
		games.push_back(g);
	}

	ui::HomeView home;
	home.logo = logo;
	home.tabs = { "Games", "USB", "Network" };
	home.status = { { "Insignia", ui::P().ok }, { "21:42", 0 } };
	home.coverProgress = 0.37f;   // 0.0.3: the covers downloading
	home.coverText = "Covers 52 of 140";
	home.games = games;
	home.cover = [&](size_t i) { return covers[i]; };
	home.blur = [&](size_t i) { return blurs[i]; };
	home.gameSel = 2;
	home.kicker = "Continue";
	home.title = names[2];
	home.chips = { { "Plays well", 1 }, { "NTSC", 0 }, { "Played 2 h ago", 0 } };
	home.meta = "Left off 2 hours ago, in the middle of chapter 3. Save states: 4.";
	home.about = "Starfall Tactics is a made-up turn-based strategy game for the tests. A fleet of salvaged ships crosses a broken "
		"star system, trading fuel for passage with the stations that survived, and every battle is fought on a grid that "
		"drifts with the system's two suns. Its campaign branches on which stations the player spares.";
	home.aboutSource = "From Wikipedia, \"Starfall Tactics\" \xC2\xB7 CC BY-SA 4.0";
	home.primary = "Continue";
	home.secondary = "Start from the beginning";
	home.cardsTitle = "Games";
	home.cardsSub = "/data/ogbox/games";
	home.cards = { { "Up", "ogbox", ui::Icon::Up }, { "Classics", "", ui::Icon::Folder }, { "Racing", "", ui::Icon::Folder },
		{ "Xbox dashboard", "", ui::Icon::Dash, false, true } };
	home.footer = { { "X", "Continue" }, { "S", "From the start" }, { "T", "Game Details" }, { "L2 R2", "A to Z" }, { "OPT", "Settings" },
		{ "O", "Back" } };
	home.version = "OGBox 0.0.3";

	/* the real pages: the rows ogbox_settings.cpp's layout() gives with these values, detailed ones folded
	 * as ogbox_main.cpp settingsModel does */
	const auto realPage = [&](ogbox::Page page, const char *title, int nav, const std::map<std::string, std::string> &own) {
		ui::SettingsView v;
		v.logo = logo;
		v.title = "Settings";
		const auto value = [&](const char *k) {
			const auto it = own.find(k);
			return it != own.end() ? it->second : std::string(ogbox::option(k)->def);
		};
		const int at = ogbox::presetOf(value);
		const std::string preset = at < 0 ? "Custom" : ogbox::presets()[static_cast<size_t>(at)].name;
		v.nav = { { "Picture", preset }, { "Textures and effects", value("tex_upscale") == "0" ? std::string()
				: "textures " + ogbox::Settings::label(*ogbox::option("tex_upscale"), value("tex_upscale")) },
			{ "Performance and sound", "100% \xC2\xB7 As on the Xbox" }, { "Controller", "" }, { "XBOX", "Auto \xC2\xB7 HDTV" },
			{ "Network and shares", "LAN \xC2\xB7 2 shares", ui::P().ok, false, true }, { "Game list", "with covers" },
			{ "Interface", "Dark" }, { "Updates", "the newest" }, { "About", "1.1.5" } };
		v.navSel = nav;
		v.focusNav = false;
		v.pageTitle = title;
		int folded = 0;
		if (page == ogbox::Page::Picture) {
			ui::SetRow r;
			r.kind = ui::SetRow::Kind::Action; r.key = "preset"; r.name = "Quick setup"; r.value = preset; r.icon = ui::Icon::Gear;
			r.desc = "Sets the picture in one go: Original, Performance or Beautiful. Every setting can still be changed after it (it "
				"says Custom then).";
			v.rows.push_back(r);
		}
		for (const ogbox::Group &g : ogbox::layout()) {
			bool any = g.name[0] == 0;
			for (const char *k : g.keys) {
				if (g.page != page || !ogbox::applies(k, value)) {
					continue;
				}
				const ogbox::Option &o = *ogbox::option(k);
				if (ogbox::detail(k) && value(k) == o.def) {
					folded++;
					continue;
				}
				if (!any) {
					ui::SetRow h;
					h.kind = ui::SetRow::Kind::Group; h.key = std::string("g.") + g.name; h.name = g.name;
					v.rows.push_back(h);
					any = true;
				}
				ui::SetRow r;
				r.key = k; r.name = o.label; r.desc = o.description; r.changed = value(k) != o.def;
				if (o.choices.empty()) {
					r.kind = ui::SetRow::Kind::Number; r.value = ogbox::Settings::label(o, value(k));
				} else if (o.choices.size() == 2 && std::string(o.choices[1].value) == "1") {
					r.kind = ui::SetRow::Kind::Toggle; r.on = value(k) == "1";
				} else {
					for (size_t c = 0; c < o.choices.size() && (std::string(k) != "render_scale" || c < 6); c++) {
						r.choices.push_back(o.choices[c].label);
						r.choice = value(k) == o.choices[c].value ? static_cast<int>(c) : r.choice;
					}
				}
				v.rows.push_back(r);
			}
		}
		if (folded) {
			ui::SetRow r;
			r.kind = ui::SetRow::Kind::Group; r.key = "gm"; r.name = "More"; v.rows.push_back(r);
			r = {}; r.kind = ui::SetRow::Kind::Action; r.key = "more"; r.icon = ui::Icon::Gear;
			r.name = "Show " + std::to_string(folded) + (folded == 1 ? " more setting" : " more settings");
			r.desc = "The detailed settings of every page, and the Advanced page. Most games never need them.";
			v.rows.push_back(r);
		}
		v.rowSel = 0;
		v.footer = { { "UD", "Choose" }, { "LR", "Change" }, { "T", "Default" }, { "S", "Reset section" }, { "O", "Sections" } };
		return v;
	};
	std::map<std::string, std::string> beautiful;
	for (const auto &x : ogbox::presets().back().values) {
		beautiful[x.first] = x.second;
	}
	ui::SettingsView set = realPage(ogbox::Page::Picture, "Picture", 0, {});
	ui::SettingsView fx = realPage(ogbox::Page::Effects, "Textures and effects", 1, {});
	fx.rowSel = static_cast<int>(fx.rows.size()) - 1;
	ui::SettingsView fxB = realPage(ogbox::Page::Effects, "Textures and effects", 1, beautiful);
	fxB.rowSel = 3;
	ui::PopupView quickSetup;   // (ogbox_main.cpp presetRow)
	quickSetup.title = "Quick setup";
	quickSetup.text = "Replaces the settings for resolution, edges, sharpness, textures and shadows of this game. Now: Original.";
	for (const ogbox::Preset &x : ogbox::presets()) {
		quickSetup.text += "\n\n" + std::string(x.name) + ": " + x.text;
		quickSetup.items.push_back(x.name);
	}
	quickSetup.text += "\n\nDefault: as Settings has them for every game.";
	quickSetup.items.push_back("Default");
	quickSetup.items.push_back("Go back");

	ui::SettingsView net = set;
	net.navSel = 3;
	net.pageTitle = "Network and shares";
	net.pageAction = "";
	net.rows.clear();
	{
		ui::SetRow r;
		r.kind = ui::SetRow::Kind::Group; r.key = "g1"; r.name = "Online play"; net.rows.push_back(r);
		r = {}; r.key = "conn"; r.name = "Connection"; r.choices = { "Off (no cable)", "LAN: consoles on this network", "XLink Kai: over the Internet",
			"Xbox Live: Insignia (work in progress)" }; r.choice = 3; r.offChoices = { 3 };
		net.rows.push_back(r);
		r = {}; r.kind = ui::SetRow::Kind::Text; r.key = "dns"; r.name = "Insignia DNS"; r.value = "46.101.64.175"; r.placeholder = "DNS";
		r.desc = "Accounts are made on insignia.live and tied to the console's identity; sign in from the Xbox dashboard.";
		net.rows.push_back(r);
		r = {}; r.kind = ui::SetRow::Kind::Text; r.key = "kai"; r.name = "XLink Kai engine"; r.placeholder = "address";
		net.rows.push_back(r);
		r = {}; r.kind = ui::SetRow::Kind::Group; r.key = "g2"; r.name = "Network shares"; net.rows.push_back(r);
		r = {}; r.kind = ui::SetRow::Kind::Share; r.key = "s1"; r.name = "Synology"; r.desc = "smb://192.168.1.10/games/xbox \xC2\xB7 as kuba";
		r.value = "Connected \xC2\xB7 212 games"; r.dot = ui::P().ok; r.icon = ui::Icon::Server; net.rows.push_back(r);
		r = {}; r.kind = ui::SetRow::Kind::Share; r.key = "s2"; r.name = "Desk PC"; r.desc = "nfs://192.168.1.22/export/xbox";
		r.value = "Not reachable"; r.dot = ui::P().warn; r.icon = ui::Icon::Server; net.rows.push_back(r);
		r = {}; r.kind = ui::SetRow::Kind::Action; r.key = "add"; r.name = "Add a network share"; r.value = "SMB or NFS"; r.icon = ui::Icon::Plus;
		net.rows.push_back(r);
	}
	net.rowSel = 2;
	net.footer = { { "X", "Edit" }, { "S", "Test" }, { "T", "Remove" }, { "O", "Back" } };

	ui::FormView form;
	form.title = "Add a network share";
	{
		ui::SetRow r;
		r.kind = ui::SetRow::Kind::Text; r.key = "name"; r.name = "Name"; r.value = "Synology"; form.rows.push_back(r);
		r = {}; r.key = "proto"; r.name = "Protocol"; r.choices = { "SMB", "NFS" }; form.rows.push_back(r);
		r = {}; r.kind = ui::SetRow::Kind::Text; r.key = "host"; r.name = "Server"; r.value = "192.168.1.1"; form.rows.push_back(r);
		r = {}; r.kind = ui::SetRow::Kind::Text; r.key = "share"; r.name = "Share and folder"; r.placeholder = "games/xbox"; form.rows.push_back(r);
		r = {}; r.kind = ui::SetRow::Kind::Text; r.key = "user"; r.name = "User"; r.placeholder = "empty for a guest"; form.rows.push_back(r);
		r = {}; r.kind = ui::SetRow::Kind::Text; r.key = "pass"; r.name = "Password"; r.password = true; r.value = "secret"; form.rows.push_back(r);
		r = {}; r.kind = ui::SetRow::Kind::Action; r.key = "go"; r.name = "Connect and add"; form.rows.push_back(r);
	}
	form.sel = 2;
	form.note = "Saved to /data/ogbox/network.cfg; the password stays on the console.";
	ui::Keyboard kb;

	ui::GameView gp;
	gp.title = names[2];
	gp.cover = covers[2];
	gp.chips = { { "Plays well", 1 }, { "NTSC-U", 0 } };
	gp.facts = { { "Played", "12 h 40 min" }, { "Last", "2 hours ago" }, { "Title ID", "4D530064" }, { "Folder", "Games" } };
	gp.about = "A made-up game for the tests: a lighthouse keeper's daughter crosses a harbour of drowned streets, "
		"trading lamps for passage with the creatures that live under the bridges, in a world that changes with the tide. "
		"Its levels are built from the same twelve rooms, rearranged each night by the sea.";
	gp.aboutSource = "From Wikipedia, \"Hollow Harbor\" \xC2\xB7 CC BY-SA 4.0";
	for (int i = 0; i < 4; i++) {
		ui::GameState s;
		s.label = i == 0 ? "Where I left off" : "Slot " + std::to_string(i);
		s.picture = fakeCover(static_cast<uint32_t>(100 + i * 70), 320, 240);
		gp.states.push_back(s);
	}
	gp.states.push_back({ "Empty slot", {}, true });
	gp.facts = { { "Last played", "2 hours ago" }, { "Title ID", "4D530064.01" }, { "Serial", "MS-064" }, { "File", "Starfall Tactics.iso" } };
	gp.actions = { { "Continue", "Where you left off, 2 hours ago", ui::Icon::Play }, { "From the start", "", ui::Icon::Restart },
		{ "Load State", "4 saved", ui::Icon::Load }, { "Settings", "3 of its own", ui::Icon::Gear },
		{ "Language: Auto (Deutsch)", "X for the next: Auto, English, Fran\xC3\xA7" "ais, Deutsch, Espa\xC3\xB1ol, Italiano", ui::Icon::Info },
		{ "Game Patches", "12 for it, 2 on", ui::Icon::Puzzle }, { "Xbox Live: Off",
			"Insignia off. X turns it on: the game plays online, with no patches, mods or cheats", ui::Icon::Network },
		{ "Import Saves", "", ui::Icon::Save } };
	gp.footer = { { "LR", "Choose" }, { "X", "Open" }, { "O", "Back" } };

	ui::PopupView pop;
	pop.title = "Where you left off";
	pop.text = "This game has a save state from when you last left it, 2 hours ago.";
	pop.items = { "Go on from there", "Start from the beginning", "Go back" };
	pop.sel = 0;

	const ui::Head setHead{ logo, "Game Patches", "Starfall Tactics \xC2\xB7 4D530064.01", {} };
	ui::ListScreenView mods;
	mods.head = setHead;
	{
		using R = ui::ListRow;
		R r;
		r.kind = R::Kind::Section; r.key = "s1"; r.title = "Patches"; mods.rows.push_back(r);
		r = {}; r.key = "p1"; r.title = "16:9 widescreen"; r.sub = "by Mobcat \xC2\xB7 from patches.db"; r.toggle = 1; mods.rows.push_back(r);
		r = {}; r.key = "p2"; r.title = "60 FPS"; r.sub = "by Jay"; r.toggle = 0; r.dim = true;
		r.right = "Incompatible"; mods.rows.push_back(r);
		r = {}; r.kind = R::Kind::Section; r.key = "s2"; r.title = "Cheats"; mods.rows.push_back(r);
		r = {}; r.key = "c1"; r.title = "Infinite health"; r.toggle = 0; mods.rows.push_back(r);
		r = {}; r.key = "c2"; r.title = "All levels open"; r.toggle = 1; r.right = "once"; mods.rows.push_back(r);
		r = {}; r.kind = R::Kind::Section; r.key = "s3"; r.title = "Trainers \xC2\xB7 one at a time"; mods.rows.push_back(r);
		r = {}; r.key = "t0"; r.title = "No trainer"; r.toggle = 0; mods.rows.push_back(r);
		r = {}; r.key = "t1"; r.title = "Starfall Tactics +6"; r.right = "6 options"; r.toggle = 1; mods.rows.push_back(r);
		r = {}; r.key = "o1"; r.title = "Infinite ammo"; r.toggle = 1; r.indent = 1; mods.rows.push_back(r);
		r = {}; r.key = "o2"; r.title = "Slow motion"; r.right = "in-game keys"; r.toggle = 0; r.indent = 1; mods.rows.push_back(r);
	}
	mods.sel = 2;
	mods.aside.title = "16:9 widescreen";
	mods.aside.text = "Draws the game in 16:9 with the right shape. By Mobcat, from patches.db. Applied at the game's next start; "
		"a patch whose bytes are not in this disc's XBE is left out (the boot log says so).";
	mods.aside.note = "/data/ogbox/mods.txt \xC2\xB7 default.xbe CRC-32 1A2B3C4D";
	mods.footer = { { "UD", "Choose" }, { "X", "On / off" }, { "O", "Back" } };
	/* 1.0.4: the player's own patches: their group, with the files to attach by hand shown */
	ui::ListScreenView yours = mods;
	{
		using R = ui::ListRow;
		yours.rows.clear();
		R r;
		r.kind = R::Kind::Section; r.key = "s1"; r.title = "Patches"; yours.rows.push_back(r);
		r = {}; r.key = "p1"; r.title = "16:9 widescreen"; r.sub = "by Mobcat"; r.toggle = 0; yours.rows.push_back(r);
		r = {}; r.kind = R::Kind::Section; r.key = "s2"; r.title = "Your patches"; yours.rows.push_back(r);
		r = {}; r.key = "u1"; r.title = "Starfall Tactics 60fps"; r.sub = "patches/Starfall Tactics 60fps.jmp"; r.toggle = 1; yours.rows.push_back(r);
		r = {}; r.key = "u2"; r.title = "4D530064 hud"; r.sub = "patches/4D530064/hud.ips"; r.toggle = 0;
		r.right = "release not checked"; yours.rows.push_back(r);
		r = {}; r.key = "u3"; r.title = "broken"; r.sub = "patches/broken.jmp"; r.toggle = -1; r.dim = true;
		r.right = "Incompatible"; yours.rows.push_back(r);
		r = {}; r.key = "uadd"; r.title = "Add a patch from the patches folder"; r.icon = ui::Icon::Plus;
		r.sub = "2 files no rule gives a game"; r.right = "hide"; yours.rows.push_back(r);
		r = {}; r.key = "f1"; r.title = "crt-filter.ips"; r.toggle = 1; r.indent = 1; yours.rows.push_back(r);
		r = {}; r.key = "f2"; r.title = "misc/no-intro.ips"; r.toggle = 0; r.indent = 1; yours.rows.push_back(r);
		r = {}; r.kind = R::Kind::Section; r.key = "s3"; r.title = "Cheats"; yours.rows.push_back(r);
		r = {}; r.key = "c1"; r.title = "Infinite health"; r.toggle = 0; yours.rows.push_back(r);
	}
	yours.sel = 6;
	yours.aside.title = "Add a patch from the patches folder";
	yours.aside.text = "Copy .jmp, .ips and .bps patches into /data/ogbox/patches (or a folder in it): each game lists its own "
		"here, off till turned on. The others are listed here to attach to the game by hand (CROSS), or detach.";

	ui::ListScreenView storage;
	storage.head = { logo, "Data folder", "where OGBox keeps the Xbox hard disk, caches, covers", {} };
	storage.intro = "Now: /data/ogbox (412 GB free). Choose another place and OGBox moves your Xbox hard disk, caches, covers and "
		"screenshots there.";
	{
		using R = ui::ListRow;
		R r;
		r.key = "a"; r.title = "This console"; r.sub = "/data/ogbox \xC2\xB7 412 GB free"; r.icon = ui::Icon::Console; r.current = true;
		storage.rows.push_back(r);
		r = {}; r.key = "b"; r.title = "USB drive 0"; r.sub = "/mnt/usb0/OGBox \xC2\xB7 1.8 TB free"; r.icon = ui::Icon::Usb; r.right = "recommended";
		r.accent = true; storage.rows.push_back(r);
		r = {}; r.key = "c"; r.title = "Another folder\xE2\x80\xA6"; r.sub = "internal storage, USB, extended storage"; r.icon = ui::Icon::Folder;
		storage.rows.push_back(r);
	}
	storage.sel = 1;
	storage.aside.title = "What goes there";
	storage.aside.facts = { { "hdd", "The Xbox's hard disk: saves, the dashboard if you add one" },
		{ "cache", "Shaders built for your games, patched XBEs" }, { "covers, shots", "The game list's covers, your screenshots" } };
	storage.aside.note = "A USB drive must stay plugged in while you play. exFAT is best; FAT32 can't hold files over 4 GB.";
	storage.footer = { { "X", "Choose" }, { "O", "Back" } };

	ui::ListScreenView hdd;
	hdd.head = { logo, "Xbox hard disk", "E: 1.2 GB used", {} };
	hdd.twoLists = true;
	{
		using R = ui::ListRow;
		R r;
		r.key = "i"; r.title = "Bring saves in\xE2\x80\xA6"; r.icon = ui::Icon::Load; hdd.rows.push_back(r);
		r = {}; r.key = "e"; r.title = "Copy every save out\xE2\x80\xA6"; r.icon = ui::Icon::Save; hdd.rows.push_back(r);
		r = {}; r.key = "c"; r.title = "Empty the cache drives"; r.right = "312 MB"; r.icon = ui::Icon::Trash; hdd.rows.push_back(r);
		r = {}; r.kind = R::Kind::Section; r.key = "g"; r.title = "Games"; hdd.rows.push_back(r);
		for (int i = 0; i < 4; i++) {
			r = {}; r.key = "t" + std::to_string(i); r.title = names[i]; r.sub = std::to_string(i + 1) + " saves \xC2\xB7 " + std::to_string(120 * (i + 1)) + " KB";
			r.thumb = covers[i]; r.thumbSlot = true; hdd.rows.push_back(r);
		}
	}
	hdd.sel = 6;
	hdd.title2 = "Saves of Starfall Tactics";
	{
		using R = ui::ListRow;
		R r;
		for (int i = 0; i < 3; i++) {
			r = {}; r.key = "s" + std::to_string(i); r.title = i == 0 ? "Chapter 3 \xE2\x80\x94 The Tide" : i == 1 ? "Chapter 2" : "Autosave";
			r.sub = std::to_string(i + 1) + " days ago \xC2\xB7 64 KB"; hdd.rows2.push_back(r);
		}
	}
	hdd.sel2 = 0;
	hdd.footer = { { "X", "Choose" }, { "T", "Copy, delete" }, { "O", "Back" } };

	ui::QuickView qv;
	qv.cover = covers[2];
	qv.title = names[2];
	qv.sub = "4D530064.01";
	{
		using R = ui::ListRow;
		R r;
		r.key = "apply"; r.title = "Apply Changes Now"; r.right = "restarts the game here"; r.icon = ui::Icon::Restart; r.accent = true; qv.rows.push_back(r);
		r = {}; r.key = "resume"; r.title = "Resume"; r.icon = ui::Icon::Play; qv.rows.push_back(r);
		r = {}; r.key = "save"; r.title = "Save State"; r.right = "\xE2\x86\x90 slot 3 \xE2\x86\x92"; r.icon = ui::Icon::Save; qv.rows.push_back(r);
		r = {}; r.key = "load"; r.title = "Load State"; r.right = "\xE2\x86\x90 slot 3 \xE2\x86\x92"; r.icon = ui::Icon::Load; qv.rows.push_back(r);
		r = {}; r.key = "opt:render_scale"; r.title = "Internal resolution"; r.right = "\xE2\x86\x90 3x \xE2\x86\x92"; r.icon = ui::Icon::Gear; qv.rows.push_back(r);
		r = {}; r.key = "opt:framegen"; r.title = "Frame generation"; r.right = "\xE2\x86\x90 FSR 3 optical flow \xE2\x86\x92"; r.icon = ui::Icon::Gear; qv.rows.push_back(r);
		r = {}; r.key = "set"; r.title = "Game Settings"; r.icon = ui::Icon::Gear; qv.rows.push_back(r);
		r = {}; r.key = "mods"; r.title = "Patches"; r.right = "next start"; r.icon = ui::Icon::Puzzle; qv.rows.push_back(r);
		r = {}; r.key = "log"; r.title = "Log What the GPU Draws"; r.right = "debugging only"; r.icon = ui::Icon::Info; qv.rows.push_back(r);
		r = {}; r.key = "restart"; r.title = "Restart the Game"; r.icon = ui::Icon::Restart; qv.rows.push_back(r);
		r = {}; r.key = "quit"; r.title = "Quit the Game"; r.icon = ui::Icon::Power; r.danger = true; qv.rows.push_back(r);
	}
	qv.sel = 2;
	qv.showSlot = true;
	qv.slot.picture = fakeCover(300, 320, 180);
	qv.slot.title = "Slot 3";
	qv.slot.text = "Saved yesterday, 21:14";
	qv.footer = { { "X", "Choose" }, { "LR", "Slot" }, { "T", "Edit menu" }, { "O", "Resume" } };
	ui::QuickView qe = qv;
	qe.status = "Editing the menu";
	qe.showSlot = false;
	qe.rows.erase(qe.rows.begin());
	for (auto &r : qe.rows) { r.right.clear(); r.danger = false; r.toggle = 1; }
	qe.rows.front().toggle = -1; qe.rows.front().right = "always shown";
	qe.rows.back().toggle = -1; qe.rows.back().right = "always shown";
	{ ui::ListRow r; r.key = "opt:dither"; r.title = "16-bit dithering"; r.icon = ui::Icon::Gear; r.toggle = 0; qe.rows.push_back(r); }
	qe.sel = 3;
	qe.footer = { { "X", "Show / hide" }, { "LR", "Move up / down" }, { "S", "Default order" }, { "T", "Done" } };

	ui::NoticeView notice;
	notice.kicker = "Experimental build";
	notice.title = "Expect crashes and freezes";
	notice.subtitle = "OGBox 0.0.4 for PS5";
	notice.lead = "This is a highly experimental build of an original Xbox emulator.";
	notice.paragraphs = { "Many games don't start yet, and the ones that do can stop, slow down, or show missing graphics or sound "
		"problems at any point. Save in game often, and keep a copy of anything you care about.",
		"If something goes wrong, ogbox-boot.log in OGBox's title folder says what happened: please include it when you report a problem." };
	notice.fine = "OGBox comes with no games, BIOS or keys. Use it only with backups of games you own.";
	notice.canContinue = true;

	ui::HudView hud;
	hud.showFps = true;
	hud.fps = 59.8f;
	hud.showLed = true;
	hud.ledColour = IM_COL32(77, 255, 64, 255);
	hud.ledText = "green";
	hud.showStatus = true;
	hud.statusTitle = "OGBox 0.0.4";
	hud.statusLines = { { "Disc", "Starfall Tactics.iso" }, { "Core", "booting" } };
	hud.note = "Loading the kernel's patches for this release; the first start of a game builds its shaders and takes longer.";
	hud.waiting = true;
	hud.statusHints = { { "OPT", "Quick menu: save, load, quit" } };

	// 1.0.4: the loading screen, a game's start
	ui::LoadingView load;
	load.cover = covers[2];
	load.tint = games[2].tint;
	load.title = names[2];
	load.sub = "4D530064.1  \xC2\xB7  Starfall Tactics (USA).iso";
	{
		using S = ui::LoadStep::State;
		const char *steps[] = { "Reading the disc", "Starting the Xbox", "Starting graphics", "Building cached shaders", "Starting the game" };
		for (int i = 0; i < 5; i++) {
			ui::LoadStep st;
			st.name = steps[i];
			st.state = i < 3 ? S::Done : i == 3 ? S::Active : S::Waiting;
			load.steps.push_back(st);
		}
		load.steps[3].detail = "412 of 1024";
		load.steps[3].progress = 412.0f / 1024.0f;
		load.steps[3].seconds = 3.0f;
		load.progress = (3.0f + 412.0f / 1024.0f) / 5.0f;
	}
	load.footer = { { "OPT", "Quick menu: save, load, quit" } };
	ui::LoadingView loadLong = load;
	loadLong.title = "The Lantern Keeper: Chronicles of the Drowned Harbour Collector's Edition";
	loadLong.cover = {};
	loadLong.tint = ui::tintFor(loadLong.title);
	loadLong.steps[3].seconds = 14.0f;
	loadLong.steps[3].detail = "980 of 1024";
	loadLong.steps[3].progress = 980.0f / 1024.0f;
	loadLong.note = "Building the shaders this game used before, so it doesn't stutter on them later. Settings > Advanced > "
		"Build cached shaders at start turns this off.";
	ui::LoadingView loadFail = load;
	loadFail.steps[3].state = ui::LoadStep::State::Done;
	loadFail.steps[3].detail = "1024 built";
	loadFail.steps[3].progress = -1.0f;
	loadFail.steps[4].state = ui::LoadStep::State::Failed;
	loadFail.progress = 0.8f;
	loadFail.note = "The game stopped while starting: the XBE's kernel import 327 isn't there (see ogbox-boot.log).";
	loadFail.noteBad = true;

	// 1.0.4: Settings > Interface with its accessibility rows (the words as ogbox_settings.cpp has them)
	ui::SettingsView inter = set;
	inter.navSel = 5;
	inter.pageTitle = "Interface";
	inter.rows.clear();
	{
		ui::SetRow r;
		r.key = "theme"; r.name = "Theme"; r.choices = { "Dark", "Code" }; inter.rows.push_back(r);
		r = {}; r.kind = ui::SetRow::Kind::Toggle; r.key = "startup_video"; r.name = "Startup video"; r.on = true; inter.rows.push_back(r);
		r = {}; r.key = "quick_menu"; r.name = "Quick menu button"; r.choices = { "OPTIONS" }; inter.rows.push_back(r);
		r = {}; r.kind = ui::SetRow::Kind::Group; r.key = "ga"; r.name = "Accessibility"; inter.rows.push_back(r);
		r = {}; r.key = "text_size"; r.name = "Larger text"; r.choices = { "Normal", "Large", "Larger" }; r.choice = 2; r.changed = true;
		r.desc = "The menus' smaller words drawn larger: Large about a sixth, Larger nearly a third. The titles stay as they are. "
			"Sharpest from OGBox's next start.";
		inter.rows.push_back(r);
		r = {}; r.kind = ui::SetRow::Kind::Toggle; r.key = "high_contrast"; r.name = "High contrast"; r.on = true; r.changed = true;
		inter.rows.push_back(r);
		r = {}; r.kind = ui::SetRow::Kind::Toggle; r.key = "reduce_motion"; r.name = "Reduce motion"; inter.rows.push_back(r);
	}
	inter.rowSel = 4;

	// 1.0.4: Settings > Picture's Textures and Lighting and Effects groups, ambient occlusion on (the words as
	// ogbox_settings.cpp has them)
	ui::SettingsView light = set;
	light.rows.clear();
	{
		ui::SetRow r;
		r.key = "lod_bias"; r.name = "Texture sharpness"; r.choices = { "Normal", "Sharper", "Sharpest" }; r.choice = 2; r.changed = true;
		light.rows.push_back(r);
		r = {}; r.kind = ui::SetRow::Kind::Toggle; r.key = "tex_role"; r.name = "Sharpness for colour textures only"; r.on = true;
		light.rows.push_back(r);
		r = {}; r.kind = ui::SetRow::Kind::Group; r.key = "gt"; r.name = "Textures"; light.rows.push_back(r);
		r = {}; r.key = "tex_upscale"; r.name = "Texture upscaling"; r.choices = { "Off", "2x", "4x", "6x" }; r.choice = 1; r.changed = true;
		light.rows.push_back(r);
		r = {}; r.key = "tex_upscale_bc"; r.name = "Upscaled texture format"; r.choices = { "Compressed", "Uncompressed" };
		light.rows.push_back(r);
		r = {}; r.key = "alpha_aa"; r.name = "Foliage coverage"; r.choices = { "Off", "Alpha-tested", "Alpha-tested and blended" };
		r.choice = 2; light.rows.push_back(r);
		r = {}; r.kind = ui::SetRow::Kind::Group; r.key = "gl"; r.name = "Lighting and Effects"; light.rows.push_back(r);
		r = {}; r.kind = ui::SetRow::Kind::Toggle; r.key = "ff_pixel_light"; r.name = "Per-pixel lighting"; light.rows.push_back(r);
		r = {}; r.key = "shadow_pcf"; r.name = "Shadow softness"; r.choices = { "Xbox (2x2)", "Soft (3x3)", "Soft, wide (4 taps)", "Softer (5x5)" };
		r.choice = 2; light.rows.push_back(r);
		r = {}; r.kind = ui::SetRow::Kind::Toggle; r.key = "smallrt_filter"; r.name = "Smooth small effects"; r.on = true;
		light.rows.push_back(r);
		r = {}; r.kind = ui::SetRow::Kind::Toggle; r.key = "ao"; r.name = "Ambient occlusion"; r.on = true; r.changed = true;
		r.desc = "Darkens corners and creases from the game's depth, drawn under the HUD. Works by itself for games without "
			"vertex programs; for the others set Near and Far below (the log says which a game is and why none is drawn).";
		light.rows.push_back(r);
		r = {}; r.key = "ao_strength"; r.name = "Ambient occlusion strength"; r.choices = { "Light", "Normal", "Strong" }; r.choice = 1;
		light.rows.push_back(r);
		r = {}; r.key = "ao_radius"; r.name = "Ambient occlusion radius"; r.choices = { "Small (2%)", "Normal (4%)", "Large (6%)" };
		r.choice = 1; light.rows.push_back(r);
		r = {}; r.key = "ao_near"; r.name = "Ambient occlusion near"; r.choices = { "Not set", "0.1", "0.5", "1" }; light.rows.push_back(r);
		r = {}; r.key = "ao_far"; r.name = "Ambient occlusion far"; r.choices = { "Not set", "100", "500", "1000" }; light.rows.push_back(r);
		r = {}; r.key = "ao_fov"; r.name = "Ambient occlusion field of view"; r.choices = { "45 degrees", "60 degrees" }; r.choice = 1;
		light.rows.push_back(r);
	}
	light.rowSel = 10;

	// What's new: after an update, the versions since the one the console had (made-up changes)
	ui::NewsView news;
	news.head = { logo, "What's New Since 1.1.0", "2 versions, newest first  \xE2\x80\x94  3 added  \xC2\xB7  2 changed  \xC2\xB7  3 fixed", {} };
	news.lines = {
		{ 0, "OGBox 1.2.0", 0 }, { 1, "Added", 1 },
		{ 2, "What's New as a page of its own: every version's changes, newest first, shown by itself once after an update.", 1 },
		{ 2, "Settings grouped by what they are for: anti-aliasing, scaling, HDR, textures, frame rate, shaders and sound each under a heading.", 1 },
		{ 1, "Changed", 2 },
		{ 2, "The quick menu's Apply row names the settings that wait for a restart, and goes away when each is put back.", 2 },
		{ 2, "Restart the Game asks, as Quit the Game does.", 2 },
		{ 1, "Fixed", 3 },
		{ 2, "Delete, replace and empty questions open on Go back.", 3 },
		{ 2, "A save's export keeps the backup made before until the new one is in its place.", 3 },
		{ 0, "OGBox 1.1.1", 0 }, { 1, "Added", 1 }, { 2, "A new startup video: the reactor, along one of four camera paths.", 1 },
		{ 1, "Fixed", 3 }, { 2, "A bright line at the right and bottom edges at 2x-4x internal resolution.", 3 },
		{ 3, "The full notes of each release are on its page on GitHub.", 0 },
	};
	news.footer = { { "UD", "Scroll" }, { "L1", "Page up" }, { "R1", "Page down" }, { "O", "Back" } };
	news.footerRight = "OGBox 1.2.0";

	std::vector<Frame> frames = {
		{ "home", [&](ImDrawList *dl, ImVec2 S) {
			ui::backdrop(dl, S, { games[2].tint, blurs[2], games[2].id });
			ui::drawHome(dl, S, home);
		} },
		{ "home-nocover", [&](ImDrawList *dl, ImVec2 S) {
			ui::HomeView v = home;
			v.gameSel = 1;
			v.title = names[1];
			v.kicker = "Play";
			v.primary = "Play";
			v.secondary.clear();
			v.chips = { { "Untested", 2 } };
			v.meta = "";
			ui::backdrop(dl, S, { games[1].tint, {}, games[1].id });
			ui::drawHome(dl, S, v);
		} },
		{ "home-strip", [&](ImDrawList *dl, ImVec2 S) {
			ui::HomeView v = home;
			v.focusRow = 1;
			v.cardSel = 1;
			ui::backdrop(dl, S, { games[2].tint, blurs[2], games[2].id });
			ui::drawHome(dl, S, v);
		} },
		{ "home-list", [&](ImDrawList *dl, ImVec2 S) {
			ui::HomeView v = home;
			v.list = true;
			for (auto &g : v.games) {
				g.sub = "USA";
				g.size = "4.2 GB";
			}
			ui::backdrop(dl, S, { games[2].tint, blurs[2], games[2].id });
			ui::drawHome(dl, S, v);
		} },
		{ "home-shorter", [&](ImDrawList *dl, ImVec2 S) {
			// a late game of a long list, then a shorter folder: the shelf's scroll must come back to the list
			static int calls = 0;
			ui::HomeView v = home;
			if (calls++ < 60) {
				v.gameSel = 9;
			} else {
				v.games.resize(4);
				v.gameSel = 1;
			}
			v.title = names[static_cast<size_t>(v.gameSel)];
			ui::backdrop(dl, S, { games[2].tint, blurs[2], games[2].id });
			ui::drawHome(dl, S, v);
		} },
		{ "game", [&](ImDrawList *dl, ImVec2 S) {
			ui::backdrop(dl, S, { games[2].tint, blurs[2], games[2].id });
			ui::drawGamePage(dl, S, gp, 1.0f);
		} },
		{ "news", [&](ImDrawList *dl, ImVec2 S) {
			ui::backdrop(dl, S, { 0, {}, "news", { 0.2f, 0.3f }, 0.6f });
			ui::drawNews(dl, S, news);
		} },
		{ "settings", [&](ImDrawList *dl, ImVec2 S) {
			ui::backdrop(dl, S, { 0, {}, "settings", { 0.2f, 0.3f }, 0.6f });
			ui::drawSettings(dl, S, set);
		} },
		{ "settings-effects", [&](ImDrawList *dl, ImVec2 S) {
			ui::backdrop(dl, S, { 0, {}, "settings", { 0.2f, 0.3f }, 0.6f });
			ui::drawSettings(dl, S, fx);
		} },
		{ "settings-effects-beautiful", [&](ImDrawList *dl, ImVec2 S) {
			ui::backdrop(dl, S, { 0, {}, "settings", { 0.2f, 0.3f }, 0.6f });
			ui::drawSettings(dl, S, fxB);
		} },
		{ "quick-setup", [&](ImDrawList *dl, ImVec2 S) {
			ui::backdrop(dl, S, { 0, {}, "settings", { 0.2f, 0.3f }, 0.6f });
			ui::drawSettings(dl, S, set);
			ui::drawPopup(dl, S, quickSetup, 1.0f);
		} },
		{ "settings-lighting", [&](ImDrawList *dl, ImVec2 S) {
			ui::backdrop(dl, S, { 0, {}, "settings", { 0.2f, 0.3f }, 0.6f });
			ui::drawSettings(dl, S, light);
		} },
		{ "network", [&](ImDrawList *dl, ImVec2 S) {
			ui::backdrop(dl, S, { 0, {}, "settings", { 0.2f, 0.3f }, 0.6f });
			ui::drawSettings(dl, S, net);
		} },
		{ "controller", [&](ImDrawList *dl, ImVec2 S) {
			ui::SettingsView v = set;
			v.navSel = 1;
			v.nav.insert(v.nav.begin() + 1, ui::SetNav{ "Controller", "2 changed" });
			v.pageTitle = "Controller";
			v.rows.clear();
			ui::SetRow r;
			const char *names[][3] = { { "pad_lt", "Left trigger", "L2" }, { "pad_lthumb", "Left stick click", "L3" },
				{ "pad_up", "D-pad up", "D-pad up" }, { "pad_down", "D-pad down", "D-pad down" }, { "pad_left", "D-pad left", "D-pad left" },
				{ "pad_right", "D-pad right", "D-pad right" }, { "pad_back", "Back", "Touch pad" }, { "pad_rt", "Right trigger", "R2" },
				{ "pad_y", "Y", "Triangle" }, { "pad_x", "X", "Square" }, { "pad_b", "B", "Circle" }, { "pad_a", "A", "Square" },
				{ "pad_white", "White", "L1" }, { "pad_black", "Black", "R1" }, { "pad_start", "Start", "Touch pad" },
				{ "pad_rthumb", "Right stick click", "R3" } };
			for (const auto &n : names) {
				r = {}; r.key = n[0]; r.name = n[1]; r.choices = { n[2] }; r.choice = 0; r.hidden = true;
				r.changed = std::string(n[0]) == "pad_a";
				v.rows.push_back(r);
				v.pad.push_back({ n[0], n[1], n[2], r.changed });
			}
			r = {}; r.kind = ui::SetRow::Kind::Group; r.key = "gs"; r.name = "Sticks and triggers"; v.rows.push_back(r);
			r = {}; r.key = "sticks"; r.name = "Sticks"; r.choices = { "Normal", "Swapped" }; v.rows.push_back(r);
			r = {}; r.kind = ui::SetRow::Kind::Toggle; r.key = "inv"; r.name = "Invert left stick"; v.rows.push_back(r);
			r = {}; r.key = "dl"; r.name = "Left stick deadzone"; r.choices = { "15%" }; r.changed = true; v.rows.push_back(r);
			r = {}; r.kind = ui::SetRow::Kind::Group; r.key = "gr"; r.name = "Rumble"; v.rows.push_back(r);
			r = {}; r.key = "rumble"; r.name = "Rumble strength"; r.choices = { "80%" }; r.changed = true; v.rows.push_back(r);
			v.rowSel = 11;
			ui::backdrop(dl, S, { 0, {}, "settings", { 0.2f, 0.3f }, 0.6f });
			ui::drawSettings(dl, S, v);
		} },
		{ "keyboard", [&](ImDrawList *dl, ImVec2 S) {
			ui::backdrop(dl, S, { 0, {}, "settings", { 0.2f, 0.3f }, 0.6f });
			ui::drawSettings(dl, S, net);
			ui::drawForm(dl, S, form, 1.0f);
			if (!kb.isOpen()) {
				kb.open("Server", "192.168.1.1", "address or name", ui::Keyboard::Kind::Address, false, nullptr);
			}
			kb.draw(dl, S, true);
		} },
		{ "game-live", [&](ImDrawList *dl, ImVec2 S) {   // (the longest hint, under a button at the right)
			ui::GameView v = gp;
			v.actions.erase(v.actions.begin() + 1);
			v.actions.pop_back();
			v.actionSel = static_cast<int>(v.actions.size()) - 1;
			ui::backdrop(dl, S, { games[2].tint, blurs[2], games[2].id });
			ui::drawGamePage(dl, S, v, 1.0f);
		} },
		{ "game-states", [&](ImDrawList *dl, ImVec2 S) {
			ui::GameView v = gp;
			v.stateSel = 1;
			v.about.clear();
			v.footer = { { "LR", "Choose" }, { "X", "Load" }, { "O", "Back" } };
			ui::backdrop(dl, S, { games[2].tint, blurs[2], games[2].id });
			ui::drawGamePage(dl, S, v, 1.0f);
		} },
		{ "mods", [&](ImDrawList *dl, ImVec2 S) {
			ui::backdrop(dl, S, { 0, {}, "mods", { 0.2f, 0.3f }, 0.6f });
			ui::drawListScreen(dl, S, mods);
		} },
		{ "mods-yours", [&](ImDrawList *dl, ImVec2 S) {
			ui::backdrop(dl, S, { 0, {}, "mods", { 0.2f, 0.3f }, 0.6f });
			ui::drawListScreen(dl, S, yours);
		} },
		{ "storage", [&](ImDrawList *dl, ImVec2 S) {
			ui::backdrop(dl, S, { 0, {}, "storage", { 0.2f, 0.3f }, 0.6f });
			ui::drawListScreen(dl, S, storage);
		} },
		{ "popup-back", [&](ImDrawList *dl, ImVec2 S) {   // a question that can't be undone opens on "Go back"
			ui::PopupView v;
			v.title = "Delete the save?";
			v.text = "Slot 1 (Starfall Tactics)";
			v.items = { "Delete", "Go back" };
			v.sel = 1;
			ui::backdrop(dl, S, { 0, {}, "storage", { 0.2f, 0.3f }, 0.6f });
			ui::drawListScreen(dl, S, storage);
			ui::drawPopup(dl, S, v, 1.0f);
		} },
		{ "storage-confirm", [&](ImDrawList *dl, ImVec2 S) {
			ui::ListScreenView v = storage;
			v.intro = "OGBox has 1.2 GB of data in /data/ogbox. The new folder: /mnt/usb0/OGBox (120 GB free).";
			v.rows.clear();
			ui::ListRow r;
			r.key = "move"; r.title = "Move my data there"; r.right = "1.2 GB"; r.icon = ui::Icon::Check; r.accent = true;
			v.rows.push_back(r);
			r = {}; r.key = "empty"; r.title = "Start there empty"; r.sub = "the data stays in /data/ogbox"; r.icon = ui::Icon::Plus;
			v.rows.push_back(r);
			r = {}; r.key = "cancel"; r.title = "Go back"; r.icon = ui::Icon::Back; r.back = true;
			v.rows.push_back(r);
			v.sel = 0;
			ui::backdrop(dl, S, { 0, {}, "storage", { 0.2f, 0.3f }, 0.6f });
			ui::drawListScreen(dl, S, v);
		} },
		{ "storage-moving", [&](ImDrawList *dl, ImVec2 S) {
			ui::ListScreenView v = storage;
			v.intro = "Moving your data to /mnt/usb0/OGBox. Leave OGBox open until it's done.";
			v.rows.clear();
			v.progress = 0.42f;
			v.progressText = "1.4 GB of 3.3 GB \xC2\xB7 hdd/UDATA/4d530064/";
			v.footer = {};
			v.footerRight = "Moving\xE2\x80\xA6";
			ui::backdrop(dl, S, { 0, {}, "storage", { 0.2f, 0.3f }, 0.6f });
			ui::drawListScreen(dl, S, v);
		} },
		{ "hdd", [&](ImDrawList *dl, ImVec2 S) {
			ui::backdrop(dl, S, { 0, {}, "hdd", { 0.2f, 0.3f }, 0.6f });
			ui::drawListScreen(dl, S, hdd);
		} },
		{ "quick", [&](ImDrawList *dl, ImVec2 S) {
			ui::Tex shot = fakeCover(31, 640, 360);
			dl->AddImage(shot.id, ImVec2(0, 0), S);
			ui::drawHud(dl, S, ui::HudView{});
			ui::drawQuickMenu(dl, S, qv, 1.0f);
		} },
		{ "quick-edit", [&](ImDrawList *dl, ImVec2 S) {
			ui::Tex shot = fakeCover(31, 640, 360);
			dl->AddImage(shot.id, ImVec2(0, 0), S);
			ui::drawQuickMenu(dl, S, qe, 1.0f);
		} },
		{ "notice", [&](ImDrawList *dl, ImVec2 S) {
			ui::backdrop(dl, S, { 0, {}, "notice", { 0.5f, 0.3f }, 0.5f });
			ui::drawNotice(dl, S, notice);
		} },
		{ "boot", [&](ImDrawList *dl, ImVec2 S) {
			dl->AddRectFilled(ImVec2(0, 0), S, IM_COL32(0, 0, 0, 255));
			const float lh = S.y * 0.46f, lw = lh * logo.w / logo.h;
			const ImVec4 box((S.x - lw) * 0.5f, S.y * 0.12f, lw, lh);
			dl->AddImage(logo.id, ImVec2(box.x, box.y), ImVec2(box.x + box.z, box.y + box.w));
			ui::BootView b;
			b.logoBox = box;
			b.progress = 0.6f;
			b.left = "Starting the Xbox";
			b.right = "OGBox 0.0.4";
			b.lines = { "hakuX core: ready", "disc: Starfall Tactics.iso (XISO, 4.2 GB)", "kernel: 5838, EEPROM: NTSC-U", "video: 640 x 480, 3x" };
			b.elapsed = 1.6f;
			ui::drawBoot(dl, S, b);
		} },
		{ "hud", [&](ImDrawList *dl, ImVec2 S) {
			dl->AddRectFilled(ImVec2(0, 0), S, IM_COL32(12, 16, 22, 255));
			ui::drawHud(dl, S, hud);
		} },
		{ "popup", [&](ImDrawList *dl, ImVec2 S) {
			ui::backdrop(dl, S, { games[2].tint, blurs[2], games[2].id });
			ui::drawHome(dl, S, home);
			ui::drawPopup(dl, S, pop, 1.0f);
			ui::drawToast(dl, S, "Share Synology added: 212 games", 1.0f);
		} },
	};
	{
		/* The other views (ogbox_ui_views.cpp), each from a folder of 140 games: the made-up ones over
		 * again with a number, every seventh without a cover; the 23rd chosen, three played. */
		static std::vector<ui::HomeGame> many;
		static std::vector<int> manyCover;
		for (int i = 0; i < 140; i++) {
			ui::HomeGame g = games[static_cast<size_t>(i % 10)];
			if (i >= 10) {
				g.title += " " + std::to_string(i / 10 + 1);
				g.id += std::to_string(i);
			}
			g.sub = i % 3 == 0 ? "Europe" : i % 3 == 1 ? "USA" : "Japan";
			g.size = i % 4 == 0 ? "6.9 GB" : "4.2 GB";
			g.languages = i % 3 == 0 ? "En, Fr, De, Es, It" : i % 3 == 1 ? "En" : "";
			const int cv = i % 7 == 3 ? 1 : i % 10;   // (1 and 4 have none)
			manyCover.push_back(cv);
			if (!covers[static_cast<size_t>(cv)]) {
				g.tint = ui::tintFor(g.title);
			}
			many.push_back(g);
		}
		const auto viewFrame = [&](ui::HomeLayout layout, int sel, bool strip) {
			return [&, layout, sel, strip](ImDrawList *dl, ImVec2 S) {
				ui::HomeView v = home;
				v.layout = layout;
				v.games = many;
				v.cover = [&](size_t i) { return covers[static_cast<size_t>(manyCover[i])]; };
				v.gameSel = sel;
				v.title = many[static_cast<size_t>(sel)].title;
				v.chips = { { "Europe", 0 }, { "4.2 GB", 0 }, { "2 mods on", 1 }, { "4D530039 v1", 0 } };
				v.meta = "Left off 2 hours ago. In /data/ogbox/games.";
				v.recent = { 22, 5, 61 };
				v.shelf = strip ? 1 : 0;
				v.played = [](size_t i) { return i % 5 == 2 ? std::string("3 days ago") : i % 5 == 0 ? std::string("12 Nov 2026") : std::string(); };
				v.footer = { { "X", "Continue" }, { "S", "From the start" }, { "T", "Game Details" }, { "L2 R2", "A to Z" }, { "TP", "View" },
					{ "OPT", "Settings" }, { "O", "Back" } };
				if (strip) {
					v.focusRow = 1;
					v.cardSel = 1;
				}
				const size_t cv = static_cast<size_t>(manyCover[static_cast<size_t>(sel)]);
				ui::backdrop(dl, S, { many[static_cast<size_t>(sel)].tint, blurs[cv], many[static_cast<size_t>(sel)].id });
				ui::drawHome(dl, S, v);
			};
		};
		for (int l = static_cast<int>(ui::HomeLayout::Shelves); l < static_cast<int>(ui::HomeLayout::Count); l++) {
			const ui::HomeLayout layout = static_cast<ui::HomeLayout>(l);
			frames.push_back({ std::string("home-") + ui::homeLayoutKey(layout), viewFrame(layout, 22, false) });
		}
		// the strip with the controller; a game without a cover chosen; the list's last game
		frames.push_back({ "home-grid-strip", viewFrame(ui::HomeLayout::Grid, 22, true) });
		frames.push_back({ "home-shelves-all", viewFrame(ui::HomeLayout::Shelves, 31, true) });
		frames.push_back({ "home-wall-end", viewFrame(ui::HomeLayout::Wall, 139, false) });
		frames.push_back({ "home-flow-nocover", viewFrame(ui::HomeLayout::Flow, 24, false) });
		frames.push_back({ "home-discs-nocover", viewFrame(ui::HomeLayout::Discs, 24, false) });
		frames.push_back({ "home-bookcase-end", viewFrame(ui::HomeLayout::Bookcase, 139, false) });
	}
	{
		/* 1.0.4: the loading screen in both themes; then the screens again at Larger text with High
		 * contrast (and Reduce motion: their motion at its end), at 2160 lines and at 1080 */
		const auto loadFrame = [&](const ui::LoadingView &lv) {
			return [&, lv](ImDrawList *dl, ImVec2 S) {
				ui::backdrop(dl, S, { lv.tint, lv.cover ? blurs[2] : ui::Tex{}, "loading", { 0.5f, 0.32f }, 0.8f });
				ui::drawLoading(dl, S, lv);
			};
		};
		frames.push_back({ "loading", loadFrame(load) });
		frames.push_back({ "loading-long", loadFrame(loadLong) });
		frames.push_back({ "loading-failed", loadFrame(loadFail) });
		Frame code{ "loading-code", [&](ImDrawList *dl, ImVec2 S) {
			dl->AddRectFilled(ImVec2(0, 0), S, IM_COL32(0, 0, 0, 255));
			ui::drawLoading(dl, S, load);
		} };
		code.theme = ui::Theme::Code;
		frames.push_back(code);
		frames.push_back({ "interface", [&](ImDrawList *dl, ImVec2 S) {
			ui::backdrop(dl, S, { 0, {}, "settings", { 0.2f, 0.3f }, 0.6f });
			ui::drawSettings(dl, S, inter);
		} });
		ui::Access big;
		big.text = 1.3f;
		big.contrast = true;
		big.still = true;
		const std::vector<std::string> again = { "home", "home-list", "home-shelves", "home-grid", "home-flow", "home-bookcase",
			"home-table", "home-showcase", "home-wheel", "home-wall", "home-discs", "game", "game-live", "game-states", "settings", "settings-effects", "quick-setup", "network",
			"controller",
			"keyboard", "mods", "storage", "storage-moving", "hdd", "quick", "quick-edit", "notice", "hud", "popup", "loading",
			"loading-long", "loading-failed", "loading-code", "interface", "news" };
		const size_t n = frames.size();
		for (int hd = 0; hd < 2; hd++) {
			for (size_t i = 0; i < n; i++) {
				if (std::find(again.begin(), again.end(), frames[i].name) == again.end()) {
					continue;
				}
				Frame f = frames[i];
				f.name = "a11y-" + std::string(hd ? "1080-" : "") + f.name;
				f.access = big;
				f.hd = hd != 0;
				frames.push_back(f);
			}
		}
	}

	int off = 0;
	for (const Frame &f : frames) {
		ui::setAccess(f.access);
		ui::setTheme(f.theme);
		const int fw = f.hd ? 1920 : W, fh = f.hd ? 1080 : H;
		io.DisplaySize = ImVec2(static_cast<float>(fw), static_cast<float>(fh));
		ui::setScale(static_cast<float>(fh) / 1080.0f);
		// a second of frames, so the motion settles
		for (int i = 0; i < 90; i++) {
			io.DeltaTime = 1.0f / 60.0f;
			ImGui::NewFrame();
			ui::beginFrame(static_cast<double>(i) / 60.0 + 10.0);
			ImGui::SetNextWindowPos(ImVec2(0, 0));
			ImGui::SetNextWindowSize(io.DisplaySize);
			ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
			ImGui::Begin("screen", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoSavedSettings);
			f.draw(ImGui::GetWindowDrawList(), io.DisplaySize);
			ImGui::End();
			ImGui::PopStyleVar();
			ImGui::Render();
			if (i == 89) {
				Canvas cv(fw, fh);
				render(cv, ImGui::GetDrawData());
				save(cv, out + "/" + f.name + ".ppm");
				std::printf("%s\n", f.name.c_str());
				if (const int n = offScreen(ImGui::GetDrawData(), io.Fonts->TexID, io.DisplaySize.x, io.DisplaySize.y)) {
					std::printf("FAIL: %s: words run off the screen (%d pieces)\n", f.name.c_str(), n);
					off++;
				}
			}
		}
	}
	ImGui::DestroyContext();
	std::printf("ui: %zu screens, words off the screen on %d\n", frames.size(), off);
	return off ? 1 : 0;
}
