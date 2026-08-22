/* *****************************************************************************
*  games/puzzleland/src/pd_helperfuncs.h                                      *
*  --------------------------------------------------------------------------- *
*  Port of the original pd_helperfuncs.h - `const char*` -> `int*`.            *
*  `DrawBitmapScaledSrcRec` was DROPPED: confirmed by grep across upstream's   *
*  whole src tree that it's declared but never actually called anywhere       *
*  (dead code upstream, same "declared but unused" class as bunnymark's own    *
*  `terminate()` finding) - and this dialect requires every declared          *
*  function be fully DEFINED somewhere in the one translation unit regardless *
*  of whether it's called, so keeping a genuinely-dead prototype around would *
*  cost a whole unused function body for nothing. `DrawBitmapSrcRec` (used    *
*  once, for CPlayer/CFairy sprite-strip cropping in the ORIGINAL upstream    *
*  source) is likewise not needed here - both were converted to real          *
*  LCDBitmapTables instead, see cplayer.c/cfairy.c's own header comments.     *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef PD_HELPERFUNCS_H
    #define PD_HELPERFUNCS_H

LCDFont* loadFontAtPath( int* path );
LCDBitmap* loadImageAtPath( int* path );
LCDBitmapTable* loadBitmapTableAtPath( int* path );
int logPower( int* filename, int logIntervalSeconds, int prevLogTimeIn );

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
