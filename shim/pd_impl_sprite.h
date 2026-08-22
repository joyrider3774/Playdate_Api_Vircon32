/* *****************************************************************************
*  Playdate_Api_Vircon32: "shim/pd_impl_sprite.h"                              *
*  --------------------------------------------------------------------------- *
*  Real implementation of playdate_sprite: full lifecycle, position/bounds/    *
*  z-order/visibility, update+draw dispatch, and an AABB collision world.      *
*  A sprite with no `image` but a `drawFunction` (the crisp-game-lib-style     *
*  pattern - draw custom shapes via playdate->graphics primitives inside the   *
*  callback) draws via that callback; a plain `setImage()`-only sprite (the    *
*  far more common real-world pattern - see games/playpong's own              *
*  NGN_Sprite_Create) draws its bitmap directly via                           *
*  pd_impl_gfx_drawBitmap() (hence this file now #includes                    *
*  pd_impl_bitmap.h). BOTH paths are real, not just the drawFunction one -     *
*  see CLAUDE.md's "sprite image drawing" entry for why the image path was     *
*  missing for several sessions (a bare comment, "bitmap drawing not          *
*  implemented yet") without any prior port surfacing it: every earlier       *
*  sprite-heavy port either used setDrawFunction throughout (the sprite       *
*  probes) or didn't rely on drawSprites() for its own bitmaps at all         *
*  (several games draw bitmaps directly via playdate->graphics->drawBitmap    *
*  instead of through a sprite) - games/playpong was the first port whose     *
*  entire visual output is plain image-only sprites end to end.              *
*                                                                              *
*  Storage: a fixed pool (PD_MAX_SPRITES) rather than malloc'd nodes - simple, *
*  no allocator bugs, and Vircon32's tiny RAM budget makes a generous fixed    *
*  cap perfectly reasonable for this platform's realistic sprite counts.       *
*                                                                              *
*  Collision: NOT a true continuous swept-AABB (unlike the real API's         *
*  implication via the `ti` time-of-impact field) - a discrete N-step          *
*  interpolation along the straight path from current to goal position,       *
*  stopping at the last step that didn't overlap anything, then trying an     *
*  axis-separated "slide" from there. Simpler and easier to get right than    *
*  exact swept-AABB math, and accurate enough at the per-frame movement        *
*  speeds real games use - but it can theoretically miss a very fast-moving   *
*  thin sprite tunneling through a thin obstacle between steps (increase      *
*  PD_COLLISION_STEPS if that turns out to matter for a real game). Response   *
*  types slide/freeze are both handled by this same axis-slide path (not      *
*  distinctly - freeze doesn't yet fully stop rather than sliding on the      *
*  open axis); overlap correctly never blocks movement; bounce is NOT         *
*  implemented (falls back to freeze/slide's blocking behavior, no velocity   *
*  reflection) - all documented simplifications, not the full real API.       *
***************************************************************************** */

// *****************************************************************************
    #ifndef PD_IMPL_SPRITE_H
    #define PD_IMPL_SPRITE_H

    #include "../include/pd_api.h"
    #include "misc.h"
    // real bug fix (see CLAUDE.md "sprite image drawing" entry): drawSprites()
    // needs pd_impl_gfx_drawBitmap() for the plain-image sprite path below -
    // included here (guarded, so a harmless no-op if the includer already
    // pulled it in first, e.g. via pd_impl_all.h's own ordering) so this file
    // stays correct standalone too, not just when bitmap.h happens to be
    // included first by whoever includes this file.
    #include "pd_impl_bitmap.h"
// *****************************************************************************


// same guarded fallback definition pd_impl_bitmap.h/pd_impl_framebuffer.h/
// pd_impl_text.h each already carry, so this file works self-contained
// regardless of include order - see pd_impl.h's own copy for the full
// explanation of what these mean
#ifndef PD_SCREEN_OFFSET_X
int g_pd_drawOffsetX = 0;
int g_pd_drawOffsetY = 0;

#define PD_SCREEN_OFFSET_X (((screen_width  - LCD_COLUMNS) / 2) + g_pd_drawOffsetX)
#define PD_SCREEN_OFFSET_Y (((screen_height - LCD_ROWS) / 2) + g_pd_drawOffsetY)
#endif

#define PD_MAX_SPRITES 128
#define PD_COLLISION_STEPS 16
#define PD_MAX_COLLISION_HITS 16

struct LCDSprite
{
    bool inUse;    // pool slot occupied?
    bool active;   // added via addSprite (drawn/updated/collided)?

    float x, y;             // CENTER position (moveTo/moveBy target)
    float width, height;    // bounds size
    float centerX, centerY; // normalized anchor within bounds, default (0.5,0.5)

    LCDBitmap* image;
    LCDBitmapFlip imageFlip;
    LCDBitmapDrawMode drawMode;

    int zIndex;
    bool visible;
    bool updatesEnabled;
    bool collisionsEnabled;
    bool opaque;
    int tag;
    bool ignoresDrawOffset;
    void* userdata;

    bool hasCollideRect;
    PDRect collideRect; // offset+size relative to bounds top-left

    bool hasClipRect;   // session 6: see setClipRect below
    LCDRect clipRect;
    LCDBitmap* stencil;  // session 6: see setStencil below; NULL = none
    int stencilTile;

    LCDSpriteUpdateFunc* updateFunction;
    LCDSpriteDrawFunc* drawFunction;
    LCDSpriteCollisionFilterFunc* collisionResponseFunction;
};

LCDSprite[PD_MAX_SPRITES] g_pd_spritePool;
LCDSprite*[PD_MAX_SPRITES] g_pd_activeSprites;
int g_pd_activeSpriteCount = 0;

