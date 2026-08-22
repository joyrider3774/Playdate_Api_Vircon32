/* *****************************************************************************
*  games/worm/main.c                                                          *
*  --------------------------------------------------------------------------- *
*  Vircon32 port of Worm (https://github.com/... a Flappy-Bird-style          *
*  "steer a worm through a scrolling tunnel" game for Playdate) - built on     *
*  the real playdate_sys/playdate_graphics/playdate_file subsystems this      *
*  project's shim implements, plus a real registered font (see                *
*  src/vircon_assets.c and games/worm/README.md). Single translation unit     *
*  (no linker on this platform - see VIRCON32_C_DIALECT.md): every game .c    *
*  file is #included here directly, same amalgamation pattern as every        *
*  other port in this project.                                                *
***************************************************************************** */

#include "../../shim/pd_impl_all.h"

#include "src/Worm.h"
#include "src/SaveData.h"
#include "src/vircon_assets.c"
#include "src/Worm.c"
#include "src/main.c"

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
