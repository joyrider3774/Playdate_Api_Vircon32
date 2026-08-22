/* *****************************************************************************
*  games/znax/main.c                                                          *
*  --------------------------------------------------------------------------- *
*  Vircon32 port of Znax (https://codeberg.org/joyrider3774/znax_playdate -   *
*  a falling-blocks match/removal puzzle game for Playdate) - built on the    *
*  real playdate_sys/playdate_graphics/playdate_sound/playdate_file           *
*  subsystems this project's shim implements, plus real registered bitmaps/   *
*  font/sounds (see src/vircon_assets.c and games/znax/README.md). Single     *
*  translation unit (no linker on this platform - see                        *
*  VIRCON32_C_DIALECT.md): every game .c file is #included here directly,    *
*  same amalgamation pattern as every other port in this project.            *
*                                                                              *
*  Include order matters here (no linker means no forward-resolution across   *
*  files beyond what's textually visible by the time it's used): every        *
*  header (struct/prototype declarations only) comes first, in dependency     *
*  order, THEN every .c implementation file, also in dependency order.        *
***************************************************************************** */

#include "../../shim/pd_impl_all.h"

// --- headers (declarations only) ---
#include "src/defines.h"
#include "src/common.h"
#include "src/cworldparts.h"
#include "src/cselector.h"
#include "src/cmainmenu.h"
#include "src/cgametypemenu.h"
#include "src/gamefuncs.h"
#include "src/sound.h"
#include "src/Pd_helperfuncs.h"
#include "src/state_intro.h"
#include "src/state_titlescreen.h"
#include "src/state_credits.h"
#include "src/state_gametypemenu.h"
#include "src/state_readygo.h"
#include "src/state_game.h"
#include "src/state_timeover.h"
#include "src/state_showhighscores.h"
#include "src/state_gethighscorename.h"
#include "src/znax.h"

// --- implementations ---
#include "src/vircon_assets.c"
#include "src/common.c"
#include "src/Pd_helperfuncs.c"
#include "src/gamefuncs.c"
#include "src/sound.c"
#include "src/cworldparts.c"
#include "src/cselector.c"
#include "src/cmainmenu.c"
#include "src/cgametypemenu.c"
#include "src/state_intro.c"
#include "src/state_titlescreen.c"
#include "src/state_credits.c"
#include "src/state_gametypemenu.c"
#include "src/state_readygo.c"
#include "src/state_game.c"
#include "src/state_timeover.c"
#include "src/state_showhighscores.c"
#include "src/state_gethighscorename.c"
#include "src/znax.c"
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
