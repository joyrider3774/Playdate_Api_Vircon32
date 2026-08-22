/* *****************************************************************************
*  games/spaceshipment/main.c                                                  *
*  --------------------------------------------------------------------------- *
*  Vircon32 port of Spaceshipment (https://github.com/... - see this          *
*  directory's README.md), a real, previously-unmodified, officially shipped  *
*  Playdate game (gravity-based lunar-lander-style delivery puzzle, 50        *
*  levels). Built on this shim's real graphics vector primitives, ROM-baked   *
*  bitmaps/bitmap tables/fonts, ROM-baked SamplePlayer sound, and memcard-    *
*  backed multi-file save data - no PDSynth (replaced by a real SamplePlayer- *
*  based engine-sound module, see src/utils/enginesound.h) and no filesystem  *
*  (every real level baked into the ROM at build time, see                    *
*  tools/gen_levels.py) - see the README for the full writeup of every        *
*  scope decision.                                                            *
*                                                                              *
*  Single translation unit (no linker on this platform - see                  *
*  VIRCON32_C_DIALECT.md): every game .c file is #included here directly, in  *
*  the same amalgamation pattern as games/waternet/main.c. Each file already  *
*  #includes its own needed headers - nested quoted #includes resolve         *
*  relative to the INCLUDING file's own directory on this platform, and       *
*  src/pd_api.h is a one-line forwarding stub for the same reason.            *
***************************************************************************** */

#include "../../shim/pd_impl_all.h"

#include "src/utils/pd_pointer.c"
#include "src/utils/rensutils.c"
#include "src/utils/animation.c"
#include "src/utils/deltatime.c"
#include "src/utils/game_state.c"
#include "src/utils/fonts.c"
#include "src/utils/audio.c"
#include "src/utils/enginesound.c"
#include "src/utils/alerts.c"
#include "src/utils/transitions.c"

#include "src/level/gravity.c"
#include "src/level/explosion.c"
#include "src/level/trail.c"
#include "src/level/draw_planets.c"
#include "src/level/draw_ui.c"
#include "src/level/draw.c"
#include "src/level/level_loader.c"
#include "src/level/toasts.c"
#include "src/level/level.c"

#include "src/level_select/levels.c"
#include "src/level_select/progress.c"
#include "src/level_select/current_level.c"
#include "src/level_select/background.c"
#include "src/level_select/draw.c"
#include "src/level_select/level_select.c"

#include "src/end_credits/end_credits.c"

#include "src/game.c"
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

	pd_impl_init_all(&g_playdate);

	eventHandler(&g_playdate, kEventInit, 0);

	while (true)
		pd_impl_runFrame_all();
}
