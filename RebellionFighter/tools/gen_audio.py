#!/usr/bin/env python3
"""Generates all music, sound effects and voice lines of Rebellion Fighter.

Everything is synthesized from scratch (no samples), so the audio is original
and free to ship. Needs numpy, scipy, ffmpeg (for OGG) and espeak-ng (voices).

    python3 tools/gen_audio.py          # writes into assets/audio/
    python3 tools/gen_audio.py victory  # only the victory music and voice lines
"""
import os
import subprocess
import sys
import tempfile

import numpy as np
from scipy import signal
from scipy.io import wavfile

SR = 44100
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets", "audio")
rng = np.random.default_rng(7)

NOTE = {"C": 0, "Db": 1, "D": 2, "Eb": 3, "E": 4, "F": 5, "Gb": 6, "G": 7,
        "Ab": 8, "A": 9, "Bb": 10, "B": 11}


def midi(name):
    """'Bb4' -> 70"""
    pitch, octave = name[:-1], int(name[-1])
    return 12 * (octave + 1) + NOTE[pitch]


def hz(m):
    return 440.0 * 2 ** ((m - 69) / 12)


def env_adsr(n, a, d, s, r, sr=SR):
    a, d, r = int(a * sr), int(d * sr), int(r * sr)
    a, d = max(a, 1), max(d, 1)
    sus = max(n - a - d - r, 0)
    e = np.concatenate([np.linspace(0, 1, a), np.linspace(1, s, d), np.full(sus, s),
                        np.linspace(s, 0, max(r, 1))])
    return e[:n] if len(e) >= n else np.pad(e, (0, n - len(e)))


def lowpass(x, cutoff, order=2):
    b, a = signal.butter(order, min(cutoff / (SR / 2), 0.99), "low")
    return signal.lfilter(b, a, x)


def highpass(x, cutoff, order=2):
    b, a = signal.butter(order, cutoff / (SR / 2), "high")
    return signal.lfilter(b, a, x)


def bandpass(x, lo, hi, order=2):
    b, a = signal.butter(order, [lo / (SR / 2), hi / (SR / 2)], "band")
    return signal.lfilter(b, a, x)


# ----------------------------------------------------------------- instruments

def additive(freq, dur, harmonics, rolloff, detune_cents=(0,), vibrato=0.0, vib_rate=5.5):
    t = np.arange(int(dur * SR)) / SR
    out = np.zeros_like(t)
    vib = 1 + vibrato * np.sin(2 * np.pi * vib_rate * t) * np.clip(t / 0.3, 0, 1)
    for c in detune_cents:
        f = freq * 2 ** (c / 1200)
        phase = 2 * np.pi * np.cumsum(f * vib) / SR
        for k in range(1, harmonics + 1):
            if f * k > SR / 2.2:
                break
            out += np.sin(k * phase + rng.uniform(0, 6.28)) / k ** rolloff
    return out / len(detune_cents)


def brass(m, dur, vel=1.0):
    f = hz(m)
    x = additive(f, dur + 0.25, 14, 1.15, (-6, 0, 7), vibrato=0.004)
    n = len(x)
    # Brightness swells at the start of each note like a real horn.
    bright = lowpass(x, 900 + 2500 * vel) * 0.7 + x * 0.3
    return bright * env_adsr(n, 0.05, 0.15, 0.8, 0.25) * vel


def strings(m, dur, vel=1.0, attack=0.25):
    x = additive(hz(m), dur + 0.4, 16, 1.0, (-9, -3, 4, 10), vibrato=0.005)
    x = lowpass(x, 3500)
    return x * env_adsr(len(x), attack, 0.2, 0.85, 0.4) * vel


def staccato(m, dur, vel=1.0):
    x = additive(hz(m), dur + 0.08, 12, 1.0, (-5, 5))
    x = lowpass(x, 2200)
    return x * env_adsr(len(x), 0.008, 0.08, 0.35, 0.06) * vel


def timpani(m, dur=1.2, vel=1.0):
    n = int(dur * SR)
    t = np.arange(n) / SR
    f = hz(m) * (1 + 0.15 * np.exp(-t * 30))
    x = np.sin(2 * np.pi * np.cumsum(f) / SR) + 0.4 * np.sin(2 * np.pi * np.cumsum(f * 1.5) / SR)
    noise = lowpass(rng.standard_normal(n), 400) * np.exp(-t * 25) * 0.6
    return (x * np.exp(-t * 3.5) + noise) * vel


