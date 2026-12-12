/*
 * PS5 Vulkan Template - the console: klog, the splash, the pad, sound, time, the exit.
 *
 * Copyright (C) 2026 Mihawk
 *
 * This code is licensed under the MIT license (MIT) (http://opensource.org/licenses/MIT)
 *
 * Every console call here is one PS5_vkQuake, PS5_RetroArch or PS5_Vulkan's
 * smoke test runs with; no SDK header declares them.
 */
#include "platform.h"
#include "platform/ps5_takeover.h"
#include "platform/ps5_priority.h"

#include <ps5platform/klog.h>

#include <pthread.h>
#include <stdarg.h>
#include <stdatomic.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

int sceSystemServiceHideSplashScreen(void);
int sceSystemServiceLoadExec(const char *path, const char *const *argv);
int sceUserServiceInitialize(const void *params);
int sceUserServiceGetInitialUser(int32_t *user_id);
/* The signed-in users, at most four; unused entries are -1. */
struct user_list {
   int32_t user_id[4];
};
int sceUserServiceGetLoginUserIdList(struct user_list *list);
int scePadInit(void);
int scePadOpen(int32_t user_id, int32_t port_type, int32_t index, const void *params);
int scePadGetHandle(int32_t user_id, int32_t port_type, int32_t index);
int scePadRead(int32_t handle, void *samples, int32_t capacity);
int scePadClose(int32_t handle);
int scePadSetVibrationMode(int32_t handle, int32_t mode);
int scePadSetVibration(int32_t handle, const void *vibration);
int scePadSetLightBar(int32_t handle, const void *color);
int sceAudioOutInit(void);
int sceAudioOutOpen(int32_t user, int32_t type, int32_t index, uint32_t grain, uint32_t rate,
                    uint32_t format);
int sceAudioOutOutput(int32_t port, const void *samples);
int sceAudioOutClose(int32_t port);
int sceKernelUsleep(uint32_t microseconds);
/* libSceAudioIn: no import library in the SDK (ps5/tools/link-title.sh links audio_in_link_stub.c) */
int32_t sceAudioInOpen(int32_t user, uint32_t type, uint32_t index, uint32_t len, uint32_t freq, uint32_t param);
int32_t sceAudioInInput(int32_t handle, void *dest);
int32_t sceAudioInClose(int32_t handle);

/* OGBox (from Kelvin): when the boot log has taken standard error (ps5/src/platform/ps5_bootlog.cpp), its
 * watcher copies it on to klog, and the SDK's capture would take it back from the boot log. */
int pshakux_diag_owns_stderr(void) __attribute__((weak));

void
platform_init(const char *title_name)
{
   static char prefix[64];
   snprintf(prefix, sizeof(prefix), "[%s] ", title_name);
   if (pshakux_diag_owns_stderr && pshakux_diag_owns_stderr()) {
      say("starts (standard error to the boot log, which copies it on to klog)");
   } else {
      const int captured = ps5_klog_capture_stderr(prefix);
      say("starts (standard error to klog: %s)", captured == 0 ? "yes" : "no");
   }
   /* The shell's splash covers the title's frames until it is dismissed. */
   say("splash dismissed: %d", sceSystemServiceHideSplashScreen());
}

/* OGBox (from Kelvin): with the boot log, a line goes there and to klog at once (ps5/src/platform/ps5_bootlog.cpp). */
void pshakux_log(const char *format, ...) __attribute__((weak, format(printf, 1, 2)));

void
say(const char *format, ...)
{
   va_list args;
   va_start(args, format);
   if (pshakux_log && pshakux_diag_owns_stderr && pshakux_diag_owns_stderr()) {
      char line[1024];
      vsnprintf(line, sizeof(line), format, args);
      va_end(args);
      pshakux_log("%s", line);
      return;
   }
   vfprintf(stderr, format, args);
   va_end(args);
   fputc('\n', stderr);
   fflush(stderr);
}

double
now_seconds(void)
{
   struct timespec t;
   clock_gettime(CLOCK_MONOTONIC, &t);
   return (double)t.tv_sec + (double)t.tv_nsec / 1e9;
}

/* The title ends by asking the shell to close it. exit() and returning from
 * _start both kill it, and the console then reports a crash over a run that
 * worked. The CRT calls this after main returns; the shell closes the title
 * asynchronously, so it must wait and never return. */