// session 6: pd_impl_context.h owns the actual clip-rect/stencil SOFTWARE
// state (see that file - no scissor/stencil hardware exists on this GPU
// either) - this file can't #include that one directly (context.h already
// includes bitmap.h/text.h, and pulling it in here for two functions would
// be a heavy one-way dependency for no real benefit), so it reaches the
// same mechanism through a small function-pointer hook instead, wired by
// pd_impl_all.h once both subsystems are initialized. A sprite's clip rect
// / stencil REPLACES (not composes with) whatever the game may have set at
// the playdate->graphics level for the duration of that one sprite's draw
// call, then is cleared - not saved/restored - afterward; simplification
// accepted since games mixing global graphics-level clipping with
// per-sprite clipping in the same frame is a very unusual combination.
typedef void(LCDRect*) SpriteClipSetHookFunc;
typedef void(void) SpriteClipClearHookFunc;
typedef void(LCDBitmap*) SpriteStencilSetHookFunc;
typedef void(void) SpriteStencilClearHookFunc;
// same shape as pd_impl_context.h's pd_impl_ctx_drawBitmap - see this
// hook's own setter comment for why the plain-image sprite path (below)
// needs it instead of calling pd_impl_gfx_drawBitmap directly
typedef void(LCDBitmap*, int, int, LCDBitmapFlip) SpriteDrawBitmapHookFunc;

SpriteClipSetHookFunc* g_pd_sprite_clipSetHook = NULL;
SpriteClipClearHookFunc* g_pd_sprite_clipClearHook = NULL;
SpriteStencilSetHookFunc* g_pd_sprite_stencilSetHook = NULL;
SpriteStencilClearHookFunc* g_pd_sprite_stencilClearHook = NULL;
SpriteDrawBitmapHookFunc* g_pd_sprite_drawBitmapHook = NULL;

void pd_impl_sprite_setClipHooks( SpriteClipSetHookFunc* setHook, SpriteClipClearHookFunc* clearHook )
{
    g_pd_sprite_clipSetHook = setHook;
    g_pd_sprite_clipClearHook = clearHook;
}

void pd_impl_sprite_setStencilHooks( SpriteStencilSetHookFunc* setHook, SpriteStencilClearHookFunc* clearHook )
{
    g_pd_sprite_stencilSetHook = setHook;
    g_pd_sprite_stencilClearHook = clearHook;
}

// REAL BUG FIX (user report: sprite images ignore the clip rect entirely,
// most visible in games/retrotime's Toady/Frogger mini-game): the plain-
// image sprite draw path (below) called pd_impl_gfx_drawBitmap() directly
// - the RAW draw primitive, with NO clip-rect bounding-box check at all -
// instead of pd_impl_ctx_drawBitmap() (pd_impl_context.h), the wrapper
// every OTHER bitmap draw path (a game's own direct pd->graphics->drawBitmap
// calls) already goes through, which rejects the draw outright when the
// bitmap's full bounding box can't possibly touch the current clip rect
// (same cheap bounding-box-reject strategy as drawLine/fillPolygon/text -
// not pixel-exact clipping, but enough to stop something fully outside the
// clip rect from drawing at all). pd_impl_sprite.h can't cleanly #include
// pd_impl_context.h (same one-way-dependency reasoning as the clip/stencil
// hooks above), so this is wired the same way: a hook pd_impl_all.h sets
// once both subsystems are initialized, defaulting to the unchecked raw
// primitive only if something calls sprite drawing before that wiring has
// run at all (should never happen via pd_impl_init_all, kept only as a
// safe fallback rather than a null-pointer trap).
void pd_impl_sprite_setDrawBitmapHook( SpriteDrawBitmapHookFunc* hook )
{
    g_pd_sprite_drawBitmapHook = hook;
}


// =============================================================================
//   LIFECYCLE
// =============================================================================


LCDSprite* pd_impl_sprite_newSprite()
{
    for( int i = 0; i < PD_MAX_SPRITES; i++ )
    {
        if( !g_pd_spritePool[i].inUse )
        {
            LCDSprite* s = &g_pd_spritePool[i];
            s->inUse = true;
            s->active = false;
            s->x = 0.0; s->y = 0.0;
            s->width = 0.0; s->height = 0.0;
            s->centerX = 0.5; s->centerY = 0.5;
            s->image = NULL;
            s->imageFlip = kBitmapUnflipped;
            s->drawMode = kDrawModeCopy;
            s->zIndex = 0;
            s->visible = true;
            s->updatesEnabled = true;
            s->collisionsEnabled = true;
            s->opaque = false;
            s->tag = 0;
            s->ignoresDrawOffset = false;
            s->userdata = NULL;
            s->hasCollideRect = false;
            s->hasClipRect = false;
            s->stencil = NULL;
            s->stencilTile = 0;
            s->updateFunction = NULL;
            s->drawFunction = NULL;
            s->collisionResponseFunction = NULL;
            return s;
        }
    }
    return NULL; // pool exhausted
}

void pd_impl_sprite_removeSprite( LCDSprite* sprite );

void pd_impl_sprite_freeSprite( LCDSprite* sprite )
{
    if( sprite == NULL ) return;
    pd_impl_sprite_removeSprite( sprite );
    sprite->inUse = false;
}

LCDSprite* pd_impl_sprite_copy( LCDSprite* sprite )
{
    LCDSprite* s = pd_impl_sprite_newSprite();
    if( s == NULL ) return NULL;

    *s = *sprite;
    s->inUse = true;
    s->active = false; // copies are not automatically added to the sprite list, matches real API

    return s;
}

void pd_impl_sprite_addSprite( LCDSprite* sprite )
{
    if( sprite->active ) return;
    if( g_pd_activeSpriteCount >= PD_MAX_SPRITES ) return;

    g_pd_activeSprites[g_pd_activeSpriteCount] = sprite;
    g_pd_activeSpriteCount++;
    sprite->active = true;
}

void pd_impl_sprite_removeSprite( LCDSprite* sprite )
{
    if( !sprite->active ) return;

    int foundIndex = -1;
    for( int i = 0; i < g_pd_activeSpriteCount; i++ )
      if( g_pd_activeSprites[i] == sprite )
        foundIndex = i;

    if( foundIndex >= 0 )
    {
        for( int i = foundIndex; i < g_pd_activeSpriteCount - 1; i++ )
          g_pd_activeSprites[i] = g_pd_activeSprites[i + 1];
        g_pd_activeSpriteCount--;
    }

    sprite->active = false;
}

void pd_impl_sprite_removeSprites( LCDSprite** sprites, int count )
{
    for( int i = 0; i < count; i++ )
      pd_impl_sprite_removeSprite( sprites[i] );
}

void pd_impl_sprite_removeAllSprites()
{
    for( int i = 0; i < g_pd_activeSpriteCount; i++ )
      g_pd_activeSprites[i]->active = false;
    g_pd_activeSpriteCount = 0;
}

int pd_impl_sprite_getSpriteCount()
{
    return g_pd_activeSpriteCount;
}


