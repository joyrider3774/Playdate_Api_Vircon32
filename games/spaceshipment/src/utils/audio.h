//
//  audio.h
//
#ifndef audio_h
#define audio_h

#include "pd_api.h"

// upstream's `createSynth()` (a thin wrapper over pd->sound->synth) is GONE
// here - see src/utils/enginesound.h for why and what replaces the two real
// PDSynth call sites (level.c's engine hum, level_select.c's UI blip).
void playClickSound(void);
void playSample(SamplePlayer* player, AudioSample* sample);

#endif /* audio_h */
