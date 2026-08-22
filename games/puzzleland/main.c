/* *****************************************************************************
*  games/puzzleland/main.c                                                    *
*  --------------------------------------------------------------------------- *
*  Vircon32 port of Puzzle Land (https://github.com/joyrider3774/             *
*  puzzleland_playdate - a Playdate remake of Daedalian Opus for Game Boy) -  *
*  built on the real playdate_sys/playdate_graphics/playdate_sound/           *
*  playdate_file subsystems this project's shim implements, plus real         *
*  registered bitmaps/bitmap tables/fonts/sounds and an embedded ROM level    *
*  database (see src/vircon_assets.c, src/commonvars.h, and this port's own   *
*  README.md). Single translation unit (no linker on this platform - see      *
*  VIRCON32_C_DIALECT.md): every game .c file is #included here directly,     *
*  same amalgamation pattern as every other port in this project.             *
*                                                                              *
*  Include order matters here (no linker means no forward-resolution across   *
*  files beyond what's textually visible by the time it's used): every        *
*  header (struct/prototype declarations only) comes first, in dependency     *
*  order, THEN every .c implementation file, also in dependency order.        *
***************************************************************************** */

#include "../../shim/pd_impl_all.h"

// --- headers (declarations only) ---
#include "src/commonvars.h"
#include "src/gameobjects/chand.h"
#include "src/gameobjects/cfairy.h"
#include "src/gameobjects/cplayer.h"
#include "src/gameobjects/ccloud.h"
#include "src/gameobjects/cspaceship.h"
#include "src/gameobjects/cstageblock.h"
#include "src/gameobjects/coptionsselector.h"
#include "src/gameobjects/cpasswordselector.h"
#include "src/gameobjects/cstageselectselector.h"
#include "src/gameobjects/ctitlescreenselector.h"
#include "src/pd_helperfuncs.h"
#include "src/sound.h"
#include "src/gamestates/gamecommon.h"
#include "src/gamestates/game.h"
#include "src/gamestates/stageclear.h"
#include "src/gamestates/nextstage.h"
#include "src/gamestates/options.h"
#include "src/gamestates/stageselect.h"
#include "src/gamestates/oldmanspeaking.h"
#include "src/gamestates/passwordentry.h"
#include "src/gamestates/titlescreen.h"
#include "src/gamestates/intro.h"
#include "src/gamestates/credits.h"
#include "src/puzzleland.h"
#include "src/main.h"

// --- implementations ---
#include "src/vircon_assets.c"
#include "src/commonvars.c"
#include "src/pd_helperfuncs.c"
#include "src/sound.c"
#include "src/gameobjects/chand.c"
#include "src/gameobjects/cfairy.c"
#include "src/gameobjects/cplayer.c"
#include "src/gameobjects/ccloud.c"
#include "src/gameobjects/cspaceship.c"
#include "src/gameobjects/cstageblock.c"
#include "src/gameobjects/coptionsselector.c"
#include "src/gameobjects/cpasswordselector.c"
#include "src/gameobjects/cstageselectselector.c"
#include "src/gameobjects/ctitlescreenselector.c"
#include "src/gamestates/gamecommon.c"
#include "src/gamestates/game.c"
#include "src/gamestates/stageclear.c"
#include "src/gamestates/nextstage.c"
#include "src/gamestates/options.c"
#include "src/gamestates/stageselect.c"
#include "src/gamestates/oldmanspeaking.c"
#include "src/gamestates/passwordentry.c"
#include "src/gamestates/titlescreen.c"
#include "src/gamestates/intro.c"
#include "src/gamestates/credits.c"
#include "src/puzzleland.c"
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

    pd_impl_init_all(&g_playdate);

    eventHandler(&g_playdate, kEventInit, 0);

    while (true)
        pd_impl_runFrame_all();
}
