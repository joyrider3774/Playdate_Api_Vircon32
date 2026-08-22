/* *****************************************************************************
*  games/rubido/main.c                                                        *
*  --------------------------------------------------------------------------- *
*  Vircon32 port of Rubido (https://github.com/joyrider3774/rubido_playdate - *
*  a Peg Solitaire game for Playdate) - built on the real playdate_sys/       *
*  playdate_graphics/playdate_sound/playdate_file subsystems this project's   *
*  shim implements, plus real registered bitmaps/font/sounds (see            *
*  src/vircon_assets.c and games/rubido/README.md). Single translation unit   *
*  (no linker on this platform - see VIRCON32_C_DIALECT.md): every game .c    *
*  file is #included here directly, same amalgamation pattern as every other  *
*  port in this project.                                                      *
*                                                                              *
*  Include order matters here (no linker means no forward-resolution across   *
*  files beyond what's textually visible by the time it's used): every        *
*  header (struct/prototype declarations only) comes first, in dependency     *
*  order, THEN every .c implementation file, also in dependency order.        *
***************************************************************************** */

#include "../../shim/pd_impl_all.h"

// --- headers (declarations only) ---
#include "src/commonvars.h"
#include "src/cselector.h"
#include "src/cmainmenu.h"
#include "src/cpeg.h"
#include "src/cboardparts.h"
#include "src/pd_helperfuncs.h"
#include "src/sound.h"
#include "src/rubido.h"

// --- implementations ---
#include "src/vircon_assets.c"
#include "src/commonvars.c"
#include "src/pd_helperfuncs.c"
#include "src/sound.c"
#include "src/cpeg.c"
#include "src/cboardparts.c"
#include "src/cselector.c"
#include "src/cmainmenu.c"
#include "src/rubido.c"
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
