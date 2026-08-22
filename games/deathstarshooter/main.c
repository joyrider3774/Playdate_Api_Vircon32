/* *****************************************************************************
*  games/deathstarshooter/main.c                                              *
*  --------------------------------------------------------------------------- *
*  Vircon32 port of Death Star Shooter                                        *
*  (https://github.com/darkusagi/deathStarShooter by Clement Brandenbourger /  *
*  Darkusagi99 - a crank-controlled defense shooter: rotate a turret around a  *
*  centered Death Star via the crank, fire at approaching enemy starships     *
*  before a 60-second timer runs out) - built on the real                     *
*  playdate_sys/playdate_graphics subsystems this project's shim implements,  *
*  plus real registered bitmaps/bitmap tables/fonts (see                      *
*  src/vircon_assets.c and games/deathstarshooter/README.md). Single           *
*  translation unit (no linker on this platform - see                        *
*  VIRCON32_C_DIALECT.md): every game .c file is #included here directly,     *
*  same amalgamation pattern as every other port in this project.             *
*                                                                              *
*  This game has no bundled sound assets and makes zero pd->sound calls -     *
*  a genuine fact about the real, unmodified upstream source (confirmed by    *
*  grep, see the README), not a gap in this port. g_snd/its three nested      *
*  sub-structs are still allocated and wired below anyway, matching every     *
*  other port's top-level main.c exactly - pd_impl_sound_init() has a HARD    *
*  exit()-on-missing-pointer guard for playdate_sound_sample/_sampleplayer/    *
*  _fileplayer (CLAUDE.md's own "nested-pointer-allocation contract" note),   *
*  so skipping this allocation because the game doesn't use it would crash    *
*  pd_impl_init_all() outright, not silently no-op.                          *
***************************************************************************** */

#include "../../shim/pd_impl_all.h"

// --- headers (declarations only) ---
#include "src/game.h"
#include "src/graphics.h"
#include "src/input.h"
#include "src/physics.h"

// --- implementations ---
#include "src/font_data.h"
#include "src/vircon_assets.c"
#include "src/graphics.c"
#include "src/input.c"
#include "src/physics.c"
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
