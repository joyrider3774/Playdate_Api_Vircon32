/* *****************************************************************************
*  Playdate_Api_Vircon32: "shim/pd_impl_sysmenu.h"                             *
*  --------------------------------------------------------------------------- *
*  A real, functional "fake" Playdate system-menu OVERLAY - not part of the   *
*  real PlaydateAPI at all (real Playdate opens its system menu via a         *
*  dedicated hardware Menu button neither this shim nor Vircon32 has), so     *
*  this is triggered instead by Vircon32's own Start button (input.h's        *
*  gamepad_button_start() - a real hardware input with no equivalent bit in   *
*  PDButtons, so polling it here can never collide with anything a game       *
*  reads via getButtonState()).                                                *
*                                                                              *
*  pd_impl_sys_extra.h's PDMenuItem store was, until now, real bookkeeping    *
*  with NO on-screen UI behind it at all - checked against the reference      *
*  Playdate_Api_SDL2 project directly (src/srcstub/pd_api_sys.cpp) before     *
*  building this: it ALSO only stores items and never renders an overlay for  *
*  them ("fake menu system" is its own framing, which this project's own     *
*  pd_impl_sys_extra.h header comment already mirrored) - so there was no     *
*  reference implementation to port here, this overlay is new, original      *
*  work for this project. It adds the missing UI half: pressing Start        *
*  toggles a real panel listing every currently-registered PDMenuItem plus    *
*  one implicit trailing "Resume Game" row. While open, the game's own        *
*  update callback does NOT run (matches real hardware: the game pauses      *
*  while its system menu is open) - the previous frame's already-rendered    *
*  content just stays on screen underneath (this platform's GPU framebuffer  *
*  is never implicitly cleared between frames - the same "don't redraw, let  *
*  the last frame stand" trick this project's own games already rely on,     *
*  see games/kaesugaesu/README.md) while the menu panel draws on top of it,  *
*  every frame the menu stays open.                                          *
*                                                                              *
*  Controls (matches real Playdate's own system-menu convention): Up/Down     *
*  navigate; A activates a NORMAL item's callback and closes the menu,        *
*  toggles a CHECKMARK item's value (stays open); Left/Right cycle an         *
*  OPTIONS item's value with wraparound (stays open, no ternary - see         *
*  VIRCON32_C_DIALECT.md); B or Start again closes the menu without side      *
*  effects. Every value change invokes the item's own callback, matching      *
*  the real API's own contract.                                              *
*                                                                              *
*  Edge detection uses its OWN previous-button-state globals, entirely        *
*  separate from pd_impl.h's g_pd_prevButtons (the game's own                *
*  getButtonState() edge tracker) - necessary because the game's update       *
*  callback (the only place it would normally call getButtonState()) does    *
*  NOT run while the menu is open, so g_pd_prevButtons would otherwise go     *
*  stale for however long the menu stays open.                              *
*                                                                              *
*  Leaked-press fix (found by the user playtesting this feature): the exact  *
*  same physical A/B press that CLOSES the menu is still physically held on  *
*  the frame the game resumes - naively, that reads as a brand-new press to  *
*  whatever screen the game resumes on (e.g. choosing "give up"/"Resume"     *
*  with A immediately re-triggered an A action on the level-select or title  *
*  screen underneath). Resyncing g_pd_prevButtons alone (tried first) was    *
*  NOT enough: games/kaesugaesu's own update_input() (App.c) and its title-  *
*  screen input check both compute their OWN edge state from                *
*  getButtonState's `current` output alone, bypassing pushed/released        *
*  entirely - a game is free to do that, the real API makes no promise      *
*  otherwise. The actual fix (pd_impl.h's g_pd_suppressedButtons) masks the  *
*  raw hardware read itself: whichever buttons are still held at the exact   *
*  moment the menu closes get forced to read as "not pressed" for every     *
*  future call, for every caller, until the player genuinely releases them   *
*  - the one choke point every button read funnels through regardless of    *
*  how a given game tracks its own edges.                                    *
*                                                                              *
*  Known limitation, not attempted: closing the menu does not force any     *
*  kind of "the screen needs a full redraw now" signal back to the game -   *
*  this shim has no generic way to request that (no dirty-rect tracking     *
*  exists anywhere in this project - see CLAUDE.md's addDirtyRect entry).   *
*  A game that always fully redraws every frame (e.g. games/kaesugaesu      *
*  after its flag_draw optimization was removed, session 9) is unaffected;  *
*  a game using a partial/dirty-rect-style redraw strategy could see the    *
*  menu panel's pixels linger under its own content until its next full     *
*  redraw happens to touch that same screen region.                        *
*                                                                              *
*  Scope limits, deliberate: no setMenuImage support (g_pd_menuImage is       *
*  still stored by pd_impl_sys_extra.h but this overlay draws its own plain   *
*  panel, not a game-supplied background image - compositing a ROM-texture   *
*  bitmap behind the panel isn't attempted); no scrolling if registered       *
*  items overflow the panel height (PD_MAX_MENU_ITEMS=16 is generous          *
*  headroom no game in this project comes close to using); the selected row  *
*  is highlighted with an outline box + a "> " prefix, NOT inverted          *
*  (white-on-black) text - drawText on this shim always draws in whichever   *
*  color its active font's own draw path is hardcoded to (black for the      *
*  BIOS font, untinted for a registered glyph atlas - see pd_impl_text.h's   *
*  own header), so there is no color parameter here to invert in the first   *
*  place.                                                                    *
***************************************************************************** */

