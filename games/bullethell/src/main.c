#include "pd_api.h"

#include "game.h"

// Ported for the Vircon32 dialect: `#ifdef _WINDLL`/`__declspec(dllexport)`
// dropped (Windows-DLL-export ABI concept, irrelevant on this platform -
// _WINDLL is never defined here anyway, so this was dead code); no
// stdint.h (`uint32_t arg` -> `int arg`); `game_update` needs an explicit
// `&game_update` (no bare function name) for setUpdateCallback, this
// dialect's own established idiom.
int eventHandler( PlaydateAPI* playdate, PDSystemEvent event, int arg )
{
    if( event == kEventInit )
    {
        registerBullethellAssets(); // must run before game_init()'s loadFont() call - see vircon_assets.c
        game_init( playdate );
        playdate->display->setRefreshRate( 30.0 );
        playdate->system->setUpdateCallback( &game_update, NULL );
    }

    return 0;
}
