/* *****************************************************************************
*  games/playpong/src/game/menu.c                                             *
*  --------------------------------------------------------------------------- *
*  Port of the original menu.c (title screen: player-count select, points     *
*  select, credits). Dialect changes:                                        *
*   - `static` dropped everywhere; every module-level identifier got an       *
*     `mnu_`/`Mnu_` prefix (functions, images, sprites, sfx, consts) since    *
*     `welcome.c`/`pong.c` declare several of the exact same names            *
*     (`Start`/`Init`/`Load`/`Create`/`Render`/`CleanUp`/`Update`/`Logic`/    *
*     `StFadeIn`/`StFadeOut`, `background_img`/`background_spr`) - see        *
*     games/playpong/README.md for the full rename table.                    *
*   - This file originally has TWO separate state machines: an OUTER one      *
*     driving `Menu()` itself (`state`/`next_state`, `enum { STATE_IDLE,      *
*     STATE_START, STATE_UPDATE, STATE_GOTO_GAME, STATE_FADE_IN,              *
*     STATE_FADE_OUT, STATE_EXIT }`) and an INNER one for which menu PAGE is  *
*     showing (`menu_state`/`menu_next_state`, `enum { MENU_SELECT_PLAYER,    *
*     MENU_SELECT_POINTS, MENU_CREDITS }`). The inner one's names were        *
*     already unique project-wide and left as-is; the OUTER one's bare        *
*     `STATE_*` names collide with `pong.c`'s own OUTER state machine (which  *
*     uses the exact same `STATE_*` name set at DIFFERENT enum values, e.g.   *
*     `STATE_FADE_IN` is 4 here but 3 in pong.c - a real value mismatch, not  *
*     just a naming clash) - renamed to `MNU_SCR_*` / `mnu_state`/            *
*     `mnu_next_state`, and the inner page state renamed to                  *
*     `mnu_page_state`/`mnu_page_next_state` purely for symmetry (its enum    *
*     names were already fine and are unchanged).                            *
*   - `int32_t`/`uint8_t`/`int8_t` -> `int` (no sub-word/unsigned integer     *
*     types here). `static const float`/`static const int32_t` -> plain      *
*     `float`/`int`, dropping `const` entirely - `const` itself compiles     *
*     fine on this platform, but ASSIGNING a `const`-qualified value into a   *
*     non-const target is rejected here ("discards const qualifier"), even   *
*     for a plain value copy (VIRCON32_C_DIALECT.md SS17.1) - e.g.             *
*     `mnu_time_out = mnu_MENU_TIME_OUT;` fails if `mnu_MENU_TIME_OUT` is     *
*     `const`. Simplest fix, matching the dialect doc's own advice: drop     *
*     `const` from the module-level constant instead of threading            *
*     qualifiers through every read site.                                    *
*   - `playdate->sound->sampleplayer->play(..., 1, 1.0f)` -> dropped the `f`  *
*     suffix throughout (rejected by this dialect's lexer).                  *
*   - Asset path strings rewritten to this port's own build-time asset-       *
*     registry names (`src/vircon_assets.c`) - `"graphics/title_bg"` etc.    *
***************************************************************************** */

// SDK
#include "pd_api.h"
// Ngine
#include "../ngine/ngine.h"
// Project
#include "menu.h"
#include "vfx.h"

// Internal functions
bool Mnu_Start(void);
void Mnu_Update(void);
void Mnu_Init(void);
bool Mnu_Load(void);
void Mnu_Create(void);
void Mnu_Logic(void);
void Mnu_Render(void);
void Mnu_CleanUp(void);

// Outer screen state machine
#define MNU_SCR_IDLE      0
#define MNU_SCR_START     1
#define MNU_SCR_UPDATE    2
#define MNU_SCR_GOTO_GAME 3
#define MNU_SCR_FADE_IN   4
#define MNU_SCR_FADE_OUT  5
#define MNU_SCR_EXIT      6
int mnu_state = MNU_SCR_START;
int mnu_next_state = MNU_SCR_START;
void Mnu_StGotoGame(void);
void Mnu_StFadeIn(void);
void Mnu_StFadeOut(void);

