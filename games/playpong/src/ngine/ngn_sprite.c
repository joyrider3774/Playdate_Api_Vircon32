/* *****************************************************************************
*  games/playpong/src/ngine/ngn_sprite.c                                      *
*  --------------------------------------------------------------------------- *
*  Direct port - no dialect changes needed at all. `newSprite`/`setImage`/    *
*  `moveTo`/`addSprite`/`removeSprite`/`freeSprite` all already match this    *
*  shim's real `playdate_sprite` signatures exactly.                          *
***************************************************************************** */

// Ngine
#include "ngn_sprite.h"

// Creates a new sprite from the given image
LCDSprite* NGN_Sprite_Create(LCDBitmap* img, float x, float y)
{
    if (!img) return NULL;

    LCDSprite* spr = playdate->sprite->newSprite();
    playdate->sprite->setImage(spr, img, kBitmapUnflipped);
    playdate->sprite->moveTo(spr, x, y);
    playdate->sprite->addSprite(spr);

    return spr;
}

// Removes the given sprite
void NGN_Sprite_Delete(LCDSprite* spr)
{
    if (!spr) return;

    playdate->sprite->removeSprite(spr);

    playdate->sprite->freeSprite(spr);
    spr = NULL;
}
