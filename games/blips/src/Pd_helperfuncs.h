/* *****************************************************************************
*  games/blips/src/Pd_helperfuncs.h                                           *
*  --------------------------------------------------------------------------- *
*  Port of the original Pd_helperfuncs.h, cut down hard - grepped every real   *
*  call site across the whole game first (matching this project's own          *
*  established methodology, see games/sokoban's/games/znax's own              *
*  Pd_helperfuncs.h header comments): `drawTextColor`/`clearDrawtextBitmapCache`*
*  (the DrawTextColorBitmapCache masking trick - NEVER called anywhere in      *
*  this game, confirmed dead code in the ORIGINAL upstream source, not just    *
*  broken on this shim - same finding as games/sokoban's own                  *
*  `drawTextColor`), `startFade`/`handleFade`/`pattern_set_*`/                *
*  `bitmap_set_alpha*` (a checkerboard-dither fade effect - also never         *
*  called), `DrawBitmapSrcRec`/`DrawBitmapScaledSrcRec` (the runtime sprite-   *
*  strip crop trick - CALLED, but only from `CWorldPart.c`, and doesn't work   *
*  on this shim's `drawBitmap` for a ROM-texture bitmap anyway - fixed by      *
*  converting the affected images to real `LCDBitmapTable`s instead, see       *
*  `CWorldPart.c`'s own header comment, matching games/rubido's `peg.png`/     *
*  games/sokoban's `player.png`/`box.png`), and `logPower`/`pdDelay`/          *
*  `FileExists` (battery-logging / busy-wait / the editor's file-existence-    *
*  probing chain - none reachable without the level editor's filesystem        *
*  features, see Common.h's own header comment) are all gone. `kColorGrey`'s   *
*  two `0b`-prefixed binary-literal arrays (a checkerboard pattern, only ever   *
*  used by the dropped fade code) are dropped too - `0b`-prefixed binary       *
*  literals aren't supported by this dialect at all anyway (confirmed since    *
*  the pdxlander port - "bad floating point literal"). `loadBitmapTableAtPath` *
*  IS kept - `GameFuncs.c`'s `LoadGraphics()` genuinely calls it once per       *
*  animated sprite-strip table at startup; only the ORIGINAL per-frame         *
*  runtime crop (`DrawBitmapSrcRec`) is gone.                                 *
***************************************************************************** */

#ifndef PD_HELPERFUNCS_H
#define PD_HELPERFUNCS_H

extern PlaydateAPI* pd;

void drawText( LCDFont* fontIn, int* text, int len, int encoding, int x, int y );
LCDFont* loadFontAtPath( int* path );
LCDBitmap* loadImageAtPath( int* path );
LCDBitmapTable* loadBitmapTableAtPath( int* path );
void setPDPtr( PlaydateAPI* p );

#endif
