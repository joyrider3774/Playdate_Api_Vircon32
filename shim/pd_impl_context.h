/* *****************************************************************************
*  Playdate_Api_Vircon32: "shim/pd_impl_context.h"                             *
*  --------------------------------------------------------------------------- *
*  Real implementation of pushContext/popContext: redirects drawing into an   *
*  off-screen LCDBitmap's own pixel buffer (pd_impl_bitmap.h's newBitmap())   *
*  instead of the screen, by rewiring the relevant playdate_graphics function  *
*  pointers to dispatcher wrappers that check "is a context active" and       *
*  either fall through to the original GPU implementation (screen) or plot    *
*  directly into the target bitmap's buffer (software).                       *
*                                                                              *
*  SCOPE, chosen deliberately for safety over completeness - see below for    *
*  why "no-op while a context is active" is the RIGHT failure mode, not just  *
*  a placeholder:                                                             *
*   - REAL software rendering (drawn into the target's own buffer): clear,    *
*     setPixel, fillRect, drawRect, fillTriangle, fillEllipse (full angle     *
*     range only, matching pd_impl.h's own fillEllipse limitation).           *
*   - SAFE NO-OP while a context is active (falls through to the original    *
*     GPU-drawing implementation when no context is active, exactly as        *
*     before): drawLine, fillPolygon, drawEllipse (outline), drawRoundRect,   *
*     fillRoundRect, drawBitmap/tileBitmap/drawScaledBitmap/                  *
*     drawRotatedBitmap, drawText/drawTextInRect. Compositing a hardware      *
*     GPU texture draw or a rotated/scaled blit into a CPU-side pixel buffer  *
*     isn't something this GPU can do at all - so rather than let these       *
*     silently draw to the live SCREEN while the game thinks it's drawing     *
*     into an off-screen bitmap (a real correctness hazard - stray garbage    *
*     appearing on the visible screen instead of the intended target), they   *
*     simply do nothing while a context is active. A missing shape in a       *
*     pre-rendered icon is a much easier bug to spot and work around (e.g.    *
*     building that icon from fillRect/fillTriangle/fillEllipse instead) than *
*     screen corruption would be.                                            *
*                                                                              *
*  Also owns clip rect + stencil (setClipRect/clearClipRect/                  *
*  setScreenClipRect/setStencil/setStencilImage) - see the dedicated comment  *
*  block above pd_impl_ctx_hspan for why this file (rather than a separate    *
*  one) is where they live: both need to affect the GPU path and the         *
*  software pushContext-target path identically, and this file already owns  *
*  that dispatch. There is no scissor or stencil hardware on this GPU, so     *
*  both are real software state, pixel-exact for fillRect/drawRect/          *
*  fillTriangle/fillEllipse/setPixel/clear, and a cheap bounding-box reject   *
*  (skip the draw if it can't possibly touch the clip rect) for everything    *
*  else - see that comment block for the full reasoning.                     *
*                                                                              *
*  Must be initialized (pd_impl_context_init) AFTER pd_impl_init/             *
*  pd_impl_bitmap_init/pd_impl_text_init, since it overwrites several of the  *
*  function pointers those already set - pd_impl_all.h does this in the       *
*  right order already.                                                       *
*                                                                              *
*  Also owns LCDPattern rendering for the GPU (screen) path - a real       *
*  per-row majority-vote-color approximation (pd_impl_ctx_patternRowMajorityBit/ *
*  pd_impl_ctx_patternMajorityColor), NOT literal per-pixel dithering: a    *
*  known, accepted limitation (a fine dither like kColorGrey's own          *
*  0xAA/0x55 checkerboard renders as flat horizontal bands or a solid      *
*  color rather than true per-pixel texture) traded deliberately for real  *
*  GPU-call-count speed - see CLAUDE.md's own session-11 entry for a fuller *
*  per-pixel-accurate 3-tier system that WAS built, verified, and then     *
*  fully reverted by direct user instruction after it didn't reach real-   *
*  world performance parity with this simpler design.                     *
***************************************************************************** */

// *****************************************************************************
    #ifndef PD_IMPL_CONTEXT_H
    #define PD_IMPL_CONTEXT_H

    #include "../include/pd_api.h"
    #include "pd_impl.h"
    #include "pd_impl_bitmap.h"
    #include "pd_impl_text.h"
    #include "misc.h"
// *****************************************************************************


#define PD_CONTEXT_STACK_DEPTH 8

LCDBitmap*[PD_CONTEXT_STACK_DEPTH] g_pd_contextStack;
int g_pd_contextStackDepth = 0;
LCDBitmap* g_pd_currentTarget = NULL; // NULL = screen


// =============================================================================
//   push/pop
// =============================================================================


void pd_impl_ctx_pushContext( LCDBitmap* target )
{
    if( g_pd_contextStackDepth < PD_CONTEXT_STACK_DEPTH )
    {
        g_pd_contextStack[g_pd_contextStackDepth] = g_pd_currentTarget;
        g_pd_contextStackDepth = g_pd_contextStackDepth + 1;
    }

    g_pd_currentTarget = target; // NULL explicitly re-selects the screen, matches real API
}

void pd_impl_ctx_popContext()
{
    if( g_pd_contextStackDepth <= 0 ) return;

    g_pd_contextStackDepth = g_pd_contextStackDepth - 1;
    g_pd_currentTarget = g_pd_contextStack[g_pd_contextStackDepth];
}


// =============================================================================
//   low-level software plotting (target-local coordinates, no screen offset)
// =============================================================================


int pd_impl_ctx_colorToBit( LCDColor color )
{
    // simplification, matches pd_impl.h's pd_impl_solidColorToVircon: no
    // real background-color-aware kColorClear resolution. Pattern colors
    // are handled separately, BEFORE this is ever called on one - see
    // pd_impl_ctx_colorIsPattern/patternBit/patternRowMajorityBit below and
    // their use in pd_impl_ctx_hspan/vspan.
    if( color == kColorBlack ) return 0;
    if( color == kColorXOR ) return 0;
    return 1; // kColorWhite, kColorClear
}

// real LCDPattern support (found needed by games/pdxlander's control-panel
// backdrop, a genuine dithered checkerboard fill - `panel_bg` in the
// game's own source). LCDColor is `typedef int` and LCDPattern is
// `typedef int[16]` (pd_api_core.h) specifically so a game can do
// `(LCDColor) somePattern` - the array decays to its own address, cast to
// plain int - matching the real Playdate SDK's own "uintptr_t trick": any
// LCDColor value greater than the largest real solid-color enum
// (kColorXOR = 3) isn't a color at all, it's really a pointer. Casting it
// straight back to `int*` and indexing works precisely because a pointer
// IS just a word address in this dialect (VIRCON32_C_DIALECT.md's whole
// word-addressed-memory model) - the same round-trip already used
// throughout this project for `void*` userdata, just spelled out
// explicitly here since LCDColor's declared type is `int`, not `void*`.
//
// Pattern layout: words 0-7 = bitmap rows (bit 7 = leftmost pixel, MSB-
// first - matches every other 1bpp convention already established in this
// shim, e.g. pd_impl_bitmap.h's mask), words 8-15 = mask rows (0 =
// transparent, leave the destination pixel untouched - a real stencil-like
// effect, not just always-opaque).
bool pd_impl_ctx_colorIsPattern( LCDColor color )
{
    return color > kColorXOR;
}

// exact per-pixel lookup - cheap, used by the pushContext software target
// path (already doing per-pixel work there for stencil sub-runs). Returns
// -1 for "transparent, don't paint this pixel" (mask bit 0), else 0 or 1.
int pd_impl_ctx_patternBit( int* pattern, int x, int y )
{
    int row = y & 7;
    int col = 7 - (x & 7);
    int maskBit = (pattern[8 + row] >> col) & 1;
    if( !maskBit ) return -1;
    return (pattern[row] >> col) & 1;
}