def snare(vel=1.0):
    n = int(0.25 * SR)
    t = np.arange(n) / SR
    x = bandpass(rng.standard_normal(n), 1500, 7000) * np.exp(-t * 22)
    x += np.sin(2 * np.pi * 190 * t) * np.exp(-t * 40) * 0.6
    return x * vel * 0.5


def crash(vel=1.0, dur=3.0):
    n = int(dur * SR)
    t = np.arange(n) / SR
    return highpass(rng.standard_normal(n), 5000) * np.exp(-t * 1.6) * vel * 0.35


def reverb(x, seconds=2.2, wet=0.28):
    n = int(seconds * SR)
    t = np.arange(n) / SR
    ir_l = rng.standard_normal(n) * np.exp(-t * 6.5 / seconds)
    ir_r = rng.standard_normal(n) * np.exp(-t * 6.5 / seconds)
    ir_l, ir_r = lowpass(ir_l, 5000), lowpass(ir_r, 5000)
    ir_l /= np.sqrt(np.sum(ir_l ** 2)); ir_r /= np.sqrt(np.sum(ir_r ** 2))
    out = np.zeros((len(x) + n - 1, 2))
    for ch, ir in ((0, ir_l), (1, ir_r)):
        out[:, ch] = signal.fftconvolve(x[:, ch], ir) * wet
        out[:len(x), ch] += x[:, ch] * (1 - wet * 0.5)
    return out


class Track:
    def __init__(self, bpm, beats):
        self.spb = 60.0 / bpm
        self.buf = np.zeros((int((beats * self.spb + 6) * SR), 2))
        self.length = int(beats * self.spb * SR)

    def add(self, beat, sound, pan=0.0, gain=1.0):
        i = int(beat * self.spb * SR)
        sound = sound[: len(self.buf) - i]
        l, r = np.cos((pan + 1) * np.pi / 4), np.sin((pan + 1) * np.pi / 4)
        self.buf[i:i + len(sound), 0] += sound * l * gain
        self.buf[i:i + len(sound), 1] += sound * r * gain

    def beats(self, b):
        return b * self.spb


def chord_notes(root, quality):
    third = 3 if quality == "m" else 4
    return [root, root + third, root + 7]


def finish(track, name, loop):
    mix = reverb(track.buf)
    if loop:
        # Fold the tail back onto the start so the loop is seamless.
        body = mix[: track.length].copy()
        tail = mix[track.length:]
        body[: len(tail)] += tail[: len(body)]
        mix = body
    mix /= np.max(np.abs(mix)) + 1e-9
    mix = np.tanh(mix * 1.3) / np.tanh(1.3) * 0.9   # gentle glue/limiter
    save_ogg(mix, name, quality=4)


# ----------------------------------------------------------------- title theme

