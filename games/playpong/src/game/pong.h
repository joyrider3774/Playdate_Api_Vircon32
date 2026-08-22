/* *****************************************************************************
*  games/playpong/src/game/pong.h                                             *
*  --------------------------------------------------------------------------- *
*  Port of the original pong.h. `int8_t Pong(int8_t player, int8_t points);`  *
*  -> `int Pong(int player, int points);` (no sub-word integer types here).   *
***************************************************************************** */

#ifndef PONG_H_INCLUDED
#define PONG_H_INCLUDED

// SDK
#include "pd_api.h"
// Ngine
#include "../ngine/ngine.h"

// Module core
int Pong(int player, int points);

#endif // PONG_H_INCLUDED