void
catchReturnFromMain(int status)
{
   say("exit status %d: asking the shell to close the title", status);
   /* OGBox 0.1.4: libc.prx's old entries made safe again (ps5_takeover.h) */
   pshakux_takeover_before_exit("the shell exit");
   fflush(NULL);
   (void)sceSystemServiceLoadExec("exit", NULL);
   for (;;)
      sceKernelUsleep(100000);
}

/* ----------------------------------------------------------------- the pad */

/* One sample as the console writes it: 120 bytes, the layout PS5_vkQuake and
 * ProsperoLight read. */
struct pad_sample {
   uint32_t buttons;
   uint8_t left_x, left_y, right_x, right_y, l2, r2;
   uint8_t padding[2];
   float orientation[4];
   float acceleration[3];
   float angular_velocity[3];
   uint8_t touch_count;   /* OGBox 0.1.53: the touch pad's fingers (Crux2's layout) */
   uint8_t touch_reserved[3];
   uint32_t touch_reserved2;
   struct {
      uint16_t x, y;      /* x 0..1919 */
      uint8_t id;
      uint8_t reserved[3];
   } touch[2];
   int32_t connected;
   uint64_t timestamp_us;
   uint8_t extension[16];
   uint8_t connected_count;
   uint8_t remaining[15];
};
_Static_assert(sizeof(struct pad_sample) == 120, "the console's pad samples are 120 bytes");
_Static_assert(offsetof(struct pad_sample, connected) == 0x4c, "connection state sits at 0x4c");
_Static_assert(offsetof(struct pad_sample, touch_count) == 52, "the touch data sits at 52");
_Static_assert(offsetof(struct pad_sample, timestamp_us) == 0x50, "the timestamp sits at 0x50");

/* The two-motor rumble, as PS5_vkQuake and ProsperoLight drive it (the other
 * mode is the DualSense's haptics). */
#define PAD_VIBRATION_COMPATIBLE 2

/* A player: a signed-in user's controller, PS5_ProsperoEden's way. The console
 * pairs each controller with a user, and scePadOpen opens a user's. Player 0 is
 * the user who started the title and stays theirs; about once a second
 * pad_poll reads the signed-in users again, a new user's controller takes the
 * first free player, and a player is let go when their user signs out. */
struct pad_player_state {
   int32_t user;
   int32_t handle;
   bool connected;
   struct pad_sample last;
   struct pad_reading taken[64];
   int taken_count;
};

static struct pad_player_state pad_states[PAD_PLAYERS];
static bool pad_service;
static double pad_next_scan;
/* A user whose controller would not open, said once rather than every scan. */
static int32_t pad_unopened = -1;
#define PAD_SCAN_SECONDS 1.0

/* A player's state while they have a controller, else NULL (and always NULL
 * before pad_open has set the players up). */
static struct pad_player_state *
pad_state(int player)
{
   if (!pad_service || player < 0 || player >= PAD_PLAYERS || pad_states[player].handle < 0)
      return NULL;
   return &pad_states[player];
}

static void
pad_rest(struct pad_player_state *state)
{
   memset(state, 0, sizeof(*state));
   state->user = state->handle = -1;
   state->last.left_x = state->last.left_y = state->last.right_x = state->last.right_y = 128;
}

static bool
pad_player_open(int player, int32_t user, int attempts)
{
   struct pad_player_state *state = &pad_states[player];
   pad_rest(state);
   /* A title can start before the pad service has published the device. */
   int32_t handle = -1;
   for (int attempt = 0; attempt < attempts && handle < 0; attempt++) {
      handle = scePadOpen(user, 0, 0, NULL);
      if (handle < 0 && attempt + 1 < attempts)
         sceKernelUsleep(100000);
   }
   /* A handle this process already holds for the user is reused. */
   if (handle < 0)
      handle = scePadGetHandle(user, 0, 0);
   if (handle < 0) {
      if (user != pad_unopened)
         say("pad: scePadOpen failed for user %d (player %d)", (int)user, player);
      pad_unopened = user;
      return false;
   }
   state->user = user;
   state->handle = handle;
   say("pad: player %d opened for user %d, rumble mode %d", player, (int)user,
       scePadSetVibrationMode(handle, PAD_VIBRATION_COMPATIBLE));
   return true;
}

