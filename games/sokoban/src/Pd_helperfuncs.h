/* *****************************************************************************
*  games/sokoban/src/Pd_helperfuncs.h                                         *
*  --------------------------------------------------------------------------- *
*  Port of the original Pd_helperfuncs.h, trimmed to what this port actually   *
*  uses (grepped the whole real upstream source tree to confirm every dropped  *
*  item below is genuinely dead code, not something this port's own cuts       *
*  orphaned): the `samplepixel`/`setpixel`/`clearpixel`/`drawpixel` macros     *
*  (ternary-bodied - fails at the `#define` site itself on this dialect, same  *
*  finding as games/znax, and confirmed unused by upstream itself anyway),     *
*  the `LCDPattern`/fade helpers (`pattern_set_*`/`bitmap_set_alpha*`/         *
*  `handleFade`/`startFade`/`kColorGrey`, never called anywhere in this game),  *
*  `DrawBitmapSrcRec`/`DrawBitmapScaledSrcRec` (their one real call site,       *
*  CWorldPart.c's sprite-strip crop, was rewritten to a real bitmap-table fix   *
*  instead - see CWorldPart.c's own header comment for why the crop trick      *
*  doesn't work on this shim at all), and `logPower`/`pdDelay` (battery-       *
*  logging/busy-wait helpers, never called). `drawTextColor()` itself is ALSO   *
*  never called anywhere in this game (grepped) but is kept, simplified, for   *
*  structural fidelity matching every other port in this project.            *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef PD_HELPERFUNCS_H
    #define PD_HELPERFUNCS_H

extern PlaydateAPI* pd;
void drawText( LCDFont* font, int* text, int len, PDStringEncoding encoding, int x, int y );
void drawTextColor( bool IgnoreBitmapContext, LCDBitmap* BitmapContext, LCDFont* font, int* text, int len, PDStringEncoding encoding, int x, int y, LCDColor color, bool inverted );
LCDFont* loadFontAtPath( int* path );
LCDBitmap* loadImageAtPath( int* path );
LCDBitmapTable* loadBitmapTableAtPath( int* path );
bool FileExists( int* Path, bool datapath );
void setPDPtr( PlaydateAPI* p );

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
