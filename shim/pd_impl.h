/* *****************************************************************************
*  Playdate_Api_Vircon32: "shim/pd_impl.h"                                     *
*  --------------------------------------------------------------------------- *
*  FIRST REAL (non-stub) implementations, kept deliberately minimal: just      *
*  enough of playdate_sys (buttons) and playdate_graphics (clear/fillRect) to  *
*  drive a real game loop end to end as a vertical-slice proof, per CLAUDE.md  *
*  "fill in real implementations subsystem by subsystem". Everything else in  *
*  PlaydateAPI is still left as whatever the caller wired up (NULL if unused,  *
*  per the pd_api_init() pattern below) - do not call an unassigned field.     *
*                                                                              *
*  Coordinate mapping (CLAUDE.md point 6, still an open decision for real     *
*  aspect-correct scaling): Playdate's 400x240 canvas is simply centered,      *
*  UNSCALED, inside Vircon32's 640x360 screen - offset (120,60), no stretch.   *
*  Good enough to prove the pipeline; revisit before any real game needs the   *
*  full 400x240 to be usable pixel-for-pixel.                                 *
***************************************************************************** */

// *****************************************************************************
    #ifndef PD_IMPL_H
    #define PD_IMPL_H

    #include "../include/pd_api.h"
    #include "video.h"
    #include "input.h"
    #include "time.h"
    #include "draw_primitives.h"
// *****************************************************************************


// real playdate->graphics->setDrawOffset() state (session: waternet port) -
// ADDED into the screen-centering offset itself, so every existing draw
// call across every pd_impl_*.h file (all of which compute their Vircon32
// screen position as `<coord> + PD_SCREEN_OFFSET_X/Y`) picks up a real,
// working draw offset with no other code changes needed - this macro is
// already the single chokepoint every primitive/bitmap/text/sprite draw
// call routes its Playdate-space-to-screen-space translation through.
// Guarded (same token as before) and mirrored identically in
// pd_impl_bitmap.h/pd_impl_text.h/pd_impl_framebuffer.h so each of those
// files still works standalone if included without this one first.
#ifndef PD_SCREEN_OFFSET_X
int g_pd_drawOffsetX = 0;
int g_pd_drawOffsetY = 0;

#define PD_SCREEN_OFFSET_X (((screen_width  - LCD_COLUMNS) / 2) + g_pd_drawOffsetX)
#define PD_SCREEN_OFFSET_Y (((screen_height - LCD_ROWS) / 2) + g_pd_drawOffsetY)
#endif

void pd_impl_gfx_setDrawOffset( int dx, int dy )
{
    g_pd_drawOffsetX = dx;
    g_pd_drawOffsetY = dy;
}


// -----------------------------------------------------------------------------
//   playdate_sys: buttons + the update callback the main loop drives
// -----------------------------------------------------------------------------

PDCallbackFunc* g_pd_updateCallback = NULL;
void* g_pd_updateCallbackUserdata = NULL;

void pd_impl_setUpdateCallback( PDCallbackFunc* update, void* userdata )
{
    g_pd_updateCallback = update;
    g_pd_updateCallbackUserdata = userdata;
}

PDButtons g_pd_prevButtons = 0;

// pd_impl_sysmenu.h (session 9): whichever buttons are still physically
// held at the exact moment the fake system-menu overlay closes get added
// here, masking them to "not pressed" for every future call until the
// player actually releases them. This is the ONE place every caller's
// button read ultimately funnels through (getButtonState, and therefore
// anything built on it) - fixing the leak here works regardless of HOW a
// game tracks its own edges. Fixing it only at pd_impl_getButtonState's
// pushed/released out-params (tried first) was NOT enough: games/
// kaesugaesu's own update_input() (and its title-screen input check) both
// compute their OWN edge state from getButtonState's `current` output
// alone (passing NULL for pushed/released), bypassing that mechanism
// entirely - masking the raw read itself is the only fix that can't be
// bypassed that way, confirmed against the user's real report (selecting
// "give up"/"Resume" with A in the fake menu was immediately re-read as a
// fresh A press by the screen underneath, on both the title screen and
// mid-gameplay).
PDButtons g_pd_suppressedButtons = 0;

