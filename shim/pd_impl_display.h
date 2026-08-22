/* *****************************************************************************
*  Playdate_Api_Vircon32: "shim/pd_impl_display.h"                             *
*  --------------------------------------------------------------------------- *
*  Real implementation of playdate_display's scalar getters/setters -         *
*  written during the waternet_playdate port (games/waternet/), the first     *
*  game this shim has built that actually calls into this subsystem           *
*  (pd_api_display.h's struct shape existed since the original full-ABI       *
*  pass, but nothing had wired real bodies to it yet - api->display would     *
*  have been a live NULL-pointer trap for any game that used it before now).  *
*                                                                              *
*  REAL: getWidth/getHeight (LCD_COLUMNS/LCD_ROWS, matches every other        *
*  subsystem's screen-size assumption), setRefreshRate/getRefreshRate (real   *
*  bookkeeping) - and (session 7, follow-up) setRefreshRate is now REALLY     *
*  ENFORCED: pd_impl_runFrame_all() (shim/pd_impl_all.h) only actually runs   *
*  the update callback (and everything downstream of it - button-callback     *
*  poll, framebuffer present) at the requested rate, via                      *
*  pd_impl_disp_shouldRunFrame() below. Vircon32's own vsync (end_frame())    *
*  still runs every real frame at its native time.h `frames_per_second`       *
*  (60) regardless - only the game's OWN update logic is throttled, matching  *
*  real hardware's "the display keeps refreshing, the app just doesn't get    *
*  called as often" behavior rather than actually slowing the whole VM down.  *
*  Uses a Bresenham-style accumulator (g_pd_display_frameAccum), not a       *
*  simple frame-count modulus, so a rate that doesn't evenly divide 60 (e.g.  *
*  a game requesting 40) still averages out to the correct rate over time     *
*  instead of drifting. DEFAULT is 50 - real Playdate hardware's own default  *
*  refresh rate - so a game that never calls setRefreshRate at all still      *
*  runs at that same real-hardware cadence, not Vircon32's faster native      *
*  60Hz; a game that explicitly calls setRefreshRate(rate) gets throttled to  *
*  whatever it asked for instead (including rate>=60, which just means       *
*  "every real frame", the fastest this hardware's vsync can go anyway).      *
*                                                                              *
*  SAFE NO-OP (state accepted, no crash, but no real visual effect):          *
*  setInverted/setScale/setMosaic/setFlipped/setOffset, getFPS (returns a     *
*  fixed 60.0). setInverted is the one worth explaining: real Playdate        *
*  inverts the WHOLE framebuffer's black/white in one hardware step. This     *
*  shim has no framebuffer-wide post-process (see CLAUDE.md's framebuffer     *
*  entry - getFrame's buffer can be scanned/replayed, but that's a           *
*  different, opt-in path most games including waternet don't use for their  *
*  main scene) and its ROM-texture bitmaps are baked, sampled pixel data -    *
*  GPU multiply-color can tint/scale channels but can't invert them. A real   *
*  fix would mean baking a second, inverted copy of every texture asset and   *
*  switching between them (the same pattern skin-switching already uses) -   *
*  a real, bounded amount of work, just not done in this pass since it       *
*  would double this shim's texture-baking surface for one secondary         *
*  option. setScale/setMosaic/setFlipped/setOffset have no equivalent        *
*  concept in this shim's drawing pipeline at all.                           *
***************************************************************************** */

// *****************************************************************************
    #ifndef PD_IMPL_DISPLAY_H
    #define PD_IMPL_DISPLAY_H

    #include "../include/pd_api.h"
    #include "time.h" // frames_per_second
// *****************************************************************************


// default = 50 - matches real Playdate hardware's own default refresh rate
// (a game that never calls setRefreshRate still runs at real hardware's
// default cadence, not Vircon32's native 60Hz, even though the underlying
// vsync IS still 60Hz - see file header).
float g_pd_display_refreshRate = 50.0;
float g_pd_display_frameAccum = 0.0;