// GPU-path approximation for one row of a pattern fill (games/pdxlander's
// port, session 9): collapses the whole row to whichever bit is more
// common among its 8 mask-visible pixels, one flat GPU draw call per row -
// a deliberate, KNOWN, accepted limitation, not literal per-pixel
// dithering: a fine dither (e.g. kColorGrey's own 0xAA/0x55-per-row
// checkerboard) renders as flat horizontal bands or a single solid color
// rather than true per-pixel texture, since a majority vote by definition
// throws away every row's own column-to-column detail. This IS the
// primary, only GPU-path pattern rendering strategy in this shim - a real
// 3-tier per-pixel-exact replacement was built and real-game-verified in
// session 11 (see CLAUDE.md's own entry for the full design), but was
// FULLY REVERTED by direct user instruction after real-world testing
// found it didn't reach performance parity with this original, simpler,
// faster design - "waaayy faster... unless you can make real pattern
// equally as fast" - so speed over fidelity is the deliberate, current
// choice here, not an oversight.
//
// Exact for a uniform or mask-transparent row; for a genuine tie (a real
// bug found and fixed via games/pdxlander's own checkerboard control-
// panel backdrop: an alternating 0xAA/0x55 byte is EXACTLY 4-vs-4 every
// row, so a fixed "ties favor white" rule made the WHOLE fill collapse to
// solid white - invisible against a white background, not just
// imprecise) the tie breaks on the ABSOLUTE screen row's parity instead
// of a fixed default, so adjacent rows alternate.
// Returns -1 if the entire row is mask-transparent (draw nothing).
int pd_impl_ctx_patternRowMajorityBit( int* pattern, int y )
{
    int row = y & 7;
    int bitmapByte = pattern[row];
    int maskByte = pattern[8 + row];
    if( maskByte == 0 ) return -1;

    int ones = 0;
    int visible = 0;
    for( int col = 0; col < 8; col++ )
    {
        int maskBit = (maskByte >> col) & 1;
        if( maskBit )
        {
            visible = visible + 1;
            int bit = (bitmapByte >> col) & 1;
            if( bit ) ones = ones + 1;
        }
    }

    if( ones * 2 > visible ) return 1;
    if( ones * 2 < visible ) return 0;
    return y & 1; // exact tie - alternate by absolute row, see comment above
}

// vspan's own analog of patternRowMajorityBit's internal count above -
// black/visible counts down a single FIXED COLUMN x, across all 8
// row-phases (vspan's own "varies every 8 steps" axis is y, not x, the
// opposite of hspan/patternRowMajorityBit). vspan never had ANY pattern
// handling before session 11 (a real bug - a pattern-colored drawRect's
// vertical edges silently drew solid WHITE - see pd_impl_ctx_vspan's own
// comment), so this - together with pd_impl_ctx_patternMajorityColor
// below - is the minimum needed to give it the SAME majority-vote
// approximation hspan already had, kept even after this session's larger
// 3-tier fidelity system was reverted (see pd_impl_ctx_hspan's own
// comment for why) since removing it would reintroduce that original bug.
void pd_impl_ctx_patternColumnDensity( int* pattern, int x, int* outBlack, int* outVisible )
{
    int col = 7 - (x & 7);
    int black = 0;
    int visible = 0;
    for( int phase = 0; phase < 8; phase++ )
    {
        int maskBit = (pattern[8 + phase] >> col) & 1;
        if( maskBit )
        {
            visible = visible + 1;
            int bit = (pattern[phase] >> col) & 1;
            if( !bit ) black = black + 1;
        }
    }
    *outBlack = black;
    *outVisible = visible;
}

// majority-vote color pick for pd_impl_ctx_vspan - same majority +
// parity-tie-break logic as pd_impl_ctx_patternRowMajorityBit,
// generalized to take pre-computed black/visible counts (from
// patternColumnDensity above) instead of reading the pattern itself, and
// an arbitrary tie-break value instead of always using y - vspan draws a
// whole column as ONE flat color, so the "row parity" concept doesn't
// apply the same way; x is used instead purely so two different adjacent
// columns don't necessarily tie-break identically.
int pd_impl_ctx_patternMajorityColor( int black, int visible, int tieParity )
{
    if( black * 2 < visible ) return color_white;
    if( black * 2 > visible ) return color_black;
    if( tieParity & 1 ) return color_black;
    return color_white;
}

void pd_impl_ctx_setPixelRaw( LCDBitmap* target, int x, int y, int bit )
{
    if( x < 0 || y < 0 || x >= target->width || y >= target->height ) return;

    int rowBase = y * target->rowWords;
    int byteIndex = x / 8;
    int bitIndex = 7 - (x % 8);
    int mask = 1 << bitIndex;

    if( bit )
      target->pixels[rowBase + byteIndex] = target->pixels[rowBase + byteIndex] | mask;
    else
      target->pixels[rowBase + byteIndex] = target->pixels[rowBase + byteIndex] & (~mask);
}

void pd_impl_ctx_hlineRaw( LCDBitmap* target, int x1, int x2, int y, int bit )
{
    if( x1 > x2 ) { int t = x1; x1 = x2; x2 = t; }
    if( x1 < 0 ) x1 = 0;
    if( x2 >= target->width ) x2 = target->width - 1;

    for( int x = x1; x <= x2; x++ )
      pd_impl_ctx_setPixelRaw( target, x, y, bit );
}


// =============================================================================
//   clip rect + stencil (session 6) - no scissor/stencil hardware exists on
//   this GPU, so both are real SOFTWARE state, enforced at the one chokepoint
//   every rect-decomposable primitive below routes through
//   (pd_impl_ctx_hspan). "Rect-decomposable" (fillRect/drawRect/fillTriangle/
//   fillEllipse/setPixel/clear) get REAL pixel-exact clip+stencil, on BOTH
//   the GPU (screen) and software (pushContext target) paths, since hspan
//   itself dispatches between them - unifying that dispatch here also
//   collapsed what used to be two near-duplicate GPU/software
//   implementations per primitive into one shared one.
//   Everything else (lines, polygons, ellipse/roundRect outlines, bitmaps,
//   text) still can't be pixel-clipped without a much larger rewrite (each
//   would need its own clip-aware rasterizer) - those instead get a cheap
//   bounding-box REJECT: skip the whole draw if it can't possibly touch the
//   clip rect, draw normally (unclipped) otherwise. Not pixel-perfect at the
//   boundary for those, but correctly hides anything clearly outside a
//   clipped region - the common real use case (a HUD panel, a scrolled
//   viewport) - without pretending to solve clipping-a-rotated-bitmap-
//   against-an-axis-aligned-rect, which is a much bigger problem.
// =============================================================================


bool g_pd_clipEnabled = false;
int g_pd_clipX1 = 0, g_pd_clipY1 = 0, g_pd_clipX2 = 0, g_pd_clipY2 = 0; // Playdate-space, inclusive

// REAL BUG (found via a user report + screenshot on games/bullethell,
// session: bullethell port follow-up): a game that never calls
// setClipRect got NO clipping at all here - `g_pd_clipEnabled == false`
// meant every rect-decomposable primitive (fillRect/drawRect/
// fillTriangle/fillEllipse/setPixel/clear, all via pd_impl_ctx_hspan
// below) and the bounding-box-reject primitives (drawLine/fillPolygon/
// text) would draw at ANY coordinate, however far outside the screen,
// with nothing stopping it. On REAL Playdate hardware this can't happen
// - the physical LCD is a hard boundary regardless of whether the game
// ever calls setClipRect - drawing at x=99999 or a coordinate that
// scrolled off-camera in a scrolling game is simply invisible, clipped
// by the display itself. This shim had no equivalent: an off-camera
// bullet/enemy/grid-line in a real scrolling game (games/bullethell)
// landed in the LETTERBOX MARGIN outside the intended 400x240 area -
// still on the physical 640x360 canvas, fully visible there, since
// nothing ever clipped to either the screen OR the letterboxed viewport.
//
// Fixed by making the EFFECTIVE clip bounds always start from the
// CURRENT RENDER TARGET's own bounds (see pd_impl_ctx_effectiveClipRect
// below) - the real screen's 400x240 Playdate-space when drawing to the
// screen, or an off-screen bitmap's OWN width/height when one is pushed
// via pushContext (a game legitimately draws into bitmaps LARGER than
// the screen - e.g. a big prerendered background - and that must NOT be
// clipped to the screen's size, a real correction needed mid-fix, not
// an afterthought). `g_pd_clipEnabled`'s game-set rect (if any) then
// narrows that further via intersection - it can only make the drawable
// area SMALLER than the current target, never escape it, matching how a
// clip rect can never let a game draw outside the real LCD on hardware
// either.

LCDBitmap* g_pd_stencil = NULL; // must have real pixel data (newBitmap-created) to be sampled; NULL = no stencil

