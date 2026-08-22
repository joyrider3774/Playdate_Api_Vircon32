/* *****************************************************************************
*  games/retrotime/main.c                                                     *
*  --------------------------------------------------------------------------- *
*  Vircon32 port of RetroTime (https://github.com/joyrider3774/RetroTime - a   *
*  collection of 8 retro arcade mini-games for Playdate, playable in 3 game    *
*  modes) - built on the real playdate_sys/playdate_graphics/playdate_sound/   *
*  playdate_file subsystems this project's shim implements, plus real          *
*  registered bitmaps/fonts/sounds (see src/vircon_assets.c and                *
*  games/retrotime/README.md). Single translation unit (no linker on this      *
*  platform - see VIRCON32_C_DIALECT.md): every game .c file is #included      *
*  here directly, same amalgamation pattern as every other port in this        *
*  project.                                                                   *
*                                                                              *
*  The QR-code high-score-submission feature (scoresubmit/, SubScoreScreen's    *
*  own QR view) is deliberately NOT ported - see README.md's own section on    *
*  this exact scope cut for the reasoning.                                    *
*                                                                              *
*  Include order matters here (no linker means no forward-resolution across    *
*  files beyond what's textually visible by the time it's used): every         *
*  header (struct/prototype declarations only) comes first, in dependency      *
*  order, THEN every .c implementation file - by the time any .c body is       *
*  compiled, every function/struct it calls/uses already has a visible         *
*  prototype/definition from the header block above, so implementation-file    *
*  order itself is not load-bearing (only the header block's own internal      *
*  order is).                                                                 *
***************************************************************************** */

#include "../../shim/pd_impl_all.h"

// --- headers (declarations only) ---
#include "src/Common.h"
#include "src/SDL_HelperTypes.h"
#include "src/Vec2F.h"
#include "src/CTween.h"
#include "src/CInput.h"
#include "src/CFont.h"
#include "src/CImage.h"
#include "src/CSprites.h"
#include "src/CAudio.h"
#include "src/pd_helperfuncs.h"
#include "src/games/CSpriteObject.h"
#include "src/games/CGameBase.h"
#include "src/games/BlockStackerBlocks.h"
#include "src/games/CGameSnake.h"
#include "src/games/CGameRamIt.h"
#include "src/games/CGameBreakOut.h"
#include "src/games/CGameInvaders.h"
#include "src/games/CGamePang.h"
#include "src/games/CGameBlockStacker.h"
#include "src/games/CGameFastEddy.h"
#include "src/games/CGameFrog.h"
#include "src/CGame.h"
#include "src/Intro.h"
#include "src/TitleScreen.h"
#include "src/SubScoreScreen.h"

// --- implementations ---
#include "src/vircon_assets.c"
#include "src/Common.c"
#include "src/Vec2F.c"
#include "src/CTween.c"
#include "src/CInput.c"
#include "src/pd_helperfuncs.c"
#include "src/CImage.c"
#include "src/CFont.c"
#include "src/CSprites.c"
#include "src/CAudio.c"
#include "src/games/CSpriteObject.c"
#include "src/games/CGameBase.c"
#include "src/games/CGameSnake.c"
#include "src/games/CGameRamIt.c"
#include "src/games/CGameBreakOut.c"
#include "src/games/CGameInvaders.c"
#include "src/games/CGamePang.c"
#include "src/games/CGameBlockStacker.c"
#include "src/games/CGameFastEddy.c"
#include "src/games/CGameFrog.c"
#include "src/CGame.c"
#include "src/Intro.c"
#include "src/TitleScreen.c"
#include "src/SubScoreScreen.c"

int eventHandler( PlaydateAPI* playdate, PDSystemEvent event, int arg )
{
	if (event == kEventInit)
	{
		setPDPtr( playdate );
		registerRetrotimeAssets();
		playdate->display->setRefreshRate( DesiredFps );
		playdate->system->setUpdateCallback( &CGame_MainLoop, NULL );
		CGame_Init();
	}

	if (event == kEventTerminate)
		CGame_DeInit();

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