int pd_impl_disp_getWidth()
{
    return LCD_COLUMNS;
}

int pd_impl_disp_getHeight()
{
    return LCD_ROWS;
}

void pd_impl_disp_setRefreshRate( float rate )
{
    g_pd_display_refreshRate = rate;
}

float pd_impl_disp_getRefreshRate()
{
    return g_pd_display_refreshRate;
}

// real API returns the ACTUAL measured update rate, not the configured
// target - now that setRefreshRate is really enforced (see below), the
// update callback genuinely runs at g_pd_display_refreshRate as long as
// Vircon32 sustains its native 60Hz vsync, which this shim never models
// falling short of (no real performance variability to measure), so the
// achieved rate and the configured target are the same value here.
float pd_impl_disp_getFPS()
{
    if( g_pd_display_refreshRate <= 0.0 || g_pd_display_refreshRate >= frames_per_second )
      return frames_per_second;

    return g_pd_display_refreshRate;
}

// called once per REAL Vircon32 frame by pd_impl_runFrame_all() (shim/
// pd_impl_all.h) - returns true on exactly the real frames the game's
// update callback (and everything downstream of it) should actually run
// on, given the requested refresh rate, so a game asking for e.g. 30fps
// gets its update callback invoked on every other real 60Hz frame, not
// every single one. Bresenham-style: add the requested rate to an
// accumulator each real frame, fire (and subtract frames_per_second) once
// it reaches the native rate - this spreads the "skipped" frames evenly
// rather than clumping them, so a rate that doesn't evenly divide 60 (e.g.
// 40) still averages out correctly over time instead of drifting.
bool pd_impl_disp_shouldRunFrame()
{
    if( g_pd_display_refreshRate <= 0.0 || g_pd_display_refreshRate >= frames_per_second )
      return true; // 0/negative treated as "unthrottled" (never permanently freeze the game on a bad value)

    g_pd_display_frameAccum = g_pd_display_frameAccum + g_pd_display_refreshRate;
    if( g_pd_display_frameAccum >= frames_per_second )
    {
        g_pd_display_frameAccum = g_pd_display_frameAccum - frames_per_second;
        return true;
    }

    return false;
}

void pd_impl_disp_setInverted( int flag ) { }
void pd_impl_disp_setScale( int s ) { }
void pd_impl_disp_setMosaic( int x, int y ) { }
void pd_impl_disp_setFlipped( int x, int y ) { }
void pd_impl_disp_setOffset( int x, int y ) { }


// guarded (unlike every other pd_impl_*_init before it - see CLAUDE.md's
// nested-pointer-trap entry from the sound subsystem, which flagged this
// exact class of bug and suggested exactly this fix): pd_impl_display.h is
// NEWER than several existing probes/demos that already call
// pd_impl_init_all() without allocating a playdate_display struct (it
// didn't exist to allocate when they were written) - api->display would be
// a zero/garbage pointer for them, and writing fields through it
// unconditionally would corrupt memory at runtime, not just fail loudly.
// Any NEW caller should still allocate a real playdate_display (see
// games/waternet/main.c) to actually use this subsystem - this guard only
// stops old callers from crashing, it doesn't make the subsystem work
// without one.
void pd_impl_display_init( PlaydateAPI* api )
{
    if( api->display == NULL ) return;

    api->display->getWidth = &pd_impl_disp_getWidth;
    api->display->getHeight = &pd_impl_disp_getHeight;
    api->display->setRefreshRate = &pd_impl_disp_setRefreshRate;
    api->display->getRefreshRate = &pd_impl_disp_getRefreshRate;
    api->display->getFPS = &pd_impl_disp_getFPS;
    api->display->setInverted = &pd_impl_disp_setInverted;
    api->display->setScale = &pd_impl_disp_setScale;
    api->display->setMosaic = &pd_impl_disp_setMosaic;
    api->display->setFlipped = &pd_impl_disp_setFlipped;
    api->display->setOffset = &pd_impl_disp_setOffset;
}


// *****************************************************************************
    #endif
// *****************************************************************************