// Once-per-real-frame LATCHED button snapshot (playing-with-blocks port,
// session 10): pd_impl_getButtonState() used to re-read hardware AND
// advance g_pd_prevButtons on EVERY call, not once per frame. That's a real
// bug for any caller that legitimately calls getButtonState() more than
// once in its own single update - a common, correct pattern (e.g. once at
// the top of a frame for DAS/repeat bookkeeping, again inside a per-state
// handler for the actual button reads) - exactly what
// games/playing-with-blocks/src/scenes/board/boardScene.c does, faithfully
// ported from its real upstream Playdate source. The SECOND call within the
// same frame would see g_pd_prevButtons already equal to `now` (advanced by
// the FIRST call moments earlier), so `pushed` always came back empty on
// that second call - a single-frame-edge action (this game's piece
// rotation) could never fire, while anything relying only on `current`
// (continuous DAS-held movement) kept working, exactly matching the
// reported symptom ("can't rotate or move block" - move worked via DAS,
// rotate didn't, both read via the same getButtonState() but the rotate
// check happened to be behind the second call each frame). Confirmed via a
// dedicated isolated rotate-only probe (spawn an I-piece, tap A repeatedly,
// screenshot after each tap) before this fix, and re-confirmed fixed after.
//
// Fix: decouple the RAW hardware read + prevButtons advance (must happen
// exactly once per real frame) from pd_impl_getButtonState() itself (must
// be safely callable any number of times per frame, always returning the
// SAME snapshot) - matches real Playdate hardware's own contract, which
// polls input once per frame and hands every caller that frame's same
// cached result. pd_impl_latchButtonsForFrame() does the once-per-frame
// work now; pd_impl_all.h's pd_impl_runFrame_all() calls it exactly once,
// before the button-callback poll and the game's update callback (the only
// two consumers) - and pd_impl_sysmenu.h's post-menu-close resync (which
// used to call pd_impl_getButtonState(NULL,NULL,NULL) purely for its
// prevButtons-advancing SIDE EFFECT) now calls this function directly
// instead, since that's the operation that actually has the side effect.
PDButtons g_pd_frameCurrent = 0;
PDButtons g_pd_framePushed = 0;
PDButtons g_pd_frameReleased = 0;

PDButtons pd_impl_readButtons()
{
    PDButtons b = 0;

    if( gamepad_left()  > 0 ) b = b + kButtonLeft;
    if( gamepad_right() > 0 ) b = b + kButtonRight;
    if( gamepad_up()    > 0 ) b = b + kButtonUp;
    if( gamepad_down()  > 0 ) b = b + kButtonDown;
    if( gamepad_button_b() > 0 ) b = b + kButtonB;
    if( gamepad_button_a() > 0 ) b = b + kButtonA;

    // drop suppression for any bit no longer physically held (released),
    // then mask out whatever's left still suppressed - see the field
    // comment above
    g_pd_suppressedButtons = g_pd_suppressedButtons & b;
    return b & (~g_pd_suppressedButtons);
}

// call exactly once per real frame the game is allowed to see new input -
// see the g_pd_frameCurrent field comment above for why this must be
// decoupled from pd_impl_getButtonState() itself
void pd_impl_latchButtonsForFrame()
{
    PDButtons now = pd_impl_readButtons();

    g_pd_framePushed = now & (~g_pd_prevButtons);
    g_pd_frameReleased = g_pd_prevButtons & (~now);
    g_pd_frameCurrent = now;

    g_pd_prevButtons = now;
}

void pd_impl_getButtonState( PDButtons* current, PDButtons* pushed, PDButtons* released )
{
    if( current  != NULL ) *current = g_pd_frameCurrent;
    if( pushed   != NULL ) *pushed = g_pd_framePushed;
    if( released != NULL ) *released = g_pd_frameReleased;
}


// -----------------------------------------------------------------------------
//   playdate_graphics: vector primitives (everything buildable on the BIOS
//   white-pixel trick, i.e. no bitmap/font asset pipeline needed yet - see
//   CLAUDE.md "real implementations: just started" for what's still missing)
// -----------------------------------------------------------------------------

// LCDColor is either a small LCDSolidColor value or a pointer to an
// LCDPattern (pd_api_core.h) - only the solid colors are handled; a pattern
// pointer (any value outside 0-3) falls back to white. kColorClear resolves
// to the background color set via setBackgroundColor (default white).
int g_pd_backgroundColor = kColorWhite;

int pd_impl_solidColorToVircon( LCDColor color )
{
    if( color == kColorBlack ) return color_black;
    if( color == kColorXOR )   return color_black;   // no XOR blending yet, closest available
    if( color == kColorClear )
    {
        if( g_pd_backgroundColor == kColorBlack ) return color_black;
        return color_white;
    }
    return color_white;                              // kColorWhite, or a pattern pointer
}

void pd_impl_setBackgroundColor( LCDSolidColor color )
{
    g_pd_backgroundColor = color;
}

