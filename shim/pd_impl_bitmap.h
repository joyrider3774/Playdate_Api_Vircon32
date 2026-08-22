/* *****************************************************************************
*  Playdate_Api_Vircon32: "shim/pd_impl_bitmap.h"                              *
*  --------------------------------------------------------------------------- *
*  Real implementation of the ROM-backed half of playdate_graphics's bitmap    *
*  API: drawBitmap/tileBitmap/drawScaledBitmap/drawRotatedBitmap/loadBitmap/   *
*  loadBitmapTable/getTableBitmap/copyBitmap/freeBitmap. Modeled directly on   *
*  the "Texture" pattern from C:\github\sokoban_vircon32\src\Texture.h (a     *
*  real, shipped Vircon32 game) - LCDBitmap wraps (textureID, regionID,        *
*  width, height); drawing is select_texture+select_region+draw_region_*.      *
*                                                                              *
*  THE CENTRAL ARCHITECTURE MISMATCH THIS WORKS AROUND: real loadBitmap(path)  *
*  is a RUNTIME operation with a dynamic path string. Vircon32 has no runtime  *
*  file loading of images at all - every texture must be baked into the ROM   *
*  at BUILD time (png2vircon + a `<texture>` entry in the rom-definition XML,  *
*  in declaration order = texture ID) and referenced by a fixed integer ID.    *
*  The bridge: `pd_impl_gfx_registerBitmap()` / `_registerBitmapTable()` -     *
*  NOT part of the real PlaydateAPI - which a game must call once at startup   *
*  for each asset it will `loadBitmap()` by path, giving the (textureID,      *
*  region bounds) that asset was baked into at build time. loadBitmap() then  *
*  becomes a lookup into that table instead of a real dynamic load. This is   *
*  an honest architectural adaptation, not a temporary stub - there is no     *
*  way to make loadBitmap() truly dynamic on this hardware.                   *
*                                                                              *
*  NOT implemented (a genuinely separate, larger problem - see CLAUDE.md's    *
*  getFrame/framebuffer-batching entry, same root cause): `newBitmap()`       *
*  returns a valid-looking LCDBitmap (correct width/height) but with a        *
*  sentinel textureID (-2) meaning "not GPU-drawable" - Vircon32 has no       *
*  opcode to create/upload a texture at runtime, so a bitmap with no backing  *
*  ROM asset can only ever be drawn via the same slow per-pixel replay        *
*  technique flagged there, not attempted in this pass. drawBitmap/etc. on    *
*  such a bitmap safely no-op rather than misbehaving. getBitmapData,         *
*  pushContext/popContext, setBitmapMask, setColorToPattern, and              *
*  makeFontFromData all need that same writable-pixel-buffer foundation and   *
*  are equally out of scope here.                                            *
***************************************************************************** */

// *****************************************************************************
    #ifndef PD_IMPL_BITMAP_H
    #define PD_IMPL_BITMAP_H

    #include "../include/pd_api.h"
    #include "video.h"
    #include "misc.h"
    #include "string.h"
    #include "math.h"
// *****************************************************************************


// also defined in pd_impl.h (including the real setDrawOffset() state -
// see that file's comment) - guarded so this file works whether or not
// pd_impl.h happens to be included first in a given translation unit
#ifndef PD_SCREEN_OFFSET_X
int g_pd_drawOffsetX = 0;
int g_pd_drawOffsetY = 0;

#define PD_SCREEN_OFFSET_X (((screen_width  - LCD_COLUMNS) / 2) + g_pd_drawOffsetX)
#define PD_SCREEN_OFFSET_Y (((screen_height - LCD_ROWS) / 2) + g_pd_drawOffsetY)
#endif

#define PD_BITMAP_NO_TEXTURE -2 // sentinel: valid LCDBitmap, no backing ROM asset (see file header)

struct LCDBitmap
{
    int textureID; // PD_BITMAP_NO_TEXTURE if this is a pixel-buffer bitmap (see below)
    int regionID;
    int width;
    int height;

    // absolute texture-space coordinates of this region's own top-left
    // corner, i.e. exactly what was passed as (minX,minY) to
    // registerBitmap()/registerBitmapTable() (0 for frame 0 of a strip, but
    // frameWidth*col/frameHeight*row for any later frame, or wherever a
    // shared atlas placed it). Meaningless/unused for a pixel-buffer bitmap
    // (textureID == PD_BITMAP_NO_TEXTURE) - drawRotatedBitmap already
    // returns early for those, since GPU rotozoom drawing only applies to
    // ROM-texture regions. See pd_impl_gfx_drawRotatedBitmap's own comment
    // for exactly why this is needed: GPU_RegionHotSpotX/Y (video.h's
    // set_region_hotspot) is an ABSOLUTE texture coordinate in the SAME
    // space as MinX/MaxX, not a 0-based offset within the region - a real
    // bug found and fixed this session (see CLAUDE.md) computed the
    // rotation hotspot as `width*centerx` alone, which only happened to be
    // correct for a region whose own minX/minY is 0.
    int minX;
    int minY;

    // pixel-buffer bitmap support (pd_impl_context.h's pushContext/popContext,
    // added session 5): NULL/0 for a ROM-texture bitmap. When non-NULL, this
    // is a real writable 1bpp buffer (same convention as
    // pd_impl_framebuffer.h: bit 1 = white, bit 0 = black, MSB-first),
    // `rowWords` words per row (ceil(width/8)). newBitmap() allocates one;
    // loadBitmap()/copyBitmap() of a ROM-texture bitmap leave this NULL.
    int* pixels;
    int rowWords;

    // alpha mask (session 6): another pixel-buffer LCDBitmap of the SAME
    // width/height, whose bits mark visible (1) vs transparent (0) pixels of
    // THIS bitmap when drawn. NULL = fully opaque (draw every pixel), the
    // original behavior. Only meaningful when THIS bitmap also has real
    // pixels - see setBitmapMask.
    LCDBitmap* mask;
};

struct LCDBitmapTable
{
    int textureID;      // PD_BITMAP_NO_TEXTURE if this is a dynamic table (newBitmapTable)
    int firstRegionID;
    int count;
    int width;
    int height;

    // absolute texture-space top-left of FRAME 0 plus the grid's column
    // count - needed so getTableBitmap() can derive each individual
    // frame's own (minX,minY) for LCDBitmap.minX/minY (see that struct's
    // comment, and pd_impl_gfx_drawRotatedBitmap's fix this session).
    // Unused (0) for a dynamic (newBitmapTable) table - each frame there is
    // an independent pixel-buffer bitmap, not a region in a shared grid.
    int minX;
    int minY;
    int columns;