static void
pad_player_close(int player, const char *why)
{
   struct pad_player_state *state = &pad_states[player];
   if (state->handle < 0)
      return;
   say("pad: player %d let go (user %d %s), close %d", player, (int)state->user, why,
       scePadClose(state->handle));
   pad_rest(state);
}

/* The signed-in users again: player 0 stays; a player whose user signed out is
 * let go; a new user's controller takes the first free player. */
static void
pad_scan(void)
{
   struct user_list list = {{-1, -1, -1, -1}};
   if (sceUserServiceGetLoginUserIdList(&list) < 0)
      return;
   for (int player = 1; player < PAD_PLAYERS; player++) {
      if (pad_states[player].handle < 0)
         continue;
      bool signed_in = false;
      for (int i = 0; i < 4; i++)
         signed_in |= list.user_id[i] >= 0 && list.user_id[i] == pad_states[player].user;
      if (!signed_in)
         pad_player_close(player, "signed out");
   }
   for (int i = 0; i < 4; i++) {
      const int32_t user = list.user_id[i];
      bool known = user < 0;
      for (int player = 0; player < PAD_PLAYERS && !known; player++)
         known = pad_states[player].handle >= 0 && pad_states[player].user == user;
      for (int player = 0; player < PAD_PLAYERS && !known; player++) {
         if (pad_states[player].handle < 0) {
            (void)pad_player_open(player, user, 1);
            break;
         }
      }
   }
}

bool
pad_open(void)
{
   for (int player = 0; player < PAD_PLAYERS; player++)
      pad_rest(&pad_states[player]);
   (void)sceUserServiceInitialize(NULL);
   int32_t user = -1;
   if (sceUserServiceGetInitialUser(&user) < 0 || scePadInit() < 0) {
      say("pad: no user or no pad service");
      return false;
   }
   pad_service = true;
   const bool opened = pad_player_open(0, user, 10);
   pad_scan();
   pad_next_scan = now_seconds() + PAD_SCAN_SECONDS;
   return opened;
}

static float
stick(uint8_t value)
{
   const float v = ((float)value - 128.0f) / 127.0f;
   const float dead = 0.12f;
   if (v > -dead && v < dead)
      return 0.0f;
   return v > 0 ? (v - dead) / (1.0f - dead) : (v + dead) / (1.0f - dead);
}

static void
pad_fill(const struct pad_player_state *state, struct pad *pad)
{
   const uint32_t before = pad->held;
   pad->held = state->handle >= 0 ? state->last.buttons : 0;
   pad->pressed = pad->held & ~before;
   pad->left_x = stick(state->last.left_x);
   pad->left_y = stick(state->last.left_y);
   pad->right_x = stick(state->last.right_x);
   pad->right_y = stick(state->last.right_y);
   pad->l2 = state->last.l2 / 255.0f;
   pad->r2 = state->last.r2 / 255.0f;
   pad->touch_x = state->last.touch_count > 0 && state->last.touch_count <= 2 ? state->last.touch[0].x : -1;
}

void
pad_poll(struct pad *pad)
{
   if (pad_service && now_seconds() >= pad_next_scan) {
      pad_scan();
      pad_next_scan = now_seconds() + PAD_SCAN_SECONDS;
   }
   static struct pad_sample samples[64];
   for (int player = 0; player < PAD_PLAYERS; player++) {
      struct pad_player_state *state = pad_state(player);
      if (state == NULL)
         continue;
      state->taken_count = 0;
      const int count = scePadRead(state->handle, samples, 64);
      if (count < 0)
         state->connected = false;
      for (int i = 0; i < count && i < 64; i++) {
         const struct pad_sample *s = &samples[i];
         state->taken[state->taken_count++] = (struct pad_reading){
            s->buttons, s->left_x, s->left_y, s->right_x, s->right_y, s->l2, s->r2,
            s->connected != 0, s->timestamp_us,
            (int16_t)(s->touch_count > 0 && s->touch_count <= 2 ? s->touch[0].x : -1)};
         state->connected = s->connected != 0;
         if (s->connected && !(s->buttons & PAD_INTERCEPTED))
            state->last = *s;
      }
      /* OGBox: a controller that went away (a failed read, or samples saying so) lets go of its
       * buttons and sticks: its last sample stayed held in the menus until it came back */
      if (!state->connected) {
         memset(&state->last, 0, sizeof(state->last));
         state->last.left_x = state->last.left_y = state->last.right_x = state->last.right_y = 128;
      }
   }
   (void)pad_player(0, pad);
}