// REAL, general fix (direct user follow-up to the letterbox-margin work
// just above): this used to call clear_screen() - a single opaque GPU
// command that wipes the ENTIRE PHYSICAL screen, letterbox margins
// included - a deliberate earlier fix (see this file's own pdxlander
// investigation) from back when nothing else ever kept the margins
// clean. Now that pd_impl_drawLetterboxMargins() actively repaints them
// every single real frame regardless of what clear() does, that reason is
// gone - clear() wiping the margins too is now just redundant work, and
// the user asked for clear() to scope back down to ONLY the logical
// Playdate screen area (real Playdate's own actual concept of "the
// screen" - the letterbox margins are a Vircon32-only concept real
// Playdate source was never written with in mind). Switched from
// clear_screen() to a bounded draw_filled_rectangle() covering exactly
// LCD_COLUMNS x LCD_ROWS. Uses the FIXED centering offset, not the full
// PD_SCREEN_OFFSET_X/Y macro (same reasoning as the letterbox margins
// themselves) - "clear the screen" targets the conceptual Playdate
// display consistently, not wherever a game's own transient camera-
// shake-style setDrawOffset currently happens to be pointing.
void pd_impl_clear( LCDColor color )
{
    set_multiply_color( pd_impl_solidColorToVircon( color ) );

    int marginX = (screen_width - LCD_COLUMNS) / 2;
    int marginY = (screen_height - LCD_ROWS) / 2;
    draw_filled_rectangle( marginX, marginY, marginX + LCD_COLUMNS - 1, marginY + LCD_ROWS - 1 );
}

void pd_impl_fillRect( int x, int y, int width, int height, LCDColor color )
{
    set_multiply_color( pd_impl_solidColorToVircon( color ) );

    int x1 = x + PD_SCREEN_OFFSET_X;
    int y1 = y + PD_SCREEN_OFFSET_Y;
    int x2 = x1 + width - 1;
    int y2 = y1 + height - 1;

    draw_filled_rectangle( x1, y1, x2, y2 );
}

void pd_impl_drawRect( int x, int y, int width, int height, LCDColor color )
{
    set_multiply_color( pd_impl_solidColorToVircon( color ) );

    int x1 = x + PD_SCREEN_OFFSET_X;
    int y1 = y + PD_SCREEN_OFFSET_Y;
    int x2 = x1 + width - 1;
    int y2 = y1 + height - 1;

    draw_rectangle( x1, y1, x2, y2 );
}

void pd_impl_setPixel( int x, int y, LCDColor c )
{
    set_multiply_color( pd_impl_solidColorToVircon( c ) );
    draw_pixel( x + PD_SCREEN_OFFSET_X, y + PD_SCREEN_OFFSET_Y );
}

// HISTORY: originally (2026-08-20, found via probes/p5_thinline
// screenshots) this function stepped pixel-by-pixel for genuinely
// diagonal lines, because draw_primitives.h's own draw_line() rotozooms a
// stretched 1-texel-wide region that point-samples with visible gaps on
// shallow diagonals (a solid horizontal line right next to a dashed-
// looking diagonal one, same width/color - side by side made it obvious
// this wasn't image noise). That guaranteed full connectivity but cost
// one GPU draw call PER PIXEL of line length - fine for typical UI-scale
// lines, explicitly flagged at the time as "worth revisiting if a game
// draws many long thin diagonal lines every frame (e.g. a wireframe
// renderer)".
//
// Session 9 (games/pdxlander, exactly that wireframe-renderer case) hit
// this for real - reverted to the naive O(1) single-texel rotozoom below,
// PER EXPLICIT USER INSTRUCTION, after being shown the dashing artifact
// directly (a temporary build) and choosing performance over the
// guaranteed-solid stepped path anyway: dashing is a real, visible cosmetic
// defect on shallow-angle lines specifically, not a correctness/crash
// issue, and this shim has already separately fixed the actual crash-
// class bug this could otherwise interact with (a degenerate/out-of-range
// endpoint drawing outside the clip rect - see pd_impl_ctx_drawLine's own
// comment on width>1's real segment-clipping fix; width<=1 callers were
// already clipped to the clip rect via pd_impl_ctx_clipLineToRect BEFORE
// reaching this function, so switching the drawing technique here doesn't
// reopen that). The exact, no-dashing stepped implementation is kept
// below as `pd_impl_drawThinLineStepped`, unused by default now but not
// deleted - still exactly correct, available for any future caller (or a
// per-game choice) that needs guaranteed pixel-perfect connectivity over
// raw draw-call count.
void pd_impl_drawThinLine( int x1, int y1, int x2, int y2 )
{
    int dx = x2 - x1;
    int dy = y2 - y1;

    // axis-aligned lines have no diagonal to alias in the first place -
    // draw_primitives.h already has exactly the right O(1)-draw-call
    // primitives for this case (draw_horizontal_line/draw_vertical_line,
    // one set_drawing_scale + one draw_region_zoomed_at each, regardless
    // of length) - this turns any horizontal/vertical thin line (grid
    // lines, borders, HUD dividers, all common) into exactly one GPU call.
    if( dy == 0 )
    {
        int lo = x1; int hi = x2;
        if( lo > hi ) { lo = x2; hi = x1; }
        draw_horizontal_line( lo, y1, hi );
        return;
    }
    if( dx == 0 )
    {
        int lo = y1; int hi = y2;
        if( lo > hi ) { lo = y2; hi = y1; }
        draw_vertical_line( x1, lo, hi );
        return;
    }

    // genuinely diagonal: one GPU call regardless of length, at the cost
    // of the shallow-angle dashing described above - see this function's
    // own header comment for why that tradeoff is deliberate here now.
    float line_distance = sqrt( (float)(dx*dx + dy*dy) );
    float line_angle = atan2( (float)dy, (float)dx );
    select_texture( -1 );
    select_region( 256 );
    set_drawing_angle( line_angle );
    set_drawing_scale( line_distance, 1.0 );
    draw_region_rotozoomed_at( x1, y1 );
}

