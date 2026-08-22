/* *****************************************************************************
*  games/worm/src/main.c                                                      *
*  --------------------------------------------------------------------------- *
*  Port of the original main.c. Dropped the `#ifdef _WINDLL                    *
*  __declspec(dllexport) #endif` block (dead code on this platform, matches    *
*  every other port in this project). `arg` is `int` not `uint32_t`.          *
*  `setUpdateCallback` takes `&mainLoop` (mandatory `&function`).             *
***************************************************************************** */

int eventHandler( PlaydateAPI* playdate, PDSystemEvent event, int arg )
{
    if( event == kEventInit )
    {
        setPDPtr( playdate );
        playdate->system->logToConsole( "app.uuid=9eb248b6b44f4d6481fe3058080cbf7a" );

        // bake-time asset bridge (NOT part of upstream) - must run before
        // setupGame()'s loadFont call, see src/vircon_assets.c's own
        // header comment
        registerWormAssets();

        playdate->display->setRefreshRate( FPS );
        //original graphcis were 8x8 for a screen resolution of 128x64 (arduboy) i scaled the graphics by 3
        //so we have some space left and can use a drawoffset to center everything on the screen
        playdate->graphics->setDrawOffset( ( 400 - ScreenWidth ) >> 1, ( 240 - ScreenHeight ) >> 1 );
        playdate->system->setUpdateCallback( &mainLoop, NULL );
        setupGame();
    }

    if( event == kEventTerminate )
    {
        terminateGame();
    }

    return 0;
}
