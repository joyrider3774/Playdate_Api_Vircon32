/* *****************************************************************************
*  games/rubido/src/pd_helperfuncs.h                                          *
*  --------------------------------------------------------------------------- *
*  Port of the original pd_helperfuncs.h - `const char*` -> `int*`,           *
*  `unsigned int` -> `int` throughout.                                        *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef PD_HELPERFUNCS_H
    #define PD_HELPERFUNCS_H

void DrawBitmapScaledSrcRec( LCDBitmap* Bitmap, float xscale, float yscale, int dstX, int dstY, int srcX, int srcY, int srcW, int srcH );
void DrawBitmapSrcRec( LCDBitmap* Bitmap, int dstX, int dstY, int srcX, int srcY, int srcW, int srcH, LCDBitmapFlip FlipMode );
LCDFont* loadFontAtPath( int* path );
LCDBitmap* loadImageAtPath( int* path );
LCDBitmapTable* loadBitmapTableAtPath( int* path );
int logPower( int* filename, int logIntervalSeconds, int prevLogTime );

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
