/* *****************************************************************************
*  games/znax/src/main.c                                                      *
*  --------------------------------------------------------------------------- *
*  Port of the original main.c. Dropped the `#ifdef _WINDLL                    *
*  __declspec(dllexport) #endif` block (dead code on this platform, matches    *
*  every other port in this project). `arg` is `int` not `uint32_t`.          *
*  `setUpdateCallback` takes `&mainLoop` (mandatory `&function`). The bake-    *
*  time asset bridge (`registerZnaxAssets()`, NOT part of upstream) is called  *
*  from inside `setupGame()` itself (src/znax.c) rather than here, since       *
*  that's the earliest point any asset is actually loaded.                    *
***************************************************************************** */

int eventHandler( PlaydateAPI* playdate, PDSystemEvent event, int arg )
{
    if ( event == kEventInit )
    {
        setPDPtr( playdate );
        setupGame();
        playdate->display->setRefreshRate( FPS );
        playdate->system->setUpdateCallback( &mainLoop, NULL );
    }

    if ( event == kEventTerminate )
    {
        terminateGame();
    }

    return 0;
}
