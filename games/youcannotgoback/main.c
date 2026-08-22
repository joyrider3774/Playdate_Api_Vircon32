/* *****************************************************************************
*  games/youcannotgoback/main.c                                               *
*  --------------------------------------------------------------------------- *
*  Vircon32 port of "You Cannot Go Back" by Tim Martin - a memory/puzzle       *
*  dungeon-crawl: navigate ~35 procedurally-chosen rooms across 3 levels,      *
*  remembering hints (spells/numbers/symbols/shields/Greek letters) given in   *
*  one room to answer a puzzle in a later one, reach the treasure without      *
*  running out of lives. Built on the real playdate_sys/playdate_graphics/     *
*  playdate_sound subsystems this project's shim implements, plus real        *
*  registered bitmaps/bitmap tables/fonts/sounds (see src/vircon_assets.c and  *
*  this game's own README.md). Single translation unit (no linker on this     *
*  platform - see VIRCON32_C_DIALECT.md): every game .c file is #included      *
*  here directly, same amalgamation pattern as every other port in this        *
*  project.                                                                    *
*                                                                              *
*  No pd->sprite/pd->file/pd->json usage anywhere in the real, unmodified      *
*  upstream source (confirmed by grep) - this game keeps its own CBitmap       *
*  composite-sprite system and never touches the real Playdate save/JSON       *
*  APIs at all. g_spr/g_file/g_json are still allocated below anyway,          *
*  matching every other port's main.c exactly, since pd_impl_init_all()        *
*  wires them unconditionally regardless of whether the game ever uses them.   *
***************************************************************************** */

#include "../../shim/pd_impl_all.h"

// --- headers (declarations only) ---
#include "src/game.h"
#include "src/sprite.h"
#include "src/render.h"
#include "src/generate.h"
#include "src/sound.h"
#include "src/levels/common.h"
#include "src/levels/start.h"
#include "src/levels/stairs.h"
#include "src/levels/pword.h"
#include "src/levels/bridge.h"
#include "src/levels/maze.h"
#include "src/levels/death.h"
#include "src/levels/end.h"
#include "src/levels/maths.h"
#include "src/levels/stones.h"
#include "src/levels/dark.h"
#include "src/levels/final.h"
#include "src/levels/chest.h"
#include "src/levels/empty.h"
#include "src/levels/saw.h"
#include "src/levels/bomb.h"
#include "src/levels/boxes.h"
#include "src/levels/spikes.h"
#include "src/levels/shapes.h"
#include "src/levels/greek.h"
#include "src/levels/spikeball.h"
#include "src/levels/pattern.h"
#include "src/levels/gamble.h"
#include "src/levels/shortcut.h"
#include "src/levels/arrows.h"

// --- implementations ---
#include "src/vircon_assets.c"
#include "src/sprite.c"
#include "src/render.c"
#include "src/sound.c"
#include "src/generate.c"
#include "src/levels/common.c"
#include "src/levels/start.c"
#include "src/levels/stairs.c"
#include "src/levels/pword.c"
#include "src/levels/bridge.c"
#include "src/levels/maze.c"
#include "src/levels/death.c"
#include "src/levels/end.c"
#include "src/levels/maths.c"
#include "src/levels/stones.c"
#include "src/levels/dark.c"
#include "src/levels/final.c"
#include "src/levels/chest.c"
#include "src/levels/empty.c"
#include "src/levels/saw.c"
#include "src/levels/bomb.c"
#include "src/levels/boxes.c"
#include "src/levels/spikes.c"
#include "src/levels/shapes.c"
#include "src/levels/greek.c"
#include "src/levels/spikeball.c"
#include "src/levels/pattern.c"
#include "src/levels/gamble.c"
#include "src/levels/shortcut.c"
#include "src/levels/arrows.c"
#include "src/game.c"

void ycgb_init(PlaydateAPI* _pd) {
  initSprite(_pd);
  initSound(_pd);
  gameWindowLoad();
}

void ycgb_deinit(void) {
  deinitSprite();
  deinitSound();
  gameWindowUnload();
}

int eventHandler(PlaydateAPI* playdate, PDSystemEvent event, int arg) {
  if (event == kEventInit) {
    setPDPtr(playdate);
    registerYouCannotGoBackAssets();
    ycgb_init(playdate);
    playdate->display->setRefreshRate(20);
    playdate->system->setUpdateCallback(&gameLoop, NULL);
  } else if (event == kEventTerminate) {
    ycgb_deinit();
  }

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

    while( true )
      pd_impl_runFrame_all();
}
