/* *****************************************************************************
*  games/playpong/src/ngine/ngn_defines.h                                     *
*  --------------------------------------------------------------------------- *
*  Port of the original ngn_defines.h. Dialect changes:                       *
*   - Dropped the `#ifndef bool #define bool uint8_t ... #endif` workaround   *
*     entirely - `bool`/`true`/`false` are native, built-in types on this     *
*     platform (VIRCON32_C_DIALECT.md SS2), no shim needed at all.             *
*   - Dropped the `f` suffix from every float literal (`3.14159265f` ->       *
*     `3.14159265`) - this dialect rejects float-literal suffixes             *
*     (established since games/playing-with-blocks).                         *
*   - `typedef struct Vector2 {...} Vector2;` / `typedef struct Size2 {...}   *
*     Size2;` (named struct + typedef of the SAME name) -> bare, non-typedef'd*
*     `struct Vector2 {...};` / `struct Size2 {...};` - the tag is directly   *
*     usable as a type once defined (VIRCON32_C_DIALECT.md's "struct is a     *
*     definition-only keyword" rule, matches every other port's convention   *
*     of never keeping a redundant same-name typedef).                       *
***************************************************************************** */

#ifndef NGN_DEFINES_H_INCLUDED
#define NGN_DEFINES_H_INCLUDED

// SDK
#include "pd_api.h"

// Math constants
#define PI 3.14159265
#define DEG2RAD (PI / 180.0)
#define RAD2DEG (180.0 / PI)

// Screen parameters
#define SCR_WIDTH 400
#define SCR_HEIGHT 240

// Pointer to the SDK API
extern PlaydateAPI* playdate;

// Vector2
struct Vector2
{
    float x;
    float y;
};

// Size2
struct Size2
{
    float width;
    float height;
};

#endif // NGN_DEFINES_H_INCLUDED
