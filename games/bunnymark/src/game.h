/* *****************************************************************************
*  games/bunnymark/src/game.h                                                 *
*  --------------------------------------------------------------------------- *
*  Port of the original game.h. Dropped `#include <stdio.h>` (unused -       *
*  Vircon32 has no stdio.h at all). Dropped the `terminate(void)` prototype   *
*  - upstream declares it but never defines it anywhere (its one call site   *
*  in main.c is commented out) - real C tolerates a declared-but-undefined   *
*  function as long as nothing actually calls it (resolved at LINK time,     *
*  never reached); this dialect has no linker and rejects an undefined       *
*  function outright at compile time even if unused ("function 'terminate'   *
*  has been declared but not fully defined"). Added a prototype for          *
*  `registerBunnymarkAssets` (NOT part of upstream - see                     *
*  src/vircon_assets.c's own header comment) instead.                        *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef GAME_H
    #define GAME_H

    #include "pd_api.h"

int update( void* ud );
void setPDPtr( PlaydateAPI* p );
void setupGame( void );
void registerBunnymarkAssets( void );

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
