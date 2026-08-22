/* *****************************************************************************
*  Playdate_Api_Vircon32: "examples/demo2/main.c"                              *
*  --------------------------------------------------------------------------- *
*  Single compilation unit (see examples/demo1/main.c's header comment for     *
*  why). Draws a static scene once via eventHandler(kEventInit) - no update    *
*  callback needed, just keeps looping frames so the ROM stays alive to be     *
*  screenshotted.                                                             *
*                                                                              *
*  Session 11: upgraded from pd_impl_init()/pd_impl.h alone to the full        *
*  pd_impl_init_all()/pd_impl_all.h init. The original (session 2) version    *
*  predates pd_impl_context.h entirely - ALL of this shim's pattern-color     *
*  dispatch logic (fillRect/fillPolygon/fillRoundRect/clear's real            *
*  LCDPattern support) lives exclusively in pd_impl_context.h's pd_impl_ctx_* *
*  wrappers, which pd_impl_init() alone never wires up - the raw pd_impl_*    *
*  functions it wires instead have zero pattern handling and silently        *
*  fall back to solid white for any pattern color (pd_impl_solidColorToVircon's *
*  own default case), invisible against this demo's white background. Found  *
*  exactly this way: game.c's new pattern-filled shapes (added this session) *
*  rendered as empty outlines until this fix. Every EXISTING solid-color     *
*  shape in game.c renders identically either way - pd_impl_ctx_* wrappers   *
*  dispatch to the exact same raw functions for solid colors, this is a      *
*  strict superset, not a behavior change for anything already working.     *
***************************************************************************** */

#include "../../shim/pd_impl_all.h"
#include "game.c"

playdate_sys g_sys;
playdate_file g_file;
playdate_graphics g_gfx;
playdate_sprite g_spr;
playdate_sound g_snd;
playdate_sound_sample g_sndSample;
playdate_sound_sampleplayer g_sndSamplePlayer;
playdate_sound_fileplayer g_sndFilePlayer;
playdate_json g_json;
playdate_display g_disp;
PlaydateAPI g_playdate;

void main()
{
    g_playdate.system = &g_sys;
    g_playdate.file = &g_file;
    g_playdate.graphics = &g_gfx;
    g_playdate.sprite = &g_spr;
    g_playdate.sound = &g_snd;
    g_snd.sample = &g_sndSample;
    g_snd.sampleplayer = &g_sndSamplePlayer;
    g_snd.fileplayer = &g_sndFilePlayer;
    g_playdate.json = &g_json;
    g_playdate.display = &g_disp;

    pd_impl_init_all( &g_playdate );

    eventHandler( &g_playdate, kEventInit, 0 );

    while( true )
      pd_impl_runFrame_all();
}