    // dynamic table support (session 6): non-NULL only for a newBitmapTable()
    // result - an array of `count` independently owned pixel-buffer
    // LCDBitmap*, one per frame, each writable via pushContext like any
    // other newBitmap() result. NULL for a ROM-texture (registerBitmapTable)
    // table, which addresses frames by region ID instead.
    LCDBitmap** frames;

    // real bug, found via a user report of a crash after a few minutes of
    // idle gameplay with a real game (waternet), root-caused via the
    // -g program/-g v32 debug-symbol technique (VIRCON32_C_DIALECT.md
    // §17.4) against a captured "INVALID MEMORY WRITE" crash report - the
    // faulting instruction's IP mapped exactly to this file's
    // pd_impl_gfx_getTableBitmap(), and the crash's Immediate Value
    // (0xFFFFFFFF) matched malloc() having failed and returned this
    // dialect's error sentinel, written through unchecked.
    //
    // Root cause: for a STATIC (ROM-texture, `frames == NULL`) table,
    // getTableBitmap() used to malloc() a BRAND NEW LCDBitmap wrapper on
    // EVERY SINGLE CALL and hand it to the caller - but the real Playdate
    // API's contract (confirmed against Playdate_Api_SDL2's own
    // getTableBitmap, which just returns `table->bitmaps[idx]` - a
    // pointer the TABLE owns, not a fresh allocation) never requires the
    // caller to free what getTableBitmap returns. A real game
    // (waternet's cursor.c drawCursors(), called every single frame
    // regardless of input) calls getTableBitmap() and never frees the
    // result - entirely correct against the real API's actual contract,
    // but against this shim's old per-call-malloc behavior that leaked
    // one LCDBitmap every call, exhausting the heap after a few minutes
    // of ordinary idle gameplay (confirmed: the crash reproduced with
    // ZERO button presses, music playing, nothing but drawCursors()
    // running every frame - see CLAUDE.md's writeup).
    //
    // Fix: `cache` is a lazily-populated, `count`-sized array of wrapper
    // LCDBitmap* - allocated once on first getTableBitmap() call on a
    // static table, one entry filled in (and reused forever after) per
    // distinct idx actually requested. At most `count` wrapper bitmaps
    // ever exist for the table's lifetime, matching the real API's
    // "borrowed, table-owned" contract exactly - no caller-side free
    // needed, and no per-call allocation. Kept as a SEPARATE field from
    // `frames` rather than repurposing it, since `frames != NULL` is
    // already used elsewhere (freeBitmapTable, getTableBitmap's own
    // dispatch) as the one-and-only "is this a dynamic table" signal;
    // reusing it for the static-table cache would have broken that.
    LCDBitmap** cache;
};

int[64] g_pd_bitmap_notFoundErr = "bitmap asset not registered";


// =============================================================================
//   ASSET REGISTRATION (bridges build-time texture IDs to runtime path
//   strings - NOT part of the real PlaydateAPI, see file header)
// =============================================================================


#define PD_MAX_BITMAP_ASSETS 256
// was 64, bumped session (games/witches): witches_playdate's own rewritten
// Aseprite JSON sprite-atlas bridge registers ONE registerBitmap() call per
// individual animation frame (Aseprite's own trimmed/packed-rect frames,
// not a uniform grid table) across 11 sprite atlases - 121 frames total on
// its own, already comfortably over the previous 64 cap. Bumped generously
// past current need, same reasoning as the PD_MAX_BITMAP_TABLE_ASSETS bump
// below - so the same class of silent registerBitmap() overflow (the
// function no-ops past capacity, no error, no assert - see that class of
// bug's own writeup right below) doesn't resurface the next time a game
// needs more individually-registered bitmap regions.
// was 32 - real bug found session 8 (KaesuGaesu): registerBitmapTable()
// silently no-ops (no error, no assert) once this cap is hit, and
// games/kaesugaesu/src/vircon_assets.c makes 54 registerBitmapTable calls
// (cursor/clear/logo/level = 4, + panel3/panel4 tables for 25 backgrounds =
// 50) - only the first 32 (back00-back13's tables) were actually
// registered, silently dropping back14-back24 (11 of 25 backgrounds, both
// their 3x3 and 4x4 panel tables). loadBitmapTable() for those paths then
// legitimately returned NULL (no match found - not itself a bug), so every
// panel's picture bitmap on those backgrounds was NULL - drawBitmap/
// drawScaledBitmap both correctly no-op on a NULL bitmap, so the picture
// silently never rendered at all on those 11 backgrounds. This is what a
// user-reported "flip animation goes straight from grey to visible, no
// in-between, always the same backgrounds" bug actually was: not a missing
// animation, but a missing PICTURE (the only thing the animation was ever
// scaling) - the grey base tile and border are the only things that were
// ever actually drawn on those backgrounds. Bumped generously past current
// need (54) rather than to a tight fit, so the same class of silent
// overflow doesn't resurface the next time a game/asset table grows.
#define PD_MAX_BITMAP_TABLE_ASSETS 128
#define PD_ASSET_PATH_MAXLEN 64

struct BitmapAssetEntry
{
    bool inUse;
    int[PD_ASSET_PATH_MAXLEN] path;
    int textureID;
    int regionID;
    int width;
    int height;
    int minX; // absolute texture-space top-left - see LCDBitmap's own comment
    int minY;
};

struct BitmapTableAssetEntry
{
    bool inUse;
    int[PD_ASSET_PATH_MAXLEN] path;
    int textureID;
    int firstRegionID;
    int count;
    int width;
    int height;
    int minX;   // absolute texture-space top-left of FRAME 0 (see LCDBitmap's comment)
    int minY;
    int columns; // grid width in frames - needed to derive frame idx's own (minX,minY): col=idx%columns, row=idx/columns, gap is always 0 (matches define_region_matrix's own call below)
};

BitmapAssetEntry[PD_MAX_BITMAP_ASSETS] g_pd_bitmapAssets;
int g_pd_bitmapAssetCount = 0;

BitmapTableAssetEntry[PD_MAX_BITMAP_TABLE_ASSETS] g_pd_bitmapTableAssets;
int g_pd_bitmapTableAssetCount = 0;

