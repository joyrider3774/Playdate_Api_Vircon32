/* *****************************************************************************
*  games/witches/main.c                                                       *
*  --------------------------------------------------------------------------- *
*  Vircon32 port of Witches (https://github.com/CoBinee/witches-playdate,      *
*  "The battle between light and darkness by two witches" by CoBinee) - the    *
*  first port in this project to reimplement a Playdate game's own custom      *
*  Aseprite JSON sprite-atlas library (Aseprite.c/.h) rather than using a      *
*  simple grid-based image table. See src/Aseprite.c's own header comment      *
*  for the full design of that bridge, and this port's own README.md for the   *
*  complete write-up. Single translation unit (no linker on this platform -    *
*  see VIRCON32_C_DIALECT.md): every game .c file is #included here directly,  *
*  same amalgamation pattern as every other port in this project.              *
*                                                                              *
*  Include order matters here (no linker means no forward-resolution across    *
*  files beyond what's textually visible by the time it's used): every         *
*  header (struct/prototype declarations only) comes first, in dependency      *
*  order, THEN every .c implementation file, also in dependency order.         *
***************************************************************************** */

#include "../../shim/pd_impl_all.h"

// --- headers (declarations only) ---
#include "src/Define.h"
#include "src/Actor.h"
#include "src/Aseprite.h"
#include "src/sprite_data.h"
#include "src/Scene.h"
#include "src/Application.h"
#include "src/Filter.h"
#include "src/Fade.h"
#include "src/Announce.h"
#include "src/Notice.h"
#include "src/Back.h"
#include "src/You.h"
#include "src/Magic.h"
#include "src/Rival.h"
#include "src/Cat.h"
#include "src/Crystal.h"
#include "src/Status.h"
#include "src/Logo.h"
#include "src/Starter.h"
#include "src/Title.h"
#include "src/Game.h"
#include "src/Iocs.h"

// --- implementations, in dependency order ---
#include "src/Actor.c"
#include "src/Scene.c"
#include "src/Application.c"
#include "src/Aseprite.c"
#include "src/Iocs.c"
#include "src/Filter.c"
#include "src/Fade.c"
#include "src/Announce.c"
#include "src/Notice.c"
#include "src/Back.c"
#include "src/You.c"
#include "src/Magic.c"
#include "src/Rival.c"
#include "src/Cat.c"
#include "src/Crystal.c"
#include "src/Status.c"
#include "src/Logo.c"
#include "src/Starter.c"
#include "src/Title.c"
#include "src/Game.c"

// --- build-time asset registration (not part of the real API; sprite_data.h
// itself was already included in the header section above, since
// Aseprite.c's own function declarations reference its types) ---
#include "src/vircon_assets.c"


// --- PlaydateAPI wiring (matches every other port's own main.c pattern -
// see e.g. games/puzzleland/main.c) ---

PlaydateAPI g_pd_api;
playdate_sys g_pd_sys;
playdate_graphics g_pd_gfx;
playdate_sprite g_pd_sprite;
playdate_sound g_pd_snd;
playdate_sound_sample g_pd_snd_sample;
playdate_sound_sampleplayer g_pd_snd_sampleplayer;
playdate_sound_fileplayer g_pd_snd_fileplayer;
playdate_file g_pd_file;
playdate_json g_pd_json;
playdate_display g_pd_display;

int updateCallback(void* userdata);

int eventHandler(PlaydateAPI* playdate, PDSystemEvent event, int arg)
{
    if (event == kEventInit) {

        // build-time-baked texture/sound registration - MUST run before
        // anything below ever calls loadBitmap()/loadFont()/sample->load()
        // (IocsInitialize does, immediately)
        WitchesRegisterAssets();

        IocsInitialize(playdate);
        AsepriteInitialize("images/");
        SceneInitialize();
        ActorInitialize();
        ApplicationInitialize();

        playdate->system->setUpdateCallback(&updateCallback, playdate);

    } else {
        IocsEventHandler(event, arg);
    }

    return 0;
}

int updateCallback(void* userdata)
{
    IocsUpdateBegin();
    SceneUpdateBegin();
    ActorUpdate();
    IocsClearScreen();
    ActorDraw();
    SceneUpdateEnd();
    IocsUpdateEnd();
    return 1;
}

void main()
{
    g_pd_api.system = &g_pd_sys;
    g_pd_api.graphics = &g_pd_gfx;
    g_pd_api.sprite = &g_pd_sprite;
    g_pd_api.sound = &g_pd_snd;
    g_pd_snd.sample = &g_pd_snd_sample;
    g_pd_snd.sampleplayer = &g_pd_snd_sampleplayer;
    g_pd_snd.fileplayer = &g_pd_snd_fileplayer;
    // this port never allocates playdate_sound_channel/_source (no game
    // code here ever touches pd->sound->channel/source) - pd_impl_sound.h's
    // own soft guard (`if ((int)api->sound->channel != 0)`) is SUPPOSED to
    // skip wiring their internals in that case, but it only works if this
    // global struct's channel/source fields genuinely start life as literal
    // 0 - this dialect's own global zero-init guarantee has already been
    // found unreliable more than once in this project (see CLAUDE.md's
    // pdxlander/spaceshipment entries), and NULL here means -1, not 0 (also
    // documented), so neither "assume it's already 0" nor "assign NULL" is
    // safe. Force literal 0 explicitly so the guard's contract is actually
    // met regardless of whatever this dialect's BSS zero-init does or
    // doesn't guarantee - skips a real, confirmed "write function pointers
    // through a garbage pointer" memory-corruption bug this port hit.
    g_pd_snd.channel = (playdate_sound_channel*)0;
    g_pd_snd.source = (playdate_sound_source*)0;
    g_pd_api.file = &g_pd_file;
    g_pd_api.json = &g_pd_json;
    g_pd_api.display = &g_pd_display;

    pd_impl_init_all(&g_pd_api);

    eventHandler(&g_pd_api, kEventInit, 0);

    while (true)
        pd_impl_runFrame_all();
}