// Graphics
LCDBitmap* mnu_background_img;
LCDBitmap* mnu_players_img;
LCDBitmap* mnu_points_img;
LCDBitmap* mnu_credits_img;
LCDBitmap* mnu_cursor_img;
LCDSprite* mnu_background_spr;
LCDSprite* mnu_menu_spr;
LCDSprite* mnu_cursor_spr;

// Menu data
float mnu_CURSOR_X = 56.0;
float mnu_CURSOR_Y = 120.0;
float mnu_CURSOR_GAP = 25.0;
int mnu_OPTION_FIRST = 0;
int mnu_OPTION_LAST = 2;
int mnu_MENU_TIME_OUT = 300;       // 10 seconds
int mnu_CREDITS_TIME_OUT = 300;    // 10 seconds
int mnu_option = 0, mnu_prevOption = 0;
int mnu_players = 0, mnu_points = 0;
int mnu_time_out = 0;

// Sound effects
AudioSample* mnu_menu_select_wav;
AudioSample* mnu_menu_ok_wav;
AudioSample* mnu_title_wav;
SamplePlayer* mnu_menu_select_sfx;
SamplePlayer* mnu_menu_ok_sfx;
SamplePlayer* mnu_title_sfx;

// Inner menu-page state machine
#define MENU_SELECT_PLAYER 0
#define MENU_SELECT_POINTS 1
#define MENU_CREDITS       2
int mnu_page_state = MENU_SELECT_PLAYER;
int mnu_page_next_state = MENU_SELECT_PLAYER;
void Mnu_MenuSelectPlayers(void);
void Mnu_MenuSelectPoints(void);
void Mnu_MenuCredits(void);
void Mnu_MenuSelector(void);

// Module core
int Menu(void)
{
    NGN_System_DisableCallback();

    int r = 0xFFFFFFFF;

    switch (mnu_state) {

        case MNU_SCR_IDLE:
            break;

        case MNU_SCR_START:
            Mnu_Start();
            break;

        case MNU_SCR_UPDATE:
            Mnu_Update();
            break;

        case MNU_SCR_GOTO_GAME:
            Mnu_StGotoGame();
            break;

        case MNU_SCR_FADE_IN:
            Mnu_StFadeIn();
            break;

        case MNU_SCR_FADE_OUT:
            Mnu_StFadeOut();
            break;

        case MNU_SCR_EXIT:
            Mnu_CleanUp();
            r = ((mnu_points << 8) | mnu_players);
            break;

    }
    mnu_state = mnu_next_state;

    NGN_System_FrameSync();
    NGN_System_EnableCallback();

    return r;
}

// Initial game processes
bool Mnu_Start(void)
{
    Mnu_Init();

    if (!Mnu_Load()) {
        playdate->system->logToConsole("ERROR: Resources loading failed!");
        mnu_next_state = MNU_SCR_IDLE;
        return false;
    }

    Mnu_Create();

    Vfx_Cls();
    Vfx_FadeInSetup();

    mnu_next_state = MNU_SCR_FADE_IN;

    return true;
}

// Update loop
void Mnu_Update(void)
{
    Mnu_Logic();

    Mnu_Render();
}

// Pre-start setup
void Mnu_Init(void)
{
    mnu_background_img = NULL;
    mnu_players_img = NULL;
    mnu_points_img = NULL;
    mnu_credits_img = NULL;
    mnu_cursor_img = NULL;

    mnu_background_spr = NULL;
    mnu_menu_spr = NULL;
    mnu_cursor_spr = NULL;

    mnu_menu_select_wav = NULL;
    mnu_menu_ok_wav = NULL;
    mnu_title_wav = NULL;
    mnu_menu_select_sfx = NULL;
    mnu_menu_ok_sfx = NULL;
    mnu_title_sfx = NULL;

    mnu_prevOption = mnu_option = mnu_OPTION_FIRST;
    mnu_players = mnu_OPTION_FIRST;
    mnu_points = mnu_OPTION_FIRST;
    mnu_page_state = mnu_page_next_state = MENU_SELECT_PLAYER;
    mnu_time_out = 0;
}

