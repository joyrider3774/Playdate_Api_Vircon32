/* *****************************************************************************
*  games/puzzleland/src/main.c                                                *
*  --------------------------------------------------------------------------- *
*  Port of the original main.c. Dropped the `#ifdef _WINDLL                    *
*  __declspec(dllexport) #endif` block (dead code on this platform, matches   *
*  every other port in this project). `arg` is `int`, not `uint32_t`.         *
*  `setUpdateCallback` takes `&mainLoop` (mandatory `&function`).             *
*                                                                              *
*  `playdate->display->setOffset(...)` -> `playdate->graphics->               *
*  setDrawOffset(...)` - two DIFFERENT real Playdate APIs (`display->         *
*  setOffset` shifts the physical framebuffer's final output, `graphics->     *
*  setDrawOffset` shifts drawing coordinates), but this game only ever uses   *
*  `display->setOffset` once, for exactly the same purpose `graphics->        *
*  setDrawOffset` already achieves: centering this game's 320-wide logical    *
*  play area on the 400-wide Playdate screen. `display->setOffset` is a       *
*  documented no-op on this shim (no real hardware-level framebuffer          *
*  panning exists on Vircon32), while `graphics->setDrawOffset` is real and   *
*  working - substituting the one that actually works achieves upstream's    *
*  own visible intent instead of silently rendering flush against the left   *
*  edge of the screen. Same substitution as games/rubido's own main.c.        *
***************************************************************************** */

int eventHandler(PlaydateAPI* playdate, PDSystemEvent event, int arg)
{
    if (event == kEventInit)
    {
        setPDPtr(playdate);

        // bake-time asset bridge (NOT part of upstream) - must run before
        // setupGame()'s loadBitmap/loadFont/sample->load calls, see
        // src/vircon_assets.c's own header comment
        registerPuzzlelandAssets();

        playdate->display->setRefreshRate(FRAMERATE);
        playdate->graphics->setDrawOffset((LCD_COLUMNS - WINDOW_WIDTH) >> 1, 0);
        playdate->system->setUpdateCallback(&mainLoop, NULL);
        setupGame();
    }

    if (event == kEventTerminate)
    {
        terminateGame();
    }

    return 0;
}
