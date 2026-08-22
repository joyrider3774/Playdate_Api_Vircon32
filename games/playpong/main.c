/* *****************************************************************************
*  games/playpong/main.c                                                      *
*  --------------------------------------------------------------------------- *
*  Vircon32 port of PlayPong (https://github.com/NightFox-CR/PlayPong - a     *
*  Pong clone for Playdate by Cesar Rincon "NightFox", built on his own small *
*  "N'gine" mini-engine rather than the joyrider3774 Common.c/GameFuncs.c     *
*  pattern earlier ports in this project used) - built on the real           *
*  playdate_sys/playdate_graphics/playdate_sprite/playdate_sound subsystems   *
*  this project's shim implements, plus real registered bitmaps/sounds (see  *
*  src/vircon_assets.c and games/playpong/README.md). Single translation      *
*  unit (no linker on this platform - see VIRCON32_C_DIALECT.md): every game  *
*  .c file is #included here directly, same amalgamation pattern as every    *
*  other port in this project.                                               *
*                                                                              *
*  Include order matters here (no linker means no forward-resolution across   *
*  files beyond what's textually visible by the time it's used): every        *
*  header (struct/prototype declarations only) comes first, in dependency     *
*  order, THEN every .c implementation file, also in dependency order -       *
*  upstream's own two-folder split (game/ = PlayPong itself, ngine/ = its     *
*  small bundled mini-engine) is kept as-is inside src/ for readability,      *
*  matching upstream's own layout rather than flattening it.                 *
***************************************************************************** */

#include "../../shim/pd_impl_all.h"

// --- headers (declarations only), N'gine first (game/ depends on it) ---
#include "src/ngine/ngn_settings.h"
#include "src/ngine/ngn_defines.h"
#include "src/ngine/ngn_system.h"
#include "src/ngine/ngn_input.h"
#include "src/ngine/ngn_load.h"
#include "src/ngine/ngn_sprite.h"
#include "src/ngine/ngn_sound.h"
#include "src/ngine/ngn_collisions.h"
#include "src/game/defines.h"
#include "src/game/vfx.h"
#include "src/game/welcome.h"
#include "src/game/menu.h"
#include "src/game/pong.h"
#include "src/game/game.h"

// --- implementations ---
#include "src/vircon_assets.c"
#include "src/ngine/ngn_defines.c"
#include "src/ngine/ngn_system.c"
#include "src/ngine/ngn_input.c"
#include "src/ngine/ngn_load.c"
#include "src/ngine/ngn_sprite.c"
#include "src/ngine/ngn_sound.c"
#include "src/ngine/ngn_collisions.c"
#include "src/game/vfx.c"
#include "src/game/welcome.c"
#include "src/game/menu.c"
#include "src/game/pong.c"
#include "src/game/game.c"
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
