//
//  enginesound.h
//  --------------------------------------------------------------------------
//  NOT part of the original Spaceshipment source. Replaces the two real
//  PDSynth instances (pd->sound->synth->newSynth/playNote/setVolume/noteOff)
//  upstream uses for procedural audio - a continuously speed-modulated
//  "rocket engine" hum (level.c's playRocketSound(), driven every physics
//  tick from the player's live velocity/screen position) and a two-pitch
//  UI "selection change" blip (level_select.c) - since PDSynth is
//  placeholder-only on this shim (no DSP hardware to synthesize arbitrary
//  waveforms at runtime, same class of limitation as runtime bitmap/sound
//  creation - CLAUDE.md's original scope decision). See
//  tools/gen_engine_sounds.py for the two baked WAV assets this drives via
//  the REAL SamplePlayer setRate()/setVolume()/play(repeat) API instead -
//  a faithful reproduction of "sound reacts continuously to live gameplay
//  state", just built on pitch-shifted sample playback (a real Vircon32
//  hardware capability, VIRCON32_C_DIALECT.md section 17.6) rather than a
//  true synth engine.
#ifndef enginesound_h
#define enginesound_h

#include "pd_api.h"

void setupEngineSound(void);

// starts/keeps the looping engine hum playing, updates its volume (stereo
// pan, matching upstream's positionalVolume) and pitch (mapped from speed)
void updateEngineSound(float leftVolume, float rightVolume, float speed);
void stopEngineSound(void);

// pitchHz: the real PDSynth frequency value upstream's playNote() used
// (60 or 80 in level_select.c) - reinterpreted here as a ratio against
// blip.wav's own REF_BLIP_HZ baked reference pitch.
void playSelectionBlip(float pitchHz);

#endif /* enginesound_h */
