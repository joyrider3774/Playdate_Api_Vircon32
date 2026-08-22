/* *****************************************************************************
*  games/bunnymark/src/main.c                                                 *
*  --------------------------------------------------------------------------- *
*  Port of the original main.c. Dropped `#include <stdio.h>`/`<stdlib.h>`     *
*  (unused, Vircon32 has neither) and the `#ifdef _WINDLL                     *
*  __declspec(dllexport) #endif` block (dead code on this platform, matches   *
*  every other port in this project - e.g. games/bullethell/src/main.c).      *
*  `arg` is `int` not `uint32_t` (no unsigned types in this dialect, matches  *
*  this shim's own eventHandler prototype in pd_api.h). `setUpdateCallback`   *
*  takes `&update` (mandatory `&function`, not a bare function name, for      *
*  every callback registration on this platform).                            *
*                                                                              *
*  `playdate->display->setRefreshRate(0)` needed NO change at all - real      *
*  Playdate's own documented contract for a 0 refresh rate is "run as fast    *
*  as possible", and this shim's own setRefreshRate (see CLAUDE.md's          *
*  "setRefreshRate is now really enforced" entry) implements exactly that     *
*  same contract - which is exactly what an FPS-benchmark game like           *
*  Bunnymark actually wants.                                                  *
***************************************************************************** */

int eventHandler( PlaydateAPI* playdate, PDSystemEvent event, int arg )
{
    if( event == kEventInit )
    {
        setPDPtr( playdate );

        // bake-time asset bridge (NOT part of upstream) - must run before
        // setupGame()'s loadBitmap/loadFont calls, see
        // src/vircon_assets.c's own header comment
        registerBunnymarkAssets();

        playdate->display->setRefreshRate( 0 );
        playdate->system->setUpdateCallback( &update, NULL );
        setupGame();
    }
    if( event == kEventTerminate )
    {
        //terminate();
    }

    return 0;
}
