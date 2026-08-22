/* *****************************************************************************
*  games/znax/src/Pd_helperfuncs.c                                            *
*  --------------------------------------------------------------------------- *
*  Port of the original Pd_helperfuncs.c. Dialect changes from upstream:      *
*   - Dropped `#include <string.h>`/`<pd_api.h>` (angle brackets)/            *
*     `"Sdl_helpertypes.h"` (unused, see cselector.h's own header comment).   *
*   - `typedef struct DrawTextColorBitmapCacheItem ...;` dropped (redundant   *
*     typedef pattern). This whole cache struct/array is now dead code (see  *
*     `drawTextColor`'s own comment below) but kept, ported, and compiling    *
*     for structural fidelity - nothing else references it.                  *
*   - `0b10101010`-style binary literals -> hex (no binary-literal syntax on  *
*     this dialect at all, confirmed since the pdxlander port).               *
*   - `const uint8_t PATTERN_WHITE[8]`/`PATTERN_BLACK[8]`/`BAYER[8][8]` ->     *
*     `int[8]`/`int[8][8]`, `const` dropped project-wide.                    *
*   - `(uint8_t)((1.f - alpha) * 64.f)` -> plain `int` cast, stripped every    *
*     float-literal `f` suffix throughout this file.                         *
*   - `(*pattern)[8 + row] |= (1 << col);` (dereference a `LCDPattern*` then   *
*     index the resulting `int[16]`) and `memcpy(*pattern, PATTERN_BLACK,     *
*     sizeof(PATTERN_BLACK));` (array-to-pointer decay of that same           *
*     dereferenced array as a call argument) needed NO changes at all - both   *
*     are exactly the "pointer-to-array dereference-then-index"/"array        *
*     expression decays when passed as a call argument" idioms already        *
*     proven safe during the playing-with-blocks port.                       *
*   - `(LCDColor) pattern` (casting a LOCAL `LCDPattern pattern;` array        *
*     variable, not a pointer, to `LCDColor`) -> `(LCDColor)&pattern[0]`       *
*     (matches games/pdxlander's/games/worm's own established LCDPattern-to-  *
*     LCDColor cast idiom - an implicit array-decay-then-cast-to-int doesn't   *
*     compile in one step here).                                              *
*                                                                              *
*  **`drawTextColor()` was substantially rewritten, not just syntax-          *
*  converted** - same root cause and same fix strategy as games/worm's own    *
*  `drawTextColor()` (see that game's README for the full original write-up): *
*  this shim's `pushContext` target doesn't support `drawText` at all (a      *
*  documented, deliberate no-op in `shim/pd_impl_context.h`), so upstream's    *
*  mask-compositing trick for colored text (render into a pushed cache        *
*  bitmap, mask it, draw the masked bitmap) silently draws nothing on this    *
*  platform. Checked every real call site in this game (grepped the whole     *
*  source tree): every one of them requests plain `kColorBlack` text EXCEPT   *
*  two spots in the high-score-name-entry screen that request                 *
*  `(LCDColor)kColorGrey` (a dithered "this row is still being typed, not     *
*  yet committed" visual cue) - the real Playdate system font this game       *
*  already uses (Roobert-10-Bold, unmodified path, see vircon_assets.c's own  *
*  header comment) bakes real black ink, so `drawTextColor` now just calls    *
*  `drawText()` directly for the common `kColorBlack` case. The grey-pattern   *
*  case is a genuine, deliberate simplification: since a single glyph atlas   *
*  can only ever have ONE baked ink color (not a per-pixel dithered pattern), *
*  and building real software glyph rendering to support arbitrary per-pixel  *
*  pattern-tinted text is a much larger undertaking than this one port         *
*  warrants, that row is drawn in plain black too - a minor, purely cosmetic  *
*  loss of the "still typing" visual distinction, not a functional one (the   *
*  row position and its text content are still completely correct). The      *
*  whole 40-item text-bitmap render cache this function used to maintain is   *
*  dropped along with it - it existed purely to amortize the (broken, on      *
*  this shim) masking trick's cost, which no longer exists to amortize; a     *
*  direct `drawText()` call is already cheap on this GPU (established         *
*  project-wide since early sessions).                                       *
***************************************************************************** */

PlaydateAPI* pd;
LCDBitmap *Buffer = NULL;

struct DrawTextColorBitmapCacheItem
{
    int[DrawTextColorBitmapCacheMaxTextSize+1] Text;
    LCDBitmap* Bitmap;
    LCDColor color;
    LCDFont* font;
};

