/* *****************************************************************************
*  Playdate_Api_Vircon32: "shim/pd_impl_all.h"                                 *
*  --------------------------------------------------------------------------- *
*  Convenience header: pulls in every real subsystem implementation and       *
*  wires them all into one PlaydateAPI in a single call. A game amalgamation  *
*  can include just this one file instead of each pd_impl_*.h individually.   *
*                                                                              *
*  Caller must still allocate and point every PlaydateAPI subsystem struct    *
*  pointer (system/graphics/sprite/sound/file/json/display - lua/scoreboards  *
*  have no real implementation, see pd_api.h's own subsystem headers) before  *
*  calling pd_impl_init_all(), the same as each individual pd_impl_*_init()   *
*  requires - see examples/demo1/main.c or probes/p8_sprite/p8.c for the      *
*  pattern (those predate pd_impl_display.h, so don't allocate a display      *
*  struct themselves - see games/waternet/main.c for a caller that does).     *
***************************************************************************** */

// *****************************************************************************
    #ifndef PD_IMPL_ALL_H
    #define PD_IMPL_ALL_H

    #include "pd_impl.h"
    #include "pd_impl_sys_extra.h"
    #include "pd_impl_bitmap.h"
    #include "pd_impl_text.h"
    #include "pd_impl_framebuffer.h"
    #include "pd_impl_context.h"
    #include "pd_impl_sprite.h"
    #include "pd_impl_json.h"
    #include "pd_impl_file.h"
    #include "pd_impl_sound.h"
    #include "pd_impl_display.h"
    #include "pd_impl_sysmenu.h"
// *****************************************************************************


void pd_impl_init_all( PlaydateAPI* api )
{
    pd_impl_init( api );          // system (buttons, update callback) + graphics vector primitives
    pd_impl_sys_extra_init( api ); // system: everything else (time/menu/crank/battery/misc)
    pd_impl_bitmap_init( api );   // graphics: bitmap load/draw (ROM-baked assets)
    pd_impl_text_init( api );     // graphics: text drawing (BIOS font)
    pd_impl_framebuffer_init( api ); // graphics: getFrame/getDisplayFrame/display
    pd_impl_context_init( api );  // graphics: pushContext/popContext (rewires some of the above - must run after them)
    pd_impl_sprite_init( api );   // sprite lifecycle + collision world
    pd_impl_json_init( api );     // JSON decode/encode
    pd_impl_file_init( api );     // memcard-backed single save file
    pd_impl_sound_init( api );    // SamplePlayer/FilePlayer over the SPU
    pd_impl_display_init( api );  // display: scalar getters/setters (see pd_impl_display.h)

    // session 6: wires pd_impl_sprite.h's per-sprite clip-rect/stencil hooks
    // to pd_impl_context.h's real implementations - must run after both
    // pd_impl_context_init and pd_impl_sprite_init above (it does, here)
    pd_impl_sprite_setClipHooks( &pd_impl_ctx_setClipRectFromLCDRect, &pd_impl_ctx_clearClipRect );
    pd_impl_sprite_setStencilHooks( &pd_impl_ctx_setStencil, &pd_impl_ctx_clearStencilHook );

    // real bug fix (user report, most visible in games/retrotime's Toady/
    // Frogger mini-game): wires the plain-image sprite draw path
    // (pd_impl_sprite.h) to the SAME clip-rect-checked drawBitmap wrapper
    // every other bitmap draw call already goes through
    // (pd_impl_ctx_drawBitmap, pd_impl_context.h) instead of the raw,
    // unchecked pd_impl_gfx_drawBitmap it was calling directly before - see
    // pd_impl_sprite_setDrawBitmapHook's own comment for the full story.
    pd_impl_sprite_setDrawBitmapHook( &pd_impl_ctx_drawBitmap );
}