// the ALWAYS-applied clip bounds for whatever's currently being drawn to
// (see the big comment above g_pd_clipEnabled) - the real screen's own
// Playdate-space size when g_pd_currentTarget is NULL, or the pushed
// bitmap's own width/height otherwise - INTERSECTED with the game's own
// explicit clip rect if one is set. Every rect-decomposable primitive
// (via pd_impl_ctx_hspan) and every bounding-box-reject primitive (via
// pd_impl_ctx_boxVisible) route through this so the two can't drift out
// of sync.
void pd_impl_ctx_effectiveClipRect( int* outX1, int* outY1, int* outX2, int* outY2 )
{
    int x1, y1, x2, y2;

    if( g_pd_currentTarget != NULL )
    {
        // pushContext'd bitmap drawing writes at raw (x,y) into the
        // bitmap's own pixel buffer, unaffected by setDrawOffset (see
        // pd_impl_ctx_hspan's own dispatch: the bitmap-target branch
        // never adds PD_SCREEN_OFFSET_X/Y) - so the bitmap's own
        // dimensions are the right (and only) bounds here, no offset
        // adjustment.
        x1 = 0;
        y1 = 0;
        x2 = g_pd_currentTarget->width - 1;
        y2 = g_pd_currentTarget->height - 1;
    }
    else
    {
        // REAL BUG, found immediately after first writing this function
        // (caught by a screenshot showing the grid AND the player square
        // both vanish entirely - too aggressive to be anything but a
        // clip-space mismatch): the screen-target draw functions add
        // PD_SCREEN_OFFSET_X/Y (centering + the game's OWN setDrawOffset
        // scroll, `g_pd_drawOffsetX/Y`) to a caller's (x,y) before the
        // real GPU call - but this function was comparing the caller's
        // RAW, pre-offset (x,y) against fixed [0,LCD_COLUMNS)x[0,LCD_ROWS)
        // bounds, which only happens to be correct when the draw offset
        // is (0,0). A scrolling-camera game (games/bullethell) sets a
        // large nonzero draw offset every frame, so its raw world-space
        // coordinates (in the thousands) never fell within the
        // unadjusted [0,400) check - clipping away EVERYTHING,
        // draw-offset-relative content included. Fixed by shifting the
        // clip bounds by the CURRENT draw offset instead: since the
        // final screen position is `x + centering + g_pd_drawOffsetX`,
        // requiring that to land in `[centering, centering+LCD_COLUMNS)`
        // is equivalent to requiring the caller's raw `x` to land in
        // `[-g_pd_drawOffsetX, LCD_COLUMNS-g_pd_drawOffsetX)` - the
        // centering term cancels out entirely, only the game's own
        // scroll offset matters here.
        x1 = -g_pd_drawOffsetX;
        y1 = -g_pd_drawOffsetY;
        x2 = LCD_COLUMNS - 1 - g_pd_drawOffsetX;
        y2 = LCD_ROWS - 1 - g_pd_drawOffsetY;
    }

    if( g_pd_clipEnabled )
    {
        if( g_pd_clipX1 > x1 ) x1 = g_pd_clipX1;
        if( g_pd_clipY1 > y1 ) y1 = g_pd_clipY1;
        if( g_pd_clipX2 < x2 ) x2 = g_pd_clipX2;
        if( g_pd_clipY2 < y2 ) y2 = g_pd_clipY2;
    }

    *outX1 = x1;
    *outY1 = y1;
    *outX2 = x2;
    *outY2 = y2;
}

void pd_impl_ctx_setClipRect( int x, int y, int width, int height )
{
    g_pd_clipEnabled = true;
    g_pd_clipX1 = x;
    g_pd_clipY1 = y;
    g_pd_clipX2 = x + width - 1;
    g_pd_clipY2 = y + height - 1;
}

void pd_impl_ctx_clearClipRect()
{
    g_pd_clipEnabled = false;
}

void pd_impl_ctx_setScreenClipRect( int x, int y, int width, int height )
{
    // no separate screen-vs-drawing-context clip distinction in this shim
    pd_impl_ctx_setClipRect( x, y, width, height );
}

// LCDRect* adapter for pd_impl_sprite.h's clip hook (see the WIRING section)
void pd_impl_ctx_setClipRectFromLCDRect( LCDRect* r )
{
    pd_impl_ctx_setClipRect( r->left, r->top, r->right - r->left, r->bottom - r->top );
}

void pd_impl_ctx_setStencil( LCDBitmap* stencil )
{
    g_pd_stencil = stencil; // NULL clears it, matches real API
}

// void(void) adapter for pd_impl_sprite.h's stencil-clear hook (see the
// WIRING section) - setStencil itself takes an LCDBitmap* argument, so it
// can't be used directly as a void(void) hook
void pd_impl_ctx_clearStencilHook()
{
    pd_impl_ctx_setStencil( NULL );
}

void pd_impl_ctx_setStencilImage( LCDBitmap* stencil, int tile )
{
    // `tile` is accepted but not distinguished - the stencil always repeats
    // across the whole drawing area in this shim regardless of the flag,
    // see file header for why a real non-tiled placement isn't attempted
    g_pd_stencil = stencil;
}

// cheap bounding-box reject for primitives that aren't pixel-clipped for
// real - true if [x1,x2]x[y1,y2] could possibly be visible (clipping off,
// or genuine overlap with the clip rect)
bool pd_impl_ctx_boxVisible( int x1, int y1, int x2, int y2 )
{
    int cx1, cy1, cx2, cy2;
    pd_impl_ctx_effectiveClipRect( &cx1, &cy1, &cx2, &cy2 );
    if( x2 < cx1 || x1 > cx2 ) return false;
    if( y2 < cy1 || y1 > cy2 ) return false;
    return true;
}

int pd_impl_ctx_stencilBit( int x, int y )
{
    if( g_pd_stencil == NULL || g_pd_stencil->pixels == NULL ) return 1; // no stencil = fully visible

    int sw = g_pd_stencil->width;
    int sh = g_pd_stencil->height;
    int sx = ((x % sw) + sw) % sw;
    int sy = ((y % sh) + sh) % sh;
    return pd_impl_bitmap_getPixelBit( g_pd_stencil, sx, sy );
}

// the ONE low-level span drawer every rect-decomposable primitive routes
// through: clips against the clip rect, applies the stencil (breaking into
// sub-runs where it toggles - same technique as pd_impl_bitmap.h's mask
// handling), and dispatches to the GPU (screen) or the current pushContext
// target (software) - so clip/stencil/context-target can never drift out of
// sync with each other the way three separately-maintained code paths could.
void pd_impl_ctx_hspan( int x1, int x2, int y, LCDColor color )
{
    if( x1 > x2 ) { int t = x1; x1 = x2; x2 = t; }

    int cx1, cy1, cx2, cy2;
    pd_impl_ctx_effectiveClipRect( &cx1, &cy1, &cx2, &cy2 );
    if( y < cy1 || y > cy2 ) return;
    if( x1 < cx1 ) x1 = cx1;
    if( x2 > cx2 ) x2 = cx2;
    if( x1 > x2 ) return;

    if( g_pd_currentTarget != NULL )
    {
        if( pd_impl_ctx_colorIsPattern( color ) )
        {
            // exact per-pixel - cheap here, this is CPU-side plotting, not
            // a GPU draw call (see pd_impl_ctx_patternBit's own comment for
            // why the GPU path below can't afford the same exactness)
            int* pattern = (int*)color;
            for( int px = x1; px <= x2; px++ )
            {
                if( g_pd_stencil != NULL && !pd_impl_ctx_stencilBit( px, y ) ) continue;
                int pbit = pd_impl_ctx_patternBit( pattern, px, y );
                if( pbit >= 0 ) pd_impl_ctx_setPixelRaw( g_pd_currentTarget, px, y, pbit );
            }
            return;
        }

        int bit = pd_impl_ctx_colorToBit( color );

        if( g_pd_stencil == NULL )
        {
            pd_impl_ctx_hlineRaw( g_pd_currentTarget, x1, x2, y, bit );
            return;
        }

        int col = x1;
        while( col <= x2 )
        {
            int sBit = pd_impl_ctx_stencilBit( col, y );
            int runEnd = col + 1;
            while( runEnd <= x2 && pd_impl_ctx_stencilBit( runEnd, y ) == sBit )
              runEnd = runEnd + 1;

            if( sBit ) pd_impl_ctx_hlineRaw( g_pd_currentTarget, col, runEnd - 1, y, bit );
            col = runEnd;
        }
        return;
    }

    int vircColor;
    if( pd_impl_ctx_colorIsPattern( color ) )
    {
        // REVERTED (session 11, follow-up) - a real 3-tier fidelity
        // system (exact per-pixel-run decomposition, a build-time GPU
        // texture atlas, a solid-density fallback) was implemented,
        // tuned, and verified against a real game (games/retrotime's
        // Color Invasion), but ultimately FULLY REMOVED - not just left
        // unused - by DIRECT, EXPLICIT USER INSTRUCTION after repeated
        // real-world reports the fidelity system still wasn't performing
        // acceptably in practice ("waaayy faster... unless you can make
        // real pattern equally as fast", then "remove the pattern
        // textures as well... no new pattern-atlas assets or code left
        // behind") - performance parity with this ORIGINAL majority-vote
        // design, not just "notably better than before," was the hard
        // bar, and this session ran out of time to conclusively prove
        // parity. See this session's own CLAUDE.md entry for the full
        // design that was tried and why it was reverted - this is back to
        // the exact original single-flat-color-per-row approximation.
        int rowBit = pd_impl_ctx_patternRowMajorityBit( (int*)color, y );
        if( rowBit < 0 ) return; // this row is entirely mask-transparent
        if( rowBit == 0 ) vircColor = color_black;
        else vircColor = color_white;
    }
    else
    {
        vircColor = pd_impl_solidColorToVircon( color );
    }
    set_multiply_color( vircColor );

    if( g_pd_stencil == NULL )
    {
        draw_filled_rectangle( x1 + PD_SCREEN_OFFSET_X, y + PD_SCREEN_OFFSET_Y, x2 + PD_SCREEN_OFFSET_X, y + PD_SCREEN_OFFSET_Y );
        return;
    }

    int col = x1;
    while( col <= x2 )
    {
        int sBit = pd_impl_ctx_stencilBit( col, y );
        int runEnd = col + 1;
        while( runEnd <= x2 && pd_impl_ctx_stencilBit( runEnd, y ) == sBit )
          runEnd = runEnd + 1;

        if( sBit )
          draw_filled_rectangle( col + PD_SCREEN_OFFSET_X, y + PD_SCREEN_OFFSET_Y, (runEnd - 1) + PD_SCREEN_OFFSET_X, y + PD_SCREEN_OFFSET_Y );

        col = runEnd;
    }
}