// *****************************************************************************
    #ifndef PD_IMPL_SYSMENU_H
    #define PD_IMPL_SYSMENU_H

    #include "../include/pd_api.h"
    #include "pd_impl.h"
    #include "pd_impl_sys_extra.h"
    #include "pd_impl_context.h"
    #include "pd_impl_text.h"
    #include "input.h"
    #include "string.h"
// *****************************************************************************


bool g_pd_sysMenu_open = false;
int g_pd_sysMenu_selected = 0;

// set true for the rest of THIS call to pd_impl_sysMenu_pollNav() when a
// NORMAL item's callback just fired (and closed the menu) - tells
// pd_impl_all.h's caller to skip its usual "redraw the panel one more
// clean frame on close" step, since that callback may have already drawn
// new content (e.g. a confirmation dialog) that a stale panel redraw would
// otherwise cover. Reset at the top of every pollNav() call; only ever
// meaningfully read in the SAME frame it was set (see pd_impl_all.h).
bool g_pd_sysMenu_justFiredNormalAction = false;

// see file header - deliberately separate from pd_impl.h's g_pd_prevButtons
bool g_pd_sysMenu_prevStart = false;
bool g_pd_sysMenu_prevUp = false;
bool g_pd_sysMenu_prevDown = false;
bool g_pd_sysMenu_prevLeft = false;
bool g_pd_sysMenu_prevRight = false;
bool g_pd_sysMenu_prevA = false;
bool g_pd_sysMenu_prevB = false;


int pd_impl_sysMenu_itemCount()
{
    int n = 0;
    for( int i = 0; i < PD_MAX_MENU_ITEMS; i++ )
      if( g_pd_menuItems[i].inUse )
        n = n + 1;
    return n;
}

// returns the idx-th IN-USE item (0-based, in slot order) - the store is a
// sparse fixed array (removeMenuItem just clears inUse), so overlay "row N"
// doesn't map directly to "slot N"
PDMenuItem* pd_impl_sysMenu_itemAt( int idx )
{
    int n = 0;
    for( int i = 0; i < PD_MAX_MENU_ITEMS; i++ )
    {
        if( !g_pd_menuItems[i].inUse ) continue;
        if( n == idx ) return &g_pd_menuItems[i];
        n = n + 1;
    }
    return NULL;
}

// called every real frame pd_impl_disp_shouldRunFrame() is true, BEFORE
// deciding whether to run the game's own update callback this frame -
// toggles the menu open/closed on a fresh Start press (edge-detected, not
// held, so holding Start doesn't rapidly flicker it open/closed)
void pd_impl_sysMenu_pollToggle()
{
    bool start = (gamepad_button_start() > 0);
    if( start && !g_pd_sysMenu_prevStart )
    {
        g_pd_sysMenu_open = !g_pd_sysMenu_open;
        g_pd_sysMenu_selected = 0;
    }
    g_pd_sysMenu_prevStart = start;
}