// =============================================================================
//   BOUNDS / POSITION
// =============================================================================


void pd_impl_sprite_getBounds( LCDSprite* sprite, PDRect* out )
{
    out->width = sprite->width;
    out->height = sprite->height;
    out->x = sprite->x - sprite->width * sprite->centerX;
    out->y = sprite->y - sprite->height * sprite->centerY;
}

void pd_impl_sprite_setBounds( LCDSprite* sprite, PDRect* bounds )
{
    sprite->width = bounds->width;
    sprite->height = bounds->height;
    sprite->x = bounds->x + bounds->width * sprite->centerX;
    sprite->y = bounds->y + bounds->height * sprite->centerY;
}

void pd_impl_sprite_moveTo( LCDSprite* sprite, float x, float y )
{
    sprite->x = x;
    sprite->y = y;
}

void pd_impl_sprite_moveBy( LCDSprite* sprite, float dx, float dy )
{
    sprite->x = sprite->x + dx;
    sprite->y = sprite->y + dy;
}

void pd_impl_sprite_setSize( LCDSprite* sprite, float width, float height )
{
    sprite->width = width;
    sprite->height = height;
}

void pd_impl_sprite_setCenter( LCDSprite* sprite, float x, float y )
{
    sprite->centerX = x;
    sprite->centerY = y;
}

void pd_impl_sprite_getCenter( LCDSprite* sprite, float* x, float* y )
{
    if( x != NULL ) *x = sprite->centerX;
    if( y != NULL ) *y = sprite->centerY;
}

void pd_impl_sprite_getPosition( LCDSprite* sprite, float* x, float* y )
{
    if( x != NULL ) *x = sprite->x;
    if( y != NULL ) *y = sprite->y;
}


// =============================================================================
//   APPEARANCE
// =============================================================================


void pd_impl_sprite_setImage( LCDSprite* sprite, LCDBitmap* image, LCDBitmapFlip flip )
{
    sprite->image = image;
    sprite->imageFlip = flip;

    // REAL BUG FIX (found while porting games/playpong, chased down after
    // the drawSprites() image-drawing fix above made the SYMPTOM visible for
    // the first time - see CLAUDE.md's "sprite image drawing" entry): the
    // real API's setImage() auto-sizes the sprite's bounds to the image's
    // own dimensions, keeping the CURRENT position/anchor fixed - confirmed
    // against the reference `Playdate_Api_SDL2` implementation
    // (pd_api_sprite.cpp's own `pd_api_sprite_setImage`, which calls
    // `setBounds(x - w*centerX, y - h*centerY, w, h)` right after assigning
    // the bitmap). This shim's own setImage never did that at all - width/
    // height silently stayed at newSprite()'s 0,0 default forever unless a
    // game separately called setSize()/setBounds() itself - which nothing
    // in this shim's own sprite-drawing path could ever expose as a visible
    // bug before now, since no `image`-only sprite drew anything at all
    // until the fix above. The consequence once sprites DO draw: getBounds()
    // computes `x - width*centerX` = `x - 0` = the sprite's CENTER position,
    // not its top-left - every image sprite drew shifted right/down by
    // exactly half its own width/height instead of at its intended
    // top-left corner (confirmed exactly this way via a real screenshot -
    // games/playpong's full-screen splash images showed only their
    // bottom-right quarter, in the bottom-right quadrant of the screen).
    if( image != NULL )
    {
        sprite->width = image->width;
        sprite->height = image->height;
    }
}

LCDBitmap* pd_impl_sprite_getImage( LCDSprite* sprite )
{
    return sprite->image;
}

void pd_impl_sprite_setZIndex( LCDSprite* sprite, int zIndex )
{
    sprite->zIndex = zIndex;
}

int pd_impl_sprite_getZIndex( LCDSprite* sprite )
{
    return sprite->zIndex;
}

void pd_impl_sprite_setDrawMode( LCDSprite* sprite, LCDBitmapDrawMode mode )
{
    sprite->drawMode = mode;
}

void pd_impl_sprite_setImageFlip( LCDSprite* sprite, LCDBitmapFlip flip )
{
    sprite->imageFlip = flip;
}

LCDBitmapFlip pd_impl_sprite_getImageFlip( LCDSprite* sprite )
{
    return sprite->imageFlip;
}

void pd_impl_sprite_setUpdatesEnabled( LCDSprite* sprite, int flag )
{
    sprite->updatesEnabled = (flag != 0);
}

int pd_impl_sprite_updatesEnabled( LCDSprite* sprite )
{
    return sprite->updatesEnabled;
}

void pd_impl_sprite_setCollisionsEnabled( LCDSprite* sprite, int flag )
{
    sprite->collisionsEnabled = (flag != 0);
}

int pd_impl_sprite_collisionsEnabled( LCDSprite* sprite )
{
    return sprite->collisionsEnabled;
}

void pd_impl_sprite_setVisible( LCDSprite* sprite, int flag )
{
    sprite->visible = (flag != 0);
}

int pd_impl_sprite_isVisible( LCDSprite* sprite )
{
    return sprite->visible;
}

void pd_impl_sprite_setOpaque( LCDSprite* sprite, int flag )
{
    sprite->opaque = (flag != 0);
}

void pd_impl_sprite_markDirty( LCDSprite* sprite )
{
    // no partial-redraw/dirty-rect tracking in this shim (everything redraws
    // every frame via drawSprites) - accepted as a no-op
}

void pd_impl_sprite_setTag( LCDSprite* sprite, int tag )
{
    sprite->tag = tag;
}

int pd_impl_sprite_getTag( LCDSprite* sprite )
{
    return sprite->tag;
}

void pd_impl_sprite_setIgnoresDrawOffset( LCDSprite* sprite, int flag )
{
    sprite->ignoresDrawOffset = (flag != 0);
}

void pd_impl_sprite_setUpdateFunction( LCDSprite* sprite, LCDSpriteUpdateFunc* func )
{
    sprite->updateFunction = func;
}

void pd_impl_sprite_setDrawFunction( LCDSprite* sprite, LCDSpriteDrawFunc* func )
{
    sprite->drawFunction = func;
}

void pd_impl_sprite_setUserdata( LCDSprite* sprite, void* userdata )
{
    sprite->userdata = userdata;
}