// mirrors pd_impl_ctx_hspan above exactly, but for a single COLUMN (one x,
// a range of y) - the vertical counterpart hspan's own "one row" contract
// can't serve. Exists specifically so drawRect's two vertical edges can be
// issued as ONE GPU draw call each (the underlying `draw_filled_rectangle`
// primitive scales in both axes in a single call - nothing here is
// hspan-specific except its own row-at-a-time API shape), instead of one
// call per row of the rectangle's height - found as a real, previously-
// unnoticed O(height) blowup: a 56px-tall bordered panel (this project's
// own games/kaesugaesu, whose panel border is exactly two drawRect calls)
// was issuing 2 (top/bottom edges) + 2*56 (left/right edges, one hspan
// call per row each) = 226 GPU draws for ONE drawRect call, times 2
// (black border + white border) per revealed panel, times however many
// panels are visible - easily 1000+ draw calls a frame from border
// decoration alone on a busy board. Same clip/stencil handling as hspan,
// just walked along y instead of x.
//
// REAL BUG, found while auditing this function for pattern support
// (session 11, chasing the same user report about fine-pattern fidelity
// that also touched pd_impl_ctx_hspan/fillRect - see this session's own
// CLAUDE.md entry): unlike hspan, this function's GPU screen path never
// checked pd_impl_ctx_colorIsPattern at all - a pattern-colored
// drawRect's two VERTICAL edges (the only caller of vspan) silently fell
// through pd_impl_solidColorToVircon's own unrecognized-value default
// ("kColorWhite, or a pattern pointer" - see that function's own comment
// in pd_impl.h) and drew solid WHITE, regardless of the pattern's actual
// content. Fixed below with the SAME majority-vote-per-column
// approximation pd_impl_ctx_hspan already used for rows
// (pd_impl_ctx_patternColumnDensity/patternMajorityColor) - this
// function never had any richer per-pixel fidelity tier to revert away
// from later the way hspan/fillRect did, since it never had ANY pattern
// handling before this session at all.
void pd_impl_ctx_vspan( int x, int y1, int y2, LCDColor color )
{
    if( y1 > y2 ) { int t = y1; y1 = y2; y2 = t; }

    int cx1, cy1, cx2, cy2;
    pd_impl_ctx_effectiveClipRect( &cx1, &cy1, &cx2, &cy2 );
    if( x < cx1 || x > cx2 ) return;
    if( y1 < cy1 ) y1 = cy1;
    if( y2 > cy2 ) y2 = cy2;
    if( y1 > y2 ) return;

    if( g_pd_currentTarget != NULL )
    {
        int bit = pd_impl_ctx_colorToBit( color );

        if( g_pd_stencil == NULL )
        {
            for( int y = y1; y <= y2; y++ )
              pd_impl_ctx_setPixelRaw( g_pd_currentTarget, x, y, bit );
            return;
        }

        int row = y1;
        while( row <= y2 )
        {
            int sBit = pd_impl_ctx_stencilBit( x, row );
            int runEnd = row + 1;
            while( runEnd <= y2 && pd_impl_ctx_stencilBit( x, runEnd ) == sBit )
              runEnd = runEnd + 1;

            if( sBit )
            {
                for( int y = row; y < runEnd; y++ )
                  pd_impl_ctx_setPixelRaw( g_pd_currentTarget, x, y, bit );
            }
            row = runEnd;
        }
        return;
    }

    int vircColor;
    if( pd_impl_ctx_colorIsPattern( color ) )
    {
        // REVERTED (session 11, follow-up) - see pd_impl_ctx_hspan's own
        // matching comment for the full reasoning (direct user
        // instruction to prioritize speed over fidelity after the tiered
        // system's real-world performance didn't reach parity with this
        // original design). Majority-vote-per-column, using the same
        // pd_impl_ctx_patternMajorityColor this rare-combination path
        // already used - vspan never had a "fast path vs stencil-
        // fallback" split the way hspan did (it had NO pattern handling
        // at all before this session - see the real bug this session
        // found and fixed, still true: without this, a pattern-colored
        // drawRect's vertical edges silently drew solid WHITE), so this
        // IS now simply vspan's only pattern path, stencil or not.
        int black, visible;
        pd_impl_ctx_patternColumnDensity( (int*)color, x, &black, &visible );
        if( visible <= 0 ) return; // fully mask-transparent column
        vircColor = pd_impl_ctx_patternMajorityColor( black, visible, x );
    }
    else
    {
        vircColor = pd_impl_solidColorToVircon( color );
    }
    set_multiply_color( vircColor );

    if( g_pd_stencil == NULL )
    {
        draw_filled_rectangle( x + PD_SCREEN_OFFSET_X, y1 + PD_SCREEN_OFFSET_Y, x + PD_SCREEN_OFFSET_X, y2 + PD_SCREEN_OFFSET_Y );
        return;
    }

    int row = y1;
    while( row <= y2 )
    {
        int sBit = pd_impl_ctx_stencilBit( x, row );
        int runEnd = row + 1;
        while( runEnd <= y2 && pd_impl_ctx_stencilBit( x, runEnd ) == sBit )
          runEnd = runEnd + 1;

        if( sBit )
          draw_filled_rectangle( x + PD_SCREEN_OFFSET_X, row + PD_SCREEN_OFFSET_Y, x + PD_SCREEN_OFFSET_X, (runEnd - 1) + PD_SCREEN_OFFSET_Y );

        row = runEnd;
    }
}


// =============================================================================
//   dispatcher wrappers - REAL software+GPU rendering, clip+stencil-aware,
//   via pd_impl_ctx_hspan above
// =============================================================================


// REAL BUG FIX (session 9, found via games/pdxlander): real Playdate's
// `clear()` is documented to clear the ENTIRE display, unconditionally -
// it does NOT respect whatever clip rect happens to be active at the
// time. This function used to route through pd_impl_ctx_hspan/the clip-
// bounded row range whenever a clip rect was active, silently shrinking
// `clear()` down to "clear only the clipped region" instead. In practice
// this meant `clear()` almost never actually cleared the FULL screen once
// a game had called `setScreenClipRect` even once anywhere (the clip
// state persists across frames/calls until explicitly cleared - most
// games narrow it for one draw pass, like a 3D viewport, and never widen
// it back before the NEXT frame's `clear()` call) - anything outside
// that stale narrower rect, including this project's own screen-centering
// letterbox margin (PD_SCREEN_OFFSET_X/Y - Playdate's logical 400x240
// area centered inside Vircon32's physical 640x360 screen, an area no
// clip rect a game sets ever legitimately reaches), was NEVER actually
// wiped by ANY `clear()` call for the game's entire runtime. A single
// stray pixel drawn there once (e.g. from an unrelated, since-fixed bug)
// would sit there permanently, looking like a persistent "leftover pixel"
// pollution no amount of fixing the ORIGINAL drawing bug could clean up -
// because the real bug was that `clear()` itself was never able to erase
// it in the first place. Fixed by always clearing the full target/screen
// here, unconditionally - matching real Playdate's own documented
// contract - regardless of clip rect OR stencil state.
// REAL BUG, same class as fillPolygon's own (found while auditing every
// pd_impl_solidColorToVircon call site after a direct user ask "can that
// fix be applied elsewhere too"): the screen path below used to call
// pd_impl_clear(color) unconditionally, which itself calls the real
// clear_screen() GPU command - a single opaque instruction that fills the
// ENTIRE physical screen with one solid color in one call, with no
// per-pixel/per-row hook of any kind to make pattern-aware. A pattern
// color's own array pointer got silently reinterpreted as a raw color
// integer, same as every other now-fixed instance of this bug. Fixed by
// replicating clear_screen's own real semantics (wipe the WHOLE PHYSICAL
// screen, letterbox margins included - see this project's own pdxlander
// investigation for why clear() must ignore the clip rect and cover
// everything, not just the logical Playdate area) via
// draw_filled_rectangle, using the same per-row majority-vote +
// consecutive-same-color-run coalescing technique fillRect's own pattern
// fast path already uses (see that function's own comment) - so a
// pattern clear costs one GPU call per contiguous same-voting row-run
// across the whole screen, not one call per row.
void pd_impl_ctx_clear( LCDColor color )
{
    if( g_pd_currentTarget != NULL )
    {
        int bit = pd_impl_ctx_colorToBit( color );
        int fillWord = 0;
        if( bit ) fillWord = -1;
        memset( g_pd_currentTarget->pixels, fillWord, g_pd_currentTarget->rowWords * g_pd_currentTarget->height );
        return;
    }

    if( pd_impl_ctx_colorIsPattern( color ) )
    {
        // scoped to the LOGICAL Playdate screen only, same as the solid-
        // color path below (pd_impl_clear) - see that function's own
        // comment for why this no longer spans the full physical screen
        int marginX = (screen_width - LCD_COLUMNS) / 2;
        int marginY = (screen_height - LCD_ROWS) / 2;
        int rowEnd = marginY + LCD_ROWS;

        int* pattern = (int*)color;
        int[8] rowBits;
        for( int i = 0; i < 8; i++ )
          rowBits[i] = pd_impl_ctx_patternRowMajorityBit( pattern, i );

        int runStart = marginY;
        int runBit = rowBits[marginY & 7];
        int row = marginY + 1;
        while( row <= rowEnd )
        {
            int bit = -2; // sentinel: past the end, force a final flush
            if( row < rowEnd ) bit = rowBits[row & 7];

            if( bit != runBit )
            {
                if( runBit >= 0 )
                {
                    int vircColor = color_black;
                    if( runBit == 1 ) vircColor = color_white;
                    set_multiply_color( vircColor );
                    draw_filled_rectangle( marginX, runStart, marginX + LCD_COLUMNS - 1, row - 1 );
                }
                runStart = row;
                runBit = bit;
            }
            row++;
        }
        return;
    }

    pd_impl_clear( color );
}

