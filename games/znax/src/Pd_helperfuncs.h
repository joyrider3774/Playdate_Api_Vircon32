/* *****************************************************************************
*  games/znax/src/Pd_helperfuncs.h                                            *
*  --------------------------------------------------------------------------- *
*  Port of the original Pd_helperfuncs.h. Dialect changes from upstream:      *
*   - `enum eFadeType {...}; typedef enum eFadeType eFadeType;}` -> plain      *
*     `#define` int constants - no `enum` keyword at all on this dialect      *
*     (confirmed by probe during the playing-with-blocks port, even a         *
*     TAGGED enum fails).                                                     *
*   - `const char*` -> `int*`, `size_t` -> `int`, `unsigned int` -> `int`      *
*     throughout.                                                            *
*   - `long int DrawTextColorBitmapCacheMisses;` -> `int` (no `long` on this   *
*     platform) - now genuinely unused (see Pd_helperfuncs.c's own header     *
*     comment for why `drawTextColor`'s whole caching layer was dropped),    *
*     kept declared for structural fidelity, always 0.                       *
*   - `(uint8_t)(7 - ((x) % 8))`-style macros (`samplepixel`/`setpixel`/       *
*     `clearpixel`/`drawpixel`) -> dropped ENTIRELY, not just the `uint8_t`    *
*     cast: `samplepixel`/`drawpixel`'s bodies use the ternary operator,      *
*     which this dialect rejects outright at the macro DEFINITION site (a     *
*     real compile error, "character '?' is not a valid identifier start" -   *
*     apparently tokenized eagerly regardless of whether the macro is ever    *
*     actually invoked) - confirmed unused anywhere in this game's actual     *
*     source (grepped the whole tree), so dropping them outright (rather      *
*     than rewriting the ternary to if/else, which a macro body can't do      *
*     anyway) is both safe and necessary.                                    *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef PD_HELPERFUNCS_H
    #define PD_HELPERFUNCS_H

    #ifndef DrawTextColorBitmapCacheCount
    #define DrawTextColorBitmapCacheCount 40
    #endif

    #ifndef DrawTextColorBitmapCacheMaxTextSize
    #define DrawTextColorBitmapCacheMaxTextSize 850
    #endif

    #define fadeNone 0
    #define fadeIn 1
    #define fadeOut 2

extern int prevFadeType;

int handleFade( void );
void startFade( int fadeType, bool useWhite, float step );

void pattern_set_black( LCDPattern* pattern );
void pattern_set_white( LCDPattern* pattern );
void pattern_set_alpha( LCDPattern* pattern, float alpha );
void bitmap_set_alpha( LCDBitmap* Bitmap, float alpha );
void bitmap_set_alpha_rect( LCDBitmap* Bitmap, int rx, int ry, int rw, int rh, float alpha );

extern LCDPattern kColorGrey;
extern PlaydateAPI* pd;
extern int DrawTextColorBitmapCacheMisses;
void drawText( LCDFont* font, int* text, int len, PDStringEncoding encoding, int x, int y );
void drawTextColor( bool IgnoreBitmapContext, LCDBitmap* BitmapContext, LCDFont* font, int* text, int len, PDStringEncoding encoding, int x, int y, LCDColor color, bool inverted );
void DrawBitmapScaledSrcRec( LCDBitmap* Bitmap, float scalex, float scaley, int dstX, int dstY, int srcX, int srcY, int srcW, int srcH );
void DrawBitmapSrcRec( LCDBitmap* Bitmap, int dstX, int dstY, int srcX, int srcY, int srcW, int srcH, LCDBitmapFlip FlipMode );
void clearDrawtextBitmapCache( void );
LCDFont* loadFontAtPath( int* path );
LCDBitmap* loadImageAtPath( int* path );
LCDBitmapTable* loadBitmapTableAtPath( int* path );
int logPower( int* filename, int logIntervalSeconds, int prevLogTime );
void pdDelay( int milliseconds );
bool FileExists( int* Path, bool datapath );
void setPDPtr( PlaydateAPI* p );

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
