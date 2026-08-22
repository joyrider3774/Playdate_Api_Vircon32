/* *****************************************************************************
*  games/playpong/src/game/menu.h                                             *
*  --------------------------------------------------------------------------- *
*  Port of the original menu.h. `uint32_t Menu(void);` -> `int Menu(void);`   *
*  (no unsigned types on this platform - the 0xFFFFFFFF "not done yet"        *
*  sentinel and the packed player|points<<8 result both still fit and behave  *
*  identically as a plain 32-bit `int`, see games/playpong/src/game/game.c).  *
***************************************************************************** */

#ifndef MENU_H_INCLUDED
#define MENU_H_INCLUDED

// SDK
#include "pd_api.h"
// Ngine
#include "../ngine/ngine.h"

// Module core
int Menu(void);

#endif // MENU_H_INCLUDED
