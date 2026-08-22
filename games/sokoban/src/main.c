/* *****************************************************************************
*  games/sokoban/src/main.c                                                   *
*  --------------------------------------------------------------------------- *
*  Port of the original Main.c. Dropped the `#ifdef _WINDLL                    *
*  __declspec(dllexport) #endif` block (dead code on this platform, matches    *
*  every other port in this project). `arg` is `int` not `uint32_t`.          *
*  `setUpdateCallback` takes `&mainLoop` (mandatory `&function`).             *
***************************************************************************** */

int eventHandler(PlaydateAPI* playdate, PDSystemEvent event, int arg)
{

    if ( event == kEventInit )
    {
        setPDPtr(playdate);
        playdate->display->setRefreshRate(FPS);
        playdate->system->setUpdateCallback(&mainLoop, NULL);
        setupGame();
    }

    if (event == kEventPause)
    {
        paused = true;
    }

    if (event == kEventResume)
    {
        paused = false;
    }

    if (event == kEventTerminate)
    {
        terminateGame();
    }

    return 0;
}