// call once at startup per single-image asset; (minX,minY) is where in the
// (possibly shared/atlas) texture this image's pixels start
void pd_impl_gfx_registerBitmap( int* path, int textureID, int regionID, int minX, int minY, int width, int height )
{
    if( g_pd_bitmapAssetCount >= PD_MAX_BITMAP_ASSETS ) return;

    BitmapAssetEntry* e = &g_pd_bitmapAssets[g_pd_bitmapAssetCount];
    e->inUse = true;
    strcpy( e->path, path );
    e->textureID = textureID;
    e->regionID = regionID;
    e->width = width;
    e->height = height;
    e->minX = minX;
    e->minY = minY;

    select_texture( textureID );
    select_region( regionID );
    define_region_topleft( minX, minY, minX + width - 1, minY + height - 1 );

    g_pd_bitmapAssetCount++;
}

// call once at startup per animation-strip/table asset. Frames are laid out
// in a `columns`x`rows` grid starting at (minX,minY), filled row-major
// (matches define_region_matrix's own iteration order - see its comment in
// video.h - so region ID `firstRegionID + i` always lands on frame `i` in
// raster order regardless of the grid's physical aspect ratio). Session 6:
// generalized from an earlier horizontal-strip-only version (columns=count,
// rows=1 always) specifically because Vircon32's 1024x1024 max texture size
// can't hold a real Playdate "table-W-H" image's native tall single-column
// layout once frame counts get large (e.g. a 128-frame 24x24 table is
// 24x3072 natively) - the source PNG must be reflowed into a squarer grid
// (e.g. 16x8) at build time to fit, and this function's signature exists to
// receive that grid shape rather than assume it.
void pd_impl_gfx_registerBitmapTable( int* path, int textureID, int firstRegionID, int columns, int rows, int minX, int minY, int frameWidth, int frameHeight )
{
    if( g_pd_bitmapTableAssetCount >= PD_MAX_BITMAP_TABLE_ASSETS ) return;

    BitmapTableAssetEntry* e = &g_pd_bitmapTableAssets[g_pd_bitmapTableAssetCount];
    e->inUse = true;
    strcpy( e->path, path );
    e->textureID = textureID;
    e->firstRegionID = firstRegionID;
    e->count = columns * rows;
    e->width = frameWidth;
    e->height = frameHeight;
    e->minX = minX;
    e->minY = minY;
    e->columns = columns;

    select_texture( textureID );
    define_region_matrix( firstRegionID, minX, minY, minX + frameWidth - 1, minY + frameHeight - 1, minX, minY, columns, rows, 0 );

    g_pd_bitmapTableAssetCount++;
}


// =============================================================================
//   LCDBitmap
// =============================================================================


// real writable bitmap: allocates an actual 1bpp pixel buffer (same
// convention as pd_impl_framebuffer.h) - drawable via pd_impl_gfx_drawBitmap
// (run-length replay) and writable via pushContext (pd_impl_context.h)
LCDBitmap* pd_impl_gfx_newBitmap( int width, int height, LCDColor bgcolor )
{
    LCDBitmap* bmp = (LCDBitmap*)malloc( sizeof(LCDBitmap) );
    bmp->textureID = PD_BITMAP_NO_TEXTURE;
    bmp->regionID = 0;
    bmp->width = width;
    bmp->height = height;
    bmp->minX = 0; // unused for a pixel-buffer bitmap - see the struct's own comment
    bmp->minY = 0;

    bmp->rowWords = (width + 7) / 8;
    int size = bmp->rowWords * height;
    bmp->pixels = (int*)malloc( size );
    bmp->mask = NULL;

    // fill value is a whole-word bit pattern (every bit the same), matching
    // pd_impl_framebuffer.h's memset(-1)-for-all-white trick
    int fillWord = -1; // white
    if( bgcolor == kColorBlack || bgcolor == kColorXOR ) fillWord = 0;
    memset( bmp->pixels, fillWord, size );

    return bmp;
}

void pd_impl_gfx_freeBitmap( LCDBitmap* bitmap )
{
    if( bitmap == NULL ) return;
    if( bitmap->pixels != NULL ) free( bitmap->pixels );
    free( bitmap );
}

LCDBitmap* pd_impl_gfx_loadBitmap( int* path, int** outerr )
{
    for( int i = 0; i < g_pd_bitmapAssetCount; i++ )
    {
        if( g_pd_bitmapAssets[i].inUse && strcmp( g_pd_bitmapAssets[i].path, path ) == 0 )
        {
            LCDBitmap* bmp = (LCDBitmap*)malloc( sizeof(LCDBitmap) );
            bmp->textureID = g_pd_bitmapAssets[i].textureID;
            bmp->regionID = g_pd_bitmapAssets[i].regionID;
            bmp->width = g_pd_bitmapAssets[i].width;
            bmp->height = g_pd_bitmapAssets[i].height;
            bmp->minX = g_pd_bitmapAssets[i].minX;
            bmp->minY = g_pd_bitmapAssets[i].minY;
            bmp->pixels = NULL;
            bmp->rowWords = 0;
            bmp->mask = NULL;
            if( outerr != NULL ) *outerr = NULL;
            return bmp;
        }
    }

    if( outerr != NULL ) *outerr = g_pd_bitmap_notFoundErr;
    return NULL;
}

// loads into an EXISTING bitmap object instead of allocating a new one -
// frees any pixel buffer the target previously owned (it's being replaced
// by a ROM-texture reference, which needs none)
void pd_impl_gfx_loadIntoBitmap( int* path, LCDBitmap* bitmap, int** outerr )
{
    if( bitmap == NULL ) { if( outerr != NULL ) *outerr = g_pd_bitmap_notFoundErr; return; }

    for( int i = 0; i < g_pd_bitmapAssetCount; i++ )
    {
        if( g_pd_bitmapAssets[i].inUse && strcmp( g_pd_bitmapAssets[i].path, path ) == 0 )
        {
            if( bitmap->pixels != NULL )
            {
                free( bitmap->pixels );
                bitmap->pixels = NULL;
            }

            bitmap->textureID = g_pd_bitmapAssets[i].textureID;
            bitmap->regionID = g_pd_bitmapAssets[i].regionID;
            bitmap->width = g_pd_bitmapAssets[i].width;
            bitmap->height = g_pd_bitmapAssets[i].height;
            bitmap->minX = g_pd_bitmapAssets[i].minX;
            bitmap->minY = g_pd_bitmapAssets[i].minY;
            bitmap->rowWords = 0;
            if( outerr != NULL ) *outerr = NULL;
            return;
        }
    }

    if( outerr != NULL ) *outerr = g_pd_bitmap_notFoundErr;
}