uint32_t
pad_players(void)
{
   uint32_t players = 0;
   for (int player = 0; player < PAD_PLAYERS; player++) {
      const struct pad_player_state *state = pad_state(player);
      if (state != NULL && state->connected)
         players |= 1u << player;
   }
   return players;
}

bool
pad_player(int player, struct pad *pad)
{
   const struct pad_player_state *state = pad_state(player);
   if (state == NULL) {
      struct pad_player_state rest;
      pad_rest(&rest);
      pad_fill(&rest, pad);
      return false;
   }
   pad_fill(state, pad);
   return true;
}

int
pad_player_readings(int player, const struct pad_reading **readings)
{
   const struct pad_player_state *state = pad_state(player);
   *readings = state != NULL ? state->taken : NULL;
   return state != NULL ? state->taken_count : 0;
}

int
pad_readings(const struct pad_reading **readings)
{
   return pad_player_readings(0, readings);
}

void
pad_player_vibrate(int player, float large, float small)
{
   const struct pad_player_state *state = pad_state(player);
   if (state == NULL)
      return;
   const float l = large < 0.0f ? 0.0f : large > 1.0f ? 1.0f : large;
   const float s = small < 0.0f ? 0.0f : small > 1.0f ? 1.0f : small;
   const uint8_t motors[2] = {(uint8_t)(l * 255.0f), (uint8_t)(s * 255.0f)};
   (void)scePadSetVibration(state->handle, motors);
}

void
pad_vibrate(float large, float small)
{
   pad_player_vibrate(0, large, small);
}

void
pad_player_light_bar(int player, uint8_t r, uint8_t g, uint8_t b)
{
   const struct pad_player_state *state = pad_state(player);
   if (state == NULL)
      return;
   const uint8_t color[4] = {r, g, b, 0};
   (void)scePadSetLightBar(state->handle, color);
}

void
pad_light_bar(uint8_t r, uint8_t g, uint8_t b)
{
   pad_player_light_bar(0, r, g, b);
}

/* --------------------------------------------------------------- the sound */

#define AUDIO_GRAIN 256
#define AUDIO_ALREADY_INITIALISED ((int)0x8026000e)

static int32_t audio_port = -1;
static pthread_t audio_thread;
static atomic_bool audio_running;
static audio_fill_fn audio_fill;
static void *audio_user;

static void *
audio_main(void *unused)
{
   (void)unused;
   static int16_t grain[AUDIO_GRAIN * 2] __attribute__((aligned(64)));
   unsigned errors = 0;
   while (atomic_load(&audio_running)) {
      audio_fill(grain, AUDIO_GRAIN, audio_user);
      /* Blocks for one grain: this is what paces the thread. An output that
       * stops taking grains is said once, not left to stall the program. */
      if (sceAudioOutOutput(audio_port, grain) < 0) {
         if (errors++ == 0)
            say("audio: sceAudioOutOutput failed");
         sceKernelUsleep(5000);
      }
   }
   (void)sceAudioOutOutput(audio_port, NULL); /* drain the grain still queued */
   return NULL;
}

bool
audio_start(audio_fill_fn fill, void *user)
{
   if (audio_port >= 0 || fill == NULL)
      return false;
   const int init = sceAudioOutInit();
   if (init < 0 && init != AUDIO_ALREADY_INITIALISED) {
      say("audio: sceAudioOutInit 0x%08x", (unsigned)init);
      return false;
   }
   /* The system user's main port: 256 frames, 48 kHz, 16-bit stereo. */
   audio_port = sceAudioOutOpen(0xff, 0, 0, AUDIO_GRAIN, 48000, 1);
   if (audio_port < 0) {
      say("audio: sceAudioOutOpen 0x%08x", (unsigned)audio_port);
      audio_port = -1;
      return false;
   }
   audio_fill = fill;
   audio_user = user;
   atomic_store(&audio_running, true);
   if (pthread_create(&audio_thread, NULL, audio_main, NULL) != 0) {
      say("audio: no thread");
      atomic_store(&audio_running, false);
      (void)sceAudioOutClose(audio_port);
      audio_port = -1;
      return false;
   }
   say("audio: 48 kHz stereo on port %d", (int)audio_port);
   return true;
}