def title_theme():
    """Heroic brass fanfare in B-flat major, about 75 seconds."""
    bpm = 92
    tr = Track(bpm, 4 * 30)
    B = lambda bar, beat=0: bar * 4 + beat

    # Intro: timpani roll and string tremolo building up for two bars.
    for i in range(32):
        tr.add(i * 0.25, timpani(midi("F2"), 0.5, 0.2 + 0.6 * i / 32), pan=-0.2)
    for n in ("Bb2", "F3", "Bb3", "D4"):
        tr.add(0, strings(midi(n), tr.beats(8), 0.25, attack=3.0), pan=0.3)

    melody = [("Bb4", 1), ("F5", 1.5), ("Eb5", .25), ("F5", .25), ("G5", 1),
              ("F5", 2), ("D5", 1), ("Bb4", 1),
              ("C5", 1), ("D5", .5), ("Eb5", .5), ("F5", 1), ("Bb5", 1),
              ("A5", 3), (None, 1),
              ("G5", 1), ("A5", .5), ("Bb5", .5), ("C6", 1.5), ("Bb5", .5),
              ("A5", 1), ("G5", 1), ("F5", 2),
              ("Eb5", 1), ("D5", 1), ("C5", 1), ("A4", 1),
              ("Bb4", 4)]
    chords = [("Bb", ""), ("Eb", ""), ("F", ""), ("F", ""), ("G", "m"), ("Eb", ""), ("F", ""), ("Bb", "")]
    bridge_mel = [("D5", 2), ("G5", 2), ("F5", 1.5), ("Eb5", .5), ("D5", 2),
                  ("C5", 2), ("Eb5", 2), ("D5", 3), (None, 1),
                  ("Bb4", 2), ("Eb5", 2), ("D5", 1), ("C5", 1), ("Bb4", 2),
                  ("A4", 2), ("C5", 2), ("F5", 4)]
    bridge_ch = [("G", "m"), ("Eb", ""), ("C", "m"), ("D", ""), ("G", "m"), ("Eb", ""), ("F", ""), ("F", "")]

    def play_melody(mel, start_bar, inst, octave=0, vel=1.0, pan=0.0):
        beat = B(start_bar)
        for note, d in mel:
            if note:
                tr.add(beat, inst(midi(note) + 12 * octave, tr.beats(d) * 0.95, vel), pan=pan)
            beat += d

    def play_chords(chs, start_bar, vel=0.35, bass=True):
        for i, (root, q) in enumerate(chs):
            r = midi(root + "3")
            if r > midi("E3"):
                r -= 12
            for k, n in enumerate(chord_notes(r, q)):
                tr.add(B(start_bar + i), strings(n + 12, tr.beats(4), vel), pan=-0.5 + k * 0.5)
            if bass:
                tr.add(B(start_bar + i), strings(r - 12, tr.beats(2), vel * 1.4), pan=0)
                tr.add(B(start_bar + i, 2), strings(r - 12, tr.beats(2), vel * 1.4), pan=0)

    # Statement 1 (bars 2-9), statement 2 an octave up with horns (10-17),
    # bridge in G minor (18-25), final statement with march snare (26-29+).
    tr.add(B(2), crash(0.8))
    tr.add(B(2), timpani(midi("Bb1"), 2.0, 1.0))
    play_melody(melody, 2, brass, 0, 0.9, -0.1)
    play_chords(chords, 2)

    tr.add(B(10), crash(0.7))
    play_melody(melody, 10, brass, 0, 0.8, 0.2)
    play_melody(melody, 10, brass, -1, 0.55, -0.3)
    play_melody(melody, 10, strings, 1, 0.25, 0.4)
    play_chords(chords, 10, 0.4)
    for bar in range(10, 18):
        tr.add(B(bar), timpani(midi(chords[(bar - 10)][0] + "2"), 1.0, 0.7))

    play_melody(bridge_mel, 18, strings, 0, 0.55, 0.2)
    play_melody(bridge_mel, 18, brass, -1, 0.35, -0.3)
    play_chords(bridge_ch, 18, 0.35)
    for bar in range(18, 26):
        for b in (0, 1.5, 2, 3):
            tr.add(B(bar, b), snare(0.35 if b else 0.6), pan=0.2)

    tr.add(B(26), crash(1.0))
    final = melody[:12] + [("Bb5", 1), ("A5", .5), ("G5", .5), ("F5", 1), ("D5", 1), ("Bb5", 4)]
    play_melody(final, 26, brass, 0, 1.0, 0)
    play_melody(final, 26, brass, -1, 0.6, -0.4)
    play_chords([("Bb", ""), ("Eb", ""), ("F", ""), ("Bb", "")], 26, 0.45)
    for bar in range(26, 30):
        for b in (0, 0.5, 0.75, 1, 2, 2.5, 2.75, 3, 3.5):
            tr.add(B(bar, b), snare(0.4 if b % 1 else 0.6), pan=0.2)
        tr.add(B(bar), timpani(midi("Bb1"), 1.0, 0.9))
    tr.add(B(30) - 0.01, crash(1.0, 4.0))
    finish(tr, "music_title.ogg", loop=False)


# ----------------------------------------------------------------- battle theme