void* pd_impl_sprite_getUserdata( LCDSprite* sprite )
{
    return sprite->userdata;
}


// =============================================================================
//   DRAW / UPDATE DISPATCH
// =============================================================================


void pd_impl_sprite_drawSprites()
{
    // z-sort a working copy (insertion sort - sprite counts here are small,
    // O(n^2) is fine; see VIRCON32_C_DIALECT.md #16.3 on why cache-locality
    // tricks specifically buy nothing on this hardware, but algorithmic
    // complexity still matters - this is deliberately still O(n^2) not O(n^3))
    LCDSprite*[PD_MAX_SPRITES] sorted;
    for( int i = 0; i < g_pd_activeSpriteCount; i++ )
      sorted[i] = g_pd_activeSprites[i];

    for( int i = 1; i < g_pd_activeSpriteCount; i++ )
    {
        LCDSprite* key = sorted[i];
        int j = i - 1;
        while( j >= 0 && sorted[j]->zIndex > key->zIndex )
        {
            sorted[j + 1] = sorted[j];
            j--;
        }
        sorted[j + 1] = key;
    }

    for( int i = 0; i < g_pd_activeSpriteCount; i++ )
    {
        LCDSprite* sprite = sorted[i];
        if( !sprite->visible ) continue;

        PDRect bounds;
        pd_impl_sprite_getBounds( sprite, &bounds );

        // OPTIMIZATION (session: shim performance pass following the
        // games/bullethell port): real Playdate hardware automatically
        // skips a sprite's draw function entirely when its bounds don't
        // overlap the display at all - this shim called drawFunction
        // unconditionally for every active+visible sprite regardless of
        // position, even one the game has scrolled far off-camera. Any
        // graphics calls the draw function itself makes are already
        // safely clipped by pd_impl_context.h's fixes, but the function
        // CALL and whatever work it does before/around those calls
        // (recomputing positions, picking an animation frame, etc) still
        // ran for nothing. Matches real hardware behavior, not just a
        // performance tweak - a real Playdate game relying on off-screen
        // sprites NOT having their draw function called (a common pattern
        // for deferring expensive per-sprite work) would behave
        // differently here without this.
        float sx1 = bounds.x, sy1 = bounds.y;
        float sx2 = bounds.x + bounds.width, sy2 = bounds.y + bounds.height;
        float visX1 = (float)(-g_pd_drawOffsetX), visY1 = (float)(-g_pd_drawOffsetY);
        float visX2 = (float)(LCD_COLUMNS - g_pd_drawOffsetX), visY2 = (float)(LCD_ROWS - g_pd_drawOffsetY);
        bool spriteOnScreen = !(sx2 < visX1 || sx1 > visX2 || sy2 < visY1 || sy1 > visY2);

        if( spriteOnScreen && (sprite->drawFunction != NULL || sprite->image != NULL) )
        {
            bool pushedClip = false;
            if( sprite->hasClipRect && g_pd_sprite_clipSetHook != NULL )
            {
                g_pd_sprite_clipSetHook( &sprite->clipRect );
                pushedClip = true;
            }

            bool pushedStencil = false;
            if( sprite->stencil != NULL && g_pd_sprite_stencilSetHook != NULL )
            {
                g_pd_sprite_stencilSetHook( sprite->stencil );
                pushedStencil = true;
            }

            if( sprite->drawFunction != NULL )
            {
                // LCDSpriteDrawFunc takes PDRect* (pd_api_sprite.h - the real
                // API's by-value "PDRect bounds, PDRect drawrect" can't cross a
                // function boundary on this platform, see that header's comment)
                sprite->drawFunction( sprite, &bounds, &bounds ); // drawrect == bounds: no sub-rect dirty tracking
            }
            else
            {
                // REAL BUG FIX (found while porting games/playpong - a game
                // built entirely on plain setImage()-based sprites, never
                // setDrawFunction, went to a persistently black screen with
                // audio still working - see CLAUDE.md's "sprite image
                // drawing" entry for the full root-cause writeup): this
                // branch used to be a bare comment ("bitmap drawing not
                // implemented yet") - every sprite that only ever calls
                // setImage() (the ordinary, most common way to use a
                // Playdate sprite - see pd_helperfuncs-style NGN_Sprite_
                // Create wrappers throughout this project's ports) silently
                // drew NOTHING, every frame, forever. Bounds are already
                // top-left here (pd_impl_sprite_getBounds), matching
                // pd_impl_gfx_drawBitmap's own (x,y)-is-top-left contract.
                if( g_pd_sprite_drawBitmapHook != NULL )
                  g_pd_sprite_drawBitmapHook( sprite->image, (int)bounds.x, (int)bounds.y, sprite->imageFlip );
                else
                  pd_impl_gfx_drawBitmap( sprite->image, (int)bounds.x, (int)bounds.y, sprite->imageFlip );
            }

            if( pushedStencil ) g_pd_sprite_stencilClearHook();
            if( pushedClip ) g_pd_sprite_clipClearHook();
        }
    }
}

void pd_impl_sprite_updateAndDrawSprites()
{
    for( int i = 0; i < g_pd_activeSpriteCount; i++ )
    {
        LCDSprite* sprite = g_pd_activeSprites[i];
        if( sprite->updatesEnabled && sprite->updateFunction != NULL )
          sprite->updateFunction( sprite );
    }

    pd_impl_sprite_drawSprites();
}


// =============================================================================
//   COLLIDE RECT
// =============================================================================


void pd_impl_sprite_setCollideRect( LCDSprite* sprite, PDRect* rect )
{
    sprite->collideRect = *rect;
    sprite->hasCollideRect = true;
}

void pd_impl_sprite_getCollideRect( LCDSprite* sprite, PDRect* out )
{
    if( sprite->hasCollideRect )
      *out = sprite->collideRect;
    else
    {
        out->x = 0.0; out->y = 0.0; out->width = 0.0; out->height = 0.0;
    }
}

void pd_impl_sprite_clearCollideRect( LCDSprite* sprite )
{
    sprite->hasCollideRect = false;
}

void pd_impl_sprite_setCollisionResponseFunction( LCDSprite* sprite, LCDSpriteCollisionFilterFunc* func )
{
    sprite->collisionResponseFunction = func;
}


// =============================================================================
//   CLIP RECT + STENCIL (session 6) - real per-sprite state, applied around
//   that sprite's drawFunction call in drawSprites() via the hooks above
// =============================================================================