void
audio_stop(void)
{
   if (audio_port < 0)
      return;
   atomic_store(&audio_running, false);
   pthread_join(audio_thread, NULL);
   (void)sceAudioOutClose(audio_port);
   audio_port = -1;
}

/* ---------------------------------------------------------- the microphones */

/* A player's microphone: their user's audio input (libSceAudioIn), type 0
 * "voice chat", 16 kHz 16-bit mono, blocks of 256 samples, the call
 * PSFlycast's microphone (shell/ps5/ps5_audio.cpp) makes, after a PS5
 * title's audio test (TokenStation5's voice.cpp) recorded the DualSense's
 * microphone with it; then type 1 (general) and 5 (voice recognition), its
 * order. sceAudioInInput blocks until a block is in (16 ms), which paces the
 * thread. What the microphone hears is said every 10 s. */
#define MIC_RATE 16000
#define MIC_BLOCK 256

static struct mic_player {
   pthread_t thread;
   atomic_bool wanted, running;
} mic_players[PAD_PLAYERS];
static mic_fn mic_give;
static void *mic_user;

static void *
mic_main(void *arg)
{
   const int player = (int)(intptr_t)arg;
   struct mic_player *m = &mic_players[player];
   pshakux_priority_set(PSHAKUX_ROLE_SOUND);
   static const uint32_t types[] = {0, 1, 5};
   int16_t block[MIC_BLOCK] __attribute__((aligned(64)));
   int32_t handle = -1, user = -1;
   unsigned failures = 0, heard = 0;
   int peak = 0;
   double squares = 0;
   while (atomic_load(&m->wanted)) {
      if (handle < 0) {
         const struct pad_player_state *st = pad_state(player);
         user = st ? st->user : -1;
         if (user < 0) {
            sceKernelUsleep(500000);
            continue;
         }
         for (unsigned i = 0; i < sizeof(types) / sizeof(types[0]) && handle < 0; i++) {
            handle = sceAudioInOpen(user, types[i], 0, MIC_BLOCK, MIC_RATE, 0);
            if (failures < 6 || handle >= 0)
               say("microphone: player %d (user %d), type %u, 16 kHz: %s 0x%08x", player + 1, (int)user,
                   (unsigned)types[i], handle >= 0 ? "open" : "refused", (unsigned)handle);
         }
         if (handle < 0) {
            failures++;
            sceKernelUsleep(3000000);   /* tried again in a while */
            continue;
         }
      }
      const int32_t rc = sceAudioInInput(handle, block);
      if (rc < 0) {
         say("microphone: player %d: sceAudioInInput 0x%08x", player + 1, (unsigned)rc);
         (void)sceAudioInClose(handle);
         handle = -1;
         sceKernelUsleep(1000000);
         continue;
      }
      for (int i = 0; i < MIC_BLOCK; i++) {
         const int v = block[i] < 0 ? -block[i] : block[i];
         peak = v > peak ? v : peak;
         squares += (double)block[i] * block[i];
      }
      heard += MIC_BLOCK;
      if (heard >= MIC_RATE * 10) {
         double rms = squares / heard, x = rms > 1 ? rms : 1;
         for (int i = 0; i < 20; i++)
            x = 0.5 * (x + rms / x);   /* its square root, without libm */
         say("microphone: player %d heard 10 s, loudest %d, average %d (of 32767)", player + 1, peak, (int)x);
         heard = 0;
         peak = 0;
         squares = 0;
      }
      if (mic_give)
         mic_give(player, block, MIC_BLOCK, MIC_RATE, mic_user);
   }
   if (handle >= 0) {
      (void)sceAudioInClose(handle);
      say("microphone: player %d closed", player + 1);
   }
   atomic_store(&m->running, false);
   return NULL;
}

void
mic_set(uint32_t players, mic_fn fn, void *user)
{
   mic_give = fn;
   mic_user = user;
   for (int p = 0; p < PAD_PLAYERS; p++) {
      struct mic_player *m = &mic_players[p];
      const bool want = (players >> p) & 1;
      atomic_store(&m->wanted, want);
      if (!want || atomic_load(&m->running))
         continue;
      if (m->thread) {
         pthread_join(m->thread, NULL);   /* a thread told to stop that has */
         m->thread = 0;
      }
      atomic_store(&m->running, true);
      if (pthread_create(&m->thread, NULL, mic_main, (void *)(intptr_t)p) != 0) {
         say("microphone: player %d: no thread", p + 1);
         atomic_store(&m->running, false);
         m->thread = 0;
      }
   }
}

