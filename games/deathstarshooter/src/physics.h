/* *****************************************************************************
*  games/deathstarshooter/src/physics.h                                       *
*  --------------------------------------------------------------------------- *
*  Port of the original physics.h. `#include <pd_api.h>` (angle brackets -    *
*  rejected outright) -> `"pd_api.h"`. `struct gameInfo*` -> `GameInfo*`      *
*  (see game.h's own header comment for the type-name rename reasoning).      *
***************************************************************************** */

#ifndef DEATHSTARSHOOTER_PHYSICS_H
#define DEATHSTARSHOOTER_PHYSICS_H

#include "pd_api.h"
#include "game.h"

void addShoot(GameInfo* gameInfo);
void addStarship(GameInfo* gameInfo);
void updateBoard(PlaydateAPI* pd, GameInfo* gameInfo);
int checkCollision(PlaydateAPI* pd, GameInfo* gameInfo, int starshipIdx, int shootIdx);

#endif //DEATHSTARSHOOTER_PHYSICS_H