void pd_impl_sprite_setClipRect( LCDSprite* sprite, LCDRect* clipRect )
{
    sprite->clipRect = *clipRect;
    sprite->hasClipRect = true;
}

void pd_impl_sprite_clearClipRect( LCDSprite* sprite )
{
    sprite->hasClipRect = false;
}

// real API applies this to every currently-active sprite whose zIndex falls
// in [startZ, endZ] at the moment of the call (not "any sprite ever added to
// that range later") - matched here by writing the same per-sprite
// hasClipRect/clipRect fields the single-sprite version uses, just to every
// sprite in range at once, rather than tracking a separate range-list
void pd_impl_sprite_setClipRectsInRange( LCDRect* clipRect, int startZ, int endZ )
{
    for( int i = 0; i < g_pd_activeSpriteCount; i++ )
    {
        LCDSprite* s = g_pd_activeSprites[i];
        if( s->zIndex >= startZ && s->zIndex <= endZ )
        {
            s->clipRect = *clipRect;
            s->hasClipRect = true;
        }
    }
}

void pd_impl_sprite_clearClipRectsInRange( int startZ, int endZ )
{
    for( int i = 0; i < g_pd_activeSpriteCount; i++ )
    {
        LCDSprite* s = g_pd_activeSprites[i];
        if( s->zIndex >= startZ && s->zIndex <= endZ )
          s->hasClipRect = false;
    }
}

void pd_impl_sprite_setStencil( LCDSprite* sprite, LCDBitmap* stencil )
{
    sprite->stencil = stencil;
    sprite->stencilTile = 0;
}

void pd_impl_sprite_setStencilImage( LCDSprite* sprite, LCDBitmap* stencil, int tile )
{
    // `tile` accepted but not distinguished - same as the graphics-level
    // setStencilImage in pd_impl_context.h, see that file's comment
    sprite->stencil = stencil;
    sprite->stencilTile = tile;
}

// real (session 7 audit pass) - just setStencil(sprite, NULL), trivial
// given per-sprite stencil storage already exists
void pd_impl_sprite_clearStencil( LCDSprite* sprite )
{
    pd_impl_sprite_setStencil( sprite, NULL );
}

// safe no-ops (session 7 audit pass, see CLAUDE.md's setDrawMode entry for
// why every declared field gets wired to something now): no dirty-rect
// tracking anywhere in this shim (sprites always fully redraw already, so
// setAlwaysRedraw has no additional effect to apply - it's already the
// unconditional behavior), no raw uint8-pattern LCDPattern support
// (setStencilPattern - setStencil/setStencilImage, a full bitmap, are the
// real, working stencil path), and tilemap is out of scope entirely
// (matches pd_api_gfx.h's own placeholder playdate_tilemap).
void pd_impl_sprite_addDirtyRect( LCDRect* dirtyRect ) { }
void pd_impl_sprite_setAlwaysRedraw( int flag ) { }
void pd_impl_sprite_setStencilPattern( LCDSprite* sprite, int* pattern ) { }
void pd_impl_sprite_setTilemap( LCDSprite* sprite, LCDTileMap* tilemap ) { }
LCDTileMap* pd_impl_sprite_getTilemap( LCDSprite* sprite )
{
    return NULL;
}


// =============================================================================
//   COLLISION WORLD - see file header for the discrete-step approach
// =============================================================================


void pd_impl_sprite_worldCollideRectAt( LCDSprite* sprite, float centerX, float centerY, PDRect* out )
{
    float boundsX = centerX - sprite->width * sprite->centerX;
    float boundsY = centerY - sprite->height * sprite->centerY;

    if( sprite->hasCollideRect )
    {
        out->x = boundsX + sprite->collideRect.x;
        out->y = boundsY + sprite->collideRect.y;
        out->width = sprite->collideRect.width;
        out->height = sprite->collideRect.height;
    }
    else
    {
        out->x = boundsX;
        out->y = boundsY;
        out->width = sprite->width;
        out->height = sprite->height;
    }
}

bool pd_impl_sprite_rectsOverlap( PDRect* a, PDRect* b )
{
    if( a->x + a->width <= b->x ) return false;
    if( b->x + b->width <= a->x ) return false;
    if( a->y + a->height <= b->y ) return false;
    if( b->y + b->height <= a->y ) return false;
    return true;
}

// true if placing `sprite` at (testX,testY) overlaps ANY other active
// collidable sprite whose response isn't kCollisionTypeOverlap
bool pd_impl_sprite_isBlockedAt( LCDSprite* sprite, float testX, float testY )
{
    if( !sprite->collisionsEnabled ) return false;

    PDRect myRect;
    pd_impl_sprite_worldCollideRectAt( sprite, testX, testY, &myRect );

    for( int i = 0; i < g_pd_activeSpriteCount; i++ )
    {
        LCDSprite* other = g_pd_activeSprites[i];
        if( other == sprite || !other->collisionsEnabled ) continue;

        PDRect otherRect;
        pd_impl_sprite_worldCollideRectAt( other, other->x, other->y, &otherRect );
        if( !pd_impl_sprite_rectsOverlap( &myRect, &otherRect ) ) continue;

        SpriteCollisionResponseType response = kCollisionTypeFreeze;
        if( sprite->collisionResponseFunction != NULL )
          response = sprite->collisionResponseFunction( sprite, other );

        if( response != kCollisionTypeOverlap ) return true;
    }

    return false;
}

