/*
 * PS5 Vulkan Template - the title: the menu, its programs, and test runs.
 *
 * A launch by hand shows the menu (launcher.cpp) and runs the sample chosen
 * until OPTIONS is pressed, then shows the menu again. A title with one
 * program (src/samples.cpp) runs it at once instead, until it ends itself.
 *
 * A test run is a launch that finds /app0/test-run.txt, which ps5/tools/run.sh
 * writes just before it and the launch deletes:
 *
 *   frames 300                   frames each sample draws
 *   screenshot                   save each sample's last frame in /app0/screenshots/<id>.ppm
 *   samples all                  every sample linked in ("menu": the menu's; or ids;
 *                                "launcher": the menu itself, drawn for the budget)
 *
 * Each sample then runs in turn on a device of its own, and klog gets one line
 * for each ("sample <id>: ok, ..." or "sample <id>: FAILED, ...") and a summary.
 * The same lines go to /app0/test-results.txt as they happen, for a run with
 * no klog capture (ps5/tools/run.sh falls back to it).
 *
 * Copyright (C) 2026 Mihawk
 *
 * This code is licensed under the MIT license (MIT) (http://opensource.org/licenses/MIT)
 */

#include "vulkanexamplebase.h"
#include "ps5_samples.h"
#include "platform/ps5_bootlog.h"
#include "platform/ps5_relaunch.h"
#include "platform/ps5_takeover.h"
#include "ogbox_display.h"

#include <sys/stat.h>
#include <sys/syscall.h>
#include <unistd.h>

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <cstring>
#include <cstdarg>
#include <fstream>
#include <map>
#include <sstream>

#if !defined(PS5_HOST_REFERENCE)
extern "C" VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL vk_icdGetInstanceProcAddr(VkInstance instance, const char *name);
#endif

/* The title's folder: /app0 on the console, a build folder in the host reference build */
#ifndef PS5_APP_ROOT
#define PS5_APP_ROOT "/app0"
#endif