void pd_impl_ctx_setPixel( int x, int y, LCDColor c )
{
    pd_impl_ctx_hspan( x, x, y, c );
}

// REAL BUG, same class as pd_impl_ctx_drawLine's original one (found
// right after fixing that one, while checking whether "all the drawing
// primitives adhere to it" per a direct user ask): fillRect/drawRect's
// row loop iterated the CALLER'S FULL REQUESTED HEIGHT unconditionally,
// every single row going through pd_impl_ctx_hspan (which clips/rejects
// correctly, but only AFTER the loop already paid for that iteration and
// call). A tall rect mostly or entirely off-screen - games/bullethell's
// 2000-tall arena border being the concrete case - still cost ~2000 loop
// iterations/frame regardless of camera position. Fixed by clipping the
// ROW RANGE itself against the effective clip rect's Y bounds before the
// loop starts, so only rows that could possibly be visible are ever
// iterated at all - hspan's own per-row clipping still runs too (for the
// X range and the game's own narrower clip rect if set), this just stops
// paying for rows that can never show anything.
void pd_impl_ctx_fillRect( int x, int y, int width, int height, LCDColor color )
{
    int cx1, cy1, cx2, cy2;
    pd_impl_ctx_effectiveClipRect( &cx1, &cy1, &cx2, &cy2 );

    int row1 = y;
    if( row1 < cy1 ) row1 = cy1;
    int row2 = y + height - 1;
    if( row2 > cy2 ) row2 = cy2;
    if( row1 > row2 ) return;

    // FAST PATH - real bug fix (session 9, found via games/pdxlander's HUD
    // pegging the CPU-speed meter even with almost nothing else on
    // screen - the terrain, this shim's own first suspect, turned out
    // uninvolved). A solid-color fill with no stencil, drawn straight to
    // the real screen (no pushContext target), can go through ONE
    // draw_filled_rectangle GPU call for the WHOLE rectangle -
    // draw_filled_rectangle already scales in both axes in a single call
    // (the same fact drawRect's own O(1) fix already relies on for its
    // two vertical edges, see pd_impl_ctx_vspan's comment). The per-row
    // hspan loop below is only actually REQUIRED for: a pushContext
    // software target (genuine per-pixel CPU writes, no bulk-fill
    // primitive exists for that), a pattern color (this shim's own
    // per-row GPU approximation, see pd_impl_ctx_hspan's pattern branch),
    // or an active stencil (needs sub-run breaking). Previously this loop
    // ran unconditionally even for the plain solid-color/no-stencil/on-
    // screen case - the most common case by far - a real O(height) GPU-
    // call blowup on EVERY fillRect call in EVERY game using this shim,
    // not just this one: the same class of bug already found and fixed
    // once for drawRect's edges (CLAUDE.md session 8), missed here
    // because fillRect's per-row cost looked justified at a glance ("a
    // real 2D fill genuinely needs to touch every row" - true for a
    // CPU-side pixel buffer, false for a GPU primitive that already
    // fills a whole 2D box in one call).
    if( g_pd_currentTarget == NULL && g_pd_stencil == NULL && !pd_impl_ctx_colorIsPattern( color ) )
    {
        int x1 = x;
        int x2 = x + width - 1;
        if( x1 < cx1 ) x1 = cx1;
        if( x2 > cx2 ) x2 = cx2;
        if( x1 > x2 ) return;

        int vircColor = pd_impl_solidColorToVircon( color );
        set_multiply_color( vircColor );
        draw_filled_rectangle( x1 + PD_SCREEN_OFFSET_X, row1 + PD_SCREEN_OFFSET_Y, x2 + PD_SCREEN_OFFSET_X, row2 + PD_SCREEN_OFFSET_Y );
        return;
    }

    // PATTERN FAST-ISH PATH (REVERTED to this original, session-10-era
    // design by direct user instruction - session 11, follow-up - after a
    // real 3-tier fidelity replacement, real-game-verified against
    // games/retrotime's Color Invasion, still didn't reach performance
    // parity with THIS design in practice; see this session's own
    // CLAUDE.md entry for the full story, and pd_impl_ctx_hspan's
    // matching comment for why the replacement's code is left intact but
    // unused rather than deleted).
    //
    // pd_impl_ctx_patternRowMajorityBit's result only ever depends on
    // `y & 7` (see its own comment - the pattern repeats every 8 rows,
    // and its only other input, `y & 1`, is already implied by `y & 7`),
    // so the majority-vote outcome for the WHOLE fill can be precomputed
    // as just 8 values instead of recomputed per row. Consecutive rows
    // that vote the same way get coalesced into ONE draw_filled_rectangle
    // call instead of one call per row - for a pattern where every row
    // happens to vote the same way (worm's own kColorGrey2/kColorGrey3
    // tunnel-wall patterns both do - see Worm.c), a tall pattern-filled
    // rect that used to cost one GPU call per pixel-row of height now
    // costs exactly one call, identical to the plain-solid-color fast
    // path just above. Worm's scrolling tunnel draws roughly a hundred
    // such rects EVERY frame, continuously - the per-row version measured
    // as several REAL SECONDS per frame in the WebEmulator, effectively a
    // black screen that never got to present a frame in any reasonable
    // wait window. For a genuinely alternating pattern (worst case, e.g.
    // games/pdxlander's checkerboard control panel) this can only match
    // the old per-row cost, never exceed it - a run boundary at every row
    // is still just one draw call per row, same as before.
    if( g_pd_currentTarget == NULL && g_pd_stencil == NULL && pd_impl_ctx_colorIsPattern( color ) )
    {
        int x1 = x;
        int x2 = x + width - 1;
        if( x1 < cx1 ) x1 = cx1;
        if( x2 > cx2 ) x2 = cx2;
        if( x1 > x2 ) return;

        int* pattern = (int*)color;
        int[8] rowBits;
        for( int i = 0; i < 8; i++ )
          rowBits[i] = pd_impl_ctx_patternRowMajorityBit( pattern, i );

        int runStart = row1;
        int runBit = rowBits[row1 & 7];
        int row = row1 + 1;
        while( row <= row2 + 1 )
        {
            int bit = -2; // sentinel: "past the end of the fill, force a final flush"
            if( row <= row2 ) bit = rowBits[row & 7];

            if( bit != runBit )
            {
                if( runBit >= 0 )
                {
                    int vircColor = color_black;
                    if( runBit == 1 ) vircColor = color_white;
                    set_multiply_color( vircColor );
                    draw_filled_rectangle( x1 + PD_SCREEN_OFFSET_X, runStart + PD_SCREEN_OFFSET_Y, x2 + PD_SCREEN_OFFSET_X, (row - 1) + PD_SCREEN_OFFSET_Y );
                }
                runStart = row;
                runBit = bit;
            }
            row++;
        }
        return;
    }

    for( int row = row1; row <= row2; row++ )
      pd_impl_ctx_hspan( x, x + width - 1, row, color );
}

