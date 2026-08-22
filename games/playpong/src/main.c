/* *****************************************************************************
*  games/playpong/src/main.c                                                  *
*  --------------------------------------------------------------------------- *
*  Port of the original main.c. Dropped the `#ifdef _WINDLL __declspec(       *
*  dllexport) #endif` block (dead code on this platform, matches every other  *
*  port in this project). `arg` is `int` not `uint32_t` (no unsigned types in  *
*  this dialect, matches this shim's own eventHandler prototype in pd_api.h). *
*                                                                              *
*  Not part of upstream, added for this port: one call to                     *
*  `registerPlayPongAssets()` (src/vircon_assets.c) BEFORE                    *
*  `NGN_System_CallbackFunction` ever runs any game code - see that file's    *
*  own header comment for why this build-time asset-registration bridge      *
*  exists at all on this platform. Placed first so every subsequent          *
*  `NGN_Load_Bitmap`/`sample->load`/`NGN_Sound_BgmOpen` call (which all       *
*  happen no earlier than `kEventInit`'s own `Setup()` -> first `Update()`    *
*  -> `Game()` -> ... -> a screen's own `Load()`) already sees a populated    *
*  asset table.                                                              *
***************************************************************************** */

// SDK
#include "pd_api.h"
// N'gine library
#include "ngine/ngine.h"
// Project
#include "game/game.h"

// Main event handler
int eventHandler(PlaydateAPI* pd_api, PDSystemEvent event, int arg)
{
    // NOT part of upstream - see this file's own header comment
    if (event == kEventInit) registerPlayPongAssets();

    // Program core
    NGN_System_CallbackFunction(pd_api, event, arg);

    // Sets the project's update function to run (only once, at startup)
    if (event == kEventInit) NGN_System_SetUpdateFunction(&Game);

    return 0x00;
}