// File loading
bool Mnu_Load(void)
{
    bool successful = true;

    mnu_background_img = NGN_Load_Bitmap("graphics/title_bg");
    if (!mnu_background_img) successful = false;

    mnu_players_img = NGN_Load_Bitmap("graphics/title_players");
    if (!mnu_players_img) successful = false;
    mnu_points_img = NGN_Load_Bitmap("graphics/title_points");
    if (!mnu_points_img) successful = false;
    mnu_credits_img = NGN_Load_Bitmap("graphics/title_credits");
    if (!mnu_credits_img) successful = false;

    mnu_cursor_img = NGN_Load_Bitmap("graphics/cursor");
    if (!mnu_cursor_img) successful = false;

    mnu_menu_select_wav = playdate->sound->sample->load("sounds/menu_select");
    if (!mnu_menu_select_wav) successful = false;
    mnu_menu_ok_wav = playdate->sound->sample->load("sounds/menu_ok");
    if (!mnu_menu_ok_wav) successful = false;
    mnu_title_wav = playdate->sound->sample->load("sounds/play_pong_voice");
    if (!mnu_title_wav) successful = false;

    if (!NGN_Sound_BgmOpen("music/menu")) successful = false;

    return successful;
}

// Scene creation
void Mnu_Create(void)
{
    mnu_background_spr = NGN_Sprite_Create(mnu_background_img, (SCR_WIDTH / 2), (SCR_HEIGHT / 2));

    mnu_menu_spr = NGN_Sprite_Create(mnu_players_img, (SCR_WIDTH / 2), (SCR_HEIGHT / 2));

    mnu_cursor_spr = NGN_Sprite_Create(mnu_cursor_img, mnu_CURSOR_X, mnu_CURSOR_Y);

    mnu_menu_select_sfx = playdate->sound->sampleplayer->newPlayer();
    playdate->sound->sampleplayer->setSample(mnu_menu_select_sfx, mnu_menu_select_wav);
    mnu_menu_ok_sfx = playdate->sound->sampleplayer->newPlayer();
    playdate->sound->sampleplayer->setSample(mnu_menu_ok_sfx, mnu_menu_ok_wav);
    mnu_title_sfx = playdate->sound->sampleplayer->newPlayer();
    playdate->sound->sampleplayer->setSample(mnu_title_sfx, mnu_title_wav);

    NGN_Sound_BgmPlay(0);
    NGN_Sound_BgmSetVolume(0.0);
}

// Menu screen logic
void Mnu_Logic(void)
{
    switch (mnu_page_state) {

        case MENU_SELECT_PLAYER:
            Mnu_MenuSelectPlayers();
            break;

        case MENU_SELECT_POINTS:
            Mnu_MenuSelectPoints();
            break;

        case MENU_CREDITS:
            Mnu_MenuCredits();
            break;

    }

    mnu_page_state = mnu_page_next_state;
}

// Graphics render
void Mnu_Render(void)
{
    playdate->sprite->drawSprites();
}

// Data cleanup before exiting
void Mnu_CleanUp(void)
{
    NGN_Sound_BgmClose();

    NGN_Sound_FreeSfx(mnu_menu_select_sfx);
    NGN_Sound_FreeSfx(mnu_menu_ok_sfx);
    NGN_Sound_FreeSfx(mnu_title_sfx);

    NGN_Sound_FreeSample(mnu_menu_select_wav);
    NGN_Sound_FreeSample(mnu_menu_ok_wav);
    NGN_Sound_FreeSample(mnu_title_wav);

    NGN_Sprite_Delete(mnu_background_spr);
    NGN_Sprite_Delete(mnu_menu_spr);
    NGN_Sprite_Delete(mnu_cursor_spr);

    playdate->sprite->removeAllSprites();

    NGN_Unload_Bitmap(mnu_background_img);
    NGN_Unload_Bitmap(mnu_players_img);
    NGN_Unload_Bitmap(mnu_points_img);
    NGN_Unload_Bitmap(mnu_credits_img);
    NGN_Unload_Bitmap(mnu_cursor_img);

    mnu_state = mnu_next_state = MNU_SCR_START;
}

// Waits for the sound effect to finish, then switches to start the game
void Mnu_StGotoGame(void)
{
    if (playdate->sound->sampleplayer->isPlaying(mnu_menu_ok_sfx)) return;

    Vfx_FadeOutSetup();

    mnu_next_state = MNU_SCR_FADE_OUT;
}