LCDBitmap* pd_impl_gfx_copyBitmap( LCDBitmap* bitmap )
{
    if( bitmap == NULL ) return NULL;
    LCDBitmap* copy = (LCDBitmap*)malloc( sizeof(LCDBitmap) );
    *copy = *bitmap;

    // a shallow `*copy = *bitmap` would leave two LCDBitmaps sharing (and
    // corrupting) the same pixels buffer - deep-copy it when present
    if( bitmap->pixels != NULL )
    {
        int size = bitmap->rowWords * bitmap->height;
        copy->pixels = (int*)malloc( size );
        memcpy( copy->pixels, bitmap->pixels, size );
    }

    return copy;
}

void pd_impl_gfx_clearBitmap( LCDBitmap* bitmap, LCDColor bgcolor )
{
    if( bitmap == NULL || bitmap->pixels == NULL ) return;

    int fillWord = -1;
    if( bgcolor == kColorBlack || bgcolor == kColorXOR ) fillWord = 0;
    memset( bitmap->pixels, fillWord, bitmap->rowWords * bitmap->height );
}

void pd_impl_gfx_getBitmapData( LCDBitmap* bitmap, int* width, int* height, int* rowbytes, int** mask, int** data )
{
    if( bitmap == NULL ) return;
    if( width != NULL ) *width = bitmap->width;
    if( height != NULL ) *height = bitmap->height;
    if( rowbytes != NULL ) *rowbytes = bitmap->rowWords;
    if( mask != NULL ) *mask = NULL; // no separate alpha-mask plane in this shim
    if( data != NULL ) *data = bitmap->pixels; // NULL for a ROM-texture bitmap
}

// out-of-bounds reads as white (1) - "nothing there" - matching how a real
// bitmap's edges behave for collision/sampling purposes
int pd_impl_bitmap_getPixelBit( LCDBitmap* bitmap, int x, int y )
{
    if( bitmap->pixels == NULL ) return 1; // ROM-texture bitmap: pixel data isn't CPU-readable at all
    if( x < 0 || y < 0 || x >= bitmap->width || y >= bitmap->height ) return 1;

    int rowBase = y * bitmap->rowWords;
    int byteIndex = x / 8;
    int bitIndex = 7 - (x % 8);
    return (bitmap->pixels[rowBase + byteIndex] >> bitIndex) & 1;
}

// only meaningful when bitmap->pixels != NULL - see pd_impl_gfx_newBitmap
void pd_impl_bitmap_setPixelBit( LCDBitmap* bitmap, int x, int y, int bit )
{
    if( x < 0 || y < 0 || x >= bitmap->width || y >= bitmap->height ) return;

    int rowBase = y * bitmap->rowWords;
    int byteIndex = x / 8;
    int bitIndex = 7 - (x % 8);
    int mask = 1 << bitIndex;

    if( bit )
      bitmap->pixels[rowBase + byteIndex] = bitmap->pixels[rowBase + byteIndex] | mask;
    else
      bitmap->pixels[rowBase + byteIndex] = bitmap->pixels[rowBase + byteIndex] & (~mask);
}

// mask bit 1 = visible, 0 = transparent - see LCDBitmap's `mask` field comment
int pd_impl_gfx_setBitmapMask( LCDBitmap* bitmap, LCDBitmap* mask )
{
    if( bitmap == NULL ) return 0;
    if( mask != NULL && (mask->width != bitmap->width || mask->height != bitmap->height) ) return 0;
    if( mask != NULL && mask->pixels == NULL ) return 0; // mask itself must have real pixel data to sample

    bitmap->mask = mask;
    return 1;
}

LCDBitmap* pd_impl_gfx_getBitmapMask( LCDBitmap* bitmap )
{
    if( bitmap == NULL ) return NULL;
    return bitmap->mask;
}

LCDSolidColor pd_impl_gfx_getBitmapPixel( LCDBitmap* bitmap, int x, int y )
{
    if( bitmap == NULL ) return kColorClear;

    int bit = pd_impl_bitmap_getPixelBit( bitmap, x, y );
    if( bit == 0 ) return kColorBlack;
    return kColorWhite;
}

// real per-pixel test when BOTH bitmaps have CPU-readable pixel data
// (newBitmap()-created or pushContext-drawn-into - a ROM texture's pixels
// can't be read back on this GPU at all); otherwise falls back to a
// bounding-box-only test clipped to `rect`, still strictly better than
// always returning 0. "Collision" = both pixels are ink (bit 0, black) at
// the same screen position, matching real Playdate mask-collision semantics
// (white is "empty").
int pd_impl_gfx_checkMaskCollision( LCDBitmap* bitmap1, int x1, int y1, LCDBitmapFlip flip1, LCDBitmap* bitmap2, int x2, int y2, LCDBitmapFlip flip2, LCDRect* rect )
{
    if( bitmap1 == NULL || bitmap2 == NULL || rect == NULL ) return 0;

    int left = x1; if( x2 > left ) left = x2;
    if( rect->left > left ) left = rect->left;
    int top = y1; if( y2 > top ) top = y2;
    if( rect->top > top ) top = rect->top;
    int right = x1 + bitmap1->width; if( x2 + bitmap2->width < right ) right = x2 + bitmap2->width;
    if( rect->right < right ) right = rect->right;
    int bottom = y1 + bitmap1->height; if( y2 + bitmap2->height < bottom ) bottom = y2 + bitmap2->height;
    if( rect->bottom < bottom ) bottom = rect->bottom;

    if( left >= right || top >= bottom ) return 0;

    if( bitmap1->pixels == NULL || bitmap2->pixels == NULL )
      return 1; // bounding boxes overlap within rect; no per-pixel data available for either/both

    for( int py = top; py < bottom; py++ )
    {
        for( int px = left; px < right; px++ )
        {
            int local1X = px - x1;
            int local1Y = py - y1;
            if( flip1 == kBitmapFlippedX || flip1 == kBitmapFlippedXY ) local1X = bitmap1->width - 1 - local1X;
            if( flip1 == kBitmapFlippedY || flip1 == kBitmapFlippedXY ) local1Y = bitmap1->height - 1 - local1Y;

            int local2X = px - x2;
            int local2Y = py - y2;
            if( flip2 == kBitmapFlippedX || flip2 == kBitmapFlippedXY ) local2X = bitmap2->width - 1 - local2X;
            if( flip2 == kBitmapFlippedY || flip2 == kBitmapFlippedXY ) local2Y = bitmap2->height - 1 - local2Y;

            int bit1 = pd_impl_bitmap_getPixelBit( bitmap1, local1X, local1Y );
            int bit2 = pd_impl_bitmap_getPixelBit( bitmap2, local2X, local2Y );

            if( bit1 == 0 && bit2 == 0 ) return 1;
        }
    }

    return 0;
}