// called INSTEAD OF the game's own update callback while the menu is open
void pd_impl_sysMenu_pollNav()
{
    g_pd_sysMenu_justFiredNormalAction = false; // fresh each call, see its own comment above
    bool wasOpenOnEntry = g_pd_sysMenu_open; // see the resync call at the bottom

    bool up = (gamepad_up() > 0);
    bool down = (gamepad_down() > 0);
    bool left = (gamepad_left() > 0);
    bool right = (gamepad_right() > 0);
    bool a = (gamepad_button_a() > 0);
    bool b = (gamepad_button_b() > 0);

    int itemCount = pd_impl_sysMenu_itemCount();
    int rowCount = itemCount + 1; // +1 for the implicit trailing "Resume Game" row

    if( up && !g_pd_sysMenu_prevUp )
    {
        g_pd_sysMenu_selected = g_pd_sysMenu_selected - 1;
        if( g_pd_sysMenu_selected < 0 ) g_pd_sysMenu_selected = rowCount - 1;
    }
    if( down && !g_pd_sysMenu_prevDown )
    {
        g_pd_sysMenu_selected = g_pd_sysMenu_selected + 1;
        if( g_pd_sysMenu_selected >= rowCount ) g_pd_sysMenu_selected = 0;
    }

    PDMenuItem* item = NULL;
    if( g_pd_sysMenu_selected < itemCount )
      item = pd_impl_sysMenu_itemAt( g_pd_sysMenu_selected );

    if( left && !g_pd_sysMenu_prevLeft && item != NULL && item->type == PD_MENU_ITEM_OPTIONS && item->optionsCount > 0 )
    {
        item->value = item->value - 1;
        if( item->value < 0 ) item->value = item->optionsCount - 1;
        if( item->callback != NULL ) item->callback( item->callbackUserdata );
    }
    if( right && !g_pd_sysMenu_prevRight && item != NULL && item->type == PD_MENU_ITEM_OPTIONS && item->optionsCount > 0 )
    {
        item->value = item->value + 1;
        if( item->value >= item->optionsCount ) item->value = 0;
        if( item->callback != NULL ) item->callback( item->callbackUserdata );
    }

    if( a && !g_pd_sysMenu_prevA )
    {
        if( item == NULL ) // the implicit "Resume Game" row
        {
            g_pd_sysMenu_open = false;
        }
        else if( item->type == PD_MENU_ITEM_CHECKMARK )
        {
            item->value = 1 - item->value; // 0<->1, matches the real API's own bool-as-int convention
            if( item->callback != NULL ) item->callback( item->callbackUserdata );
        }
        else if( item->type == PD_MENU_ITEM_OPTIONS )
        {
            // A has no effect on an options item beyond having selected the
            // row - Left/Right (above) is the real convention for changing
            // its value, matching real Playdate's own system menu
        }
        else // PD_MENU_ITEM_NORMAL
        {
            // close (and mark "don't redraw the panel this frame") BEFORE
            // firing the callback, not after - a NORMAL item's callback is
            // free to draw new content of its own (e.g. a confirmation
            // dialog, as games/sokoban's/games/blockdude's "Restart Level"
            // menu items both do) straight to the real screen via the
            // normal api->graphics calls; if the panel is still considered
            // "open" while that runs, the caller's own "one more clean-
            // close frame" logic (see pd_impl_all.h) redraws the panel
            // AFTER the callback returns, on top of whatever it just drew -
            // a real user-reported bug (a Restart Level confirmation dialog
            // rendering hidden behind the still-visible menu panel)
            g_pd_sysMenu_open = false; // matches real hardware: choosing an action item closes the menu
            g_pd_sysMenu_justFiredNormalAction = true; // tell pd_impl_all.h not to redraw the panel over whatever this callback just drew
            if( item->callback != NULL ) item->callback( item->callbackUserdata );
        }
    }

    if( b && !g_pd_sysMenu_prevB )
    {
        g_pd_sysMenu_open = false;
    }

    g_pd_sysMenu_prevUp = up;
    g_pd_sysMenu_prevDown = down;
    g_pd_sysMenu_prevLeft = left;
    g_pd_sysMenu_prevRight = right;
    g_pd_sysMenu_prevA = a;
    g_pd_sysMenu_prevB = b;

    // the menu just closed THIS call (Resume/a normal item's A, or B) -
    // suppress every button still physically held RIGHT NOW at
    // pd_impl.h's raw-read level (g_pd_suppressedButtons) until the
    // player actually releases it, so the exact same press that just
    // closed the menu can never leak through and read as a fresh press to
    // whatever screen the game resumes on - see pd_impl.h's own comment
    // on g_pd_suppressedButtons for why this has to happen at the RAW
    // read, not just via getButtonState's pushed/released out-params
    // (tried first, not enough - games/kaesugaesu bypasses those
    // entirely). Also resync the once-per-frame button latch the same way
    // (pd_impl_latchButtonsForFrame(), NOT pd_impl_getButtonState() itself
    // any more - session 10's fix made getButtonState() a pure read of
    // that latch with no side effect left to call it FOR), for any caller
    // that DOES use pushed/released.
    if( wasOpenOnEntry && !g_pd_sysMenu_open )
    {
        PDButtons heldNow = 0;
        if( up )    heldNow = heldNow + kButtonUp;
        if( down )  heldNow = heldNow + kButtonDown;
        if( left )  heldNow = heldNow + kButtonLeft;
        if( right ) heldNow = heldNow + kButtonRight;
        if( a )     heldNow = heldNow + kButtonA;
        if( b )     heldNow = heldNow + kButtonB;
        g_pd_suppressedButtons = g_pd_suppressedButtons | heldNow;

        pd_impl_latchButtonsForFrame();
    }
}

