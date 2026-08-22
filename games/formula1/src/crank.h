/* *****************************************************************************
*  games/formula1/src/crank.h                                                 *
*  --------------------------------------------------------------------------- *
*  Port of the original crank.h. Only dialect change needed: `unsigned int`   *
*  isn't a type on this platform at all (`signed`/`unsigned` are not          *
*  keywords - VIRCON32_C_DIALECT.md SS2) -> plain `int`. `#include <stdlib.h>`/  *
*  `<stdio.h>` dropped (angle-bracket includes don't exist here).             *
*                                                                              *
*  Genuinely works for real on this platform: the crank is simulated via the  *
*  L/R shoulder buttons (`shim/pd_impl_sys_extra.h`'s `pd_impl_sys_pollCrank`)*
*  and `isCrankDocked()`/`getCrankChange()` are both real, not stubs - so     *
*  this game's crank-driven lane-change control works unmodified.            *
***************************************************************************** */
#ifndef crank_h
#define crank_h

#include "commonvars.h"
#include "pd_api.h"

#define CRANKDOCKED 0
#define CRANKMOVENONE 1
#define CRANKMOVELEFT 2
#define CRANKMOVERIGHT 3

int crankUpdate(void);
void setCrankMoveThreshold(float degrees);

#endif
