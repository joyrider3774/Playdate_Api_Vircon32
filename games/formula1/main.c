/* *****************************************************************************
*  games/formula1/main.c                                                      *
*  --------------------------------------------------------------------------- *
*  Vircon32 port of Formula 1 Game & Watch (formula1_playdate -               *
*  https://github.com/joyrider3774/formula1_playdate, a three-lane dodge      *
*  game inspired by the classic Nintendo Game & Watch F1 handheld) - built    *
*  on the real playdate_sys/playdate_graphics/playdate_sound/playdate_file    *
*  subsystems this project's shim implements, plus real registered           *
*  bitmaps/bitmap tables/sounds (see src/vircon_assets.c and                 *
*  games/formula1/README.md). Single translation unit (no linker on this      *
*  platform - see VIRCON32_C_DIALECT.md): every game .c file is #included      *
*  here directly, same amalgamation pattern as every other port in this       *
*  project.                                                                    *
*                                                                              *
*  Include order matters here (no linker means no forward-resolution across   *
*  files beyond what's textually visible by the time it's used): every        *
*  header (struct/prototype declarations only) comes first, in dependency     *
*  order, THEN every .c implementation file, also in dependency order.        *
*                                                                              *
*  QR-code / online score-submission (src/scoresubmit/) is deliberately NOT   *
*  ported - see README.md's "Scope: QR code / score submission" section.      *
***************************************************************************** */

#include "../../shim/pd_impl_all.h"

// --- headers (declarations only) ---
#include "src/commonvars.h"
#include "src/crank.h"
#include "src/sound.h"
#include "src/printfuncs.h"
#include "src/savestate.h"
#include "src/intro.h"
#include "src/game.h"
#include "src/maingameloop.h"

// --- implementations ---
#include "src/vircon_assets.c"
#include "src/commonvars.c"
#include "src/crank.c"
#include "src/sound.c"
#include "src/printfuncs.c"
#include "src/savestate.c"
#include "src/intro.c"
#include "src/game.c"
#include "src/maingameloop.c"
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