// exact, no-dashing fallback - see pd_impl_drawThinLine's own header
// comment for why this isn't the default anymore. One GPU draw call PER
// PIXEL of line length; guarantees full pixel connectivity on every angle.
void pd_impl_drawThinLineStepped( int x1, int y1, int x2, int y2 )
{
    int dx = x2 - x1;
    int dy = y2 - y1;

    if( dy == 0 )
    {
        int lo = x1; int hi = x2;
        if( lo > hi ) { lo = x2; hi = x1; }
        draw_horizontal_line( lo, y1, hi );
        return;
    }
    if( dx == 0 )
    {
        int lo = y1; int hi = y2;
        if( lo > hi ) { lo = y2; hi = y1; }
        draw_vertical_line( x1, lo, hi );
        return;
    }

    int steps = dx;
    if( dx < 0 ) steps = -dx;

    int abs_dy = dy;
    if( abs_dy < 0 ) abs_dy = -abs_dy;
    if( abs_dy > steps ) steps = abs_dy;

    select_texture( -1 );
    select_region( 256 );

    if( steps == 0 )
    {
        draw_region_at( x1, y1 );
        return;
    }

    float x_step = (float)dx / (float)steps;
    float y_step = (float)dy / (float)steps;
    float x = x1;
    float y = y1;

    for( int i = 0; i <= steps; i++ )
    {
        int px = round(x);
        int py = round(y);
        draw_region_at( px, py );
        x += x_step;
        y += y_step;
    }
}

// width>1 is drawn as a rotated filled rectangle (length x width) via the
// same rotozoom technique draw_primitives.h's draw_line uses - the BIOS
// pixel's hotspot is centered, so this produces a centered stroke, matching
// real Playdate line-width semantics. width<=1 uses pd_impl_drawThinLine
// instead (see its own comment for why).
void pd_impl_drawLine( int x1, int y1, int x2, int y2, int width, LCDColor color )
{
    set_multiply_color( pd_impl_solidColorToVircon( color ) );

    int vx1 = x1 + PD_SCREEN_OFFSET_X;
    int vy1 = y1 + PD_SCREEN_OFFSET_Y;
    int vx2 = x2 + PD_SCREEN_OFFSET_X;
    int vy2 = y2 + PD_SCREEN_OFFSET_Y;

    if( width <= 1 )
    {
        pd_impl_drawThinLine( vx1, vy1, vx2, vy2 );
        return;
    }

    if( vx1 == vx2 && vy1 == vy2 )
    {
        draw_filled_rectangle( vx1 - width/2, vy1 - width/2, vx1 + width/2, vy1 + width/2 );
        return;
    }

    int delta_x = vx2 - vx1;
    int delta_y = vy2 - vy1;
    float line_distance = sqrt( (float)(delta_x*delta_x + delta_y*delta_y) );
    float line_angle = atan2( delta_y, delta_x );

    select_texture( -1 );
    select_region( 256 );
    set_drawing_angle( line_angle );
    set_drawing_scale( line_distance, width );
    draw_region_rotozoomed_at( vx1, vy1 );
}