DrawTextColorBitmapCacheItem[DrawTextColorBitmapCacheCount] DrawTextColorBitmapCache;
int DrawTextColorBitmapCacheItems = 0;
int DrawTextColorBitmapCacheMisses = 0;

LCDPattern kColorGrey = {
    // Bitmap
    0xAA,
    0x55,
    0xAA,
    0x55,
    0xAA,
    0x55,
    0xAA,
    0x55,

    // Mask
    0xFF,
    0xFF,
    0xFF,
    0xFF,
    0xFF,
    0xFF,
    0xFF,
    0xFF,
};

//START: from discord by rezich
int[8] PATTERN_WHITE = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
int[8] PATTERN_BLACK = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };

int[8][8] BAYER = {
    { 0, 32,  8, 40,  2, 34, 10, 42},
    {48, 16, 56, 24, 50, 18, 58, 26},
    {12, 44,  4, 36, 14, 46,  6, 38},
    {60, 28, 52, 20, 62, 30, 54, 22},
    { 3, 35, 11, 43,  1, 33,  9, 41},
    {51, 19, 59, 27, 49, 17, 57, 25},
    {15, 47,  7, 39, 13, 45,  5, 37},
    {63, 31, 55, 23, 61, 29, 53, 21}
};

//from discord by rezich
void pattern_set_alpha( LCDPattern* pattern, float alpha ) { // alpha goes from 0 (invisible) to 1 (fully opaque)
    int threshold = (int)((1.0 - alpha) * 64.0);
    for (int row = 0; row < 8; ++row)
        for (int col = 0; col < 8; ++col)
            if (BAYER[row][col] >= threshold)
                (*pattern)[8 + row] |=  (1 << col); // set
            else
                (*pattern)[8 + row] &= ~(1 << col); // clear
}

void pattern_set_black( LCDPattern* pattern ) { memcpy(*pattern, PATTERN_BLACK, sizeof(PATTERN_BLACK)); }
void pattern_set_white( LCDPattern* pattern ) { memcpy(*pattern, PATTERN_WHITE, sizeof(PATTERN_WHITE)); }

//END: from discord by rezich

void bitmap_set_alpha_rect( LCDBitmap* Bitmap, int rx, int ry, int rw, int rh, float alpha )
{
    if (!Bitmap)
        return;

    LCDPattern pattern;
    pattern_set_black(&pattern);
    pattern_set_alpha(&pattern, 1.0 - alpha);

    LCDBitmap* mask = pd->graphics->getBitmapMask(Bitmap);
    pd->graphics->pushContext(mask);
    pd->graphics->fillRect(rx,ry,rw,rh, (LCDColor)&pattern[0]);
    pd->graphics->popContext();
    //docs does not metion it but seems we need to free the mask returned ?
    //otherwise get 32 bytes of leaks per call to getbitmapmask
    pd->graphics->freeBitmap(mask);
}

void bitmap_set_alpha( LCDBitmap* Bitmap, float alpha )
{
    if (!Bitmap)
        return;
    int w, h;
    pd->graphics->getBitmapData(Bitmap, &w, &h, NULL, NULL, NULL);
    bitmap_set_alpha_rect(Bitmap, 0, 0, w, h, alpha);
}



float fadeAlpha = 1.0;
bool fadeUseWhite = true;
int fadeFadeType = fadeNone;
float fadeStep = 0.01;
int prevFadeType = fadeNone;

void startFade( int fadeType, bool useWhite, float step )
{
    prevFadeType = fadeType;
    fadeFadeType = fadeType;
    if (fadeFadeType == fadeIn)
    {
        fadeAlpha = 1.0;
        fadeStep = -step;
    }

    if (fadeFadeType == fadeOut)
    {
        fadeAlpha = 0.0;
        fadeStep = step;
    }
    fadeUseWhite = useWhite;
}

int handleFade( void ) {
    int ret = fadeFadeType;
    if (ret == fadeNone)
        return ret;
    LCDPattern pattern;
    if(fadeUseWhite)
        pattern_set_white(&pattern);
    else
        pattern_set_black(&pattern);

    fadeAlpha += fadeStep;

    if (fadeFadeType == fadeIn)
    {
        if (fadeAlpha < 0.0)
        {
            fadeAlpha = 0.0;
            fadeFadeType = fadeNone;
        }
    }

    if(fadeFadeType == fadeOut)
    {
        if (fadeAlpha > 1.0)
        {
            fadeAlpha = 1.0;
            fadeFadeType = fadeNone;
        }
    }
    pattern_set_alpha(&pattern, fadeAlpha);

    if(ret != fadeNone)
        pd->graphics->fillRect(0,0, LCD_COLUMNS, LCD_ROWS, (LCDColor)&pattern[0]);

    return fadeFadeType;
}