// 4 GPU draw calls total (2 horizontal edges via hspan, 2 vertical edges
// via vspan) regardless of the rectangle's size - previously the two
// vertical edges were drawn via one hspan call PER ROW (a real O(height)
// blowup found while investigating a reported slowdown in
// games/kaesugaesu, whose panel border decoration is exactly two
// same-size drawRect calls per revealed panel - see vspan's own comment).
void pd_impl_ctx_drawRect( int x, int y, int width, int height, LCDColor color )
{
    pd_impl_ctx_hspan( x, x + width - 1, y, color );
    pd_impl_ctx_hspan( x, x + width - 1, y + height - 1, color );
    pd_impl_ctx_vspan( x, y, y + height - 1, color );
    pd_impl_ctx_vspan( x + width - 1, y, y + height - 1, color );
}

// mirrors pd_impl.h's pd_impl_fillTriangleRaw's scanline math exactly, but
// emits spans via pd_impl_ctx_hspan (clip+stencil+GPU-or-software all in
// one) instead of calling draw_horizontal_line directly - this ALSO means
// fillTriangle now works correctly on-screen AND in a pushContext target
// through one shared code path, not two near-duplicates
void pd_impl_ctx_fillTriangleRaw( LCDColor color, int x0, int y0, int x1, int y1, int x2, int y2 )
{
    int tx, ty;
    if( y0 > y1 ) { tx=x0; ty=y0; x0=x1; y0=y1; x1=tx; y1=ty; }
    if( y0 > y2 ) { tx=x0; ty=y0; x0=x2; y0=y2; x2=tx; y2=ty; }
    if( y1 > y2 ) { tx=x1; ty=y1; x1=x2; y1=y2; x2=tx; y2=ty; }

    if( y0 == y2 ) return;

    float total_height = (float)(y2 - y0);

    // same fix as fillRect/drawRect (see pd_impl_ctx_effectiveClipRect's
    // own header comment for the general pattern): this loop used to run
    // the triangle's FULL requested height regardless of visibility, each
    // row only rejected AFTER paying for the loop iteration and the
    // pd_impl_ctx_hspan call. A triangle whose Y-extent vastly exceeds the
    // screen (a large world-space shape in a scrolling game) cost one
    // iteration per row of that full extent every frame. Clip the row
    // range itself first - hspan still does its own per-row/per-column
    // clipping too, this just stops paying for rows that can never draw
    // anything.
    int triY1 = y0, triY2 = y2;
    int cx1, cy1, cx2, cy2;
    pd_impl_ctx_effectiveClipRect( &cx1, &cy1, &cx2, &cy2 );
    if( triY1 < cy1 ) triY1 = cy1;
    if( triY2 > cy2 ) triY2 = cy2;

    for( int y = triY1; y <= triY2; y++ )
    {
        float alpha = (float)(y - y0) / total_height;
        int ax = x0 + (int)((x2 - x0) * alpha);
        int bx;

        if( y > y1 )
        {
            int seg = y2 - y1;
            if( seg == 0 ) { bx = x2; }
            else
            {
                float beta = (float)(y - y1) / (float)seg;
                bx = x1 + (int)((x2 - x1) * beta);
            }
        }
        else
        {
            int seg = y1 - y0;
            if( seg == 0 ) { bx = x1; }
            else
            {
                float beta = (float)(y - y0) / (float)seg;
                bx = x0 + (int)((x1 - x0) * beta);
            }
        }

        int lo = ax;
        int hi = bx;
        if( lo > hi ) { int t = lo; lo = hi; hi = t; }
        pd_impl_ctx_hspan( lo, hi, y, color );
    }
}

void pd_impl_ctx_fillTriangle( int x1, int y1, int x2, int y2, int x3, int y3, LCDColor color )
{
    pd_impl_ctx_fillTriangleRaw( color, x1, y1, x2, y2, x3, y3 );
}

// mirrors pd_impl.h's pd_impl_fillEllipse (full ellipse only, same
// documented startAngle/endAngle-ignored limitation) via pd_impl_ctx_hspan
void pd_impl_ctx_fillEllipse( int x, int y, int width, int height, float startAngle, float endAngle, LCDColor color )
{
    int cx = x + width / 2;
    int cy = y + height / 2;
    float rx = width / 2.0;
    float ry = height / 2.0;

    int min_y = (int)(cy - ry);
    int max_y = (int)(cy + ry);
    float expanded_ry = ry + 0.3;

    // same fix as fillRect/drawRect/fillTriangle - clip the row range
    // before the loop instead of relying only on hspan's own per-row
    // reject, so a huge/off-screen ellipse doesn't pay for every row of
    // its own full height
    int cx1, cy1, cx2, cy2;
    pd_impl_ctx_effectiveClipRect( &cx1, &cy1, &cx2, &cy2 );
    if( min_y < cy1 ) min_y = cy1;
    if( max_y > cy2 ) max_y = cy2;

    for( int py = min_y; py <= max_y; py++ )
    {
        float dy = py - cy;
        float ratio = dy / expanded_ry;
        float inside = 1.0 - ratio * ratio;
        if( inside < 0.0 ) continue;

        int half_width = round( rx * sqrt(inside) );
        pd_impl_ctx_hspan( cx - half_width, cx + half_width, py, color );
    }
}


// =============================================================================
//   dispatcher wrappers - SAFE NO-OP while a context is active (see file
//   header for why this is the correct failure mode, not a shortcut), PLUS
//   a cheap bounding-box clip reject (see the clip rect section above for
//   why these can't be pixel-clipped for real)
// =============================================================================


// real Liang-Barsky segment-vs-rect clip (same technique
// pd_impl_sprite.h's line-vs-sprite ray queries already use, adapted here
// for a clip rect instead) - returns false if NO part of the segment is
// inside [cx1,cx2]x[cy1,cy2], otherwise true with the endpoints shortened
// to exactly the visible portion. This is the real fix for
// games/bullethell's original CPU-pegging bug at the shim level: a
// bounding-box reject alone (pd_impl_ctx_boxVisible) does nothing for a
// line whose bbox always overlaps the screen (a vertical grid line
// spanning the whole 2000-unit arena has a bbox that trivially contains
// any 240-tall camera window) - only actually shortening the segment
// bounds the per-pixel-stepped thin-line cost (pd_impl.h's
// pd_impl_drawThinLine) to the truly visible length instead of the
// original, possibly arena-spanning one.
bool pd_impl_ctx_clipLineToRect( int x1, int y1, int x2, int y2, int cx1, int cy1, int cx2, int cy2,
                                  int* outX1, int* outY1, int* outX2, int* outY2 )
{
    float dx = (float)(x2 - x1);
    float dy = (float)(y2 - y1);
    float t0 = 0.0;
    float t1 = 1.0;

    float[4] p = { -dx, dx, -dy, dy };
    float[4] q = { (float)(x1 - cx1), (float)(cx2 - x1), (float)(y1 - cy1), (float)(cy2 - y1) };

    for( int i = 0; i < 4; i++ )
    {
        if( p[i] == 0.0 )
        {
            if( q[i] < 0.0 ) return false; // parallel to this edge and outside it
        }
        else
        {
            float r = q[i] / p[i];
            if( p[i] < 0.0 )
            {
                if( r > t0 ) t0 = r;
            }
            else
            {
                if( r < t1 ) t1 = r;
            }
        }
    }

    if( t0 > t1 ) return false;

    *outX1 = (int)round( x1 + t0 * dx );
    *outY1 = (int)round( y1 + t0 * dy );
    *outX2 = (int)round( x1 + t1 * dx );
    *outY2 = (int)round( y1 + t1 * dy );
    return true;
}