// state code for one output column: -1 = transparent (masked out, draw
// nothing), 0 = black, 1 = white - folding mask+color into one state lets
// the run-length scan below treat "skip this span" and "draw this span" the
// same way, extending a run wherever consecutive columns share a state
int pd_impl_bitmap_pixelState( LCDBitmap* bitmap, int rowBase, int maskRowBase, int srcCol )
{
    if( bitmap->mask != NULL )
    {
        int mByte = srcCol / 8;
        int mBit = 7 - (srcCol % 8);
        int visible = (bitmap->mask->pixels[maskRowBase + mByte] >> mBit) & 1;
        if( !visible ) return -1;
    }

    int byteIndex = srcCol / 8;
    int bitIndex = 7 - (srcCol % 8);
    return (bitmap->pixels[rowBase + byteIndex] >> bitIndex) & 1;
}

// draws a pixel-buffer bitmap (newBitmap()/pushContext-drawn-into, unlike a
// ROM-texture one) via the same run-length-batched replay technique as
// pd_impl_framebuffer.h's screen presentation, just local to this bitmap's
// own buffer/dimensions instead of the whole screen. Honors an attached
// mask (setBitmapMask) by skipping (not drawing) any masked-out run.
void pd_impl_gfx_drawPixelBufferBitmap( LCDBitmap* bitmap, int x, int y, LCDBitmapFlip flip )
{
    bool flipX = (flip == kBitmapFlippedX || flip == kBitmapFlippedXY);
    bool flipY = (flip == kBitmapFlippedY || flip == kBitmapFlippedXY);

    for( int row = 0; row < bitmap->height; row++ )
    {
        int srcRow = row;
        if( flipY ) srcRow = bitmap->height - 1 - row;
        int rowBase = srcRow * bitmap->rowWords;

        int maskRowBase = 0;
        if( bitmap->mask != NULL ) maskRowBase = srcRow * bitmap->mask->rowWords;

        int col = 0;
        while( col < bitmap->width )
        {
            int srcCol = col;
            if( flipX ) srcCol = bitmap->width - 1 - col;

            int state = pd_impl_bitmap_pixelState( bitmap, rowBase, maskRowBase, srcCol );

            int runEnd = col + 1;
            while( runEnd < bitmap->width )
            {
                int sc = runEnd;
                if( flipX ) sc = bitmap->width - 1 - runEnd;

                if( pd_impl_bitmap_pixelState( bitmap, rowBase, maskRowBase, sc ) != state ) break;
                runEnd = runEnd + 1;
            }

            if( state >= 0 )
            {
                int runLen = runEnd - col;

                int vircColor = color_black;
                if( state == 1 ) vircColor = color_white;
                set_multiply_color( vircColor );

                int x1 = x + col + PD_SCREEN_OFFSET_X;
                int y1 = y + row + PD_SCREEN_OFFSET_Y;
                int x2 = x1 + runLen - 1;
                draw_filled_rectangle( x1, y1, x2, y1 );
            }
            // state == -1 (masked out): nothing drawn, background shows through

            col = runEnd;
        }
    }
}

// real nearest-neighbor rotation+scale into a NEW pixel buffer, sized to fit
// the rotated bounding box (the usual |w*cos|+|h*sin| / |w*sin|+|h*cos|
// formula). Only meaningful for a SOURCE bitmap with real pixel data -
// a ROM-texture source's pixels can't be sampled on this GPU at all, so it
// returns a correctly-SIZED but blank (white) result instead of guessing.
LCDBitmap* pd_impl_gfx_rotatedBitmap( LCDBitmap* bitmap, float rotation, float xscale, float yscale, int* allocedSize )
{
    if( bitmap == NULL ) return NULL;

    float rad = rotation * pi / 180.0;
    float cosA = cos( rad );
    float sinA = sin( rad );
    float absCos = cosA; if( absCos < 0.0 ) absCos = -absCos;
    float absSin = sinA; if( absSin < 0.0 ) absSin = -absSin;

    float srcW = bitmap->width * xscale;
    float srcH = bitmap->height * yscale;
    if( srcW < 0.0 ) srcW = -srcW;
    if( srcH < 0.0 ) srcH = -srcH;

    int newWidth = (int)(srcW * absCos + srcH * absSin + 0.999);
    int newHeight = (int)(srcW * absSin + srcH * absCos + 0.999);
    if( newWidth < 1 ) newWidth = 1;
    if( newHeight < 1 ) newHeight = 1;

    LCDBitmap* result = pd_impl_gfx_newBitmap( newWidth, newHeight, kColorWhite );

    if( bitmap->pixels != NULL && xscale != 0.0 && yscale != 0.0 )
    {
        float srcCenterX = bitmap->width / 2.0;
        float srcCenterY = bitmap->height / 2.0;
        float dstCenterX = newWidth / 2.0;
        float dstCenterY = newHeight / 2.0;

        // inverse transform (dest -> source): undo rotation then undo scale
        float invCos = cos( -rad );
        float invSin = sin( -rad );

        for( int dy = 0; dy < newHeight; dy++ )
        {
            for( int dx = 0; dx < newWidth; dx++ )
            {
                float relX = dx - dstCenterX;
                float relY = dy - dstCenterY;

                float rx = relX * invCos - relY * invSin;
                float ry = relX * invSin + relY * invCos;

                rx = rx / xscale;
                ry = ry / yscale;

                int sx = (int)(rx + srcCenterX);
                int sy = (int)(ry + srcCenterY);

                int bit = pd_impl_bitmap_getPixelBit( bitmap, sx, sy ); // out-of-bounds -> 1 (white)
                pd_impl_bitmap_setPixelBit( result, dx, dy, bit );
            }
        }
    }

    if( allocedSize != NULL ) *allocedSize = result->rowWords * result->height;
    return result;
}

// real state storage (session: waternet port, see the file-level comment
// on setStopOnUnderrun in pd_impl_sound.h for the general pattern this
// matches) - `playdate->graphics->setDrawMode` was declared in
// pd_api_gfx.h's full ABI shape but NEVER wired to any implementation, a
// live NULL-pointer trap for any game that calls it (this shim only ever
// wired the unrelated SPRITE-level setDrawMode, in pd_impl_sprite.h).
// Found via a real game (waternet) hanging the CPU calling this from
// cursor.c's drawCursors() - not hypothetical. Real bookkeeping (returns
// the true previous mode, as the real API contracts), but the mode is NOT
// actually applied to bitmap draws: ROM-texture bitmaps (the common case -
// e.g. these very cursor icons) have no CPU-readable pixels to recolor
// per-mode on this GPU, so honoring modes like kDrawModeBlackTransparent/
// kDrawModeInverted for real would need the same kind of foundation as
// pd_impl_context.h's clip/stencil work, not attempted here - documented
// visual simplification (always draws as kDrawModeCopy), not a crash.
int g_pd_drawMode = 0; // kDrawModeCopy