// shared scanline triangle fill (no ternary operator - unsupported here,
// VIRCON32_C_DIALECT.md #6 - hence the if/else instead of the usual "? :"
// this algorithm is normally written with)
void pd_impl_fillTriangleRaw( int x0, int y0, int x1, int y1, int x2, int y2 )
{
    int tx, ty;
    if( y0 > y1 ) { tx=x0; ty=y0; x0=x1; y0=y1; x1=tx; y1=ty; }
    if( y0 > y2 ) { tx=x0; ty=y0; x0=x2; y0=y2; x2=tx; y2=ty; }
    if( y1 > y2 ) { tx=x1; ty=y1; x1=x2; y1=y2; x2=tx; y2=ty; }

    if( y0 == y2 ) return; // degenerate: zero-height triangle

    float total_height = (float)(y2 - y0);

    for( int y = y0; y <= y2; y++ )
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
        draw_horizontal_line( lo, y, hi );
    }
}

void pd_impl_fillTriangle( int x1, int y1, int x2, int y2, int x3, int y3, LCDColor color )
{
    set_multiply_color( pd_impl_solidColorToVircon( color ) );

    pd_impl_fillTriangleRaw(
        x1 + PD_SCREEN_OFFSET_X, y1 + PD_SCREEN_OFFSET_Y,
        x2 + PD_SCREEN_OFFSET_X, y2 + PD_SCREEN_OFFSET_Y,
        x3 + PD_SCREEN_OFFSET_X, y3 + PD_SCREEN_OFFSET_Y );
}

// generic polygon fill (even-odd rule only - kPolygonFillNonZero is not
// honored, a documented simplification: even-odd is correct for the
// overwhelmingly common non-self-intersecting polygon case). Capped at
// PD_MAX_POLYGON_POINTS vertices - no dynamic allocation needed for this,
// and it comfortably covers ordinary game shapes.
#define PD_MAX_POLYGON_POINTS 64

void pd_impl_fillPolygon( int nPoints, int* coords, LCDColor color, LCDPolygonFillRule fillrule )
{
    if( nPoints < 3 || nPoints > PD_MAX_POLYGON_POINTS ) return;

    set_multiply_color( pd_impl_solidColorToVircon( color ) );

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
        int count = 0;

        for( int i = 0; i < nPoints; i++ )
        {
            int j = (i + 1) % nPoints;
            int y1v = py[i];
            int y2v = py[j];

            if( y1v == y2v ) continue; // horizontal edges don't cross a scanline

            bool crosses = (y >= y1v && y < y2v) || (y >= y2v && y < y1v);

            if( crosses && count < PD_MAX_POLYGON_POINTS )
            {
                float t = (float)(y - y1v) / (float)(y2v - y1v);
                xs[count] = px[i] + (int)((px[j] - px[i]) * t);
                count++;
            }
        }

        // insertion sort (count is small, no need for anything fancier)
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

        for( int a = 0; a + 1 < count; a += 2 )
          draw_horizontal_line( xs[a], y, xs[a+1] );
    }
}

// shared elliptical arc stroke, mirrors draw_primitives.h's draw_arc but
// with independent x/y radii (draw_arc only supports a single radius)
//
// REAL BUG, found via a direct user report against games/spaceshipment's
// level-select screen ("the outline of fillellipse is thin... while i
// believe a linewidth was set"): `lineWidth` was accepted by
// `pd_impl_drawEllipse` but never actually threaded through to here at
// all - every arc segment's PERPENDICULAR thickness was hardcoded to `1`
// (`set_drawing_scale(ceil(segment_length), 1)`), so any lineWidth>1
// request (spaceshipment's level nodes pass 4 or 6) silently drew a 1px
// outline regardless. This matches `draw_primitives.h`'s own base
// `draw_arc` (the Asteroids_Vircon32 technique this whole project is
// built on) - it has the identical hardcoded `1`, so this was never a
// regression, just a gap nobody had threaded a real width through before.
// Fixed by accepting a real `lineWidth` parameter and using it as the
// second (perpendicular) scale dimension, exactly the same technique
// `pd_impl_drawLine`'s own already-proven width>1 path already uses (same
// BIOS white-pixel region 256, same `draw_region_rotozoomed_at` call
// anchored at the segment's own start point) - that primitive has drawn
// correctly CENTERED thick strokes throughout this whole project, so the
// same technique centers an elliptical arc's stroke on its true path too,
// not bulging to one side.
void pd_impl_drawEllipseArc( float cx, float cy, float rx, float ry, float angle1, float angle2, int lineWidth )
{
    select_texture( -1 );
    select_region( 256 );

    if( lineWidth < 1 ) lineWidth = 1;

    // segment count must be driven by the LARGER radius: for an elongated
    // ellipse the tightest curvature (near the minor-axis ends) needs about
    // as many segments as a circle of the larger radius would - using the
    // average radius instead under-segments there and produces visible gaps
    // (found by screenshotting examples/demo2's wide test ellipse).
    float max_r = rx;
    if( ry > max_r ) max_r = ry;

    int segments = 4 * sqrt( max_r );
    segments = (int)( segments * (angle2 - angle1) / (2 * pi) );
    segments = max( 2, segments );

    float segment_angle = (angle2 - angle1) / segments;
    float segment_length = max_r * segment_angle;
    if( segment_length < 0 ) segment_length = -segment_length;
    set_drawing_scale( ceil(segment_length), lineWidth );

    int x1 = round( cx + rx * cos( angle1 ) );
    int y1 = round( cy + ry * sin( angle1 ) );

    for( int i = 1; i <= segments; i++ )
    {
        float angle = angle1 + segment_angle * i;
        int x2 = round( cx + rx * cos( angle ) );
        int y2 = round( cy + ry * sin( angle ) );

        if( x1 == x2 && y1 == y2 )
          draw_region_at( x1, y1 );
        else
        {
            int delta_x = x2 - x1;
            int delta_y = y2 - y1;
            float line_angle = atan2( delta_y, delta_x );
            set_drawing_angle( line_angle );
            draw_region_rotozoomed_at( x1, y1 );
        }

        x1 = x2;
        y1 = y2;
    }
}

