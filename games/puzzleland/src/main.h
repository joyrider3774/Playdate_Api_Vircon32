/* *****************************************************************************
*  games/puzzleland/src/main.h                                                *
*  --------------------------------------------------------------------------- *
*  Port of the original main.h - dropped the `_WINDLL`/`__declspec` block     *
*  (dead code on this platform, matches every other port in this project).    *
*  `arg` is `int`, not `uint32_t`.                                            *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef MAIN_H
    #define MAIN_H

int eventHandler(PlaydateAPI* playdate, PDSystemEvent event, int arg);

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