// shared by checkCollisions (actuallyMove=false) and moveWithCollisions
// (actuallyMove=true) - caller frees the returned array (matches real API)
SpriteCollisionInfo* pd_impl_sprite_resolveCollisions( LCDSprite* sprite, float goalX, float goalY, float* actualX, float* actualY, int* len, bool actuallyMove )
{
    float startX = sprite->x;
    float startY = sprite->y;

    LCDSprite*[PD_MAX_COLLISION_HITS] hitSprites;
    SpriteCollisionResponseType[PD_MAX_COLLISION_HITS] hitTypes;
    int hitCount = 0;

    float finalX = goalX;
    float finalY = goalY;

    // 1) walk the straight path in steps, recording every distinct sprite
    //    touched along the way, stopping at the last step that was clear
    if( sprite->collisionsEnabled )
    {
        bool blocked = false;
        float lastSafeX = startX;
        float lastSafeY = startY;

        for( int step = 1; step <= PD_COLLISION_STEPS && !blocked; step++ )
        {
            float t = (float)step / (float)PD_COLLISION_STEPS;
            float testX = startX + (goalX - startX) * t;
            float testY = startY + (goalY - startY) * t;

            PDRect myRect;
            pd_impl_sprite_worldCollideRectAt( sprite, testX, testY, &myRect );

            for( int i = 0; i < g_pd_activeSpriteCount; i++ )
            {
                LCDSprite* other = g_pd_activeSprites[i];
                if( other == sprite || !other->collisionsEnabled ) continue;

                PDRect otherRect;
                pd_impl_sprite_worldCollideRectAt( other, other->x, other->y, &otherRect );
                if( !pd_impl_sprite_rectsOverlap( &myRect, &otherRect ) ) continue;

                SpriteCollisionResponseType response = kCollisionTypeFreeze;
                if( sprite->collisionResponseFunction != NULL )
                  response = sprite->collisionResponseFunction( sprite, other );

                bool alreadyRecorded = false;
                for( int k = 0; k < hitCount; k++ )
                  if( hitSprites[k] == other ) alreadyRecorded = true;

                if( !alreadyRecorded && hitCount < PD_MAX_COLLISION_HITS )
                {
                    hitSprites[hitCount] = other;
                    hitTypes[hitCount] = response;
                    hitCount++;
                }

                if( response != kCollisionTypeOverlap )
                  blocked = true;
            }

            if( !blocked )
            {
                lastSafeX = testX;
                lastSafeY = testY;
            }
        }

        finalX = lastSafeX;
        finalY = lastSafeY;

        // 2) axis-separated slide attempt from the last safe position.
        // FIX (found via probes/p8_sprite: a mover aimed straight through a
        // 50-unit wall from 100 units away landed exactly on its goal
        // position instead of stopping): this must NOT just test whether the
        // single ENDPOINT (goalX, lastSafeY) is blocked - a large jump can
        // land past the wall entirely (mover at X=200 no longer overlaps a
        // wall at X=100-150), which reads as "clear" while tunneling right
        // through it. Stepping along each axis, the same way the diagonal
        // pass above already does, catches the collision partway along the
        // axis instead of only checking where it ends up.
        if( blocked )
        {
            float slideX = lastSafeX;
            for( int step = 1; step <= PD_COLLISION_STEPS; step++ )
            {
                float t = (float)step / (float)PD_COLLISION_STEPS;
                float testX = lastSafeX + (goalX - lastSafeX) * t;
                if( pd_impl_sprite_isBlockedAt( sprite, testX, lastSafeY ) ) break;
                slideX = testX;
            }

            float slideY = lastSafeY;
            for( int step = 1; step <= PD_COLLISION_STEPS; step++ )
            {
                float t = (float)step / (float)PD_COLLISION_STEPS;
                float testY = lastSafeY + (goalY - lastSafeY) * t;
                if( pd_impl_sprite_isBlockedAt( sprite, slideX, testY ) ) break;
                slideY = testY;
            }

            finalX = slideX;
            finalY = slideY;
        }
    }

    if( actuallyMove )
    {
        sprite->x = finalX;
        sprite->y = finalY;
    }

    if( actualX != NULL ) *actualX = finalX;
    if( actualY != NULL ) *actualY = finalY;
    if( len != NULL ) *len = hitCount;

    if( hitCount == 0 )
      return NULL;

    SpriteCollisionInfo* results = (SpriteCollisionInfo*)malloc( hitCount * sizeof(SpriteCollisionInfo) );

    for( int i = 0; i < hitCount; i++ )
    {
        results[i].sprite = sprite;
        results[i].other = hitSprites[i];
        results[i].responseType = hitTypes[i];
        results[i].overlaps = 1; // this shim doesn't distinguish "started overlapping" from "tunneled through" - documented simplification
        results[i].ti = 1.0;     // approximate: exact time-of-impact isn't tracked, see file header

        results[i].move.x = finalX - startX;
        results[i].move.y = finalY - startY;

        float dx = finalX - startX;
        float dy = finalY - startY;
        results[i].normal.x = 0;
        results[i].normal.y = 0;
        if( dx > 0 ) results[i].normal.x = -1;
        else if( dx < 0 ) results[i].normal.x = 1;
        if( dy > 0 ) results[i].normal.y = -1;
        else if( dy < 0 ) results[i].normal.y = 1;

        results[i].touch.x = finalX;
        results[i].touch.y = finalY;

        pd_impl_sprite_getBounds( sprite, &results[i].spriteRect );
        pd_impl_sprite_getBounds( hitSprites[i], &results[i].otherRect );
    }

    return results;
}

SpriteCollisionInfo* pd_impl_sprite_checkCollisions( LCDSprite* sprite, float goalX, float goalY, float* actualX, float* actualY, int* len )
{
    return pd_impl_sprite_resolveCollisions( sprite, goalX, goalY, actualX, actualY, len, false );
}

SpriteCollisionInfo* pd_impl_sprite_moveWithCollisions( LCDSprite* sprite, float goalX, float goalY, float* actualX, float* actualY, int* len )
{
    return pd_impl_sprite_resolveCollisions( sprite, goalX, goalY, actualX, actualY, len, true );
}

void pd_impl_sprite_resetCollisionWorld()
{
    // this shim has no separate collision-world state to reset - the active
    // sprite list itself IS the collision world - kept as a real no-op
    // matching the real API's call signature, not silently dropped
}


// =============================================================================
//   QUERIES (point/rect only - line/ray queries not implemented, see below)
// =============================================================================


LCDSprite** pd_impl_sprite_querySpritesAtPoint( float x, float y, int* len )
{
    LCDSprite*[PD_MAX_SPRITES] found;
    int count = 0;

    for( int i = 0; i < g_pd_activeSpriteCount; i++ )
    {
        LCDSprite* s = g_pd_activeSprites[i];
        PDRect b;
        pd_impl_sprite_getBounds( s, &b );

        if( x >= b.x && x < b.x + b.width && y >= b.y && y < b.y + b.height )
        {
            found[count] = s;
            count++;
        }
    }

    if( len != NULL ) *len = count;
    if( count == 0 ) return NULL;

    LCDSprite** result = (LCDSprite**)malloc( count * sizeof(LCDSprite*) );
    for( int i = 0; i < count; i++ )
      result[i] = found[i];
    return result;
}

