/* *****************************************************************************
*  games/formula1/src/sound.h                                                 *
*  --------------------------------------------------------------------------- *
*  Port of the original sound.h. `#include <stdint.h>` dropped (doesn't       *
*  exist here; nothing in this file needed a fixed-width type anyway).        *
*  `const char* path` -> `int* path` (strings are `int[]`/`int*` on this      *
*  platform, and `const`-qualified pointers threading into a non-const       *
*  callee are a routine friction point elsewhere in this project - simplest   *
*  to just drop `const` here, matching every other port's own convention).    *
***************************************************************************** */
#ifndef SOUND_H
#define SOUND_H

#include "pd_api.h"

void initSound(void);
void deinitSound(void);
void setSoundOn(int value);
int isSoundOn(void);
void playTickSound(void);
void playCrashSound(void);
FilePlayer* loadSoundFile(int* path);

#endif
