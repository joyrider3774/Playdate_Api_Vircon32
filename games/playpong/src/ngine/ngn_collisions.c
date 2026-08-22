/* *****************************************************************************
*  games/playpong/src/ngine/ngn_collisions.c                                  *
*  --------------------------------------------------------------------------- *
*  Port of the original ngn_collisions.c. Dialect changes:                    *
*   - `PDRect bounds = playdate->sprite->getBounds(spr_a);` (by-value return, *
*     4 floats = 4 words, over this platform's 1-word function-boundary       *
*     limit) -> the out-pointer form                                         *
*     (`PDRect bounds; playdate->sprite->getBounds(spr_a, &bounds);`),        *
*     matching `pd_api_sprite.h`'s own `Spr_GetBoundsFunc` signature          *
*     (VIRCON32_C_DIALECT.md SS15.2's b2Vec2-style out-pointer idiom).         *
*   - `fabs`/`fabsf` -> `fabs` (this dialect's math.h has no `f`-suffixed     *
*     functions at all - everything is already single-precision `float`).    *
***************************************************************************** */

// Ngine
#include "ngn_collisions.h"

// Box collision between 2 sprites
bool NGN_Collisions_SpriteBox(LCDSprite* spr_a, LCDSprite* spr_b)
{
    if (!spr_a || !spr_b) return false;

    PDRect bounds;

    // Variables for the first sprite (a)
    playdate->sprite->getBounds(spr_a, &bounds);
    float w1 = bounds.width;
    float h1 = bounds.height;
    float x1 = (bounds.x + (w1 / 2.0));
    float y1 = (bounds.y + (h1 / 2.0));

    // Variables for the second sprite (b)
    playdate->sprite->getBounds(spr_b, &bounds);
    float w2 = bounds.width;
    float h2 = bounds.height;
    float x2 = (bounds.x + (w2 / 2.0));
    float y2 = (bounds.y + (h2 / 2.0));

    // Previous calculations (distance between sprites)
    Vector2 distance;
    distance.x = fabs(x1 - x2);
    distance.y = fabs(y1 - y2);
    // Previous calculations (collision box size)
    Size2 collision_size;
    collision_size.width = (w1 / 2.0) + (w2 / 2.0);
    collision_size.height = (h1 / 2.0) + (h2 / 2.0);

    // Check if there's a collision
    if ((distance.x < collision_size.width) && (distance.y < collision_size.height)) {
        return true;
    } else {
        return false;
    }
}
