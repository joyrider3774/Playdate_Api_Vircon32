#!/usr/bin/env python3
# SPDX-License-Identifier: Unlicense
#
# NOT part of the original Bifusion/Stellarator source. Bakes the 11 sound
# effects that the real game SYNTHESIZES AT RUNTIME (code/utils.c's
# _CreateAudioSample(), fed by code/game.c's 11 AudioNoteData tables, via
# pd->sound->sample->newSampleFromData()) into real WAV files at BUILD
# TIME instead.
#
# Why this is necessary, not just convenient: Vircon32's SPU has no opcode
# to create or upload a sound at runtime at all - every sound_id a game can
# play must be baked into the ROM at build time via a <sound> XML entry
# (see shim/pd_impl_sound.h's own documented scope: "no CPU-readable PCM
# buffer... build-time-baked SPU sound ID"), exactly the same hardware
# limitation already documented for runtime bitmap creation
# (shim/pd_impl_bitmap.h's newBitmap() "no opcode to create or upload a
# texture at runtime" note). newSampleFromData() has no real implementation
# in this shim and cannot get one on this hardware.
#
# This script replicates code/utils.c's _CreateAudioSample() synthesis
# algorithm EXACTLY (same per-shape waveform formulas, same attack/fade
# envelope math, same continuously-advancing time base across a multi-note
# sequence - not reset per note, matching the original's shared `t`
# variable) so the four fully-deterministic sounds (Sin/Square shapes: menu
# select/click, the 3 countdown beeps, game-over jingle) are bit-faithful
# to what real hardware would produce. The 4 sounds using noise shapes
# (grab-empty/grab-full/shoot use NoiseSquare, merge-done uses pure Noise)
# are NOT bit-faithful - the real game reseeds its RNG from
# getSecondsSinceEpoch() every run (code/game.c's InitGame: `srand(...)`),
# so real hardware never produces the same noise twice either; this script
# just bakes ONE fixed instance using Python's own RNG, a reasonable
# approximation for what's inherently non-reproducible content anyway (same
# reasoning already used for p11_sound's WAV generation elsewhere in this
# project).
#
# Output: one 8-bit unsigned mono 44100Hz WAV per sound in
# assets/sounds/*.wav, ready for wav2vircon -> a <sound> XML entry, exactly
# like every other baked sound asset in this project.
#
# Usage: python gen_sounds.py <output_dir>

import math
import random
import struct
import sys
import wave

SAMPLE_RATE = 44100

SHAPE_SIN = 0
SHAPE_SQUARE = 1
SHAPE_NOISE_SIN = 2
SHAPE_NOISE_SQUARE = 3
SHAPE_NOISE = 4

NOTE_C = 262
NOTE_D = 294
NOTE_E = 330
NOTE_F = 349
NOTE_G = 392
NOTE_A = 440
NOTE_B = 494

