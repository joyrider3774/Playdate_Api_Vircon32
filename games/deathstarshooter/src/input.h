/* *****************************************************************************
*  games/deathstarshooter/src/input.h                                         *
*  --------------------------------------------------------------------------- *
*  Port of the original input.h. No changes beyond the include redirect -     *
*  this file already only used plain scalar types throughout.                 *
***************************************************************************** */

#ifndef DEATHSTARSHOOTER_INPUT_H
#define DEATHSTARSHOOTER_INPUT_H

#include "game.h"
#include "pd_api.h"

// Input methods
int anyButtonPressed(PlaydateAPI* pd);
int isCrankDocked(PlaydateAPI* pd);
float readDirection(PlaydateAPI* pd);

#endif //DEATHSTARSHOOTER_INPUT_H
