/* *****************************************************************************
*  games/playpong/src/ngine/ngn_system.c                                      *
*  --------------------------------------------------------------------------- *
*  Port of the original ngn_system.c. Dialect changes:                        *
*   - `static` dropped from every global/helper (unsupported on this          *
*     platform) - `ngn_update_function`, `callback_enabled`, `events_enabled`,*
*     `Setup`, `Update` don't collide with anything else in this port (every  *
*     other module's own same-named privates were prefixed, see              *
*     games/playpong/README.md), so no renaming was needed here.             *
*   - `#if defined (ENABLE_DEBUG_FRAME_COUNTER)` -> `#ifdef                   *
*     ENABLE_DEBUG_FRAME_COUNTER` - this dialect has no `#if`/`#elif` at all, *
*     only `#ifdef`/`#ifndef` (VIRCON32_C_DIALECT.md SS8). The flag itself     *
*     stays commented out below, matching upstream's own default (off).      *
*   - Dropped the unused `#include "../game/game.h"` - nothing in this file   *
*     actually calls `Game()` (the update function is wired externally via   *
*     `NGN_System_SetUpdateFunction`, from `src/main.c`), and every header in *
*     this amalgamation build is already visible by the time any .c file is  *
*     included (see games/playpong/main.c's include order), so it added      *
*     nothing but a forward-ordering risk.                                   *
*   - `int Update(void* upd)` needed no signature change - already matches   *
*     this shim's own `PDCallbackFunc` (`int(void*)`).                       *
*   - `NGN_System_CallbackFunction`'s `uint32_t arg` -> `int arg`.            *
***************************************************************************** */

// Ngine
#include "ngn_system.h"
#include "ngn_settings.h"
#include "ngn_input.h"
#include "ngn_sound.h"

// Debug options (matches upstream default: off)
//#define ENABLE_DEBUG_FRAME_COUNTER

// The project's own update function
NGN_System_UpdFnc* ngn_update_function = NULL;

// Core execution control variables
bool callback_enabled;
bool events_enabled;

// Internal functions
void Setup(void);
int Update(void* upd);

// Program core
void NGN_System_CallbackFunction(PlaydateAPI* pd_api, PDSystemEvent event, int arg)
{
    // Priority for the init event
    if (event == kEventInit) {
        playdate = pd_api;
        pd_api->display->setRefreshRate(GAME_FRAME_RATE);
        pd_api->system->setUpdateCallback(&Update, NULL);
        Setup();
        return;
    } else if (kEventTerminate) {       // NOTE: real upstream bug, ported
        // faithfully (missing "event ==" - see README) - harmless, this
        // branch always returns early for every non-init event, and no
        // other event is ever actually handled below anyway.
        return;
    }

    if (!events_enabled) return;

    switch (event) {
        default:
            break;
    }
}

// Sets the project's update function
void NGN_System_SetUpdateFunction(NGN_System_UpdFnc* f)
{
    ngn_update_function = f;
}

// Computes the frame's delta time; if lower than desired, waits
void NGN_System_FrameSync()
{
    #ifdef ENABLE_DEBUG_FRAME_COUNTER
        playdate->system->drawFPS(8, 8);
    #endif

    while (playdate->system->getElapsedTime() < FRAME_DELTA_TIME);
    playdate->system->resetElapsedTime();
}

// Initial program setup
void Setup(void)
{
    int seconds = playdate->system->getSecondsSinceEpoch(NULL);
    srand(seconds);

    NGN_System_EnableCallback();
    NGN_System_EnableEvents();

    NGN_Input_Reset();

    NGN_Sound_Init();

    playdate->system->resetElapsedTime();
}

// Callback update function
int Update(void* upd)
{
    if (!callback_enabled) return 0x00;

    NGN_Input_Update();

    if (ngn_update_function) ngn_update_function();

    return 0x01;
}

// Enables the callback
void NGN_System_EnableCallback(void) {
    callback_enabled = true;
}
// Disables the callback
void NGN_System_DisableCallback(void) {
    callback_enabled = false;
}
// Returns the current callback state
bool NGN_System_GetCallbackState(void) {
    return callback_enabled;
}

// Enables events
void NGN_System_EnableEvents(void) {
    events_enabled = true;
}
// Disables events
void NGN_System_DisableEvents(void) {
    events_enabled = false;
}
// Returns the current events state
bool NGN_System_GetEventsState(void) {
    return events_enabled;
}