int pd_impl_gfx_setDrawMode( int mode )
{
    int prev = g_pd_drawMode;
    g_pd_drawMode = mode;
    return prev;
}

void pd_impl_gfx_drawBitmap( LCDBitmap* bitmap, int x, int y, LCDBitmapFlip flip )
{
    if( bitmap == NULL ) return;

    if( bitmap->pixels != NULL )
    {
        pd_impl_gfx_drawPixelBufferBitmap( bitmap, x, y, flip );
        return;
    }

    if( bitmap->textureID == PD_BITMAP_NO_TEXTURE ) return; // no backing asset at all

    select_texture( bitmap->textureID );
    select_region( bitmap->regionID );
    // a ROM texture region holds real pixel content, not a tintable alpha
    // mask - must draw untinted (white = identity multiply), explicitly,
    // not relying on whatever a preceding fillRect/drawText/etc left the
    // GPU's multiply color at. Same bug class found and fixed in
    // pd_impl_text.h's printLenCustom this session - see that comment.
    set_multiply_color( color_white );

    float scaleX = 1.0;
    float scaleY = 1.0;
    if( flip == kBitmapFlippedX || flip == kBitmapFlippedXY ) scaleX = -1.0;
    if( flip == kBitmapFlippedY || flip == kBitmapFlippedXY ) scaleY = -1.0;

    int drawX = x + PD_SCREEN_OFFSET_X;
    int drawY = y + PD_SCREEN_OFFSET_Y;

    // the region's hotspot is top-left (registered via define_region_topleft) -
    // a negative scale flips AWAY from the hotspot, so without this the
    // bounding box would shift instead of staying anchored at (x,y)
    if( scaleX < 0.0 ) drawX = drawX + bitmap->width;
    if( scaleY < 0.0 ) drawY = drawY + bitmap->height;

    set_drawing_scale( scaleX, scaleY );
    draw_region_zoomed_at( drawX, drawY );
}

void pd_impl_gfx_tileBitmap( LCDBitmap* bitmap, int x, int y, int width, int height, LCDBitmapFlip flip )
{
    if( bitmap == NULL || bitmap->textureID == PD_BITMAP_NO_TEXTURE ) return;
    if( bitmap->width <= 0 || bitmap->height <= 0 ) return;

    int tilesX = (width + bitmap->width - 1) / bitmap->width;
    int tilesY = (height + bitmap->height - 1) / bitmap->height;

    for( int ty = 0; ty < tilesY; ty++ )
      for( int tx = 0; tx < tilesX; tx++ )
        pd_impl_gfx_drawBitmap( bitmap, x + tx * bitmap->width, y + ty * bitmap->height, flip );
}

// Real bug found and fixed (session: investigating a user report that
// games/kaesugaesu's title-logo pop-in animation visibly swings/drifts
// instead of staying in place - found while checking whether that report
// shared a root cause with the drawRotatedBitmap pivot bug above; it does
// NOT call drawRotatedBitmap at all, so it can't be that bug, but this is a
// real sibling bug in the SAME family: negative-scale position handling
// missing from this function specifically, not from drawBitmap).
//
// drawBitmap (above) already compensates the draw position for a negative
// scale (its own comment: "a negative scale flips AWAY from the hotspot,
// so without this the bounding box would shift instead of staying
// anchored at (x,y)") - but that compensation was never added here. Since
// the region's hotspot is its own top-left (matches drawBitmap's own
// comment), a NEGATIVE xscale/yscale here draws the bitmap mirrored with
// its bounding box extending in the OPPOSITE direction from (x,y) instead
// of the SAME direction scaled by |xscale| - so for any caller passing a
// scale that continuously varies through zero (e.g. a squash/flip pop-in
// animation - exactly kaesugaesu's own draw_title(), which passes
// `cos(t*pi/10)` as the scale, genuinely negative for part of every
// cycle), the rendered position visibly JUMPS from one side of (x,y) to
// the other the instant the scale's sign flips - looking exactly like
// "swings/drifts" instead of "scales in place", matching the report.
void pd_impl_gfx_drawScaledBitmap( LCDBitmap* bitmap, int x, int y, float xscale, float yscale )
{
    if( bitmap == NULL || bitmap->textureID == PD_BITMAP_NO_TEXTURE ) return;

    select_texture( bitmap->textureID );
    select_region( bitmap->regionID );
    set_multiply_color( color_white ); // see drawBitmap's comment on why this is required, not optional

    int drawX = x + PD_SCREEN_OFFSET_X;
    int drawY = y + PD_SCREEN_OFFSET_Y;

    // same idea as drawBitmap's compensation, generalized for an arbitrary
    // scale MAGNITUDE (drawBitmap only ever deals with |scale|==1, a plain
    // flip) - shift the translation point by the full scaled width/height
    // so the rendered bounding box's near edge lands at (x,y) exactly like
    // the positive-scale case does, instead of the bounding box extending
    // away from (x,y) in the opposite direction.
    if( xscale < 0.0 ) drawX = drawX + (int)(bitmap->width * (-xscale));
    if( yscale < 0.0 ) drawY = drawY + (int)(bitmap->height * (-yscale));

    set_drawing_scale( xscale, yscale );
    draw_region_zoomed_at( drawX, drawY );
}