// x/y/width/height define the BOUNDING BOX (real Playdate semantics), not a
// center+radius. lineWidth IS honored (see pd_impl_drawEllipseArc's own
// comment for the fix - this used to be thin-outline-only, a real bug).
//
// REAL BUG, found via a direct user report against games/spaceshipment's
// level-select screen ("the circles are all drawn fully black while it
// should have a thick white outline"): real Playdate's own documented
// convention (confirmed against the reference Playdate_Api_SDL2
// implementation's own drawEllipseRGBASurfacePlaydate, which has an
// explicit `full_ellipse = (startAngle==0 && endAngle==0)` special case,
// PLUS a second check collapsing ANY startAngle==endAngle pair to a full
// ellipse too) is that equal start/end angles mean "draw the WHOLE
// ellipse", not a zero-length arc - this is almost certainly the MOST
// common way a game calls drawEllipse for a plain circle/oval outline
// (spaceshipment's own level-select nodes do exactly `drawEllipse(...,
// stroke, 0, 0, lineColour)`). This shim never implemented that special
// case - pd_impl_drawEllipseArc took a 0-width angle range completely
// literally, degenerating (via its own `segments = max(2, ...)` floor) to
// two zero-length "segments" both landing on the SAME single point
// (angle=0, the ellipse's rightmost point) - a near-invisible single dot,
// not a circle outline at all. Combined with fillEllipse (which already,
// correctly, always fills the FULL ellipse regardless of angle - see its
// own header comment) being called first, a filled-then-outlined circle
// looked like a plain solid-black disc with no visible ring. Fixed by
// special-casing startAngle==endAngle (within float tolerance, matching
// the reference implementation's own 0.001 epsilon) to a real 0..2*pi
// sweep before handing off to pd_impl_drawEllipseArc - this is a general
// shim fix, not spaceshipment-specific: any other game's plain "draw a
// circle outline" call (equal start/end angles, the overwhelmingly common
// case vs. a genuine partial arc/pie-slice) was silently broken the same
// way and is fixed by this change too.
void pd_impl_drawEllipse( int x, int y, int width, int height, int lineWidth, float startAngle, float endAngle, LCDColor color )
{
    set_multiply_color( pd_impl_solidColorToVircon( color ) );

    float cx = x + PD_SCREEN_OFFSET_X + width / 2.0;
    float cy = y + PD_SCREEN_OFFSET_Y + height / 2.0;
    float rx = width / 2.0;
    float ry = height / 2.0;

    float a1 = startAngle;
    float a2 = endAngle;
    float diff = a2 - a1;
    if( diff < 0 ) diff = -diff;
    if( diff < 0.001 )
    {
        a1 = 0.0;
        a2 = 360.0;
    }

    pd_impl_drawEllipseArc( cx, cy, rx, ry, a1 * pi / 180.0, a2 * pi / 180.0, lineWidth );
}