// called every frame the menu is open, AFTER the game's own (frozen, not
// re-rendered this frame) content - draws straight to the real screen via
// pd_impl_ctx_fillRect/drawRect/pd_impl_gfx_drawText, bypassing the
// pushContext-aware api->graphics function pointers entirely: by the time
// this runs (once per real Vircon32 frame, strictly after the game's own
// update callback has already returned), any pushContext the game did
// during its own draw should already be matched with a popContext - this
// overlay must always land on the real screen regardless, never redirect
// into a leftover pushed target
// forces the BIOS font for the whole overlay, regardless of whatever font
// the GAME currently has active via setFont() - real user request, since
// a game's own registered custom font can draw in an unexpected/
// inconsistent color (a custom glyph atlas always draws its own baked ink
// color untinted, unlike the BIOS font's white-alpha-plus-black-tint
// regions - see this file's own header comment on why there's no
// draw-mode/color parameter to invert here) or even render invisibly
// (the same black-on-black class of bug this project has hit repeatedly
// in several real game ports) - this shim-level overlay should look
// consistent and legible no matter what the game underneath it is doing
// with fonts. Saved/restored around the whole draw so the game's own
// font state next frame is completely unaffected.
void pd_impl_sysMenu_draw()
{
    LCDFont* savedFont = g_pd_current_font;
    g_pd_current_font = &g_pd_bios_font;

    int rowH = pd_impl_gfx_getFontHeight( NULL ) + 6;
    int itemCount = pd_impl_sysMenu_itemCount();
    int rowCount = itemCount + 1;

    int panelW = 220;
    int panelH = rowCount*rowH + 12;
    int panelX = (LCD_COLUMNS - panelW) / 2;
    int panelY = (LCD_ROWS - panelH) / 2;

    pd_impl_ctx_fillRect( panelX, panelY, panelW, panelH, kColorWhite );
    pd_impl_ctx_drawRect( panelX, panelY, panelW, panelH, kColorBlack );

    for( int row = 0; row < rowCount; row++ )
    {
        int rowY = panelY + 6 + row*rowH;

        if( row == g_pd_sysMenu_selected )
          pd_impl_ctx_drawRect( panelX + 3, rowY - 3, panelW - 6, rowH, kColorBlack );

        int[96] label;
        if( row == g_pd_sysMenu_selected )
          strcpy( label, "> " );
        else
          strcpy( label, "  " );

        if( row < itemCount )
        {
            PDMenuItem* item = pd_impl_sysMenu_itemAt( row );

            if( item->type == PD_MENU_ITEM_CHECKMARK )
            {
                if( item->value != 0 ) strcat( label, "[x] " );
                else strcat( label, "[ ] " );
                strcat( label, item->title );
            }
            else if( item->type == PD_MENU_ITEM_OPTIONS )
            {
                strcat( label, item->title );
                strcat( label, ": " );
                // optionTitles is a fixed embedded array now (see its own
                // field comment in pd_impl_sys_extra.h) - optionsCount
                // alone is the real bounds check, nothing to null-check
                if( item->value >= 0 && item->value < item->optionsCount )
                  strcat( label, item->optionTitles[item->value] );
            }
            else
            {
                strcat( label, item->title );
            }
        }
        else
        {
            strcat( label, "Resume Game" );
        }

        pd_impl_gfx_drawText( label, strlen(label), kASCIIEncoding, panelX + 10, rowY );
    }

    g_pd_current_font = savedFont;
}


// *****************************************************************************
    #endif
// *****************************************************************************