// rotation in degrees, (centerx,centery) normalized 0..1 anchor within the
// bitmap - matched by temporarily moving the region's hotspot there
// (set_region_hotspot is a lighter call than a full define_region) and
// restoring it to top-left afterward so a later plain drawBitmap isn't affected
//
// Real bug found and fixed (session: games/retrotime's Brick Breaker
// block-death-spin, see CLAUDE.md's own writeup): video.h's
// GPU_RegionHotSpotX/Y (set_region_hotspot) is NOT a 0-based offset within
// the region - it's an ABSOLUTE texture-space coordinate, the exact same
// coordinate space as GPU_RegionMinX/MaxX (confirmed both from video.h's
// own define_region_topleft/define_region_center, which pass min_x/
// (min_x+max_x)/2 directly as the hotspot, and from the WebEmulator's own
// GPU source, V32GPU.cpp's DrawRegion(): `RelativeMinX = Region.MinX -
// Region.HotspotX`). The old code here computed `hotspotX =
// bitmap->width*centerx` alone - a region-RELATIVE 0..width offset - which
// only ever produced the correct absolute coordinate for a region whose
// own minX/minY happens to be 0 (e.g. probes/p10_bitmap's single test
// bitmap, or frame 0 of any strip/table). For any OTHER frame (nonzero
// minX/minY, e.g. any frame past the first in a registerBitmapTable() grid
// - exactly what an animated sprite/block rotates through) the hotspot
// landed at the WRONG absolute texture coordinate, so the extra
// (Region.MinX,Region.MinY) offset baked into the resulting relative quad
// coordinates got rotated right along with the bitmap itself as the angle
// changed - producing a bitmap that visibly swings/orbits around a point
// that isn't its own center, exactly the user-reported symptom, instead of
// spinning in place. Confirmed empirically, not just algebraically, by
// probes/p25_rotatedbitmap_pivot (kept as a permanent regression check):
// frame 0 of a 2-frame table rotated correctly in place at every angle,
// frame 1 (minX nonzero) visibly swung away from its own requested
// drawing point, exactly reproducing the report in isolation.
//
// Fixed by using bitmap->minX/minY (this region's own real absolute
// texture-space top-left, tracked since this fix - see LCDBitmap's own
// struct comment) as the base, not 0. This also fixes a related, more
// insidious SECOND bug the old code had: it "restored" the hotspot to
// literal (0,0) after drawing, when the region's own correct resting
// hotspot (matching how it was registered, define_region_topleft) is
// (bitmap->minX, bitmap->minY) - for any region not at texture origin, one
// single drawRotatedBitmap() call used to permanently corrupt that
// region's hotspot for every LATER plain drawBitmap()/drawScaledBitmap()
// call too, not just the rotated one, since nothing else ever redefines a
// region's hotspot after startup registration.
void pd_impl_gfx_drawRotatedBitmap( LCDBitmap* bitmap, int x, int y, float rotation, float centerx, float centery, float xscale, float yscale )
{
    if( bitmap == NULL || bitmap->textureID == PD_BITMAP_NO_TEXTURE ) return;

    select_texture( bitmap->textureID );
    select_region( bitmap->regionID );
    set_multiply_color( color_white ); // see drawBitmap's comment on why this is required, not optional

    int hotspotX = bitmap->minX + (int)(bitmap->width * centerx);
    int hotspotY = bitmap->minY + (int)(bitmap->height * centery);
    set_region_hotspot( hotspotX, hotspotY );

    set_drawing_angle( rotation * pi / 180.0 );
    set_drawing_scale( xscale, yscale );
    draw_region_rotozoomed_at( x + PD_SCREEN_OFFSET_X, y + PD_SCREEN_OFFSET_Y );

    set_region_hotspot( bitmap->minX, bitmap->minY ); // restore to this region's OWN real topleft, not literal (0,0) - see comment above
    set_drawing_angle( 0.0 );
}


// =============================================================================
//   LCDBitmapTable
// =============================================================================


LCDBitmapTable* pd_impl_gfx_loadBitmapTable( int* path, int** outerr )
{
    for( int i = 0; i < g_pd_bitmapTableAssetCount; i++ )
    {
        if( g_pd_bitmapTableAssets[i].inUse && strcmp( g_pd_bitmapTableAssets[i].path, path ) == 0 )
        {
            LCDBitmapTable* t = (LCDBitmapTable*)malloc( sizeof(LCDBitmapTable) );
            t->textureID = g_pd_bitmapTableAssets[i].textureID;
            t->firstRegionID = g_pd_bitmapTableAssets[i].firstRegionID;
            t->count = g_pd_bitmapTableAssets[i].count;
            t->width = g_pd_bitmapTableAssets[i].width;
            t->height = g_pd_bitmapTableAssets[i].height;
            t->minX = g_pd_bitmapTableAssets[i].minX;
            t->minY = g_pd_bitmapTableAssets[i].minY;
            t->columns = g_pd_bitmapTableAssets[i].columns;
            t->frames = NULL;
            t->cache = NULL; // lazily allocated on first getTableBitmap() call - see struct comment
            if( outerr != NULL ) *outerr = NULL;
            return t;
        }
    }

    if( outerr != NULL ) *outerr = g_pd_bitmap_notFoundErr;
    return NULL;
}

void pd_impl_gfx_loadIntoBitmapTable( int* path, LCDBitmapTable* table, int** outerr )
{
    if( table == NULL ) { if( outerr != NULL ) *outerr = g_pd_bitmap_notFoundErr; return; }

    for( int i = 0; i < g_pd_bitmapTableAssetCount; i++ )
    {
        if( g_pd_bitmapTableAssets[i].inUse && strcmp( g_pd_bitmapTableAssets[i].path, path ) == 0 )
        {
            if( table->frames != NULL )
            {
                for( int f = 0; f < table->count; f++ )
                  pd_impl_gfx_freeBitmap( table->frames[f] );
                free( table->frames );
                table->frames = NULL;
            }

            // the old cache's wrapper bitmaps (if any) describe the OLD
            // asset's textureID/firstRegionID - stale and wrong once this
            // table is repointed at a different asset, so throw them away
            // too (see the struct's own comment for what `cache` is)
            if( table->cache != NULL )
            {
                for( int f = 0; f < table->count; f++ )
                  if( table->cache[f] != NULL )
                    pd_impl_gfx_freeBitmap( table->cache[f] );
                free( table->cache );
                table->cache = NULL;
            }

            table->textureID = g_pd_bitmapTableAssets[i].textureID;
            table->firstRegionID = g_pd_bitmapTableAssets[i].firstRegionID;
            table->count = g_pd_bitmapTableAssets[i].count;
            table->width = g_pd_bitmapTableAssets[i].width;
            table->height = g_pd_bitmapTableAssets[i].height;
            table->minX = g_pd_bitmapTableAssets[i].minX;
            table->minY = g_pd_bitmapTableAssets[i].minY;
            table->columns = g_pd_bitmapTableAssets[i].columns;
            if( outerr != NULL ) *outerr = NULL;
            return;
        }
    }

    if( outerr != NULL ) *outerr = g_pd_bitmap_notFoundErr;
}