namespace {

// OGBox 0.1.3: in the title folder as it is named now (out of the sandbox it is not /app0:
// src/platform/ps5_sandbox.cpp); set by main once the boot log knows it.
std::string g_testRunPath = PS5_APP_ROOT "/test-run.txt";
std::string g_resultsPath = PS5_APP_ROOT "/test-results.txt";
std::string g_screenshotDir = PS5_APP_ROOT "/screenshots";
#define testRunPath (g_testRunPath.c_str())
#define resultsPath (g_resultsPath.c_str())
#define screenshotDir (g_screenshotDir.c_str())
FILE *results = nullptr;
// test-run.txt's "orbit <program> <degrees a second>" lines
std::map<std::string, float> orbits;

/* A test run's line: to klog, and to the results file, flushed at once so a
 * run that crashes keeps what came before. */
__attribute__((format(printf, 1, 2))) void report(const char *format, ...)
{
	char line[512];
	va_list args;
	va_start(args, format);
	vsnprintf(line, sizeof(line), format, args);
	va_end(args);
	say("%s", line);
	if (results) {
		fprintf(results, "%s\n", line);
		fflush(results);
	}
}

struct TestRun {
	uint32_t frames{ 0 };
	bool screenshot{ false };
	std::vector<std::string> samples;
};

bool readTestRun(TestRun &run)
{
	std::ifstream file(testRunPath);
	if (!file) {
		return false;
	}
	std::string line;
	while (std::getline(file, line)) {
		std::istringstream words(line);
		std::string key;
		if (!(words >> key)) {
			continue;
		}
		if (key == "frames") {
			words >> run.frames;
		} else if (key == "screenshot") {
			run.screenshot = true;
		} else if (key == "samples") {
			for (std::string id; words >> id;) {
				run.samples.push_back(id);
			}
		} else if (key == "press") {
			Ps5Press press;
			if (words >> press.program >> press.frame >> press.action) {
				ps5Presses.push_back(press);
			}
		} else if (key == "beat") {
			words >> ps5Beat;
		} else if (key == "orbit") {
			// "orbit 20" for every program, "orbit deferred 8" for one
			std::string first, second;
			words >> first;
			if (words >> second) {
				orbits[first] = std::strtof(second.c_str(), nullptr);   // (a garbled number is 0, not an exception at every start)
			} else {
				ps5Orbit = std::strtof(first.c_str(), nullptr);
			}
		} else if (key == "overlay") {
			std::string value;
			words >> value;
			ps5HideOverlay = value == "off";
		} else {
			say("test run: unknown line \"%s\"", line.c_str());
		}
	}
	file.close();
	remove(testRunPath);
	if (run.frames == 0) {
		run.frames = 300;
	}
	return true;
}

struct Result {
	bool ok{ false };
	uint32_t frames{ 0 };
	double seconds{ 0.0 };
	double steadyFps{ 0.0 };
	std::string error;
};

double now()
{
	return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

/* One sample from start to end, on an instance and a device of its own. A
 * fatal error in it (vks::tools::exitFatal) arrives here as an exception: the
 * sample is ended and the title carries on. */
Result runSample(const Ps5Sample &sample, uint32_t frameBudget, const std::string &screenshotPath,
	bool optionsEnds = true, const std::string &variant = "")
{
	Result result;
	VulkanExampleBase *example = nullptr;
	// A variant is reported, and its picture saved, under "id.variant"
	const std::string name = variant.empty() ? sample.id : std::string(sample.id) + "." + variant;
	report("sample %s: starts", name.c_str());
	const double start = now();
	try {
		example = sample.create();
		// A test run is deterministic: upstream's samples seed their random
		// generators with 0 when benchmark.active is set, and the render loop
		// steps time by 1/60 s a frame (base/vulkanexamplebase.cpp)
		example->benchmark.active = frameBudget > 0;
		example->ps5.frameBudget = frameBudget;
		example->ps5.screenshotPath = screenshotPath;
		example->ps5.optionsEnds = optionsEnds;
		example->ps5.variant = variant;
		const auto orbit = orbits.find(name);
		example->ps5.orbit = !frameBudget ? 0.0f : orbit != orbits.end() ? orbit->second : ps5Orbit;
		if (frameBudget && ps5HideOverlay && strcmp(sample.id, "imgui") != 0) {
			example->settings.overlay = false;
		}
		if (!example->initVulkan()) {
			throw std::runtime_error("initVulkan failed");
		}
		example->prepare();
		const double loopStart = now();
		example->renderLoop();
		const double end = now();
		result.frames = example->ps5.framesDrawn;
		result.seconds = end - start;
		// The frame rate once the first frames (pipeline compiles, uploads) are
		// behind it, up to the last frame (whose screenshot takes its time)
		const auto &times = example->ps5;
		if (times.halfwayTime > 0.0 && times.lastFrameTime > times.halfwayTime) {
			result.steadyFps = (frameBudget - 1 - frameBudget / 2) / (times.lastFrameTime - times.halfwayTime);
		} else if (end > loopStart) {
			result.steadyFps = result.frames / (end - loopStart);
		}
		result.ok = true;
	} catch (const std::exception &e) {
		result.error = e.what();
		result.seconds = now() - start;
	}
	if (example) {
		if (example->vulkanDevice) {
			vkDeviceWaitIdle(example->vulkanDevice->logicalDevice);
		}
		delete example;
	}
	if (result.ok) {
		report("sample %s: ok, %u frames in %.2f s, %.1f fps after the first half", name.c_str(), result.frames,
			result.seconds, result.steadyFps);
	} else {
		report("sample %s: FAILED after %.2f s: %s", name.c_str(), result.seconds, result.error.c_str());
	}
	return result;
}

/* The variants samples.cpp lists for a sample; none for most */
std::vector<std::string> variantsOf(const Ps5Sample &sample)
{
	std::vector<std::string> names;
	for (size_t i = 0; i < ps5VariantCount; i++) {
		if (strcmp(ps5Variants[i].id, sample.id) == 0) {
			std::istringstream words(ps5Variants[i].names);
			for (std::string name; words >> name;) {
				names.push_back(name);
			}
		}
	}
	return names;
}

struct Chosen {
	const Ps5Sample *sample;
	std::string variant;
	std::string name() const { return variant.empty() ? sample->id : std::string(sample->id) + "." + variant; }
};

int runTests(const TestRun &run)
{
	ps5TestRun = true;
	std::vector<Chosen> chosen;
	const bool launcher = std::find(run.samples.begin(), run.samples.end(), "launcher") != run.samples.end();
	bool start = false, themes = false;
#if defined(PS5_UI)
	start = std::find(run.samples.begin(), run.samples.end(), "start") != run.samples.end();
	themes = std::find(run.samples.begin(), run.samples.end(), "themes") != run.samples.end();
#endif
	for (const std::string &word : run.samples) {
		// "id.variant" names one variant; "all" and "menu" take every variant
		const size_t dot = word.find('.');
		const std::string id = word.substr(0, dot);
		for (size_t i = 0; i < ps5SampleCount; i++) {
			const Ps5Sample &sample = ps5Samples[i];
			if (word == "all" || (word == "menu" && sample.inMenu)) {
				const std::vector<std::string> variants = variantsOf(sample);
				if (variants.empty()) {
					chosen.push_back({ &sample, "" });
				}
				for (const std::string &variant : variants) {
					chosen.push_back({ &sample, variant });
				}
			} else if (id == sample.id) {
				chosen.push_back({ &sample, dot == std::string::npos ? "" : word.substr(dot + 1) });
			}
		}
	}
	if (chosen.empty() && !launcher && !start && !themes) {
		say("test run: no sample matches");
		return 1;
	}
	if (run.screenshot) {
		mkdir(screenshotDir, 0777);
		chmod(screenshotDir, 0777);
		// No picture of an earlier run may pass for this one's
		for (const Chosen &entry : chosen) {
			remove((std::string(screenshotDir) + "/" + entry.name() + ".ppm").c_str());
		}
	}
	results = fopen(resultsPath, "w");
	if (results) {
		chmod(resultsPath, 0666);
	}
	const size_t screens = (launcher ? 1 : 0) + (start ? 1 : 0) + (themes ? 1 : 0);
	report("test run: %zu samples, %u frames each%s", chosen.size() + screens, run.frames,
		run.screenshot ? ", a screenshot of each" : "");
	int failed = 0;
	if (launcher) {
		// The menu as a launch by hand shows it, ended by the budget instead of the pad
		report("sample launcher: starts");
		const double start = now();
		const std::string screenshot = run.screenshot ? std::string(screenshotDir) + "/launcher.ppm" : "";
		if (run.screenshot) {
			remove(screenshot.c_str());
		}
		ps5_run_launcher(-1, "", run.frames, screenshot);
		report("sample launcher: ok, %u frames in %.2f s", run.frames, now() - start);
	}
#if defined(PS5_UI)
	if (start) {
		// The start screen as a launch by hand shows it, ended by the budget
		report("sample start: starts");
		const double began = now();
		const std::string screenshot = run.screenshot ? std::string(screenshotDir) + "/start.ppm" : "";
		if (run.screenshot) {
			remove(screenshot.c_str());
		}
		ps5_run_start(0, run.frames, screenshot);
		report("sample start: ok, %u frames in %.2f s", run.frames, now() - began);
	}
	if (themes) {
		report("sample themes: starts");
		const double began = now();
		const std::string screenshot = run.screenshot ? std::string(screenshotDir) + "/themes.ppm" : "";
		if (run.screenshot) {
			remove(screenshot.c_str());
		}
		ps5_run_theme_picker(run.frames, screenshot);
		report("sample themes: ok, %u frames in %.2f s", run.frames, now() - began);
	}
#endif
	for (const Chosen &entry : chosen) {
		const std::string screenshot = run.screenshot ? std::string(screenshotDir) + "/" + entry.name() + ".ppm" : "";
		if (!runSample(*entry.sample, run.frames, screenshot, true, entry.variant).ok) {
			failed++;
		}
	}
	report("samples: %zu ok, %d failed", chosen.size() + screens - failed, failed);
	return failed ? 1 : 0;
}

/* The menu of samples, until Quit (or Back, when the start screen opened it) */
void runSamplesMenu(const char *leave)
{
	int selected = -1;
	std::string message;
	for (;;) {
		const int chosen = ps5_run_launcher(selected, message, 0, "", leave);
		if (chosen < 0) {
			return;
		}
		selected = chosen;
		const Result result = runSample(ps5Samples[chosen], 0, "");
		message = result.ok ? "" : std::string(ps5Samples[chosen].title) + " ended: " + result.error;
	}
}

void runMenu()
{
#if defined(PS5_UI)
	// With the UI module the title opens on its start screen: Samples (the menu
	// above), Designs (the kit's gallery) or Themes (the title's theme); each
	// comes back to it
	const Ps5Sample *gallery = nullptr;
	for (size_t i = 0; i < ps5SampleCount; i++) {
		if (strcmp(ps5Samples[i].id, "uikit") == 0) {
			gallery = &ps5Samples[i];
		}
	}
	if (gallery) {
		int choice = 0;
		for (;;) {
			choice = ps5_run_start(choice);
			if (choice < 0) {
				return;
			}
			if (choice == 1) {
				runSample(*gallery, 0, "");
			} else if (choice == 2) {
				ps5_run_theme_picker();
			} else {
				runSamplesMenu("Back");
			}
		}
	}
#endif
	runSamplesMenu("Quit");
}

} // namespace

// OGBox: the arguments of a relaunch (src/platform/ps5_relaunch.h): on the console argv[0] is the
// first argument passed, not a program name, and none is skipped.
extern "C" void pshakux_args_set(int argc, char **argv);

int main(int argc, char **argv)
{
	// OGBox (from Kelvin): the boot log first (ogbox-boot.log in the title folder: its header, standard error
	// a line at a time, the crash report, the heartbeat), so everything after is in it.
	// OGBox 0.0.2: a relaunch of the title (its first argument the marker, ps5_relaunch.h) goes on in
	// the session's log, one file from the PS5's menu to the title's close
	{
		bool relaunched = false;
		for (int i = 0; i < argc && argv; i++) {
			relaunched |= argv[i] && !std::strcmp(argv[i], PSHAKUX_RELAUNCHED);
		}
		pshakux_diag_continue(relaunched);
	}
	pshakux_diag_start(PS5_TITLE_NAME);
	{
		// OGBox 0.1.3: the title folder may be named otherwise than /app0 now (out of the
		// sandbox): the shaders, the assets and the test run's files are found under its name.
		const std::string dir = pshakux_title_dir();
		if (dir != PS5_APP_ROOT) {
			vks::tools::resourcePath = dir;
			g_testRunPath = dir + "/test-run.txt";
			g_resultsPath = dir + "/test-results.txt";
			g_screenshotDir = dir + "/screenshots";
			pshakux_log("title folder: %s: shaders and assets read from there", dir.c_str());
		}
	}
	// OGBox 0.1.6: the data folder is /data/ogbox now (it was /data/pshakux when the title was named
	// PSHakuX): moved once, before anything reads it (the takeover's flag files, the hard disk,
	// the caches, props.txt). An existing /data/ogbox is never touched or merged.
	{
		struct stat old_st, new_st;
		const bool have_old = stat("/data/pshakux", &old_st) == 0 && S_ISDIR(old_st.st_mode);
		const bool have_new = stat("/data/ogbox", &new_st) == 0;
		if (have_old && !have_new) {
			if (rename("/data/pshakux", "/data/ogbox") == 0) {
				pshakux_log("data folder: /data/pshakux renamed to /data/ogbox (the title's old name)");
			} else {
				pshakux_log("data folder: renaming /data/pshakux to /data/ogbox failed: %s; /data/ogbox is used, "
					"move the old folder's files yourself", std::strerror(errno));
			}
		} else if (have_old) {
			pshakux_log("data folder: /data/ogbox is used; /data/pshakux is there too and left as it is");
		}
	}
	pshakux_args_set(argc, argv);
	// OGBox 0.1.4: 0x80000000-0x80200000 from the title's libc.prx (src/platform/ps5_takeover.h),
	// before the title starts threads of its own; the core maps the guest's window there later.
	pshakux_takeover_prepare();
	// OGBox 0.0.2: the open-file limit as high as the console lets it be (a game's emulated hard
	// disk keeps host files open: Chaos Theory has some 300 open in a level), said either way
	{
		struct { long long cur, max; } lim{};
		if (syscall(SYS_getrlimit, 8 /* RLIMIT_NOFILE */, &lim) == 0) {
			const long long was = lim.cur;
			if (lim.cur < lim.max) {
				lim.cur = lim.max;
				syscall(SYS_setrlimit, 8, &lim);
				syscall(SYS_getrlimit, 8, &lim);
			}
			pshakux_log("files: open-file limit %lld (was %lld, the most %lld)", lim.cur, was, lim.max);
		} else {
			pshakux_log("files: the open-file limit is the console's own (%s to ask it); hakuX shares a "
				"file's descriptor between its handles", std::strerror(errno));
		}
	}
	platform_init(PS5_TITLE_NAME);
	pshakux_place_again();   // 1.1.8: libc.prx where the Xbox needs its memory: other addresses
	ogbox::configureDisplay();   // 0.0.7: 120 Hz / variable refresh, before the display opens
	// The samples report on std::cout and std::cerr: both reach klog
	std::cout.rdbuf(std::cerr.rdbuf());
	pad_open();
#if defined(PS5_HOST_REFERENCE)
	// The PC's Vulkan loader
	if (volkInitialize() != VK_SUCCESS) {
		say("no Vulkan loader");
		return 1;
	}
#else
	// Vulkan's commands come from the RADV linked into the title, through volk
	volkInitializeCustom(vk_icdGetInstanceProcAddr);
#endif

	int status = 0;
	TestRun run;
	if (readTestRun(run)) {
		status = runTests(run);
	} else if (ps5SampleCount == 1) {
		// A title with one program: no menu, and the title ends with the program
		status = runSample(ps5Samples[0], 0, "", false).ok ? 0 : 1;
	} else {
		runMenu();
	}
	pshakux_diag_session_end(status);
	if (results) {
		report("ends: status %d", status);
		fclose(results);
	} else {
		say("ends: status %d", status);
	}
	pshakux_diag_drain();
	return status;
}
