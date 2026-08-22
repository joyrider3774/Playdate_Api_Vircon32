/* *****************************************************************************
*  games/playpong/src/ngine/ngn_collisions.h                                  *
*  --------------------------------------------------------------------------- *
*  Direct port - no dialect changes needed.                                   *
***************************************************************************** */

#ifndef NGN_COLLISIONS_H_INCLUDED
#define NGN_COLLISIONS_H_INCLUDED

// SDK
#include "pd_api.h"
// Ngine
#include "ngn_defines.h"
#include "ngn_settings.h"

// Box collision between 2 sprites
bool NGN_Collisions_SpriteBox(LCDSprite* spr_a, LCDSprite* spr_b);

#endif // NGN_COLLISIONS_H_INCLUDED