// a real DYNAMIC table (unlike loadBitmapTable's ROM-texture-backed one):
// `count` independently owned, freshly allocated pixel-buffer bitmaps, each
// writable via pushContext exactly like any other newBitmap() result
LCDBitmapTable* pd_impl_gfx_newBitmapTable( int count, int width, int height )
{
    LCDBitmapTable* t = (LCDBitmapTable*)malloc( sizeof(LCDBitmapTable) );
    t->textureID = PD_BITMAP_NO_TEXTURE;
    t->firstRegionID = 0;
    t->count = count;
    t->width = width;
    t->height = height;
    t->minX = 0; // unused for a dynamic table - see struct comment
    t->minY = 0;
    t->columns = 0;
    t->frames = (LCDBitmap**)malloc( count * sizeof(LCDBitmap*) );
    t->cache = NULL; // dynamic tables never use the static-table cache path

    for( int i = 0; i < count; i++ )
      t->frames[i] = pd_impl_gfx_newBitmap( width, height, kColorWhite );

    return t;
}

void pd_impl_gfx_freeBitmapTable( LCDBitmapTable* table )
{
    if( table == NULL ) return;

    if( table->frames != NULL )
    {
        for( int i = 0; i < table->count; i++ )
          pd_impl_gfx_freeBitmap( table->frames[i] );
        free( table->frames );
    }

    if( table->cache != NULL )
    {
        for( int i = 0; i < table->count; i++ )
          if( table->cache[i] != NULL )
            pd_impl_gfx_freeBitmap( table->cache[i] );
        free( table->cache );
    }

    free( table );
}

LCDBitmap* pd_impl_gfx_getTableBitmap( LCDBitmapTable* table, int idx )
{
    if( table == NULL || idx < 0 || idx >= table->count ) return NULL;

    if( table->frames != NULL )
      return table->frames[idx]; // dynamic table: the actual owned bitmap, not a copy - matches real ownership semantics

    // static (ROM-texture) table: lazily build and cache ONE wrapper
    // LCDBitmap* per distinct idx ever requested, then keep returning that
    // same pointer - see this struct's `cache` field comment for the real
    // per-call-leak bug this replaced (found via a real user-reported
    // crash after a few minutes of idle gameplay).
    if( table->cache == NULL )
    {
        table->cache = (LCDBitmap**)malloc( table->count * sizeof(LCDBitmap*) );
        for( int i = 0; i < table->count; i++ )
          table->cache[i] = NULL;
    }

    if( table->cache[idx] == NULL )
    {
        LCDBitmap* bmp = (LCDBitmap*)malloc( sizeof(LCDBitmap) );
        bmp->textureID = table->textureID;
        bmp->regionID = table->firstRegionID + idx;
        bmp->width = table->width;
        bmp->height = table->height;
        // derive THIS frame's own absolute texture-space top-left from the
        // table's grid (row-major, gap 0 - matches define_region_matrix's
        // own iteration order, registerBitmapTable's own comment) - frame 0
        // sits at (minX,minY), but frame idx>0 does NOT, and treating it as
        // if it did is exactly the bug pd_impl_gfx_drawRotatedBitmap had
        // (see LCDBitmap's own comment)
        int col = idx % table->columns;
        int row = idx / table->columns;
        bmp->minX = table->minX + col * table->width;
        bmp->minY = table->minY + row * table->height;
        bmp->pixels = NULL;
        bmp->rowWords = 0;
        bmp->mask = NULL;
        table->cache[idx] = bmp;
    }

    return table->cache[idx];
}

void pd_impl_gfx_getBitmapTableInfo( LCDBitmapTable* table, int* count, int* width )
{
    if( table == NULL ) return;
    if( count != NULL ) *count = table->count;
    if( width != NULL ) *width = table->width;
}


// =============================================================================
//   WIRING
// =============================================================================


// safe no-ops (session 7 audit pass - see CLAUDE.md's setDrawMode entry for
// why every declared field gets wired to SOMETHING now, even when a real
// implementation isn't attempted): no LCDPattern support anywhere in this
// shim (setColorToPattern), and pd_impl_drawLine/pd_impl_ctx_drawLine don't
// model line joins/caps at all (setLineCapStyle) - both accepted, neither
// applied, neither a NULL-pointer trap anymore.
void pd_impl_gfx_setColorToPattern( LCDColor* color, LCDBitmap* bitmap, int x, int y ) { }
void pd_impl_gfx_setLineCapStyle( int style ) { }

void pd_impl_bitmap_init( PlaydateAPI* api )
{
    api->graphics->newBitmap = &pd_impl_gfx_newBitmap;
    api->graphics->freeBitmap = &pd_impl_gfx_freeBitmap;
    api->graphics->loadBitmap = &pd_impl_gfx_loadBitmap;
    api->graphics->setDrawMode = &pd_impl_gfx_setDrawMode;
    api->graphics->loadIntoBitmap = &pd_impl_gfx_loadIntoBitmap;
    api->graphics->copyBitmap = &pd_impl_gfx_copyBitmap;
    api->graphics->clearBitmap = &pd_impl_gfx_clearBitmap;
    api->graphics->getBitmapData = &pd_impl_gfx_getBitmapData;
    api->graphics->rotatedBitmap = &pd_impl_gfx_rotatedBitmap;

    api->graphics->drawBitmap = &pd_impl_gfx_drawBitmap;
    api->graphics->tileBitmap = &pd_impl_gfx_tileBitmap;
    api->graphics->drawScaledBitmap = &pd_impl_gfx_drawScaledBitmap;
    api->graphics->drawRotatedBitmap = &pd_impl_gfx_drawRotatedBitmap;

    api->graphics->newBitmapTable = &pd_impl_gfx_newBitmapTable;
    api->graphics->loadBitmapTable = &pd_impl_gfx_loadBitmapTable;
    api->graphics->loadIntoBitmapTable = &pd_impl_gfx_loadIntoBitmapTable;
    api->graphics->freeBitmapTable = &pd_impl_gfx_freeBitmapTable;
    api->graphics->getTableBitmap = &pd_impl_gfx_getTableBitmap;
    api->graphics->getBitmapTableInfo = &pd_impl_gfx_getBitmapTableInfo;

    api->graphics->getBitmapPixel = &pd_impl_gfx_getBitmapPixel;
    api->graphics->checkMaskCollision = &pd_impl_gfx_checkMaskCollision;
    api->graphics->setBitmapMask = &pd_impl_gfx_setBitmapMask;
    api->graphics->getBitmapMask = &pd_impl_gfx_getBitmapMask;

    api->graphics->setColorToPattern = &pd_impl_gfx_setColorToPattern;
    api->graphics->setLineCapStyle = &pd_impl_gfx_setLineCapStyle;

    // pushContext/popContext are wired separately by pd_impl_context.h,
    // which must be initialized AFTER this (it rewires several of the
    // fields set above/by pd_impl.h to be context-aware) - see that file.
}


// *****************************************************************************
    #endif
// *****************************************************************************