// NOTE: startAngle/endAngle are NOT honored (always fills the full ellipse) -
// true pie-slice clipping is a real gap, not implemented yet. Full-ellipse
// fills (by far the common case - e.g. a plain filled circle/oval) are correct.
void pd_impl_fillEllipse( int x, int y, int width, int height, float startAngle, float endAngle, LCDColor color )
{
    set_multiply_color( pd_impl_solidColorToVircon( color ) );

    int cx = x + PD_SCREEN_OFFSET_X + width / 2;
    int cy = y + PD_SCREEN_OFFSET_Y + height / 2;
    float rx = width / 2.0;
    float ry = height / 2.0;

    int min_y = (int)(cy - ry);
    int max_y = (int)(cy + ry);

    if( max_y < 0 || min_y >= screen_height ) return;
    min_y = max( min_y, 0 );
    max_y = min( max_y, screen_height - 1 );

    float expanded_ry = ry + 0.3;

    for( int py = min_y; py <= max_y; py++ )
    {
        float dy = py - cy;
        float ratio = dy / expanded_ry;
        float inside = 1.0 - ratio * ratio;
        if( inside < 0.0 ) continue;

        int half_width = round( rx * sqrt(inside) );
        draw_horizontal_line( cx - half_width, py, cx + half_width );
    }
}

// REAL BUG, same class and same fix as pd_impl_drawEllipseArc's own (found
// in the same audit pass, "any other linewidth capable functions have same
// issue?" after the drawEllipse fix): this drew its 4 straight edges via
// draw_horizontal_line/draw_vertical_line and its 4 rounded corners via
// draw_arc - all three always exactly 1px thick, with lineWidth silently
// ignored. Fixed by drawing the straight edges as lineWidth-thick filled
// rects (centered ON the rectangle's true boundary, straddling it evenly
// inward/outward, to match the corners below) and the 4 rounded corners
// via pd_impl_drawEllipseArc (now real lineWidth-aware, see its own
// comment) with rx=ry=radius - same true-boundary-centered stroke either
// way, so the straight edges and the rounded corners join up as one
// visually consistent thickness all the way around.
void pd_impl_drawRoundRect( int x, int y, int width, int height, int radius, int lineWidth, LCDColor color )
{
    if( lineWidth < 1 ) lineWidth = 1;

    set_multiply_color( pd_impl_solidColorToVircon( color ) );

    int vx = x + PD_SCREEN_OFFSET_X;
    int vy = y + PD_SCREEN_OFFSET_Y;

    if( radius > width / 2 )  radius = width / 2;
    if( radius > height / 2 ) radius = height / 2;

    int halfW = lineWidth / 2;

    draw_filled_rectangle( vx + radius, vy - halfW, vx + width - radius - 1, vy - halfW + lineWidth - 1 );
    draw_filled_rectangle( vx + radius, vy + height - 1 - halfW, vx + width - radius - 1, vy + height - 1 - halfW + lineWidth - 1 );
    draw_filled_rectangle( vx - halfW, vy + radius, vx - halfW + lineWidth - 1, vy + height - radius - 1 );
    draw_filled_rectangle( vx + width - 1 - halfW, vy + radius, vx + width - 1 - halfW + lineWidth - 1, vy + height - radius - 1 );

    pd_impl_drawEllipseArc( vx + radius, vy + radius, radius, radius, pi, 1.5 * pi, lineWidth );
    pd_impl_drawEllipseArc( vx + width - 1 - radius, vy + radius, radius, radius, 1.5 * pi, 2.0 * pi, lineWidth );
    pd_impl_drawEllipseArc( vx + width - 1 - radius, vy + height - 1 - radius, radius, radius, 0.0, 0.5 * pi, lineWidth );
    pd_impl_drawEllipseArc( vx + radius, vy + height - 1 - radius, radius, radius, 0.5 * pi, pi, lineWidth );
}

// classic "3 rects + 4 full corner circles" technique: each corner circle is
// centered exactly on its rounded corner, so it's tangent to (never crosses)
// the rect boundary - the 3/4 of each circle that falls inside the rect just
// overlaps already-filled area harmlessly, leaving only the correct rounded
// corner visible outside the straight-edge rects.
void pd_impl_fillRoundRect( int x, int y, int width, int height, int radius, LCDColor color )
{
    set_multiply_color( pd_impl_solidColorToVircon( color ) );

    int vx = x + PD_SCREEN_OFFSET_X;
    int vy = y + PD_SCREEN_OFFSET_Y;

    if( radius > width / 2 )  radius = width / 2;
    if( radius > height / 2 ) radius = height / 2;

    draw_filled_rectangle( vx + radius, vy, vx + width - radius - 1, vy + height - 1 );
    draw_filled_rectangle( vx, vy + radius, vx + radius - 1, vy + height - radius - 1 );
    draw_filled_rectangle( vx + width - radius, vy + radius, vx + width - 1, vy + height - radius - 1 );

    draw_filled_circle( vx + radius, vy + radius, radius );
    draw_filled_circle( vx + width - 1 - radius, vy + radius, radius );
    draw_filled_circle( vx + width - 1 - radius, vy + height - 1 - radius, radius );
    draw_filled_circle( vx + radius, vy + height - 1 - radius, radius );
}


