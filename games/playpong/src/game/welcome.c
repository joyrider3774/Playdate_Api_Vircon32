/* *****************************************************************************
*  games/playpong/src/game/welcome.c                                          *
*  --------------------------------------------------------------------------- *
*  Port of the original welcome.c (the N'gine/NightFox splash screens).       *
*  Dialect changes:                                                          *
*   - `static` dropped everywhere; every remaining module-level identifier    *
*     got a `wel_` prefix (`wel_state`/`wel_next_state`/`wel_ngine_img`/      *
*     `wel_nightfoxandco_img`/`wel_background_spr`/`wel_voice_wav`/           *
*     `wel_voice_sfx`/`wel_DELAY`/`wel_SCR_TIME`/`wel_timer`/`Wel_Start`/     *
*     `Wel_Init`/`Wel_Load`/`Wel_Create`/`Wel_Render`/`Wel_CleanUp`) since    *
*     `menu.c`/`pong.c` declare their own same-named privates                *
*     (`state`/`next_state`/`background_spr`/`Start`/`Init`/`Load`/`Create`/  *
*     `Render`/`CleanUp` all appear in at least one other module) - see      *
*     games/playpong/README.md for the full rename table.                    *
*   - `enum { STATE_IDLE, ... };` -> `#define WEL_STATE_IDLE 0` etc (no       *
*     `enum` on this platform at all), renamed with the `WEL_` prefix for    *
*     the same collision reason (`menu.c`/`pong.c` each declare their own    *
*     `STATE_*` set with DIFFERENT values at several shared names, e.g.      *
*     `STATE_FADE_IN` is 3 in one module's original enum and 4 in another's -*
*     a straight macro collision, not just a style clash).                  *
*   - `int8_t Welcome(void)`/`bool Start(void)` -> `int`/`bool` (no sub-word  *
*     integer types here at all). `static const int8_t DELAY`/`SCR_TIME` ->  *
*     plain `int`, dropping `const` entirely - assigning a `const`-qualified *
*     value into a non-const target (`wel_timer < wel_DELAY` compiles, but   *
*     `if (wel_timer < wel_DELAY) ... wel_timer = 0;`-style code elsewhere    *
*     in this port that copies a const value out does not) is rejected here  *
*     ("discards const qualifier", VIRCON32_C_DIALECT.md SS17.1) - see        *
*     menu.c's own header comment for the fuller explanation.               *
*   - `playdate->sound->sampleplayer->play(voice_sfx, 1, 1.0f)` -> dropped   *
*     the `f` suffix (`1.0`) - this dialect rejects float-literal suffixes.  *
*   - Asset path strings (`"data/images/ngine_400x240.png"`, etc.) rewritten *
*     to the build-time asset-registry names this port's own                *
*     `src/vircon_assets.c` registers them under (`"graphics/ngine"`, etc.)  *
*     - see games/playpong/README.md's asset pipeline section for why.      *
***************************************************************************** */

// SDK
#include "pd_api.h"
// Ngine
#include "../ngine/ngine.h"
// Project
#include "welcome.h"
#include "vfx.h"

// Internal functions
bool Wel_Start(void);
void Wel_Init(void);
bool Wel_Load(void);
void Wel_Create(void);
void Wel_Render(void);
void Wel_CleanUp(void);

// State machine
#define WEL_STATE_IDLE          0
#define WEL_STATE_START         1
#define WEL_STATE_WAIT_NGINE    2
#define WEL_STATE_FADEIN_NGINE  3
#define WEL_STATE_RUN_NGINE     4
#define WEL_STATE_FADEOUT_NGINE 5
#define WEL_STATE_WAIT_NFOX     6
#define WEL_STATE_FADEIN_NFOX   7
#define WEL_STATE_RUN_NFOX      8
#define WEL_STATE_FADEOUT_NFOX  9
#define WEL_STATE_WAIT_EXIT     10
#define WEL_STATE_EXIT          11
int wel_state = WEL_STATE_START;
int wel_next_state = WEL_STATE_START;

// Graphics
LCDBitmap* wel_ngine_img;
LCDBitmap* wel_nightfoxandco_img;
LCDSprite* wel_background_spr;

// Sound effects
AudioSample* wel_voice_wav;
SamplePlayer* wel_voice_sfx;

// Scene control
int wel_DELAY = 15;
int wel_SCR_TIME = 45;
int wel_timer;

