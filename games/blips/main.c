/* *****************************************************************************
*  games/blips/main.c                                                         *
*  --------------------------------------------------------------------------- *
*  Vircon32 port of Blips (https://github.com/joyrider3774/blips_playdate -    *
*  a Sokoban-style puzzle game with exploding dynamite, special boxes, and     *
*  dollar-coin collecting, remaking the DOS Bips/Bips Gold/Bips Platinum       *
*  games) - built on the real playdate_sys/playdate_graphics/playdate_sound/   *
*  playdate_file subsystems this project's shim implements, plus real          *
*  registered bitmaps/sounds/fonts (see src/vircon_assets.c) and all 69 real   *
*  bundled levels across 4 level packs baked straight into the ROM (see        *
*  src/Levels.h and README.md's "Scope: the level editor is cut; level packs   *
*  are NOT" section - a real, deliberate, user-approved scope reduction, not   *
*  an oversight). Single translation unit (no linker on this platform - see    *
*  VIRCON32_C_DIALECT.md): every game .c file is #included here directly,      *
*  same amalgamation pattern as every other port in this project.             *
*                                                                              *
*  Include order matters here (no linker means no forward-resolution across    *
*  files beyond what's textually visible by the time it's used): every         *
*  header (struct/prototype declarations only) comes first, in dependency      *
*  order, THEN every .c implementation file.                                  *
***************************************************************************** */

#include "../../shim/pd_impl_all.h"

// --- headers (declarations only) ---
#include "src/Defines.h"
#include "src/Levels.h"
#include "src/Common.h"
#include "src/CViewPort.h"
#include "src/CWorldPart.h"
#include "src/CWorldParts.h"
#include "src/Crank.h"
#include "src/Sound.h"
#include "src/Pd_helperfuncs.h"
#include "src/GameFuncs.h"
#include "src/Menus.h"
#include "src/Intro.h"
#include "src/TitleScreen.h"
#include "src/Credits.h"
#include "src/StageSelect.h"
#include "src/Game.h"
#include "src/Options.h"
#include "src/Instructions.h"
#include "src/Blips.h"

// --- implementations ---
#include "src/vircon_assets.c"
#include "src/Common.c"
#include "src/Pd_helperfuncs.c"
#include "src/GameFuncs.c"
#include "src/Sound.c"
#include "src/CViewPort.c"
#include "src/CWorldPart.c"
#include "src/CWorldParts.c"
#include "src/Crank.c"
#include "src/Menus.c"
#include "src/Intro.c"
#include "src/TitleScreen.c"
#include "src/Credits.c"
#include "src/StageSelect.c"
#include "src/Game.c"
#include "src/Options.c"
#include "src/Instructions.c"
#include "src/Blips.c"

int eventHandler( PlaydateAPI* playdate, PDSystemEvent event, int arg )
{
    if (event == kEventInit)
    {
        setPDPtr( playdate );
        playdate->display->setRefreshRate( FPS );
        playdate->system->setUpdateCallback( &mainLoop, NULL );
        setupGame();
    }

    if (event == kEventPause)
        paused = true;

    if (event == kEventResume)
        paused = false;

    if (event == kEventTerminate)
        terminateGame();

    return 0;
}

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

    while (true)
        pd_impl_runFrame_all();
}