LCDSprite** pd_impl_sprite_querySpritesInRect( float x, float y, float width, float height, int* len )
{
    LCDSprite*[PD_MAX_SPRITES] found;
    int count = 0;
    PDRect queryRect;
    queryRect.x = x; queryRect.y = y; queryRect.width = width; queryRect.height = height;

    for( int i = 0; i < g_pd_activeSpriteCount; i++ )
    {
        LCDSprite* s = g_pd_activeSprites[i];
        PDRect b;
        pd_impl_sprite_getBounds( s, &b );

        if( pd_impl_sprite_rectsOverlap( &queryRect, &b ) )
        {
            found[count] = s;
            count++;
        }
    }

    if( len != NULL ) *len = count;
    if( count == 0 ) return NULL;

    LCDSprite** result = (LCDSprite**)malloc( count * sizeof(LCDSprite*) );
    for( int i = 0; i < count; i++ )
      result[i] = found[i];
    return result;
}

LCDSprite** pd_impl_sprite_overlappingSprites( LCDSprite* sprite, int* len )
{
    PDRect myRect;
    pd_impl_sprite_getBounds( sprite, &myRect );

    LCDSprite*[PD_MAX_SPRITES] found;
    int count = 0;

    for( int i = 0; i < g_pd_activeSpriteCount; i++ )
    {
        LCDSprite* other = g_pd_activeSprites[i];
        if( other == sprite ) continue;

        PDRect otherRect;
        pd_impl_sprite_getBounds( other, &otherRect );

        if( pd_impl_sprite_rectsOverlap( &myRect, &otherRect ) )
        {
            found[count] = other;
            count++;
        }
    }

    if( len != NULL ) *len = count;
    if( count == 0 ) return NULL;

    LCDSprite** result = (LCDSprite**)malloc( count * sizeof(LCDSprite*) );
    for( int i = 0; i < count; i++ )
      result[i] = found[i];
    return result;
}

LCDSprite** pd_impl_sprite_allOverlappingSprites( int* len )
{
    LCDSprite*[PD_MAX_SPRITES] found;
    int count = 0;

    for( int i = 0; i < g_pd_activeSpriteCount; i++ )
    {
        LCDSprite* a = g_pd_activeSprites[i];
        PDRect ra;
        pd_impl_sprite_getBounds( a, &ra );

        bool overlapsAny = false;
        for( int j = 0; j < g_pd_activeSpriteCount; j++ )
        {
            if( i == j ) continue;

            LCDSprite* b = g_pd_activeSprites[j];
            PDRect rb;
            pd_impl_sprite_getBounds( b, &rb );

            if( pd_impl_sprite_rectsOverlap( &ra, &rb ) )
              overlapsAny = true;
        }

        if( overlapsAny )
        {
            found[count] = a;
            count++;
        }
    }

    if( len != NULL ) *len = count;
    if( count == 0 ) return NULL;

    LCDSprite** result = (LCDSprite**)malloc( count * sizeof(LCDSprite*) );
    for( int i = 0; i < count; i++ )
      result[i] = found[i];
    return result;
}


// =============================================================================
//   LINE-SEGMENT QUERIES (real Liang-Barsky segment-vs-AABB clipping, not a
//   stepped approximation - gives exact ti1/ti2 entry/exit fractions)
// =============================================================================


bool pd_impl_sprite_lineIntersectsRect( float x1, float y1, float x2, float y2, PDRect* rect, float* outTi1, float* outTi2 )
{
    float dx = x2 - x1;
    float dy = y2 - y1;

    float t0 = 0.0;
    float t1 = 1.0;

    float[4] p;
    float[4] q;
    p[0] = -dx; q[0] = x1 - rect->x;
    p[1] = dx;  q[1] = (rect->x + rect->width) - x1;
    p[2] = -dy; q[2] = y1 - rect->y;
    p[3] = dy;  q[3] = (rect->y + rect->height) - y1;

    for( int i = 0; i < 4; i++ )
    {
        if( p[i] == 0.0 )
        {
            if( q[i] < 0.0 ) return false; // parallel to this edge and entirely outside it
        }
        else
        {
            float r = q[i] / p[i];

            if( p[i] < 0.0 )
            {
                if( r > t1 ) return false;
                if( r > t0 ) t0 = r;
            }
            else
            {
                if( r < t0 ) return false;
                if( r < t1 ) t1 = r;
            }
        }
    }

    if( outTi1 != NULL ) *outTi1 = t0;
    if( outTi2 != NULL ) *outTi2 = t1;
    return true;
}

LCDSprite** pd_impl_sprite_querySpritesAlongLine( float x1, float y1, float x2, float y2, int* len )
{
    LCDSprite*[PD_MAX_SPRITES] found;
    int count = 0;

    for( int i = 0; i < g_pd_activeSpriteCount; i++ )
    {
        LCDSprite* s = g_pd_activeSprites[i];
        PDRect b;
        pd_impl_sprite_getBounds( s, &b );

        if( pd_impl_sprite_lineIntersectsRect( x1, y1, x2, y2, &b, NULL, NULL ) )
        {
            found[count] = s;
            count++;
        }
    }

    if( len != NULL ) *len = count;
    if( count == 0 ) return NULL;

    LCDSprite** result = (LCDSprite**)malloc( count * sizeof(LCDSprite*) );
    for( int i = 0; i < count; i++ )
      result[i] = found[i];
    return result;
}

SpriteQueryInfo* pd_impl_sprite_querySpriteInfoAlongLine( float x1, float y1, float x2, float y2, int* len )
{
    SpriteQueryInfo[PD_MAX_SPRITES] found;
    int count = 0;

    for( int i = 0; i < g_pd_activeSpriteCount; i++ )
    {
        LCDSprite* s = g_pd_activeSprites[i];
        PDRect b;
        pd_impl_sprite_getBounds( s, &b );

        float ti1, ti2;
        if( pd_impl_sprite_lineIntersectsRect( x1, y1, x2, y2, &b, &ti1, &ti2 ) )
        {
            found[count].sprite = s;
            found[count].ti1 = ti1;
            found[count].ti2 = ti2;
            found[count].entryPoint.x = x1 + (x2 - x1) * ti1;
            found[count].entryPoint.y = y1 + (y2 - y1) * ti1;
            found[count].exitPoint.x = x1 + (x2 - x1) * ti2;
            found[count].exitPoint.y = y1 + (y2 - y1) * ti2;
            count++;
        }
    }

    if( len != NULL ) *len = count;
    if( count == 0 ) return NULL;

    SpriteQueryInfo* result = (SpriteQueryInfo*)malloc( count * sizeof(SpriteQueryInfo) );
    for( int i = 0; i < count; i++ )
      result[i] = found[i];
    return result;
}


