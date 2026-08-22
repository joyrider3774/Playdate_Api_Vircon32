/* *****************************************************************************
*  Playdate_Api_Vircon32: "examples/demo3/main.c"                              *
*  --------------------------------------------------------------------------- *
*  Single compilation unit (see examples/demo1/main.c's header comment for     *
*  why). Needs the FULL pd_impl_init_all()/pd_impl_all.h init, not the bare    *
*  pd_impl_init() demo1 uses - bitmap loading/drawing lives in                 *
*  pd_impl_bitmap.h, only wired up by pd_impl_init_all() (see examples/demo2's *
*  own main.c header comment for the identical lesson learned the hard way    *
*  with LCDPattern support - the same "which init function wires which        *
*  subsystem" question applies here too).                                     *
***************************************************************************** */

#include "../../shim/pd_impl_all.h"
#include "vircon_assets.c"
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
