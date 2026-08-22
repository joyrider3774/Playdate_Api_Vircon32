/* *****************************************************************************
*  games/playing-with-blocks/src/main.c                                       *
*  --------------------------------------------------------------------------- *
*  Port of the original src/main.c. Dropped the `#ifdef _WINDLL                *
*  __declspec(dllexport) #endif` (dead code on this platform, matches every    *
*  other port in this project - e.g. games/bullethell/src/main.c). `arg` is    *
*  `int` not `uint32_t`, matching this shim's own eventHandler prototype in    *
*  pd_api.h (uint32_t doesn't exist in this dialect - no unsigned types at     *
*  all).                                                                       *
***************************************************************************** */

int eventHandler( PlaydateAPI* playdate, PDSystemEvent event, int arg )
{
    if( event == kEventInit )
    {
        gameInit( playdate );
    }

    return 0;
}
