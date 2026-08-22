/* *****************************************************************************
*  games/waternet/main.c                                                       *
*  --------------------------------------------------------------------------- *
*  Vircon32 port of waternet_playdate (https://github.com/joyrider3774/         *
*  waternet_playdate), built entirely on the real subsystems this project's    *
*  shim implements (graphics vector primitives, ROM-baked bitmaps/bitmap       *
*  tables, ROM-baked FilePlayer sound, memcard-backed multi-file save data,    *
*  system menu items, BIOS text) - no stubs were needed for anything this game *
*  actually touches.                                                           *
*                                                                                *
*  Single translation unit (no linker on this platform - see                   *
*  VIRCON32_C_DIALECT.md): every game .c file is #included here directly, in   *
*  the same amalgamation pattern as examples/demo1|demo2/main.c. Each game .c   *
*  file already #includes its own needed headers (commonvars.h etc) exactly    *
*  as it did upstream - those resolve correctly because nested quoted          *
*  #includes resolve relative to the INCLUDING file's own directory on this    *
*  platform, and src/pd_api.h is a one-line forwarding stub for the same       *
*  reason (see that file). Include ORDER below barely matters as a result -    *
*  every file already declares what it calls via its own header includes.      *
***************************************************************************** */

#include "../../shim/pd_impl_all.h"

#include "src/commonvars.c"
#include "src/crank.c"
#include "src/cursor.c"
#include "src/helperfuncs.c"
#include "src/printfuncs.c"
#include "src/sound.c"
#include "src/savestate.c"
#include "src/intro.c"
#include "src/titlescreen.c"
#include "src/levelselect.c"
#include "src/level.c"
#include "src/game.c"
#include "src/levelscleared.c"
#include "src/helpscreens.c"
#include "src/maingameloop.c"
#include "src/vircon_assets.c"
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

    // must run before eventHandler(kEventInit) -> setupGame() ->
    // preloadImages()/initSound(), which loadBitmap(Table)/loadSoundFile()
    // by path - see src/vircon_assets.c
    registerWaternetAssets();

    eventHandler( &g_playdate, kEventInit, 0 );

    while( true )
      pd_impl_runFrame_all();
}
