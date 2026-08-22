/* *****************************************************************************
*  games/playing-with-blocks/src/global.h                                      *
*  --------------------------------------------------------------------------- *
*  Direct (near-unmodified) port of the original Playing With Blocks           *
*  src/global.h. FPS/pd/the GFX-SND-SPR-SYS subsystem shortcut macros are all   *
*  identical in spirit to upstream - only difference is upstream's FPS was a   *
*  plain int used with playdate->display->setRefreshRate(FPS), which this      *
*  shim's setRefreshRate also takes as a plain int, so no change was needed    *
*  here at all.                                                                *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef GLOBAL_H
    #define GLOBAL_H

    #include "pd_api.h"

    #define FPS 50

    extern PlaydateAPI* pd;

    #define GFX pd->graphics
    #define SND pd->sound
    #define SPR pd->sprite
    #define SYS pd->system
// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
