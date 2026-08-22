/* *****************************************************************************
*  games/playpong/src/game/game.c                                             *
*  --------------------------------------------------------------------------- *
*  Port of the original game.c - the TOP-LEVEL state machine (boot -> welcome *
*  -> menu -> pong -> back to menu). Dialect changes:                         *
*   - `uint8_t state = STATE_BOOT_UP;` / `next_state` -> plain globals        *
*     (`static` dropped, unsupported here) RENAMED to `appState`/            *
*     `appNextState` - `welcome.c`, `menu.c`, and `pong.c` each declare their *
*     OWN same-named `state`/`next_state` file-scope statics; once `static`  *
*     is dropped project-wide (this dialect has no storage-class keyword     *
*     that would keep them file-private), all four would collide as one      *
*     single-TU amalgamation. Every module in this port got its own unique   *
*     prefix for this reason - see games/playpong/README.md for the full     *
*     rename table.                                                          *
*   - `enum { STATE_IDLE, ... };` -> `#define APP_STATE_IDLE 0` etc (no       *
*     `enum` at all on this platform) - renamed from plain `STATE_*` to       *
*     `APP_STATE_*` for the same collision reason as above: `pong.c`'s own    *
*     OUTER state machine also used bare `STATE_*` names upstream, and with  *
*     macros sharing one global namespace (unlike enum members, which were   *
*     at least scoped per translation unit before amalgamation), reusing the *
*     same names for different values would silently break one module.      *
*   - `int8_t player = 0, points = 0;` -> `int appPlayer = 0, appPoints = 0;` *
*     (renamed for clarity alongside the state vars, and to keep every       *
*     module-level global in this file consistently prefixed).              *
*   - `int8_t`/`uint8_t` -> `int` throughout (no sub-word integer types on    *
*     this platform - VIRCON32_C_DIALECT.md SS2).                             *
***************************************************************************** */

// SDK
#include "pd_api.h"
// Ngine
#include "../ngine/ngine.h"
// Project
#include "game.h"
#include "defines.h"
#include "welcome.h"
#include "menu.h"
#include "pong.h"

// Top-level state machine
#define APP_STATE_IDLE    0
#define APP_STATE_BOOT_UP 1
#define APP_STATE_WELCOME 2
#define APP_STATE_MENU    3
#define APP_STATE_PONG    4
int appState = APP_STATE_BOOT_UP;
int appNextState = APP_STATE_BOOT_UP;

// Menu control
int appPlayer = 0, appPoints = 0;

// Internal functions
void StBootUp(void);
void StWelcome(void);
void StMenu(void);
void StPong(void);

// Program core
void Game(void)
{
    switch (appState) {

        case APP_STATE_IDLE:
            break;

        case APP_STATE_BOOT_UP:
            StBootUp();
            break;

        case APP_STATE_WELCOME:
            StWelcome();
            break;

        case APP_STATE_MENU:
            StMenu();
            break;

        case APP_STATE_PONG:
            StPong();
            break;

    }

    appState = appNextState;
}

// Initial startup processes
void StBootUp(void)
{
    appNextState = APP_STATE_WELCOME;
}

// Splash screens
void StWelcome(void)
{
    int r = Welcome();
    if (r < 0) return;

    appNextState = APP_STATE_MENU;
}

// Game menu
void StMenu(void)
{
    int r = Menu();
    if (r == 0xFFFFFFFF) return;

    // Number of players, from the menu option
    switch (r & 0xFF) {
        case 0:     // 1 Player (left, D-PAD)
            appPlayer = PLAYER_ID_LEFT;
            break;
        case 1:     // 1 Player (right, Crank)
            appPlayer = PLAYER_ID_RIGHT;
            break;
        case 2:     // 2 Players (versus)
            appPlayer = PLAYER_ID_NEUTRAL;
            break;
        default:
            break;
    }

    // Number of points, from the menu option
    switch ((r >> 8) & 0xFF) {
        case 0:
            appPoints = 3;
            break;
        case 1:
            appPoints = 7;
            break;
        case 2:
            appPoints = 15;
            break;
        default:
            break;
    }

    appNextState = APP_STATE_PONG;
}

// Game execution
void StPong(void)
{
    int r = Pong(appPlayer, appPoints);
    if (r < 0) return;

    appNextState = APP_STATE_MENU;
}
