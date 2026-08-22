/* *****************************************************************************
*  Playdate_Api_Vircon32: "pd_api_sprite.h"                                    *
*  --------------------------------------------------------------------------- *
*  Stub of the real playdate_sprite subsystem. BREADTH-FIRST STUB PASS: see    *
*  CLAUDE.md and pd_api_sys.h's header comment for the one-typedef-per-field   *
*  pattern.                                                                    *
*                                                                              *
*  This is the subsystem hit hardest by the one-word by-value rule            *
*  (VIRCON32_C_DIALECT.md #4/#15): PDRect (4 floats) and LCDRect (4 ints) are  *
*  both passed AND returned by value throughout the real API. Every one       *
*  became pointer-based (b2Vec2 idiom, #15.2) - see the per-field comments     *
*  below for the exact before/after on each. This is the subsystem where      *
*  "recompile game source unaltered" breaks down hardest: getBounds() and     *
*  getCollideRect() in particular are extremely common idioms in real         *
*  Playdate game code (`PDRect r = playdate->sprite->getBounds(s);`), and      *
*  every such call site needs editing to the out-pointer form.                *
*                                                                              *
*  LCDSpriteDrawFunction is a GAME-PROVIDED callback whose real signature      *
*  also takes two PDRect by value ("bounds", "drawrect") - same conversion     *
*  applies to callbacks, not just API entry points.                          *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef PD_API_SPRITE_H
    #define PD_API_SPRITE_H

    #include "pd_api_core.h"
    #include "pd_api_gfx.h"
// *****************************************************************************


typedef int SpriteCollisionResponseType;
#define kCollisionTypeSlide   0
#define kCollisionTypeFreeze  1
#define kCollisionTypeOverlap 2
#define kCollisionTypeBounce  3

struct CollisionPoint { float x; float y; };
struct CollisionVector { int x; int y; };

struct LCDSprite;
struct LCDTileMap;   // out of scope (see pd_api_gfx.h video/tilemap note); opaque pointer type only

struct SpriteCollisionInfo
{
    LCDSprite* sprite;
    LCDSprite* other;
    SpriteCollisionResponseType responseType;
    int overlaps;
    float ti;
    CollisionPoint move;
    CollisionVector normal;
    CollisionPoint touch;
    PDRect spriteRect;
    PDRect otherRect;
};

struct SpriteQueryInfo
{
    LCDSprite* sprite;
    float ti1;
    float ti2;
    CollisionPoint entryPoint;
    CollisionPoint exitPoint;
};

// callback signatures - LCDSpriteDrawFunction's real signature takes two
// PDRect BY VALUE ("bounds", "drawrect"); converted to pointers, see file header
typedef void(LCDSprite*, PDRect*, PDRect*) LCDSpriteDrawFunc;
typedef void(LCDSprite*) LCDSpriteUpdateFunc;
typedef SpriteCollisionResponseType(LCDSprite*, LCDSprite*) LCDSpriteCollisionFilterFunc;

// -----------------------------------------------------------------------------
//   one typedef per field's signature
// -----------------------------------------------------------------------------

typedef void(int) Spr_SetAlwaysRedrawFunc;
typedef void(LCDRect*) Spr_AddDirtyRectFunc;                       // was: LCDRect dirtyRect (by value)
typedef void(void) Spr_DrawSpritesFunc;
typedef void(void) Spr_UpdateAndDrawSpritesFunc;

typedef LCDSprite*(void) Spr_NewSpriteFunc;
typedef void(LCDSprite*) Spr_FreeSpriteFunc;
typedef LCDSprite*(LCDSprite*) Spr_CopyFunc;

typedef void(LCDSprite*) Spr_AddSpriteFunc;
typedef void(LCDSprite*) Spr_RemoveSpriteFunc;
typedef void(LCDSprite**, int) Spr_RemoveSpritesFunc;
typedef void(void) Spr_RemoveAllSpritesFunc;
typedef int(void) Spr_GetSpriteCountFunc;

typedef void(LCDSprite*, PDRect*) Spr_SetBoundsFunc;                // was: PDRect bounds (by value)
typedef void(LCDSprite*, PDRect*) Spr_GetBoundsFunc;                // was: returned PDRect by value -> out-pointer
typedef void(LCDSprite*, float, float) Spr_MoveToFunc;
typedef void(LCDSprite*, float, float) Spr_MoveByFunc;

typedef void(LCDSprite*, LCDBitmap*, LCDBitmapFlip) Spr_SetImageFunc;
typedef LCDBitmap*(LCDSprite*) Spr_GetImageFunc;
typedef void(LCDSprite*, float, float) Spr_SetSizeFunc;
typedef void(LCDSprite*, int) Spr_SetZIndexFunc;
typedef int(LCDSprite*) Spr_GetZIndexFunc;

typedef void(LCDSprite*, LCDBitmapDrawMode) Spr_SetDrawModeFunc;
typedef void(LCDSprite*, LCDBitmapFlip) Spr_SetImageFlipFunc;
typedef LCDBitmapFlip(LCDSprite*) Spr_GetImageFlipFunc;
typedef void(LCDSprite*, LCDBitmap*) Spr_SetStencilFunc;

typedef void(LCDSprite*, LCDRect*) Spr_SetClipRectFunc;             // was: LCDRect clipRect (by value)
typedef void(LCDSprite*) Spr_ClearClipRectFunc;
typedef void(LCDRect*, int, int) Spr_SetClipRectsInRangeFunc;       // was: LCDRect clipRect (by value)
typedef void(int, int) Spr_ClearClipRectsInRangeFunc;

typedef void(LCDSprite*, int) Spr_SetUpdatesEnabledFunc;
typedef int(LCDSprite*) Spr_UpdatesEnabledFunc;
typedef void(LCDSprite*, int) Spr_SetCollisionsEnabledFunc;
typedef int(LCDSprite*) Spr_CollisionsEnabledFunc;
typedef void(LCDSprite*, int) Spr_SetVisibleFunc;
typedef int(LCDSprite*) Spr_IsVisibleFunc;
typedef void(LCDSprite*, int) Spr_SetOpaqueFunc;
typedef void(LCDSprite*) Spr_MarkDirtyFunc;

typedef void(LCDSprite*, int) Spr_SetTagFunc;
typedef int(LCDSprite*) Spr_GetTagFunc;

typedef void(LCDSprite*, int) Spr_SetIgnoresDrawOffsetFunc;

typedef void(LCDSprite*, LCDSpriteUpdateFunc*) Spr_SetUpdateFunctionFunc;
typedef void(LCDSprite*, LCDSpriteDrawFunc*) Spr_SetDrawFunctionFunc;

typedef void(LCDSprite*, float*, float*) Spr_GetPositionFunc;

typedef void(void) Spr_ResetCollisionWorldFunc;

typedef void(LCDSprite*, PDRect*) Spr_SetCollideRectFunc;           // was: PDRect collideRect (by value)
typedef void(LCDSprite*, PDRect*) Spr_GetCollideRectFunc;           // was: returned PDRect by value -> out-pointer
typedef void(LCDSprite*) Spr_ClearCollideRectFunc;

typedef void(LCDSprite*, LCDSpriteCollisionFilterFunc*) Spr_SetCollisionResponseFunctionFunc;
typedef SpriteCollisionInfo*(LCDSprite*, float, float, float*, float*, int*) Spr_CheckCollisionsFunc;
typedef LCDSprite**(float, float, int*) Spr_QuerySpritesAtPointFunc;
typedef LCDSprite**(float, float, float, float, int*) Spr_QuerySpritesInRectFunc;
typedef LCDSprite**(float, float, float, float, int*) Spr_QuerySpritesAlongLineFunc;
typedef SpriteQueryInfo*(float, float, float, float, int*) Spr_QuerySpriteInfoAlongLineFunc;
typedef LCDSprite**(LCDSprite*, int*) Spr_OverlappingSpritesFunc;
typedef LCDSprite**(int*) Spr_AllOverlappingSpritesFunc;

typedef void(LCDSprite*, int*) Spr_SetStencilPatternFunc;           // was: uint8_t pattern[8] -> decays to int*
typedef void(LCDSprite*) Spr_ClearStencilFunc;

typedef void(LCDSprite*, void*) Spr_SetUserdataFunc;
typedef void*(LCDSprite*) Spr_GetUserdataFunc;

typedef void(LCDSprite*, LCDBitmap*, int) Spr_SetStencilImageFunc;

typedef void(LCDSprite*, float, float) Spr_SetCenterFunc;
typedef void(LCDSprite*, float*, float*) Spr_GetCenterFunc;

typedef void(LCDSprite*, LCDTileMap*) Spr_SetTilemapFunc;
typedef LCDTileMap*(LCDSprite*) Spr_GetTilemapFunc;

// -----------------------------------------------------------------------------

struct playdate_sprite
{
    Spr_SetAlwaysRedrawFunc* setAlwaysRedraw;
    Spr_AddDirtyRectFunc* addDirtyRect;
    Spr_DrawSpritesFunc* drawSprites;
    Spr_UpdateAndDrawSpritesFunc* updateAndDrawSprites;

    Spr_NewSpriteFunc* newSprite;
    Spr_FreeSpriteFunc* freeSprite;
    Spr_CopyFunc* copy;

    Spr_AddSpriteFunc* addSprite;
    Spr_RemoveSpriteFunc* removeSprite;
    Spr_RemoveSpritesFunc* removeSprites;
    Spr_RemoveAllSpritesFunc* removeAllSprites;
    Spr_GetSpriteCountFunc* getSpriteCount;

    Spr_SetBoundsFunc* setBounds;
    Spr_GetBoundsFunc* getBounds;
    Spr_MoveToFunc* moveTo;
    Spr_MoveByFunc* moveBy;

    Spr_SetImageFunc* setImage;
    Spr_GetImageFunc* getImage;
    Spr_SetSizeFunc* setSize;
    Spr_SetZIndexFunc* setZIndex;
    Spr_GetZIndexFunc* getZIndex;

    Spr_SetDrawModeFunc* setDrawMode;
    Spr_SetImageFlipFunc* setImageFlip;
    Spr_GetImageFlipFunc* getImageFlip;
    Spr_SetStencilFunc* setStencil;

    Spr_SetClipRectFunc* setClipRect;
    Spr_ClearClipRectFunc* clearClipRect;
    Spr_SetClipRectsInRangeFunc* setClipRectsInRange;
    Spr_ClearClipRectsInRangeFunc* clearClipRectsInRange;

    Spr_SetUpdatesEnabledFunc* setUpdatesEnabled;
    Spr_UpdatesEnabledFunc* updatesEnabled;
    Spr_SetCollisionsEnabledFunc* setCollisionsEnabled;
    Spr_CollisionsEnabledFunc* collisionsEnabled;
    Spr_SetVisibleFunc* setVisible;
    Spr_IsVisibleFunc* isVisible;
    Spr_SetOpaqueFunc* setOpaque;
    Spr_MarkDirtyFunc* markDirty;

    Spr_SetTagFunc* setTag;
    Spr_GetTagFunc* getTag;

    Spr_SetIgnoresDrawOffsetFunc* setIgnoresDrawOffset;

    Spr_SetUpdateFunctionFunc* setUpdateFunction;
    Spr_SetDrawFunctionFunc* setDrawFunction;

    Spr_GetPositionFunc* getPosition;

    Spr_ResetCollisionWorldFunc* resetCollisionWorld;

    Spr_SetCollideRectFunc* setCollideRect;
    Spr_GetCollideRectFunc* getCollideRect;
    Spr_ClearCollideRectFunc* clearCollideRect;

    Spr_SetCollisionResponseFunctionFunc* setCollisionResponseFunction;
    Spr_CheckCollisionsFunc* checkCollisions;
    Spr_CheckCollisionsFunc* moveWithCollisions;                    // same shape as checkCollisions
    Spr_QuerySpritesAtPointFunc* querySpritesAtPoint;
    Spr_QuerySpritesInRectFunc* querySpritesInRect;
    Spr_QuerySpritesAlongLineFunc* querySpritesAlongLine;
    Spr_QuerySpriteInfoAlongLineFunc* querySpriteInfoAlongLine;
    Spr_OverlappingSpritesFunc* overlappingSprites;
    Spr_AllOverlappingSpritesFunc* allOverlappingSprites;

    Spr_SetStencilPatternFunc* setStencilPattern;
    Spr_ClearStencilFunc* clearStencil;

    Spr_SetUserdataFunc* setUserdata;
    Spr_GetUserdataFunc* getUserdata;

    Spr_SetStencilImageFunc* setStencilImage;

    Spr_SetCenterFunc* setCenter;
    Spr_GetCenterFunc* getCenter;

    Spr_SetTilemapFunc* setTilemap;
    Spr_GetTilemapFunc* getTilemap;
};


// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