// Module core
int Welcome(void)
{
    NGN_System_DisableCallback();

    int r = -1;

    switch (wel_state) {

        case WEL_STATE_IDLE:
            break;

        case WEL_STATE_START:
            Wel_Start();
            break;

        case WEL_STATE_WAIT_NGINE:
            wel_timer ++;
            if (wel_timer < wel_DELAY) break;
            wel_timer = 0;
            Vfx_FadeInSetup();
            wel_next_state = WEL_STATE_FADEIN_NGINE;
            break;

        case WEL_STATE_FADEIN_NGINE:
            if (!Vfx_FadeInRun()) {
                playdate->sound->sampleplayer->play(wel_voice_sfx, 1, 1.0);
                wel_next_state = WEL_STATE_RUN_NGINE;
            }
            Wel_Render();
            break;

        case WEL_STATE_RUN_NGINE:
            wel_timer ++;
            if (wel_timer < wel_SCR_TIME) break;
            if (playdate->sound->sampleplayer->isPlaying(wel_voice_sfx)) break;
            wel_timer = 0;
            Vfx_FadeOutSetup();
            wel_next_state = WEL_STATE_FADEOUT_NGINE;
            break;

        case WEL_STATE_FADEOUT_NGINE:
            if (!Vfx_FadeOutRun()) wel_next_state = WEL_STATE_WAIT_NFOX;
            Wel_Render();
            break;

        case WEL_STATE_WAIT_NFOX:
            wel_timer ++;
            if (wel_timer < wel_DELAY) break;
            wel_timer = 0;
            playdate->sprite->setImage(wel_background_spr, wel_nightfoxandco_img, kBitmapUnflipped);
            Vfx_FadeInSetup();
            wel_next_state = WEL_STATE_FADEIN_NFOX;
            break;

        case WEL_STATE_FADEIN_NFOX:
            if (!Vfx_FadeInRun()) wel_next_state = WEL_STATE_RUN_NFOX;
            Wel_Render();
            break;

        case WEL_STATE_RUN_NFOX:
            wel_timer ++;
            if (wel_timer < wel_SCR_TIME) break;
            wel_timer = 0;
            Vfx_FadeOutSetup();
            wel_next_state = WEL_STATE_FADEOUT_NFOX;
            break;

        case WEL_STATE_FADEOUT_NFOX:
            if (!Vfx_FadeOutRun()) wel_next_state = WEL_STATE_WAIT_EXIT;
            Wel_Render();
            break;

        case WEL_STATE_WAIT_EXIT:
            wel_timer ++;
            if (wel_timer < wel_DELAY) break;
            wel_timer = 0;
            wel_next_state = WEL_STATE_EXIT;
            break;

        case WEL_STATE_EXIT:
            Wel_CleanUp();
            r = 0;
            break;

    }
    wel_state = wel_next_state;

    NGN_System_FrameSync();
    NGN_System_EnableCallback();

    return r;
}

// Initial game processes
bool Wel_Start(void)
{
    Wel_Init();

    if (!Wel_Load()) {
        playdate->system->logToConsole("ERROR: Resources loading failed!");
        wel_next_state = WEL_STATE_IDLE;
        return false;
    }

    Wel_Create();

    wel_next_state = WEL_STATE_WAIT_NGINE;

    return true;
}

// Pre-start setup
void Wel_Init(void)
{
    wel_ngine_img = NULL;
    wel_nightfoxandco_img = NULL;

    wel_background_spr = NULL;

    wel_voice_wav = NULL;
    wel_voice_sfx = NULL;

    wel_timer = 0;
}

// File loading
bool Wel_Load(void)
{
    bool successful = true;

    wel_ngine_img = NGN_Load_Bitmap("graphics/ngine");
    if (!wel_ngine_img) successful = false;

    wel_nightfoxandco_img = NGN_Load_Bitmap("graphics/nightfoxandco");
    if (!wel_nightfoxandco_img) successful = false;

    wel_voice_wav = playdate->sound->sample->load("sounds/ngine_voice");
    if (!wel_voice_wav) successful = false;

    return successful;
}

// Scene creation
void Wel_Create(void)
{
    wel_background_spr = NGN_Sprite_Create(wel_ngine_img, (SCR_WIDTH / 2), (SCR_HEIGHT / 2));

    wel_voice_sfx = playdate->sound->sampleplayer->newPlayer();
    playdate->sound->sampleplayer->setSample(wel_voice_sfx, wel_voice_wav);

    Vfx_Cls();
}

// Graphics render
void Wel_Render(void)
{
    playdate->sprite->drawSprites();

    Vfx_FadeRender();
}

// Data cleanup before exiting
void Wel_CleanUp(void)
{
    NGN_Sound_FreeSfx(wel_voice_sfx);

    NGN_Sound_FreeSample(wel_voice_wav);

    NGN_Sprite_Delete(wel_background_spr);

    playdate->sprite->removeAllSprites();

    NGN_Unload_Bitmap(wel_ngine_img);
    NGN_Unload_Bitmap(wel_nightfoxandco_img);

    wel_state = wel_next_state = WEL_STATE_START;
}