// Fade-in effect
void Mnu_StFadeIn(void)
{
    bool r = Vfx_FadeInRun();
    Mnu_Render();
    Vfx_FadeRender();

    if (r) return;

    playdate->sound->sampleplayer->play(mnu_title_sfx, 1, 1.0);

    mnu_next_state = MNU_SCR_UPDATE;
}

// Fade-out effect
void Mnu_StFadeOut(void)
{
    bool r = Vfx_FadeOutRun();
    Vfx_FadeRender();

    if (r) return;

    Vfx_Cls();

    mnu_next_state = MNU_SCR_EXIT;
}

// Selects the number of players
void Mnu_MenuSelectPlayers(void)
{
    Mnu_MenuSelector();

    if (!ngn_input.any_key.held) {
        mnu_time_out ++;
        if (mnu_time_out >= mnu_MENU_TIME_OUT) {
            playdate->sprite->setImage(mnu_menu_spr, mnu_credits_img, kBitmapUnflipped);
            playdate->sprite->setVisible(mnu_cursor_spr, false);
            mnu_time_out = 0;
            mnu_page_next_state = MENU_CREDITS;
        }
    } else {
        mnu_time_out = 0;
    }

    if (!ngn_input.button.a.press) return;

    mnu_players = mnu_option;

    mnu_option = mnu_prevOption = mnu_points;
    playdate->sprite->moveTo(mnu_cursor_spr, mnu_CURSOR_X, (mnu_CURSOR_Y + (mnu_CURSOR_GAP * mnu_option)));
    playdate->sprite->setImage(mnu_menu_spr, mnu_points_img, kBitmapUnflipped);

    playdate->sound->sampleplayer->play(mnu_menu_ok_sfx, 1, 1.0);

    mnu_page_next_state = MENU_SELECT_POINTS;
}

// Selects the number of points
void Mnu_MenuSelectPoints(void)
{
    Mnu_MenuSelector();

    if (ngn_input.button.b.press) {
        mnu_option = mnu_prevOption = mnu_players;
        playdate->sprite->moveTo(mnu_cursor_spr, mnu_CURSOR_X, (mnu_CURSOR_Y + (mnu_CURSOR_GAP * mnu_option)));
        playdate->sprite->setImage(mnu_menu_spr, mnu_players_img, kBitmapUnflipped);
        mnu_page_next_state = MENU_SELECT_PLAYER;
        return;
    }

    if (!ngn_input.button.a.press) return;

    mnu_points = mnu_option;

    playdate->sound->sampleplayer->play(mnu_menu_ok_sfx, 1, 1.0);

    mnu_next_state = MNU_SCR_GOTO_GAME;
}

// Shows the credits
void Mnu_MenuCredits(void)
{
    mnu_time_out ++;

    if (ngn_input.any_key.press) mnu_time_out = mnu_CREDITS_TIME_OUT;

    if (mnu_time_out < mnu_CREDITS_TIME_OUT) return;

    mnu_time_out = 0;
    playdate->sprite->setImage(mnu_menu_spr, mnu_players_img, kBitmapUnflipped);
    playdate->sprite->setVisible(mnu_cursor_spr, true);
    mnu_page_next_state = MENU_SELECT_PLAYER;
}

// Menu selector
void Mnu_MenuSelector(void)
{
    if (ngn_input.dpad.up.press) {
        mnu_option --;
        if (mnu_option < mnu_OPTION_FIRST) mnu_option = mnu_OPTION_FIRST;
    }

    if (ngn_input.dpad.down.press) {
        mnu_option ++;
        if (mnu_option > mnu_OPTION_LAST) mnu_option = mnu_OPTION_LAST;
    }

    if (mnu_option != mnu_prevOption) {
        playdate->sprite->moveTo(mnu_cursor_spr, mnu_CURSOR_X, (mnu_CURSOR_Y + (mnu_CURSOR_GAP * mnu_option)));
        playdate->sound->sampleplayer->play(mnu_menu_select_sfx, 1, 1.0);
    }
    mnu_prevOption = mnu_option;
}
