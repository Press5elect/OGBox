# OGBox - hakuX for PS5. Copyright (C) 2026 Press5elect. SPDX-License-Identifier: GPL-3.0-or-later.
# Additional terms (GPL-3.0 section 7(b)): keep the attribution "OGBox by Press5elect"; see NOTICE.
# The startup video (ps5/art/intro, README.md there): the sound, the same for every camera path. Dark and low: a sub
# drone, rumble, metal groans, radio static and distant garbled transmissions with their beeps, a boom at the flare,
# one deep hit at the logo. No notes, no chords. Everything is synthesized here (no recordings); timed to main.js's
# timeline (T).   python3 audio.py ../intro.wav
import sys, wave
import numpy as np

SR = 48000; DUR = 8.0; N = int(SR * DUR)
T = dict(orb=0.5, wake=1.2, flare=5.3, logo=6.0, fade=7.4, end=8.0)
rng = np.random.default_rng(1969)
t = np.arange(N) / SR
L = np.zeros(N); R = np.zeros(N); REV = np.zeros(N)

def sm(a, b, x): x = np.clip((x - a) / (b - a), 0, 1); return x * x * (3 - 2 * x)
def tt(d): return np.arange(int(d * SR)) / SR
def band(x, lo, hi, order=4):
    X = np.fft.rfft(x); f = np.fft.rfftfreq(len(x), 1 / SR)
    X *= 1 / np.sqrt(1 + (lo / np.maximum(f, 1e-3)) ** (2 * order)) / np.sqrt(1 + (f / hi) ** (2 * order))
    return np.fft.irfft(X, len(x))
def norm(x): return x / (np.abs(x).max() + 1e-9)
def add(sig, t0, pan=0.0, gain=1.0, send=0.0):
    i = int(t0 * SR)
    if i >= N: return
    n = min(len(sig), N - i); s = sig[:n] * gain
    gl, gr = np.cos((pan + 1) * np.pi / 4), np.sin((pan + 1) * np.pi / 4)
    L[i:i + n] += s * gl; R[i:i + n] += s * gr; REV[i:i + n] += s * send

live = 1 - sm(T['flare'] + 0.2, T['logo'] + 0.3, t)          # the chamber's sound ends in the flare
build = sm(0.0, T['flare'], t)

# ---- 1 the sub drone: two tones a fraction of a hertz apart beating slowly, sinking a little as it grows
f0 = 34 - 4 * build
ph = 2 * np.pi * np.cumsum(f0) / SR
drone = np.sin(ph) + 0.8 * np.sin(ph * 1.013 + 1) + 0.9 * np.tanh(3 * np.sin(ph * 2.004)) + 0.5 * np.tanh(4 * np.sin(ph * 3.01 + 2))
add(drone * sm(0.0, 2.0, t) * (0.5 + 0.5 * build) * live, 0, 0, 0.20)

# ---- 2 rumble: brown noise under 90 Hz, heaving
rum = norm(band(np.cumsum(rng.standard_normal(N)), 25, 220, 2))
add(rum * (0.6 + 0.4 * np.sin(2 * np.pi * 0.31 * t + 1)) * sm(0, 1.5, t) * live, 0, -0.2, 0.30)
rum2 = norm(band(np.cumsum(rng.standard_normal(N)), 25, 220, 2))
add(rum2 * (0.6 + 0.4 * np.sin(2 * np.pi * 0.27 * t)) * sm(0, 1.5, t) * live, 0, 0.2, 0.30)

# ---- 3 metal groans: narrow bands of noise at unrelated low pitches, each swelling and sliding down
for (t0, d, f, pan) in [(0.9, 2.6, 71, -0.6), (2.2, 2.8, 113, 0.6), (3.3, 2.3, 87, -0.3), (4.1, 1.6, 139, 0.4)]:
    dd = tt(d); x = rng.standard_normal(len(dd))
    car = np.sin(2 * np.pi * np.cumsum(f * (1 - 0.12 * dd / d)) / SR)
    g = norm(band(x, 0.3, 6)) * car * np.sin(np.pi * dd / d) ** 2      # slow random amplitude on a sliding tone
    add(norm(g), t0, pan, 0.42, send=0.7)
    add(norm(band(x, 0.3, 6)) * np.sin(2 * np.pi * np.cumsum(2.76 * f * (1 - 0.12 * dd / d)) / SR) * np.sin(np.pi * dd / d) ** 2, t0, pan, 0.10, send=0.8)