// =============================================================================
//   WIRING
// =============================================================================


void pd_impl_sprite_init( PlaydateAPI* api )
{
    api->sprite->newSprite = &pd_impl_sprite_newSprite;
    api->sprite->freeSprite = &pd_impl_sprite_freeSprite;
    api->sprite->copy = &pd_impl_sprite_copy;

    api->sprite->addSprite = &pd_impl_sprite_addSprite;
    api->sprite->removeSprite = &pd_impl_sprite_removeSprite;
    api->sprite->removeSprites = &pd_impl_sprite_removeSprites;
    api->sprite->removeAllSprites = &pd_impl_sprite_removeAllSprites;
    api->sprite->getSpriteCount = &pd_impl_sprite_getSpriteCount;

    api->sprite->setBounds = &pd_impl_sprite_setBounds;
    api->sprite->getBounds = &pd_impl_sprite_getBounds;
    api->sprite->moveTo = &pd_impl_sprite_moveTo;
    api->sprite->moveBy = &pd_impl_sprite_moveBy;

    api->sprite->setImage = &pd_impl_sprite_setImage;
    api->sprite->getImage = &pd_impl_sprite_getImage;
    api->sprite->setSize = &pd_impl_sprite_setSize;
    api->sprite->setZIndex = &pd_impl_sprite_setZIndex;
    api->sprite->getZIndex = &pd_impl_sprite_getZIndex;

    api->sprite->setDrawMode = &pd_impl_sprite_setDrawMode;
    api->sprite->setImageFlip = &pd_impl_sprite_setImageFlip;
    api->sprite->getImageFlip = &pd_impl_sprite_getImageFlip;

    api->sprite->setUpdatesEnabled = &pd_impl_sprite_setUpdatesEnabled;
    api->sprite->updatesEnabled = &pd_impl_sprite_updatesEnabled;
    api->sprite->setCollisionsEnabled = &pd_impl_sprite_setCollisionsEnabled;
    api->sprite->collisionsEnabled = &pd_impl_sprite_collisionsEnabled;
    api->sprite->setVisible = &pd_impl_sprite_setVisible;
    api->sprite->isVisible = &pd_impl_sprite_isVisible;
    api->sprite->setOpaque = &pd_impl_sprite_setOpaque;
    api->sprite->markDirty = &pd_impl_sprite_markDirty;

    api->sprite->setTag = &pd_impl_sprite_setTag;
    api->sprite->getTag = &pd_impl_sprite_getTag;

    api->sprite->setIgnoresDrawOffset = &pd_impl_sprite_setIgnoresDrawOffset;

    api->sprite->setUpdateFunction = &pd_impl_sprite_setUpdateFunction;
    api->sprite->setDrawFunction = &pd_impl_sprite_setDrawFunction;

    api->sprite->getPosition = &pd_impl_sprite_getPosition;

    api->sprite->resetCollisionWorld = &pd_impl_sprite_resetCollisionWorld;

    api->sprite->setCollideRect = &pd_impl_sprite_setCollideRect;
    api->sprite->getCollideRect = &pd_impl_sprite_getCollideRect;
    api->sprite->clearCollideRect = &pd_impl_sprite_clearCollideRect;

    api->sprite->setCollisionResponseFunction = &pd_impl_sprite_setCollisionResponseFunction;
    api->sprite->checkCollisions = &pd_impl_sprite_checkCollisions;
    api->sprite->moveWithCollisions = &pd_impl_sprite_moveWithCollisions;
    api->sprite->querySpritesAtPoint = &pd_impl_sprite_querySpritesAtPoint;
    api->sprite->querySpritesInRect = &pd_impl_sprite_querySpritesInRect;
    api->sprite->overlappingSprites = &pd_impl_sprite_overlappingSprites;
    api->sprite->allOverlappingSprites = &pd_impl_sprite_allOverlappingSprites;
    api->sprite->querySpritesAlongLine = &pd_impl_sprite_querySpritesAlongLine;
    api->sprite->querySpriteInfoAlongLine = &pd_impl_sprite_querySpriteInfoAlongLine;

    api->sprite->setUserdata = &pd_impl_sprite_setUserdata;
    api->sprite->getUserdata = &pd_impl_sprite_getUserdata;

    api->sprite->setCenter = &pd_impl_sprite_setCenter;
    api->sprite->getCenter = &pd_impl_sprite_getCenter;

    api->sprite->drawSprites = &pd_impl_sprite_drawSprites;
    api->sprite->updateAndDrawSprites = &pd_impl_sprite_updateAndDrawSprites;

    api->sprite->setClipRect = &pd_impl_sprite_setClipRect;
    api->sprite->clearClipRect = &pd_impl_sprite_clearClipRect;
    api->sprite->setClipRectsInRange = &pd_impl_sprite_setClipRectsInRange;
    api->sprite->clearClipRectsInRange = &pd_impl_sprite_clearClipRectsInRange;
    api->sprite->setStencil = &pd_impl_sprite_setStencil;
    api->sprite->setStencilImage = &pd_impl_sprite_setStencilImage;
    api->sprite->clearStencil = &pd_impl_sprite_clearStencil;
    api->sprite->setStencilPattern = &pd_impl_sprite_setStencilPattern;
    api->sprite->setTilemap = &pd_impl_sprite_setTilemap;
    api->sprite->getTilemap = &pd_impl_sprite_getTilemap;
    api->sprite->setAlwaysRedraw = &pd_impl_sprite_setAlwaysRedraw;
    api->sprite->addDirtyRect = &pd_impl_sprite_addDirtyRect;

    // setClipRect/setStencil(Image) actually apply during drawSprites() via
    // hooks into pd_impl_context.h - see pd_impl_all.h, which wires those
    // hooks after both pd_impl_context_init and pd_impl_sprite_init have run.
}


// *****************************************************************************
    #endif
// *****************************************************************************