void pd_impl_ctx_drawLine( int x1, int y1, int x2, int y2, int width, LCDColor color )
{
    if( g_pd_currentTarget != NULL ) return;

    int cx1, cy1, cx2, cy2;
    pd_impl_ctx_effectiveClipRect( &cx1, &cy1, &cx2, &cy2 );

    if( width <= 1 )
    {
        // real segment clipping - bounds the per-pixel-stepped cost to the
        // visible portion, not just an all-or-nothing reject (see this
        // function's own comment above)
        int clx1, cly1, clx2, cly2;
        if( !pd_impl_ctx_clipLineToRect( x1, y1, x2, y2, cx1, cy1, cx2, cy2, &clx1, &cly1, &clx2, &cly2 ) )
          return;
        pd_impl_drawLine( clx1, cly1, clx2, cly2, width, color );
        return;
    }

    // width>1 draws as one rotozoomed region regardless of length (no
    // per-pixel cost to bound). Used to be JUST a cheap bounding-box
    // reject (skip the whole draw if it can't possibly touch the clip
    // rect) with no actual clipping - real bug found via games/pdxlander
    // (a wireframe 3D renderer whose own near-plane clipping can, on a
    // degenerate frame, hand this a segment with one endpoint miles
    // outside the clip rect): the bbox reject correctly lets the draw
    // through whenever ANY part of it could be visible, but then the
    // UNCLIPPED endpoint still got passed to the rotozoom, stretching the
    // whole rotated rectangle out to that wild coordinate - a visible
    // "scribble" fanning out past the clip rect, confirmed by the user
    // specifically isolating it to width>=2 lines not clipping the same
    // way width<=1 lines already correctly do. Fixed the same way: clip
    // the SEGMENT to the clip rect first (via the same
    // pd_impl_ctx_clipLineToRect the width<=1 path already uses) - not
    // pixel-exact for the rotated rectangle's own edges (which extend
    // width/2 perpendicular to the segment, so the rect can still overhang
    // the clip rect by a a couple pixels at a shallow angle), but that's
    // a cosmetic few-pixel overhang, not an unbounded scribble, and the
    // clip rect is padded by half the line width first so a legitimately
    // thick line clipped right at the boundary doesn't get its visible
    // edge shaved off in the process.
    int halfW = width / 2 + 1;
    int px1 = cx1 - halfW, py1 = cy1 - halfW, px2 = cx2 + halfW, py2 = cy2 + halfW;

    int clx1, cly1, clx2, cly2;
    if( !pd_impl_ctx_clipLineToRect( x1, y1, x2, y2, px1, py1, px2, py2, &clx1, &cly1, &clx2, &cly2 ) )
      return;

    pd_impl_drawLine( clx1, cly1, clx2, cly2, width, color );
}

// REAL BUG, found via a direct user report against games/spaceshipment's
// screen-transition wipe ("it seems to be drawn solid white instead of
// checkered"): `pd_impl_fillPolygon` (pd_impl.h) called
// `set_multiply_color(pd_impl_solidColorToVircon(color))` completely
// unconditionally, with ZERO pattern-color handling of any kind - not
// even the majority-vote APPROXIMATION every other fill primitive
// (fillRect/hspan/vspan) already has. A pattern's own array pointer got
// silently reinterpreted as a raw color integer, same bug class already
// found and fixed for drawLine's width>1 path (see draw.c's
// drawTrajectory comment) - so this transition wipe was never really
// rendering the intended grey10 dither at all, just some undefined
// garbage tint, before a separate direct instruction ("draw anything
// that is drawn grey in white") replaced it with a real, correct, but
// intentionally FLAT solid white. This is NOT the same tradeoff as the
// reverted session-11 pattern-fidelity project (see
// pd_impl_ctx_patternRowMajorityBit's own comment) - that revert was
// about a PER-FRAME, CONTINUOUSLY-REDRAWN gameplay element (bars growing
// every frame), where CPU cost compounds forever; a transition wipe fires
// for roughly one second, a handful of times per play session, so the
// existing per-row majority-vote approximation (already proven fast
// enough for every OTHER pattern-filled primitive in this shim) is by
// definition affordable here too - there is no real reason for
// fillPolygon to be the one primitive with literally no pattern support
// at all. Fixed with a real (if approximate, same fidelity level as
// fillRect/hspan) pattern-aware polygon scanline fill, dispatched
// alongside the existing solid-color fast path.
void pd_impl_ctx_fillPolygonPattern( int nPoints, int* coords, int* pattern, LCDPolygonFillRule fillrule )
{
    int[PD_MAX_POLYGON_POINTS] px;
    int[PD_MAX_POLYGON_POINTS] py;
    int min_y = 1000000;
    int max_y = -1000000;

    for( int i = 0; i < nPoints; i++ )
    {
        px[i] = coords[i*2]     + PD_SCREEN_OFFSET_X;
        py[i] = coords[i*2 + 1] + PD_SCREEN_OFFSET_Y;
        if( py[i] < min_y ) min_y = py[i];
        if( py[i] > max_y ) max_y = py[i];
    }

    int[PD_MAX_POLYGON_POINTS] xs;

    for( int y = min_y; y <= max_y; y++ )
    {
        int rowBit = pd_impl_ctx_patternRowMajorityBit( pattern, y );
        if( rowBit == -1 ) continue; // whole row mask-transparent, draw nothing

        int count = 0;

        for( int i = 0; i < nPoints; i++ )
        {
            int j = (i + 1) % nPoints;
            int y1v = py[i];
            int y2v = py[j];

            if( y1v == y2v ) continue;

            bool crosses = (y >= y1v && y < y2v) || (y >= y2v && y < y1v);

            if( crosses && count < PD_MAX_POLYGON_POINTS )
            {
                float t = (float)(y - y1v) / (float)(y2v - y1v);
                xs[count] = px[i] + (int)((px[j] - px[i]) * t);
                count++;
            }
        }

        for( int a = 1; a < count; a++ )
        {
            int key = xs[a];
            int b = a - 1;
            while( b >= 0 && xs[b] > key )
            {
                xs[b+1] = xs[b];
                b--;
            }
            xs[b+1] = key;
        }

        if( rowBit == 1 )
          set_multiply_color( color_white );
        else
          set_multiply_color( color_black );
        for( int a = 0; a + 1 < count; a += 2 )
          draw_horizontal_line( xs[a], y, xs[a+1] );
    }
}

void pd_impl_ctx_fillPolygon( int nPoints, int* coords, LCDColor color, LCDPolygonFillRule fillrule )
{
    if( g_pd_currentTarget != NULL ) return;

    // always bbox-checked now (not just when the game set an explicit
    // clip rect - see the g_pd_clipEnabled comment above): pd_impl_ctx_boxVisible
    // itself always clips against at least the current target's own
    // bounds, on top of any narrower rect the game may have set
    if( nPoints > 0 )
    {
        int minX = coords[0], maxX = coords[0], minY = coords[1], maxY = coords[1];
        for( int i = 1; i < nPoints; i++ )
        {
            int px = coords[i * 2];
            int py = coords[i * 2 + 1];
            if( px < minX ) minX = px;
            if( px > maxX ) maxX = px;
            if( py < minY ) minY = py;
            if( py > maxY ) maxY = py;
        }
        if( !pd_impl_ctx_boxVisible( minX, minY, maxX, maxY ) ) return;
    }

    if( pd_impl_ctx_colorIsPattern( color ) )
    {
        pd_impl_ctx_fillPolygonPattern( nPoints, coords, (int*)color, fillrule );
        return;
    }

    pd_impl_fillPolygon( nPoints, coords, color, fillrule );
}

void pd_impl_ctx_drawEllipse( int x, int y, int width, int height, int lineWidth, float startAngle, float endAngle, LCDColor color )
{
    if( g_pd_currentTarget != NULL ) return;
    if( !pd_impl_ctx_boxVisible( x, y, x + width, y + height ) ) return;
    pd_impl_drawEllipse( x, y, width, height, lineWidth, startAngle, endAngle, color );
}

void pd_impl_ctx_drawRoundRect( int x, int y, int width, int height, int radius, int lineWidth, LCDColor color )
{
    if( g_pd_currentTarget != NULL ) return;
    if( !pd_impl_ctx_boxVisible( x, y, x + width, y + height ) ) return;
    pd_impl_drawRoundRect( x, y, width, height, radius, lineWidth, color );
}

// REAL BUG, same class as fillPolygon/clear's own (found in the same
// audit pass, "can that fix be applied elsewhere too"): pd_impl_fillRoundRect
// (pd_impl.h) draws via a "3 rects + 4 filled circles" GPU-primitive
// decomposition with no pattern-color handling at all. Fixed with a real
// per-row scan (mirrors pd_impl_ctx_fillEllipse's own existing approach
// exactly, see that function's comment) dispatched through
// pd_impl_ctx_hspan (already fully pattern-aware) instead of the raw GPU
// primitives - for each row, the horizontal inset is 0 in the straight
// middle vertical band and shrinks per the corner circle's own equation
// within radius of the top/bottom edge, giving the same rounded-corner
// shape the fast GPU path draws, just decomposed into spans hspan can
// color per-row. Solid colors keep the original fast "3 rects + 4
// circles" path (still just 7 GPU calls total, unaffected) - this new
// scan only runs for the pattern case, matching every other primitive's
// established solid-vs-pattern dispatch split.
void pd_impl_ctx_fillRoundRectPattern( int x, int y, int width, int height, int radius, LCDColor color )
{
    if( radius > width / 2 )  radius = width / 2;
    if( radius > height / 2 ) radius = height / 2;

    int topCenterY = y + radius;
    int bottomCenterY = y + height - 1 - radius;

    int cx1, cy1, cx2, cy2;
    pd_impl_ctx_effectiveClipRect( &cx1, &cy1, &cx2, &cy2 );
    int row1 = y;
    if( row1 < cy1 ) row1 = cy1;
    int row2 = y + height - 1;
    if( row2 > cy2 ) row2 = cy2;

    for( int py = row1; py <= row2; py++ )
    {
        int dy = 0;
        if( py < topCenterY ) dy = topCenterY - py;
        else if( py > bottomCenterY ) dy = py - bottomCenterY;

        int inset = 0;
        if( dy > 0 && radius > 0 )
        {
            if( dy > radius ) continue; // shouldn't happen (py already clamped to [y, y+height-1]), safety only
            inset = radius - (int)round( sqrt( (float)(radius*radius - dy*dy) ) );
            if( inset < 0 ) inset = 0;
        }

        pd_impl_ctx_hspan( x + inset, x + width - 1 - inset, py, color );
    }
}