# ---- 4 the radio: a bed of static, pops, and two distant transmissions
static = norm(band(rng.standard_normal(N), 500, 3200)) * (0.7 + 0.3 * norm(band(rng.standard_normal(N), 0.5, 9)))
add(static * sm(0.2, 1.2, t) * live, 0, 0.5, 0.05, send=0.3)
for _ in range(26):
    dd = tt(0.004); add(rng.standard_normal(len(dd)) * np.exp(-dd / 0.0008), rng.uniform(0.4, T['flare']), rng.uniform(-0.8, 0.8), rng.uniform(0.02, 0.07), send=0.4)
def beep(f, d=0.25):
    dd = tt(d); return np.sin(2 * np.pi * f * dd) * np.minimum(dd / 0.004, 1) * np.minimum((d - dd) / 0.004, 1)
def voice(d, pitch):
    """An unintelligible voice on a narrow radio channel: a buzzing source, three wandering resonances, syllables."""
    dd = tt(d); n = len(dd)
    wander = lambda lo, hi, rate: lo + (hi - lo) * (0.5 + 0.5 * norm(band(rng.standard_normal(n), 0.2, rate)))
    f = pitch * (0.85 + 0.3 * (0.5 + 0.5 * norm(band(rng.standard_normal(n), 0.2, 3)))) ; phs = 2 * np.pi * np.cumsum(f) / SR
    F = [wander(300, 800, 5), wander(900, 2100, 5), wander(2200, 2900, 3)]
    y = np.zeros(n)
    for k in range(1, 28):
        fk = f * k; a = sum(np.exp(-((fk - Fi) / bw) ** 2) for Fi, bw in zip(F, (110, 160, 220)))
        y += a * np.sin(k * phs) / np.sqrt(k)
    syl = np.clip(norm(band(rng.standard_normal(n), 1.5, 5.5)) * 2.2 + 0.25, 0, 1)        # syllables and gaps
    y = norm(y) * syl + rng.standard_normal(n) * 0.10                                       # with the channel's hiss
    y = np.tanh(band(y, 450, 2600, 3) / np.abs(y).max() * 2)                                # narrow band, overdriven
    return norm(y) * np.minimum(dd / 0.01, 1) * np.minimum((d - dd) / 0.01, 1)
for (t0, d, pitch, pan, g) in [(T['wake'] + 0.05, 1.25, 105, -0.55, 0.075), (3.35, 1.1, 128, 0.6, 0.068)]:
    add(beep(2525), t0, pan, g * 0.55, send=0.5)                                            # the tone that opens a transmission
    add(voice(d, pitch), t0 + 0.27, pan, g, send=1.4)
    add(beep(2475), t0 + 0.29 + d, pan, g * 0.55, send=0.5)                                 # and the one that closes it
# a third one starts and is cut off by the flare
add(beep(2525), T['flare'] - 0.62, 0.1, 0.045, send=0.5)
add(voice(0.34, 96), T['flare'] - 0.35, 0.1, 0.08, send=0.6)

# ---- 5 the orb: slow low pulses, like something large breathing (in step with its glow, sin(4t))
pulse = np.tanh(2.5 * np.sin(2 * np.pi * 52 * t)) * np.clip(np.sin(4.0 * t), 0, 1) ** 4
add(pulse * sm(T['wake'], T['wake'] + 1.2, t) * (1 - sm(T['flare'] - 0.1, T['flare'] + 0.2, t)), 0, 0, 0.26, send=0.25)

# ---- 6 into the flare: the rumble rises and the pitch sinks under it
dd = tt(1.5); u = dd / 1.5
swell = norm(band(np.cumsum(rng.standard_normal(len(dd))), 25, 240)) * u ** 2.5
sink = np.sin(2 * np.pi * np.cumsum(90 - 50 * u) / SR) * u ** 2
add(swell, T['flare'] - 1.25, 0, 0.55, send=0.3); add(sink, T['flare'] - 1.25, 0, 0.28)

