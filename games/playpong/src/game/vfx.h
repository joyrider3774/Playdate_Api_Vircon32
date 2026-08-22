/* *****************************************************************************
*  games/playpong/src/game/vfx.h                                              *
*  --------------------------------------------------------------------------- *
*  Dropped the `void Vfx_Init(void);` prototype - declared upstream but      *
*  never defined anywhere in vfx.c, and never called anywhere either         *
*  (confirmed by grep) - same class of dead-declaration-is-a-hard-error       *
*  finding as games/bunnymark's own `terminate()` (this dialect has no       *
*  linker, so a declared-but-never-defined function is a compile error even  *
*  if nothing calls it).                                                    *
***************************************************************************** */

#ifndef VFX_H_INCLUDED
#define VFX_H_INCLUDED

// SDK
#include "pd_api.h"
// Ngine
#include "../ngine/ngine.h"

// Fade-in effect
void Vfx_FadeInSetup(void);
bool Vfx_FadeInRun(void);

// Fade-out effect
void Vfx_FadeOutSetup(void);
bool Vfx_FadeOutRun(void);

// Fade render
void Vfx_FadeRender(void);

// Clears the screen (paints it black)
void Vfx_Cls(void);

#endif // VFX_H_INCLUDED
