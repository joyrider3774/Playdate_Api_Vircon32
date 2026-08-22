/* *****************************************************************************
*  games/playing-with-blocks/main.c                                           *
*  --------------------------------------------------------------------------- *
*  Vircon32 port of Playing With Blocks                                       *
*  (https://github.com/tylerhannan/playing-with-blocks - a Game Boy DMG-      *
*  edition-inspired Tetris clone for Playdate) - built on the real            *
*  playdate_sys/playdate_graphics/playdate_sound/playdate_display subsystems  *
*  this project's shim implements, plus real registered bitmaps/fonts/       *
*  sounds (see src/vircon_assets.c and games/playing-with-blocks/README.md).  *
*  Single translation unit (no linker on this platform - see                  *
*  VIRCON32_C_DIALECT.md): every game .c file is #included here directly,     *
*  same amalgamation pattern as every other port in this project.             *
*                                                                              *
*  Include order matters here (no linker means no forward-resolution across   *
*  files beyond what's textually visible by the time it's used): every        *
*  header (struct/prototype declarations only) comes first, in dependency     *
*  order, THEN every .c implementation file, also in dependency order -       *
*  matching the same two-pass shape VIRCON32_C_DIALECT.md SS11 describes for  *
*  an amalgamation build in general.                                          *
***************************************************************************** */

#include "../../shim/pd_impl_all.h"

// --- headers (declarations only) ---
#include "src/global.h"
#include "src/scene.h"
#include "src/game.h"
#include "src/asset.h"
#include "src/text.h"
#include "src/rand.h"
#include "src/form.h"
#include "src/scenes/board/matrix.h"
#include "src/scenes/board/assets.h"
#include "src/scenes/title/titleScene.h"
#include "src/scenes/options/optionsScene.h"
#include "src/scenes/board/boardScene.h"

// --- implementations ---
#include "src/vircon_assets.c"
#include "src/rand.c"
#include "src/asset.c"
#include "src/text.c"
#include "src/form.c"
#include "src/scenes/board/matrix.c"
#include "src/scenes/board/assets.c"
#include "src/scenes/title/titleScene.c"
#include "src/scenes/options/optionsScene.c"
#include "src/scenes/board/boardScene.c"
#include "src/game.c"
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
