/* *****************************************************************************
*  games/playpong/src/ngine/ngn_sound.h                                       *
*  --------------------------------------------------------------------------- *
*  Port of the original ngn_sound.h. `const char*` -> `int*`, `uint32_t` ->   *
*  `int` (no unsigned types on this platform at all).                        *
***************************************************************************** */

#ifndef NGN_SOUND_H_INCLUDED
#define NGN_SOUND_H_INCLUDED

// SDK
#include "pd_api.h"
// Ngine
#include "ngn_defines.h"
#include "ngn_settings.h"

// Starts the sound subsystem
void NGN_Sound_Init(void);

// Background music (BGM)
bool NGN_Sound_BgmOpen(int* path);
void NGN_Sound_BgmClose(void);
void NGN_Sound_BgmPlay(int loops);
void NGN_Sound_BgmStop(void);
void NGN_Sound_BgmPause(void);
void NGN_Sound_BgmSetVolume(float v);
float NGN_Sound_BgmGetVolume(void);
void NGN_Sound_BgmSetPanning(float p);
float NGN_Sound_BgmGetPanning(void);

// Sound effects (SFX)
void NGN_Sound_FreeSfx(SamplePlayer* sample_player);
void NGN_Sound_FreeSample(AudioSample* sample);

#endif // NGN_SOUND_H_INCLUDED
