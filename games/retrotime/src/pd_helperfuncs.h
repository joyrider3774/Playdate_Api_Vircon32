/* *****************************************************************************
*  games/retrotime/src/pd_helperfuncs.h                                       *
*  --------------------------------------------------------------------------- *
*  Trimmed port of the original pd_helperfuncs.h, matching the simplified      *
*  pattern already established by games/sokoban and games/rubido's own         *
*  Pd_helperfuncs.h: `drawTextColor()` becomes a plain `drawText()` (this      *
*  shim's `pushContext` target has never supported `drawText`, and a           *
*  registered custom font always draws its own baked ink color regardless of   *
*  the requested draw mode/color anyway - see CFont.c's own header comment     *
*  for how this game's white-on-black HUD text was actually handled).         *
*  `DrawBitmapSrcRec`/`DrawBitmapScaledSrcRec`/the bitmap-mask text-cache      *
*  system are dropped entirely - see CImage.c/CSprites.c's own header          *
*  comments for the real replacement (a `LCDBitmapTable` + frame-index         *
*  design, matching the real, already-shipped `retrotime_vircon32` sibling's   *
*  own `CImage`/`CSprites` redesign, not this shim's SrcRect-cropping trap).   *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef PD_HELPERFUNCS_H
    #define PD_HELPERFUNCS_H

extern PlaydateAPI* pd;
void drawText( LCDFont* font, int* text, int len, int x, int y );
LCDFont* loadFontAtPath( int* path );
LCDBitmap* loadImageAtPath( int* path );
LCDBitmapTable* loadBitmapTableAtPath( int* path );
void setPDPtr( PlaydateAPI* p );

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
