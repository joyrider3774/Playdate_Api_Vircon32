#!/usr/bin/env python3
# games/spaceshipment/tools/gen_engine_sounds.py
# --------------------------------------------------------------------------
# NOT part of the original Spaceshipment source. Spaceshipment uses two real
# PDSynth instances (pd->sound->synth) for procedural, continuously-varying
# audio - a "rocket engine" noise synth whose PITCH and VOLUME are updated
# every physics tick from the player's live speed/screen position
# (level.c's playRocketSound()), and a UI "selection change" noise synth
# whose pitch is one of two fixed values depending on navigation direction
# (level_select.c's processLevelSelectInput()). PDSynth (LFO/envelope/
# waveform-generator machinery) is placeholder-only on this shim by original
# scope decision (CLAUDE.md: "no DSP capability to synthesize arbitrary
# waveforms with a real synth engine at runtime" - genuinely no hardware
# opcode for this, the same class of limitation as runtime bitmap/sound
# creation) - an empty struct, so any attempt to call ->synth->newSynth()
# etc. is a compile error, not a silent runtime gap.
#
# Since Vircon32's SPU DOES support real-time PITCH control of an already-
# loaded looping sample (set_channel_speed(), see
# VIRCON32_C_DIALECT.md section 17.6 - "a single short single-cycle waveform
# sample... covers this without needing a full synth engine"), this script
# bakes two short WAV assets at build time that src/utils/enginesound.c then
# drives through the REAL SamplePlayer setRate()/setVolume()/play(repeat=0)
# API this shim already implements for real - not a synth engine, but a
# faithful reproduction of "a continuously pitch/volume-modulated sound
# reacting to live gameplay state", which is the actual behavior a player
# experiences:
#   - rocket.wav: a short (0.5s), phase-continuous white-noise loop (byte-
#     for-byte periodic at the loop point, so set_sound_loop(true) produces
#     no audible click) - kWaveformNoise's own upstream waveform, matching
#     the real synth's own choice of waveform exactly, just pre-rendered
#     instead of generated live.
#   - blip.wav: a short two-harmonic decaying tone (envelope shape modeled
#     on this shim's own createSynth() attack/decay/sustain/release helper,
#     see src/utils/audio.c) at a fixed reference pitch REF_BLIP_HZ - runtime
#     code computes setRate(targetHz / REF_BLIP_HZ) to reach the two real
#     pitches upstream's playNote(selectionChangeSound, 60 or 80, ...) used.
#
# Output: 16-bit signed mono 44100Hz WAV (wav2vircon already confirmed to
# accept Spaceshipment's own bundled WAVs in assorted bit depths/rates
# directly - 16-bit is used here for headroom, matching this shim's other
# baked SFX).
#
# Usage: python gen_engine_sounds.py
# Writes ..\assets\sounds\rocket.wav and ..\assets\sounds\blip.wav
import math
import os
import random
import struct
import wave

SAMPLE_RATE = 44100
OUT_DIR = os.path.join(os.path.dirname(__file__), "..", "assets", "sounds")

REF_BLIP_HZ = 440.0  # the rate=1.0 reference pitch baked into blip.wav


def write_wav(path, samples):
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(SAMPLE_RATE)
        w.writeframes(b"".join(struct.pack("<h", max(-32768, min(32767, s))) for s in samples))


def gen_rocket_noise():
    # A short, EXACTLY-periodic noise loop (fixed random seed so the build
    # is reproducible) - looping a non-periodic noise clip via
    # set_sound_loop() would produce an audible click/discontinuity at the
    # wrap point, so the same random block is simply repeated back-to-back
    # a few times, guaranteeing the loop point falls on an identical
    # sample-to-sample transition every cycle (i.e. genuinely seamless,
    # not just short enough that the click is hard to notice).
    rng = random.Random(1234)
    period_samples = int(SAMPLE_RATE * 0.05)  # 50ms base noise block
    block = [rng.randint(-9000, 9000) for _ in range(period_samples)]
    repeats = 10  # -> 0.5s total file, same block repeated exactly
    return block * repeats


def gen_blip():
    duration = 0.12
    n = int(duration * SAMPLE_RATE)
    attack = int(n * 0.1)
    out = []
    for i in range(n):
        t = i / SAMPLE_RATE
        env = 1.0
        if i < attack:
            env = i / attack
        else:
            env = max(0.0, 1.0 - (i - attack) / (n - attack))
        s = 0.6 * math.sin(2 * math.pi * REF_BLIP_HZ * t) + 0.3 * math.sin(2 * math.pi * REF_BLIP_HZ * 2 * t)
        out.append(int(s * env * 16000))
    return out


def main():
    os.makedirs(OUT_DIR, exist_ok=True)
    write_wav(os.path.join(OUT_DIR, "rocket.wav"), gen_rocket_noise())
    write_wav(os.path.join(OUT_DIR, "blip.wav"), gen_blip())
    print("Wrote rocket.wav (seamless noise loop) and blip.wav (reference pitch %gHz)" % REF_BLIP_HZ)


if __name__ == "__main__":
    main()