// use THIS instead of pd_impl_runFrame() directly when using pd_impl_all.h -
// also presents the raw framebuffer (pd_impl_framebuffer.h) if the game used
// it this frame, and polls the button callback (pd_impl_sys_extra.h) if the
// game registered one. NOT simply "pd_impl_runFrame() then present": the
// framebuffer replay must happen BEFORE end_frame()'s vsync wait, same as
// every other draw call this frame, or it renders one frame late - so this
// reimplements pd_impl_runFrame()'s body with both steps inserted in the
// right places, rather than composing the calls naively. pd_impl_latchButtonsForFrame()
// runs first, once, before EITHER the button-callback poll or the update
// callback (session 10 fix, see pd_impl.h's g_pd_frameCurrent comment) -
// both of those (and the game's own possibly-multiple getButtonState()
// calls inside its own update callback) now safely read the same latched
// snapshot for the whole frame, instead of each call re-reading hardware
// and re-advancing g_pd_prevButtons (which made pushed/released come back
// empty on every call after the first within a single frame).
//
// setRefreshRate enforcement (session 7, follow-up): pd_impl_disp_shouldRunFrame()
// (pd_impl_display.h) gates the button-callback poll, the update callback,
// and the framebuffer present ALL together, every real Vircon32 frame -
// end_frame() itself still runs unconditionally every real frame regardless,
// so Vircon32's own vsync pacing is untouched; only the game's own update
// cadence is throttled. On a real frame this returns false for, nothing
// above happens at all - the previous frame's rendered content (GPU draws
// already issued, or the raw framebuffer if last presented) just stays on
// screen exactly like real hardware between two of its own refreshes.
//
// Fake system-menu overlay (session 9, pd_impl_sysmenu.h): Start toggles it
// open/closed every real frame regardless of shouldRunFrame() (so the menu
// can always be opened/closed even while the game itself is throttled to a
// slower rate than Vircon32's native 60Hz - a system menu isn't part of the
// game's own update cadence on real hardware either). While open, the
// game's own update callback (and its button-callback/crank polling) does
// NOT run - pd_impl_sysMenu_pollNav() runs instead - matching real
// hardware's "the game pauses while its system menu is open" behavior; the
// overlay itself is drawn AFTER the framebuffer present step so it always
// lands on top of whatever the game (or the raw framebuffer) last rendered.
void pd_impl_runFrame_all()
{
    pd_impl_sysMenu_pollToggle();

    if( pd_impl_disp_shouldRunFrame() )
    {
        // snapshot BEFORE pollNav - a press that closes the menu THIS frame
        // (Resume/A on the last row, or B) should still draw the overlay
        // one last time so the close reads as clean/deliberate rather than
        // the panel just vanishing mid-frame; it's gone from the NEXT frame
        // onward once the game's own draw resumes overdrawing that region.
        // EXCEPTION: a NORMAL item's own callback (fired inside pollNav,
        // below) may have already drawn real new content of its own this
        // frame (e.g. a confirmation dialog) - redrawing the panel over
        // that afterward would hide it, a real user-reported bug (see
        // pd_impl_sysmenu.h's own comment on g_pd_sysMenu_justFiredNormalAction)
        bool wasMenuOpen = g_pd_sysMenu_open;

        if( wasMenuOpen )
        {
            pd_impl_sysMenu_pollNav();
        }
        else
        {
            // once-per-real-frame button latch (session 10 fix, see
            // pd_impl.h's g_pd_frameCurrent comment) - must run before
            // BOTH consumers below, since pd_impl_getButtonState() no
            // longer advances anything itself
            pd_impl_latchButtonsForFrame();

            pd_impl_sys_pollButtonCallback();
            pd_impl_sys_pollCrank(); // see pd_impl_sys_extra.h's crank simulation

            if( g_pd_updateCallback != NULL )
              g_pd_updateCallback( g_pd_updateCallbackUserdata );
        }

        pd_impl_framebuffer_presentIfUsed();

        if( wasMenuOpen && !g_pd_sysMenu_justFiredNormalAction )
          pd_impl_sysMenu_draw();
    }

    // runs every real frame UNCONDITIONALLY, regardless of shouldRunFrame()'s
    // own throttling - the letterbox margins are a physical-screen concern,
    // not tied to the game's own update cadence (same reasoning end_frame()
    // itself already gets unconditional treatment for) - see
    // pd_impl_drawLetterboxMargins's own comment in pd_impl.h for the full
    // story (direct user request, general fix, applies to pd_impl_runFrame()
    // too for callers that don't use this _all() driver).
    pd_impl_drawLetterboxMargins();

    end_frame();
}


// *****************************************************************************
    #endif
// *****************************************************************************