# (shape, frequencyHz, durationSec, attack[0..1], fade[0..1], volume[0..1])
# - transcribed verbatim from code/game.c's AudioDataXxx[] tables.
SOUNDS = {
    "menuselect": [
        (SHAPE_SIN, NOTE_D, 0.05, 0.2, 0.0, 0.1),
        (SHAPE_SIN, 2 * NOTE_E, 0.05, 0.0, 0.5, 0.2),
    ],
    "menuclick": [
        (SHAPE_SIN, NOTE_F, 0.05, 0.2, 0.0, 0.2),
        (SHAPE_SIN, 2 * NOTE_G, 0.10, 0.0, 0.5, 0.3),
    ],
    "grabempty": [
        (SHAPE_NOISE_SQUARE, 50, 1.0, 1.0, 0.0, 0.10),
    ],
    "grabfull": [
        (SHAPE_NOISE_SQUARE, 100, 1.0, 0.1, 0.9, 0.15),
    ],
    "shoot": [
        (SHAPE_NOISE_SQUARE, 200, 0.1, 0.0, 0.1, 0.2),
        (SHAPE_NOISE_SQUARE, 100, 1.0, 0.0, 0.5, 0.1),
    ],
    "mergefail": [
        (SHAPE_SIN, 100, 0.05, 0.1, 0.0, 0.1),
        (SHAPE_SIN, 150, 0.2, 0.0, 1.0, 0.2),
    ],
    "mergedone": [
        (SHAPE_NOISE, 100, 0.1, 0.1, 0.1, 0.3),
        (SHAPE_NOISE, 100, 0.3, 0.1, 0.1, 0.15),
        (SHAPE_NOISE, 100, 0.15, 0.1, 0.5, 0.26),
    ],
    "gameover": [
        (SHAPE_SQUARE, NOTE_A, 0.2, 0.1, 0.1, 0.3),
        (SHAPE_SQUARE, NOTE_F, 0.4, 0.1, 0.5, 0.15),
        (SHAPE_SQUARE, NOTE_B, 0.2, 0.1, 0.5, 0.3),
        (SHAPE_SQUARE, NOTE_E, 0.8, 0.1, 0.5, 0.3),
    ],
    "countdown3": [(SHAPE_SIN, NOTE_D, 0.4, 0.1, 0.1, 0.3)],
    "countdown2": [(SHAPE_SIN, NOTE_F, 0.4, 0.1, 0.1, 0.3)],
    "countdown1": [(SHAPE_SIN, NOTE_B, 0.4, 0.1, 0.1, 0.3)],
}


def synth(notes):
    dt = 1.0 / SAMPLE_RATE
    t = 0.0  # NOT reset between notes - matches the original's shared `t`
    out = bytearray()

    for shape, freq, duration, attack, fade, volume in notes:
        angularFreq = 2.0 * math.pi * freq
        vol = int(volume * 255)  # uint8_t truncation, as in the original
        noteSamples = int(duration * SAMPLE_RATE)
        sampleAttack = int(attack * noteSamples)
        attackDelta = (1.0 / sampleAttack) if sampleAttack > 0 else 0.0
        sampleFade = int((1.0 - fade) * noteSamples)
        fadeDelta = (1.0 / (noteSamples - sampleFade)) if sampleFade < noteSamples else 0.0
        modulator = 1.0 if sampleAttack == 0 else 0.0

        for j in range(noteSamples):
            if shape == SHAPE_SIN:
                raw = 0.5 * (1.0 + math.cos(t * angularFreq))
            elif shape == SHAPE_NOISE_SIN:
                raw = 0.5 * (1.0 + math.sin(t * angularFreq)) * random.random()
            elif shape == SHAPE_NOISE_SQUARE:
                sign = 1.0 if math.sin(t * angularFreq) > 0.0 else 0.0
                raw = sign * random.random()
            elif shape == SHAPE_SQUARE:
                raw = 1.0 if math.sin(t * angularFreq) > 0.0 else 0.0
            elif shape == SHAPE_NOISE:
                raw = random.random()
            else:
                raw = 0.0

            val = modulator * vol * raw
            # matches C's `soundData[ind] = (uint8_t)val;` narrowing:
            # truncate toward zero, then wrap to 8 bits (the fade tail can
            # legitimately go negative since modulator isn't clamped at 0
            # in the original code either).
            byteVal = int(val) & 0xFF
            out.append(byteVal)

            if j < sampleAttack:
                modulator += attackDelta
            elif j > sampleFade:
                modulator -= fadeDelta

            t += dt

    return bytes(out)


def main():
    if len(sys.argv) != 2:
        print("usage: gen_sounds.py <output_dir>")
        return 1

    outDir = sys.argv[1]
    random.seed(1)  # reproducible builds - same noise bake every run

    for name, notes in SOUNDS.items():
        pcm = synth(notes)
        path = f"{outDir}/{name}.wav"
        with wave.open(path, "wb") as w:
            w.setnchannels(1)
            w.setsampwidth(1)  # 8-bit
            w.setframerate(SAMPLE_RATE)
            w.writeframes(pcm)
        print(f"wrote {path}: {len(pcm)} samples ({len(pcm) / SAMPLE_RATE:.3f}s)")

    return 0


if __name__ == "__main__":
    sys.exit(main())