/* ------------------------------------------------------- the pad speakers */

/* OGBox 1.1.3: a player's controller speaker: their user's sceAudioOut port of type 4 (the pad
 * speaker), 48 kHz, 256 samples a grain, 16-bit mono (format 0), else stereo (format 1) with the
 * sample twice. sceAudioOutOutput blocks while the grain before plays, which paces the thread. A
 * refused port is tried again every 3 s, said the first few times; state hears each open and
 * close, so the caller can play the sound elsewhere meanwhile. */
#define SPK_GRAIN 256

static struct spk_player {
   pthread_t thread;
   atomic_bool wanted, running;
} spk_players[PAD_PLAYERS];
static padspk_fn spk_take;
static padspk_state_fn spk_state;
static void *spk_user;

static void *
spk_main(void *arg)
{
   const int player = (int)(intptr_t)arg;
   struct spk_player *m = &spk_players[player];
   pshakux_priority_set(PSHAKUX_ROLE_SOUND);
   int16_t mono[SPK_GRAIN] __attribute__((aligned(64)));
   int16_t stereo[SPK_GRAIN * 2] __attribute__((aligned(64)));
   int32_t port = -1;
   bool is_stereo = false;
   unsigned failures = 0;
   while (atomic_load(&m->wanted)) {
      if (port < 0) {
         const struct pad_player_state *st = pad_state(player);
         const int32_t user = st ? st->user : -1;
         if (user < 0) {
            sceKernelUsleep(500000);
            continue;
         }
         static const uint32_t formats[] = {0, 1};   /* mono, stereo */
         for (unsigned i = 0; i < 2 && port < 0; i++) {
            port = sceAudioOutOpen(user, 4, 0, SPK_GRAIN, 48000, formats[i]);
            is_stereo = formats[i] == 1;
            if (failures < 4 || port >= 0)
               say("controller speaker: player %d (user %d), %s: %s 0x%08x", player + 1, (int)user,
                   formats[i] ? "stereo" : "mono", port >= 0 ? "open" : "refused", (unsigned)port);
         }
         if (port < 0) {
            failures++;
            sceKernelUsleep(3000000);
            continue;
         }
         if (spk_state)
            spk_state(player, true, spk_user);
      }
      memset(mono, 0, sizeof(mono));
      if (spk_take)
         spk_take(player, mono, SPK_GRAIN, spk_user);
      const void *out = mono;
      if (is_stereo) {
         for (int i = 0; i < SPK_GRAIN; i++)
            stereo[2 * i] = stereo[2 * i + 1] = mono[i];
         out = stereo;
      }
      const int rc = sceAudioOutOutput(port, out);
      if (rc < 0) {
         say("controller speaker: player %d: sceAudioOutOutput 0x%08x", player + 1, (unsigned)rc);
         (void)sceAudioOutClose(port);
         port = -1;
         if (spk_state)
            spk_state(player, false, spk_user);
         sceKernelUsleep(1000000);
      }
   }
   if (port >= 0) {
      (void)sceAudioOutClose(port);
      if (spk_state)
         spk_state(player, false, spk_user);
      say("controller speaker: player %d closed", player + 1);
   }
   atomic_store(&m->running, false);
   return NULL;
}

void
padspk_set(uint32_t players, padspk_fn fn, padspk_state_fn state, void *user)
{
   spk_take = fn;
   spk_state = state;
   spk_user = user;
   for (int p = 0; p < PAD_PLAYERS; p++) {
      struct spk_player *m = &spk_players[p];
      const bool want = (players >> p) & 1;
      atomic_store(&m->wanted, want);
      if (!want || atomic_load(&m->running))
         continue;
      if (m->thread) {
         pthread_join(m->thread, NULL);
         m->thread = 0;
      }
      atomic_store(&m->running, true);
      if (pthread_create(&m->thread, NULL, spk_main, (void *)(intptr_t)p) != 0) {
         say("controller speaker: player %d: no thread", p + 1);
         atomic_store(&m->running, false);
         m->thread = 0;
      }
   }
}