def battle_theme(name, key_root, minor_chords, bpm, seed):
    """Driving ostinato loop for combat, 32 bars."""
    global rng
    rng = np.random.default_rng(seed)
    bars = 32
    tr = Track(bpm, bars * 4)
    prog = minor_chords
    root0 = midi(key_root)

    for bar in range(bars):
        root_off, q = prog[(bar // 2) % len(prog)]
        r = root0 + root_off
        # Low string ostinato: galloping eighths/sixteenths.
        pattern = [0, 0.5, 0.75, 1, 1.5, 1.75, 2, 2.5, 2.75, 3, 3.5, 3.75]
        for i, b in enumerate(pattern):
            n = r - 12 + (12 if i in (3, 9) else 0) + (7 if i == 6 else 0)
            tr.add(bar * 4 + b, staccato(n, tr.beats(0.22), 0.55), pan=-0.3)
        # Sustained chord pad.
        for k, n in enumerate(chord_notes(r + 12, q)):
            tr.add(bar * 4, strings(n, tr.beats(4), 0.12), pan=0.4 - k * 0.3)
        # Drums.
        tr.add(bar * 4, timpani(r - 24, 0.8, 0.8))
        if bar % 2 == 1:
            tr.add(bar * 4 + 2.5, timpani(r - 24 + 7, 0.5, 0.5))
        for b in (1, 3):
            tr.add(bar * 4 + b, snare(0.55), pan=0.15)
        if bar % 4 == 3:
            for b in (3.25, 3.5, 3.75):
                tr.add(bar * 4 + b, snare(0.4), pan=0.15)

    # Brass calls on top in the second half of each 8-bar phrase.
    calls = [(0, 1.5), (3, .5), (7, 1), (5, 1), (3, 2), (2, 1), (0, 1),
             (7, 1.5), (8, .5), (10, 1), (12, 3)]
    for phrase in range(bars // 8):
        if phrase == 0:
            continue
        beat = phrase * 32 + 16
        for off, d in calls:
            tr.add(beat, brass(root0 + 12 + off + (2 if phrase == 2 else 0), tr.beats(d) * 0.9, 0.8), pan=-0.1)
            tr.add(beat, brass(root0 + off, tr.beats(d) * 0.9, 0.45), pan=0.3)
            beat += d
        tr.add(phrase * 32, crash(0.6))
    finish(tr, name, loop=True)


# ---------------------------------------------------------------- victory theme

def victory_theme():
    """Triumphant march in C major for the end of a campaign, 20 bars, loops."""
    global rng
    rng = np.random.default_rng(41)
    bpm = 100
    bars = 20
    tr = Track(bpm, bars * 4)
    B = lambda bar, beat=0: bar * 4 + beat

    # Fanfare intro: repeated brass triplets on the tonic chord over a timpani roll.
    for bar in range(2):
        for i, n in enumerate(("C4", "E4", "G4", "C5", "G4", "E4")):
            tr.add(B(bar, i * 2 / 3), brass(midi(n), tr.beats(0.6), 0.6 + 0.2 * bar), pan=-0.2 + 0.1 * i)
        for i in range(16):
            tr.add(B(bar, i * 0.25), timpani(midi("C2"), 0.4, 0.3 + 0.3 * (bar * 16 + i) / 32))

    melody = [("G4", 1), ("C5", 1), ("E5", 1.5), ("D5", .5),
              ("C5", 1), ("G5", 2), ("E5", 1),
              ("F5", 1), ("E5", .5), ("D5", .5), ("C5", 1), ("A5", 1),
              ("G5", 3), (None, 1),
              ("A5", 1), ("G5", .5), ("F5", .5), ("E5", 1), ("C6", 1),
              ("B5", 1.5), ("A5", .5), ("G5", 2),
              ("F5", 1), ("A5", 1), ("G5", 1), ("D5", 1),
              ("C5", 4)]
    chords = [("C", ""), ("C", ""), ("F", ""), ("G", ""), ("F", ""), ("G", ""), ("D", "m"), ("C", "")]

    def play_melody(start_bar, inst, octave, vel, pan):
        beat = B(start_bar)
        for note, d in melody:
            if note:
                tr.add(beat, inst(midi(note) + 12 * octave, tr.beats(d) * 0.95, vel), pan=pan)
            beat += d

    def play_chords(start_bar, vel):
        for i, (root, q) in enumerate(chords):
            r = midi(root + "3")
            if r > midi("E3"):
                r -= 12
            for k, n in enumerate(chord_notes(r, q)):
                tr.add(B(start_bar + i), strings(n + 12, tr.beats(4), vel), pan=-0.5 + k * 0.5)
            tr.add(B(start_bar + i), timpani(r - 12, 0.9, 0.7))
            tr.add(B(start_bar + i, 2), strings(r - 12, tr.beats(2), vel * 1.3))
            for b in (0, 1, 2, 2.5, 3):
                tr.add(B(start_bar + i, b), snare(0.5 if b == 0 else 0.3), pan=0.2)

    tr.add(B(2), crash(0.9))
    play_melody(2, brass, 0, 0.9, -0.1)
    play_chords(2, 0.35)

    tr.add(B(10), crash(0.9))
    play_melody(10, brass, 0, 0.9, 0.1)
    play_melody(10, brass, -1, 0.5, -0.3)
    play_melody(10, strings, 1, 0.3, 0.4)
    play_chords(10, 0.42)

    # Cadence: a held tonic chord with a timpani roll, then back to the fanfare.
    for k, n in enumerate(("C4", "E4", "G4", "C5")):
        tr.add(B(18), brass(midi(n), tr.beats(7), 0.7), pan=-0.3 + 0.2 * k)
        tr.add(B(18), strings(midi(n) + 12, tr.beats(8), 0.3), pan=0.3 - 0.2 * k)
    for i in range(24):
        tr.add(B(18, i * 0.25), timpani(midi("C2"), 0.4, 0.4 + 0.4 * i / 24))
    tr.add(B(18), crash(1.0, 4.0))
    finish(tr, "music_victory.ogg", loop=True)


# ---------------------------------------------------------------- sound effects

def sweep(f0, f1, dur, shape="exp"):
    n = int(dur * SR)
    t = np.linspace(0, 1, n)
    f = f0 * (f1 / f0) ** t if shape == "exp" else f0 + (f1 - f0) * t
    return np.cumsum(f) / SR * 2 * np.pi, n


def sfx_laser(f0, f1, dur, grit):
    ph, n = sweep(f0, f1, dur)
    t = np.arange(n) / SR
    x = np.sin(ph) + 0.5 * np.sign(np.sin(ph * 2)) * grit + 0.3 * np.sin(ph * 3.01)
    x *= np.exp(-t * (6 / dur)) * np.clip(t / 0.004, 0, 1)
    return x


def sfx_explosion(dur, low):
    n = int(dur * SR)
    t = np.arange(n) / SR
    noise = rng.standard_normal(n)
    brown = np.cumsum(noise)
    brown = highpass(brown, 20)
    brown /= np.max(np.abs(brown))
    rumble = lowpass(brown, 200 + 1800 * 1) * np.exp(-t * (3.5 / dur))
    crack = highpass(noise, 1500) * np.exp(-t * 30) * 0.5
    thump = np.sin(2 * np.pi * np.cumsum(low * (1 + 2 * np.exp(-t * 20))) / SR) * np.exp(-t * 6)
    x = rumble * 1.2 + crack + thump * 0.9
    return np.tanh(x * 1.5)


def sfx_hit():
    n = int(0.15 * SR)
    t = np.arange(n) / SR
    x = (np.sin(2 * np.pi * 1300 * t) + 0.6 * np.sin(2 * np.pi * 2730 * t)) * np.exp(-t * 35)
    x += bandpass(rng.standard_normal(n), 2000, 8000) * np.exp(-t * 50) * 0.7
    return x


def sfx_hurt():
    n = int(0.6 * SR)
    t = np.arange(n) / SR
    x = np.sin(2 * np.pi * np.cumsum(220 * np.exp(-t * 3)) / SR)
    x += lowpass(rng.standard_normal(n), 900) * 0.8
    return np.tanh(x * 3 * np.exp(-t * 6)) * 0.9


def sfx_blip(freqs, each=0.06):
    parts = []
    for f in freqs:
        n = int(each * SR)
        t = np.arange(n) / SR
        parts.append((np.sign(np.sin(2 * np.pi * f * t)) * 0.4 + np.sin(2 * np.pi * f * t)) * np.exp(-t * 25))
    return np.concatenate(parts)


def sfx_alarm():
    parts = []
    for _ in range(2):
        for f0, f1 in ((520, 780), (780, 520)):
            ph, n = sweep(f0, f1, 0.22, "lin")
            parts.append(np.sign(np.sin(ph)) * 0.35 + np.sin(ph) * 0.5)
    x = np.concatenate(parts)
    return lowpass(x, 3000) * np.linspace(1, 0.7, len(x))


def sfx_whoosh():
    n = int(1.1 * SR)
    t = np.arange(n) / SR
    noise = rng.standard_normal(n)
    out = np.zeros(n)
    for i in range(0, n, 2048):
        c = 300 + 3500 * (i / n)
        out[i:i + 2048] = bandpass(noise[i:i + 2048], c * 0.7, c * 1.3)
    return out * np.sin(np.pi * t / 1.1) ** 2 * 2


# ------------------------------------------------------------------- voices

VOICE_LINES = {
    # file: (text, espeak voice, pitch)
    "vo_wave_incoming": ("Incoming enemy fighters. Lock S-foils, weapons hot.", "en-us+m3", 45),
    "vo_wave_cleared": ("Sector clear. Good shooting, pilot.", "en-us+m3", 45),
    "vo_hit": ("I'm hit! Shields are failing!", "en-us+m1", 55),
    "vo_gunship": ("Heavy gunship on the scope. Watch your flanks!", "en-us+m3", 45),
    "vo_bomber": ("Bombers inbound. Take them out before they spread fire!", "en-us+m3", 45),
    "vo_game_over": ("We've lost the pilot. All ships, pull back!", "en-gb+m4", 40),
    "vo_start": ("Rebel squadron, this is command. The fleet is counting on you. Go!", "en-gb+m4", 40),
}


# Added with the eras update (generated last so older files stay identical).
VOICE_LINES_ERAS = {
    "vo_start_republic": ("Republic squadron, the droid armada is breaking through. Hold the line!",
                          "en-gb+m4", 40),
    "vo_jump": ("Hyperspace jump complete. New sector, stay sharp.", "en-us+m3", 45),
}


# Added with the bosses update.
VOICE_LINES_BOSSES = {
    "vo_boss_republic": ("Droid carrier dropping out of hyperspace! Target the core!", "en-gb+m4", 40),
    "vo_boss_empire": ("Imperial dreadnought on intercept course! All wings, attack!", "en-gb+m4", 40),
    "vo_boss_down": ("Capital ship destroyed! Outstanding flying!", "en-us+m3", 45),
}


# Added with the Old Republic era.
VOICE_LINES_OLD_REPUBLIC = {
    "vo_start_jedi": ("Jedi wing, the Sith fleet has crossed into Republic space. Hold them back!",
                      "en-gb+m4", 40),
    "vo_boss_sith": ("Sith warship dropping in! Hit its reactor core!", "en-gb+m4", 40),
}


def sfx_powerup():
    parts = []
    for f in (523, 659, 784, 1047):
        n = int(0.07 * SR)
        t = np.arange(n) / SR
        parts.append((np.sin(2 * np.pi * f * t) + 0.3 * np.sin(4 * np.pi * f * t)) * np.exp(-t * 12))
    x = np.concatenate(parts)
    shimmer = bandpass(rng.standard_normal(len(x)), 4000, 9000) * np.linspace(0, 0.2, len(x))
    return x + shimmer


def sfx_shield_hit():
    n = int(0.35 * SR)
    t = np.arange(n) / SR
    f = 300 + 500 * np.exp(-t * 10)
    x = np.sin(2 * np.pi * np.cumsum(f) / SR) * np.exp(-t * 9)
    x += np.sin(2 * np.pi * np.cumsum(f * 2.02) / SR) * np.exp(-t * 14) * 0.5
    return x


def radio(x):
    """Cockpit radio: band-limited, slightly crunchy, with static and click in/out."""
    x = bandpass(x, 350, 3200, 3)
    x = np.tanh(x * 2.5) * 0.8
    x += bandpass(rng.standard_normal(len(x)), 1000, 6000) * 0.03
    click = bandpass(rng.standard_normal(int(0.05 * SR)), 800, 5000) * 0.4
    return np.concatenate([click, x, click * 0.7])


def make_voice(name, text, voice, pitch):
    with tempfile.NamedTemporaryFile(suffix=".wav", delete=False) as f:
        path = f.name
    try:
        subprocess.run(["espeak-ng", "-v", voice, "-p", str(pitch), "-s", "165", "-w", path, text],
                       check=True)
        sr, data = wavfile.read(path)
    finally:
        os.unlink(path)
    data = data.astype(np.float64) / 32768.0
    data = signal.resample_poly(data, SR, sr)
    save_ogg(radio(data), name + ".ogg", quality=2)


VOICE_LINES_VICTORY = {
    "vo_victory": ("All wings, the enemy fleet is in full retreat. You did it, pilot! The galaxy is free!",
                   "en-us+m3", 45),
    "vo_checkpoint": ("Sector secured. Progress logged with fleet command.", "en-us+f2", 55),
}


# --------------------------------------------------------------------- output

def to_stereo(x):
    return np.stack([x, x], axis=1) if x.ndim == 1 else x


def save_wav(x, name, gain=0.8):
    x = x / (np.max(np.abs(x)) + 1e-9) * gain
    wavfile.write(os.path.join(OUT, name), SR, (x * 32767).astype(np.int16))


def save_ogg(x, name, quality=4):
    x = to_stereo(x)
    x = x / (np.max(np.abs(x)) + 1e-9) * 0.9
    with tempfile.NamedTemporaryFile(suffix=".wav", delete=False) as f:
        tmp = f.name
    try:
        wavfile.write(tmp, SR, (x * 32767).astype(np.int16))
        subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-i", tmp, "-c:a", "libvorbis",
                        "-q:a", str(quality), os.path.join(OUT, name)], check=True)
    finally:
        os.unlink(tmp)
    print("wrote", name)


def victory():
    victory_theme()
    for name, (text, voice, pitch) in VOICE_LINES_VICTORY.items():
        make_voice(name, text, voice, pitch)


def main():
    os.makedirs(OUT, exist_ok=True)
    if sys.argv[1:] == ["victory"]:
        victory()
        return

    save_wav(sfx_laser(2400, 380, 0.16, 0.3), "laser_player.wav", 0.6)
    save_wav(sfx_laser(1300, 180, 0.24, 0.8), "laser_enemy.wav", 0.5)
    save_wav(sfx_laser(700, 90, 0.35, 1.0), "laser_heavy.wav", 0.6)
    save_wav(sfx_explosion(1.2, 70), "explosion.wav", 0.9)
    save_wav(sfx_explosion(2.4, 45), "explosion_big.wav", 1.0)
    save_wav(sfx_hit(), "hit.wav", 0.5)
    save_wav(sfx_hurt(), "hurt.wav", 0.9)
    save_wav(sfx_blip([880]), "menu_move.wav", 0.4)
    save_wav(sfx_blip([660, 990], 0.07), "menu_select.wav", 0.5)
    save_wav(sfx_alarm(), "alarm.wav", 0.5)
    save_wav(sfx_whoosh(), "whoosh.wav", 0.6)
    print("wrote sound effects")

    for name, (text, voice, pitch) in VOICE_LINES.items():
        make_voice(name, text, voice, pitch)

    title_theme()
    # Two battle loops with different moods, used by different eras.
    battle_theme("music_battle_1.ogg", "D3", [(0, "m"), (-2, ""), (-4, ""), (-5, "")], 144, 11)
    battle_theme("music_battle_2.ogg", "E3", [(0, "m"), (1, ""), (-2, ""), (-4, "m")], 156, 23)

    for name, (text, voice, pitch) in VOICE_LINES_ERAS.items():
        make_voice(name, text, voice, pitch)

    save_wav(sfx_powerup(), "powerup.wav", 0.6)
    save_wav(sfx_shield_hit(), "shield_hit.wav", 0.6)
    save_wav(sfx_explosion(4.0, 35), "explosion_boss.wav", 1.0)
    for name, (text, voice, pitch) in VOICE_LINES_BOSSES.items():
        make_voice(name, text, voice, pitch)

    battle_theme("music_battle_3.ogg", "C3", [(0, "m"), (-4, ""), (-2, ""), (-5, "")], 132, 31)
    for name, (text, voice, pitch) in VOICE_LINES_OLD_REPUBLIC.items():
        make_voice(name, text, voice, pitch)
    victory()


if __name__ == "__main__":
    main()
