/* *****************************************************************************
*  games/playpong/src/ngine/ngn_sprite.h                                      *
*  --------------------------------------------------------------------------- *
*  Direct port - no dialect changes needed at all.                            *
***************************************************************************** */

#ifndef NGN_SPRITE_H_INCLUDED
#define NGN_SPRITE_H_INCLUDED

// SDK
#include "pd_api.h"
// Ngine
#include "ngn_defines.h"
#include "ngn_settings.h"

// Creates a new sprite from the given image
LCDSprite* NGN_Sprite_Create(LCDBitmap* img, float x, float y);

// Removes the given sprite
void NGN_Sprite_Delete(LCDSprite* spr);

#endif // NGN_SPRITE_H_INCLUDED
