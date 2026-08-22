/* *****************************************************************************
*  games/retrotime/src/Vec2F.h                                                *
*  --------------------------------------------------------------------------- *
*  Port of the original Vec2F.h/.c. `Vec2F` is 2 words (two floats), so every  *
*  function that upstream took/returned it BY VALUE is a hard compile error    *
*  here (VIRCON32_C_DIALECT.md SS15.1) - `clampVec2F`/`length` both converted   *
*  to the out-pointer/in-pointer idiom. This ripples into every call site      *
*  across all 8 games (mostly `CSprites_GetSpriteLocation`, position math).    *
*  Dropped the `typedef struct Vec2F Vec2F;` line (bare tag works once         *
*  defined, matches every other port - see SDL_HelperTypes.h's own comment).   *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef VEC2F_H
    #define VEC2F_H

struct Vec2F {
	float x;
	float y;
};

float clampFloat( float value, float min, float max );
void clampVec2F( Vec2F* value, Vec2F* min, Vec2F* max, Vec2F* out );
float length( Vec2F* value );

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
