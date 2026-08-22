/* *****************************************************************************
*  games/retrotime/src/SDL_HelperTypes.h                                      *
*  --------------------------------------------------------------------------- *
*  Port of the original SDL_HelperTypes.h - two small POD structs used         *
*  throughout the game for point/rect math. Dropped the `typedef struct X X;`  *
*  lines (rejected on this dialect - a bare tag is directly usable as a type    *
*  once defined, matching every other port in this project, e.g.               *
*  games/rubido/src/cselector.h's own header comment). Both are 2/4-word       *
*  structs, so any function that upstream RETURNED one of these by value       *
*  needed the out-pointer conversion (VIRCON32_C_DIALECT.md's b2Vec2 idiom) at  *
*  every call site - see CImage.h/CSprites.h's own header comments.           *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef SDL_HELPERTYPES
    #define SDL_HELPERTYPES

struct SDL_Point {
	int x;
	int y;
};

struct SDL_Rect {
	int x;
	int y;
	int w;
	int h;
};

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