void pd_impl_ctx_fillRoundRect( int x, int y, int width, int height, int radius, LCDColor color )
{
    if( g_pd_currentTarget != NULL ) return;
    if( !pd_impl_ctx_boxVisible( x, y, x + width, y + height ) ) return;

    if( pd_impl_ctx_colorIsPattern( color ) )
    {
        pd_impl_ctx_fillRoundRectPattern( x, y, width, height, radius, color );
        return;
    }

    pd_impl_fillRoundRect( x, y, width, height, radius, color );
}

void pd_impl_ctx_drawBitmap( LCDBitmap* bitmap, int x, int y, LCDBitmapFlip flip )
{
    if( g_pd_currentTarget != NULL ) return;
    if( bitmap != NULL && !pd_impl_ctx_boxVisible( x, y, x + bitmap->width, y + bitmap->height ) ) return;
    pd_impl_gfx_drawBitmap( bitmap, x, y, flip );
}

// REAL BUG, same class as fillRect/drawRect/fillTriangle/fillEllipse's
// unbounded-iteration issue: pd_impl_gfx_tileBitmap (pd_impl_bitmap.h)
// tiles across the CALLER'S FULL REQUESTED width/height unconditionally -
// a tiled background much larger than the screen (a scrolling game
// tiling a floor texture across a large arena, the common real use case
// for tileBitmap at all) would issue one draw call per tile across the
// ENTIRE region, not just the visible slice - this wrapper's own
// boxVisible check only rejects the call when NOTHING is visible, same
// gap drawLine's bounding-box-only reject had for a line whose bbox
// always overlaps the screen. Fixed by computing only the tile INDEX
// RANGE that can possibly be visible and drawing directly, bypassing
// pd_impl_gfx_tileBitmap's own unbounded loop entirely instead of
// wrapping it.
void pd_impl_ctx_tileBitmap( LCDBitmap* bitmap, int x, int y, int width, int height, LCDBitmapFlip flip )
{
    if( g_pd_currentTarget != NULL ) return;
    if( bitmap == NULL || bitmap->textureID == PD_BITMAP_NO_TEXTURE ) return;
    if( bitmap->width <= 0 || bitmap->height <= 0 ) return;
    if( !pd_impl_ctx_boxVisible( x, y, x + width, y + height ) ) return;

    int cx1, cy1, cx2, cy2;
    pd_impl_ctx_effectiveClipRect( &cx1, &cy1, &cx2, &cy2 );

    int tilesX = (width + bitmap->width - 1) / bitmap->width;
    int tilesY = (height + bitmap->height - 1) / bitmap->height;

    int firstTx = (cx1 - x) / bitmap->width;
    if( firstTx < 0 ) firstTx = 0;
    int lastTx = (cx2 - x) / bitmap->width;
    if( lastTx > tilesX - 1 ) lastTx = tilesX - 1;

    int firstTy = (cy1 - y) / bitmap->height;
    if( firstTy < 0 ) firstTy = 0;
    int lastTy = (cy2 - y) / bitmap->height;
    if( lastTy > tilesY - 1 ) lastTy = tilesY - 1;

    for( int ty = firstTy; ty <= lastTy; ty++ )
      for( int tx = firstTx; tx <= lastTx; tx++ )
        pd_impl_gfx_drawBitmap( bitmap, x + tx * bitmap->width, y + ty * bitmap->height, flip );
}

void pd_impl_ctx_drawScaledBitmap( LCDBitmap* bitmap, int x, int y, float xscale, float yscale )
{
    if( g_pd_currentTarget != NULL ) return;
    if( bitmap != NULL )
    {
        float w = bitmap->width * xscale;
        if( w < 0.0 ) w = -w;
        float h = bitmap->height * yscale;
        if( h < 0.0 ) h = -h;
        if( !pd_impl_ctx_boxVisible( x, y, x + (int)w, y + (int)h ) ) return;
    }
    pd_impl_gfx_drawScaledBitmap( bitmap, x, y, xscale, yscale );
}

void pd_impl_ctx_drawRotatedBitmap( LCDBitmap* bitmap, int x, int y, float rotation, float centerx, float centery, float xscale, float yscale )
{
    if( g_pd_currentTarget != NULL ) return;
    if( bitmap != NULL )
    {
        // rotation makes the exact box unknown here - conservatively use the
        // full diagonal as a radius around (x,y), so this only ever rejects
        // shapes that truly cannot touch the clip rect at any angle
        float w = bitmap->width * xscale;
        if( w < 0.0 ) w = -w;
        float h = bitmap->height * yscale;
        if( h < 0.0 ) h = -h;
        int r = (int)sqrt( w * w + h * h ) + 1;
        if( !pd_impl_ctx_boxVisible( x - r, y - r, x + r, y + r ) ) return;
    }
    pd_impl_gfx_drawRotatedBitmap( bitmap, x, y, rotation, centerx, centery, xscale, yscale );
}

int pd_impl_ctx_drawText( int* text, int len, PDStringEncoding encoding, int x, int y )
{
    if( g_pd_currentTarget != NULL ) return 0;

    // always bbox-checked now, not just when the game set an explicit
    // clip rect - see the g_pd_clipEnabled comment above pd_impl_ctx_hspan
    if( text != NULL && len > 0 )
    {
        int w = pd_impl_gfx_getTextWidth( g_pd_current_font, text, len, encoding, g_pd_text_tracking );
        int h = pd_impl_gfx_getFontHeight( g_pd_current_font );
        if( !pd_impl_ctx_boxVisible( x, y, x + w, y + h ) ) return 0;
    }

    return pd_impl_gfx_drawText( text, len, encoding, x, y );
}

void pd_impl_ctx_drawTextInRect( int* text, int len, PDStringEncoding encoding, int x, int y, int width, int height, PDTextWrappingMode wrap, PDTextAlignment align )
{
    if( g_pd_currentTarget != NULL ) return;
    if( !pd_impl_ctx_boxVisible( x, y, x + width, y + height ) ) return;
    pd_impl_gfx_drawTextInRect( text, len, encoding, x, y, width, height, wrap, align );
}


// =============================================================================
//   WIRING - rewires fields pd_impl_init()/pd_impl_bitmap_init() already
//   set, so this must run AFTER those (pd_impl_all.h does)
// =============================================================================


void pd_impl_context_init( PlaydateAPI* api )
{
    api->graphics->pushContext = &pd_impl_ctx_pushContext;
    api->graphics->popContext = &pd_impl_ctx_popContext;

    api->graphics->clear = &pd_impl_ctx_clear;
    api->graphics->setPixel = &pd_impl_ctx_setPixel;
    api->graphics->fillRect = &pd_impl_ctx_fillRect;
    api->graphics->drawRect = &pd_impl_ctx_drawRect;
    api->graphics->fillTriangle = &pd_impl_ctx_fillTriangle;
    api->graphics->fillEllipse = &pd_impl_ctx_fillEllipse;

    api->graphics->drawLine = &pd_impl_ctx_drawLine;
    api->graphics->fillPolygon = &pd_impl_ctx_fillPolygon;
    api->graphics->drawEllipse = &pd_impl_ctx_drawEllipse;
    api->graphics->drawRoundRect = &pd_impl_ctx_drawRoundRect;
    api->graphics->fillRoundRect = &pd_impl_ctx_fillRoundRect;
    api->graphics->drawBitmap = &pd_impl_ctx_drawBitmap;
    api->graphics->tileBitmap = &pd_impl_ctx_tileBitmap;
    api->graphics->drawScaledBitmap = &pd_impl_ctx_drawScaledBitmap;
    api->graphics->drawRotatedBitmap = &pd_impl_ctx_drawRotatedBitmap;
    api->graphics->drawText = &pd_impl_ctx_drawText;
    api->graphics->drawTextInRect = &pd_impl_ctx_drawTextInRect;

    api->graphics->setClipRect = &pd_impl_ctx_setClipRect;
    api->graphics->clearClipRect = &pd_impl_ctx_clearClipRect;
    api->graphics->setScreenClipRect = &pd_impl_ctx_setScreenClipRect;
    api->graphics->setStencil = &pd_impl_ctx_setStencil;
    api->graphics->setStencilImage = &pd_impl_ctx_setStencilImage;
}


// *****************************************************************************
    #endif
// *****************************************************************************
