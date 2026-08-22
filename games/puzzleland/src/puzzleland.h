/* *****************************************************************************
*  games/puzzleland/src/puzzleland.h                                          *
*  --------------------------------------------------------------------------- *
*  Port of the original puzzleland.h - no dialect changes needed              *
*  (`PDCallbackFunc` is already `int(void*)` on both platforms).              *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef PUZZLELAND_H
    #define PUZZLELAND_H

int mainLoop(void* ud);
void setupGame(void);
void terminateGame(void);

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