void clearDrawtextBitmapCache( void )
{
    for (int i = 0; i < DrawTextColorBitmapCacheItems; i++)
    {
        if (DrawTextColorBitmapCache[i].Bitmap)
        {
            pd->graphics->freeBitmap(DrawTextColorBitmapCache[i].Bitmap);
            DrawTextColorBitmapCache[i].font = NULL;
            DrawTextColorBitmapCache[i].Text[0] = 0;
        }
    }
    DrawTextColorBitmapCacheItems = 0;
}

void drawText( LCDFont* font, int* text, int len, PDStringEncoding encoding, int x, int y )
{
    pd->graphics->setFont(font);
    pd->graphics->drawText(text, len, encoding, x, y);
}

// see this file's own header comment for why this no longer builds a
// pushContext'd mask bitmap or maintains a render cache -
// `IgnoreBitmapContext`/`BitmapContext`/`inverted` are kept as parameters
// (every call site already passes them, and every real call site already
// passes `IgnoreBitmapContext=true`/`BitmapContext=NULL` anyway) but are no
// longer used
void drawTextColor( bool IgnoreBitmapContext, LCDBitmap* BitmapContext, LCDFont* font, int* text, int len, PDStringEncoding encoding, int x, int y, LCDColor color, bool inverted )
{
    pd->graphics->setFont(font);
    pd->graphics->drawText(text, len, encoding, x, y);
}


LCDBitmap* loadImageAtPath( int* path )
{
    int* outErr = NULL;
    LCDBitmap* img = pd->graphics->loadBitmap(path, &outErr);
    return img;
}

LCDBitmapTable* loadBitmapTableAtPath( int* path )
{
    int* outErr = NULL;
    LCDBitmapTable* table = pd->graphics->loadBitmapTable(path, &outErr);
    return table;
}

LCDFont* loadFontAtPath( int* path )
{
    int* outErr = NULL;
    LCDFont* fnt = pd->graphics->loadFont(path, &outErr);
    return fnt;
}

void DrawBitmapSrcRec( LCDBitmap* Bitmap, int dstX, int dstY, int srcX, int srcY, int srcW, int srcH, LCDBitmapFlip FlipMode )
{
    pd->graphics->setClipRect(dstX, dstY, srcW, srcH);
    pd->graphics->setDrawOffset((-srcX) + dstX, (-srcY) + dstY);
    pd->graphics->drawBitmap(Bitmap, 0, 0, FlipMode);
    pd->graphics->setDrawOffset(0, 0);
    pd->graphics->clearClipRect();
}

void DrawBitmapScaledSrcRec( LCDBitmap* Bitmap, float scalex, float scaley, int dstX, int dstY, int srcX, int srcY, int srcW, int srcH )
{
    pd->graphics->setClipRect(dstX, dstY, (int)(srcW * scalex), (int)(srcH * scaley));
    pd->graphics->setDrawOffset((int)(-srcX * scalex) + dstX, (int)(-srcY * scaley) + dstY);
    pd->graphics->drawScaledBitmap(Bitmap, 0, 0, scalex, scaley);
    pd->graphics->setDrawOffset(0, 0);
    pd->graphics->clearClipRect();
}

int logPower( int* filename, int logIntervalSeconds, int prevLogTime )
{
    int s = pd->system->getSecondsSinceEpoch(NULL);
    if(s - prevLogTime >= logIntervalSeconds)
    {
        SDFile* file = pd->file->open(filename, kFileAppend);
        if (file)
        {
            int[32] num;
            int[64] line;
            itoa(s, num, 10);
            strcpy(line, num);
            strcat(line, "\n");
            pd->file->write(file, line, strlen(line));
            pd->file->flush(file);
            pd->file->close(file);
        }
        return s;
    }
    return prevLogTime;
}

void pdDelay( int milliseconds )
{
    int start = pd->system->getCurrentTimeMilliseconds();
    while (start + milliseconds > pd->system->getCurrentTimeMilliseconds());
}

bool FileExists( int* Path, bool datapath )
{
    bool result = false;
    FileOptions mode = kFileRead;
    if (datapath)
        mode = kFileReadData;
    SDFile* File = pd->file->open(Path, mode);
    if (File)
    {
        result = true;
        pd->file->close(File);
    }

    return result;
}

void setPDPtr( PlaydateAPI* p )
{
    pd = p;
}