// -----------------------------------------------------------------------------
//   wiring: only assigns the fields implemented above - everything else in
//   the passed-in subsystem structs is left as the caller set it (NULL if
//   never touched). Caller must still point PlaydateAPI's subsystem pointers
//   (system/graphics/...) at real struct instances before calling this.
// -----------------------------------------------------------------------------

void pd_impl_init( PlaydateAPI* api )
{
    api->system->getButtonState = &pd_impl_getButtonState;
    api->system->setUpdateCallback = &pd_impl_setUpdateCallback;

    api->graphics->clear = &pd_impl_clear;
    api->graphics->setBackgroundColor = &pd_impl_setBackgroundColor;
    api->graphics->fillRect = &pd_impl_fillRect;
    api->graphics->drawRect = &pd_impl_drawRect;
    api->graphics->setPixel = &pd_impl_setPixel;
    api->graphics->drawLine = &pd_impl_drawLine;
    api->graphics->fillTriangle = &pd_impl_fillTriangle;
    api->graphics->fillPolygon = &pd_impl_fillPolygon;
    api->graphics->drawEllipse = &pd_impl_drawEllipse;
    api->graphics->fillEllipse = &pd_impl_fillEllipse;
    api->graphics->drawRoundRect = &pd_impl_drawRoundRect;
    api->graphics->fillRoundRect = &pd_impl_fillRoundRect;
    api->graphics->setDrawOffset = &pd_impl_gfx_setDrawOffset;
}

// REAL, general fix (direct user request): Vircon32's physical screen
// (640x360) is bigger than Playdate's logical one (400x240, LCD_COLUMNS x
// LCD_ROWS) - the difference is letterboxed as 4 margin strips around the
// centered logical area. Nothing ever draws there under NORMAL play (every
// real draw call goes through PD_SCREEN_OFFSET_X/Y, confining it to the
// logical area), but the margins themselves were never actively kept
// clean either - clear() wiping the whole physical screen (a separate,
// earlier fix - see this project's own pdxlander investigation) only
// refreshes them at the MOMENT clear() happens to run. Fixed by actively
// repainting all 4 margin strips at the end of every real frame, so they
// always stay clean regardless of when/whether the game itself calls
// clear(). Always solid BLACK (direct user instruction - not tied to
// g_pd_backgroundColor, a simpler and more predictable choice than
// tracking the game's own current background color). Deliberately uses
// the FIXED centering offset ((screen_width-LCD_COLUMNS)/2, not the full
// PD_SCREEN_OFFSET_X/Y macro) - the margins are a physical-screen
// concept, not something that should move with a game's own transient
// camera-shake-style setDrawOffset.
void pd_impl_drawLetterboxMargins()
{
    int marginX = (screen_width - LCD_COLUMNS) / 2;
    int marginY = (screen_height - LCD_ROWS) / 2;
    if( marginX <= 0 && marginY <= 0 ) return; // logical screen already fills the physical one

    set_multiply_color( color_black );

    if( marginY > 0 )
    {
        draw_filled_rectangle( 0, 0, screen_width - 1, marginY - 1 );                               // top
        draw_filled_rectangle( 0, marginY + LCD_ROWS, screen_width - 1, screen_height - 1 );         // bottom
    }
    if( marginX > 0 )
    {
        draw_filled_rectangle( 0, marginY, marginX - 1, marginY + LCD_ROWS - 1 );                    // left
        draw_filled_rectangle( marginX + LCD_COLUMNS, marginY, screen_width - 1, marginY + LCD_ROWS - 1 ); // right
    }
}

// called once per frame by main() after eventHandler(kEventInit) has run and
// registered a callback via setUpdateCallback - not part of PlaydateAPI
// itself, this is the shim's own driver loop helper.
void pd_impl_runFrame()
{
    if( g_pd_updateCallback != NULL )
      g_pd_updateCallback( g_pd_updateCallbackUserdata );

    // must run BEFORE end_frame() - same "before the vsync wait, not after"
    // rule the framebuffer/pushContext work already established, so this
    // frame's own margin repaint isn't delayed a frame late
    pd_impl_drawLetterboxMargins();

    // Vircon32 has no separate present/flip call - clear_screen/draw_region
    // commands issued during the callback above already affected this
    // frame's output; end_frame() just waits for the next vsync (time.h).
    end_frame();
}


// *****************************************************************************
    #endif
// *****************************************************************************
