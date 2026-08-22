/* *****************************************************************************
*  games/sokoban/main.c                                                       *
*  --------------------------------------------------------------------------- *
*  Vircon32 port of Playdoban (https://github.com/joyrider3774/sokoban_playdate *
*  - a Sokoban puzzle game for Playdate) - built on the real playdate_sys/     *
*  playdate_graphics/playdate_sound/playdate_file subsystems this project's    *
*  shim implements, plus real registered bitmaps/sounds (see                  *
*  src/vircon_assets.c and games/sokoban/README.md - in particular the        *
*  README's "Scope: level packs and the level editor" section, a real,        *
*  deliberate, user-approved scope reduction, not an oversight). Single       *
*  translation unit (no linker on this platform - see                        *
*  VIRCON32_C_DIALECT.md): every game .c file is #included here directly,     *
*  same amalgamation pattern as every other port in this project.            *
*                                                                              *
*  Include order matters here (no linker means no forward-resolution across   *
*  files beyond what's textually visible by the time it's used): every        *
*  header (struct/prototype declarations only) comes first, in dependency     *
*  order, THEN every .c implementation file - by the time any .c body is      *
*  compiled, every function/struct it calls/uses already has a visible        *
*  prototype/definition from the header block above, so implementation-file   *
*  order itself is not load-bearing (only the header block's own internal     *
*  order is, e.g. Defines.h before CLevelPackFile.h for NrOfCols/NrOfRows).   *
***************************************************************************** */

#include "../../shim/pd_impl_all.h"

// --- headers (declarations only) ---
#include "src/Defines.h"
#include "src/leveldata.h"
#include "src/Common.h"
#include "src/CLevelPackFile.h"
#include "src/CWorldPart.h"
#include "src/CWorldParts.h"
#include "src/CHistory.h"
#include "src/Crank.h"
#include "src/Sound.h"
#include "src/Pd_helperfuncs.h"
#include "src/GameFuncs.h"
#include "src/Menus.h"
#include "src/Titlescreen.h"
#include "src/Credits.h"
#include "src/StageSelect.h"
#include "src/Game.h"
#include "src/Sokoban.h"

// --- implementations ---
#include "src/vircon_assets.c"
#include "src/Common.c"
#include "src/CLevelPackFile.c"
#include "src/Pd_helperfuncs.c"
#include "src/GameFuncs.c"
#include "src/Sound.c"
#include "src/CHistory.c"
#include "src/CWorldPart.c"
#include "src/CWorldParts.c"
#include "src/Crank.c"
#include "src/Menus.c"
#include "src/Titlescreen.c"
#include "src/Credits.c"
#include "src/StageSelect.c"
#include "src/Game.c"
#include "src/Sokoban.c"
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