# ---- 7 the flare: a boom that falls away below hearing, and the radio blown out into static
tb = T['flare'] + 0.25; dd = tt(3.0)
boom = np.sin(2 * np.pi * np.cumsum(24 + 60 * np.exp(-dd / 0.12)) / SR) * np.exp(-dd / 0.75) * np.minimum(dd / 0.004, 1)
add(boom, tb, 0, 0.5, send=0.35)
add(norm(band(np.cumsum(rng.standard_normal(len(dd))), 60, 400, 2)) * np.exp(-dd / 0.5), tb, 0, 0.45, send=0.5)
crack = norm(band(rng.standard_normal(len(dd)), 300, 5000)) * np.exp(-dd / 0.22)
add(crack, tb, 0, 0.32, send=0.8)

# ---- 8 the logo: one deep hit, and the dark tone it leaves behind, falling
tl = T['logo'] + 0.03; dd = tt(DUR - tl)
hit = np.sin(2 * np.pi * np.cumsum(31 + 45 * np.exp(-dd / 0.05)) / SR) * np.exp(-dd / 0.9) * np.minimum(dd / 0.003, 1)
add(hit, tl, 0, 0.48, send=0.3)
add(norm(band(np.cumsum(rng.standard_normal(len(dd))), 70, 350, 2)) * np.exp(-dd / 0.35), tl, 0, 0.35, send=0.6)
tail = 0.6 * np.tanh(3 * np.sin(2 * np.pi * np.cumsum(92 - 16 * dd / dd[-1]) / SR)) + np.sin(2 * np.pi * np.cumsum(46 - 8 * dd / dd[-1]) / SR) + 0.7 * np.sin(2 * np.pi * np.cumsum(46.6 - 8 * dd / dd[-1]) / SR + 2)
add(tail * np.minimum(dd / 0.3, 1) * np.exp(-dd / 1.1), tl, 0, 0.22, send=0.2)
air = norm(band(rng.standard_normal(len(dd)), 150, 900)) * np.exp(-dd / 0.8) * np.minimum(dd / 0.05, 1)
add(air, tl, 0, 0.07, send=0.8)
add(beep(2475, 0.2), tl + 0.75, -0.4, 0.045, send=0.9)                                      # far off, a channel closing

# ---- the room: a long dark reverb, the sides unlike
irt = tt(3.2)
def conv(x, h):
    m = 1 << (len(x) + len(h) - 1).bit_length()
    return np.fft.irfft(np.fft.rfft(x, m) * np.fft.rfft(h, m), m)[:len(x)]
for out in (L, R):
    ir = band(rng.standard_normal(len(irt)) * np.exp(-irt * 6.91 / 2.6) * (irt > 0.03), 60, 1800, 2)
    out += conv(REV, ir / np.sqrt((ir ** 2).sum())) * 0.55

out = np.stack([L, R], 1)
out *= (np.minimum(t / 0.01, 1) * np.clip((DUR - t) / 0.6, 0, 1))[:, None]
# a look-ahead limiter (gain only ever moves smoothly, nothing is clipped), then true-peak headroom
pk = np.abs(out).max(1); w = int(0.005 * SR)
env = np.array([pk[max(0, i - w):i + w + 1].max() for i in range(0, N, 48)]).repeat(48)[:N]
ceil = np.percentile(pk, 99.9) * 0.9
gain = np.minimum(1, ceil / np.maximum(env, 1e-9))
k = np.hanning(int(0.02 * SR)); gain = np.convolve(np.pad(gain, len(k), mode='edge'), k / k.sum(), 'same')[len(k):-len(k)]
out *= gain[:, None]
up = np.fft.irfft(np.fft.rfft(out, axis=0), 4 * N, axis=0) * 4                      # peaks between the samples count too
out *= 10 ** (-3 / 20) / np.abs(up).max()
with wave.open(sys.argv[-1], 'wb') as w:
    w.setnchannels(2); w.setsampwidth(2); w.setframerate(SR)
    w.writeframes((out * 32767).astype('<i2').tobytes())
