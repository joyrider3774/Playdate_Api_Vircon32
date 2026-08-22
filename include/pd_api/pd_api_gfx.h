/* *****************************************************************************
*  Playdate_Api_Vircon32: "pd_api_gfx.h"                                       *
*  --------------------------------------------------------------------------- *
*  Stub of the real playdate_graphics subsystem. BREADTH-FIRST STUB PASS: see  *
*  CLAUDE.md and pd_api_sys.h's header comment for the one-typedef-per-field   *
*  pattern this dialect requires.                                             *
*                                                                              *
*  Only ONE function needed a by-value -> pointer ABI change here:             *
*  checkMaskCollision's trailing "LCDRect rect" (4 words) became               *
*  "LCDRect* rect". Every other playdate_graphics function already takes      *
*  plain scalars/pointers in the real API, so this subsystem is much less     *
*  affected by the one-word rule than sprite's PDRect/LCDRect-heavy surface.   *
*                                                                              *
*  Strings are `int*` throughout (Vircon32 string.h convention: one word per  *
*  character, see VIRCON32_C_DIALECT.md #2). `uint8_t*` raw-byte buffers      *
*  (getBitmapData's mask/data, the framebuffer) become `int*`: one full word  *
*  holds one conceptual byte value 0-255 (CLAUDE.md point 5) - 4x the real    *
*  RAM cost, trivial at Vircon32's scale, unaffected in logic/API shape.      *
*                                                                              *
*  video/tilemap/videostream sub-APIs are OUT OF SCOPE (matches the SDL2      *
*  reference shim's own "Not Implemented" list) and are given empty          *
*  placeholder structs purely so `playdate->graphics->video` etc. exist as    *
*  correctly-typed (always-NULL) fields rather than being silently dropped.   *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef PD_API_GFX_H
    #define PD_API_GFX_H

    #include "pd_api_core.h"
// *****************************************************************************


// opaque handle types - bodies given when each is actually implemented
struct LCDBitmap;
struct LCDBitmapTable;
struct LCDFont;
struct LCDFontData;
struct LCDFontPage;
struct LCDFontGlyph;

// out-of-scope sub-APIs: placeholder types only, always-NULL fields in
// playdate_graphics, no function pointers (nothing to call into)
struct playdate_video { int placeholder; };
struct playdate_tilemap { int placeholder; };
struct playdate_videostream { int placeholder; };

// -----------------------------------------------------------------------------
//   one typedef per field's signature
// -----------------------------------------------------------------------------

typedef void(LCDColor) Gfx_ClearFunc;
typedef void(LCDSolidColor) Gfx_SetBackgroundColorFunc;
typedef void(LCDBitmap*) Gfx_SetStencilFunc;
typedef LCDBitmapDrawMode(LCDBitmapDrawMode) Gfx_SetDrawModeFunc;             // returns previous mode
typedef void(int, int) Gfx_SetDrawOffsetFunc;
typedef void(int, int, int, int) Gfx_SetClipRectFunc;
typedef void(void) Gfx_ClearClipRectFunc;
typedef void(LCDLineCapStyle) Gfx_SetLineCapStyleFunc;
typedef void(LCDFont*) Gfx_SetFontFunc;
typedef void(int) Gfx_SetTextTrackingFunc;
typedef void(LCDBitmap*) Gfx_PushContextFunc;
typedef void(void) Gfx_PopContextFunc;

typedef void(LCDBitmap*, int, int, LCDBitmapFlip) Gfx_DrawBitmapFunc;
typedef void(LCDBitmap*, int, int, int, int, LCDBitmapFlip) Gfx_TileBitmapFunc;
typedef void(int, int, int, int, int, LCDColor) Gfx_DrawLineFunc;
typedef void(int, int, int, int, int, int, LCDColor) Gfx_FillTriangleFunc;
typedef void(int, int, int, int, LCDColor) Gfx_RectFunc;                     // drawRect/fillRect share this shape
typedef void(int, int, int, int, int, float, float, LCDColor) Gfx_DrawEllipseFunc;
typedef void(int, int, int, int, float, float, LCDColor) Gfx_FillEllipseFunc;
typedef void(LCDBitmap*, int, int, float, float) Gfx_DrawScaledBitmapFunc;
typedef int(int*, int, PDStringEncoding, int, int) Gfx_DrawTextFunc;         // (text, len, encoding, x, y)

typedef LCDBitmap*(int, int, LCDColor) Gfx_NewBitmapFunc;
typedef void(LCDBitmap*) Gfx_FreeBitmapFunc;
typedef LCDBitmap*(int*, int**) Gfx_LoadBitmapFunc;                          // (path, outerr)
typedef LCDBitmap*(LCDBitmap*) Gfx_CopyBitmapFunc;
typedef void(int*, LCDBitmap*, int**) Gfx_LoadIntoBitmapFunc;
typedef void(LCDBitmap*, int*, int*, int*, int**, int**) Gfx_GetBitmapDataFunc; // (bitmap,w,h,rowbytes,mask,data)
typedef void(LCDBitmap*, LCDColor) Gfx_ClearBitmapFunc;
typedef LCDBitmap*(LCDBitmap*, float, float, float, int*) Gfx_RotatedBitmapFunc; // (bitmap,rotation,xscale,yscale,allocedSize)

typedef LCDBitmapTable*(int, int, int) Gfx_NewBitmapTableFunc;
typedef void(LCDBitmapTable*) Gfx_FreeBitmapTableFunc;
typedef LCDBitmapTable*(int*, int**) Gfx_LoadBitmapTableFunc;
typedef void(int*, LCDBitmapTable*, int**) Gfx_LoadIntoBitmapTableFunc;
typedef LCDBitmap*(LCDBitmapTable*, int) Gfx_GetTableBitmapFunc;

typedef LCDFont*(int*, int**) Gfx_LoadFontFunc;
typedef LCDFontPage*(LCDFont*, int) Gfx_GetFontPageFunc;
typedef LCDFontGlyph*(LCDFontPage*, int, LCDBitmap**, int*) Gfx_GetPageGlyphFunc;
typedef int(LCDFontGlyph*, int, int) Gfx_GetGlyphKerningFunc;
typedef int(LCDFont*, int*, int, PDStringEncoding, int) Gfx_GetTextWidthFunc;

typedef int*(void) Gfx_GetFrameFunc;
typedef LCDBitmap*(void) Gfx_GetDebugBitmapFunc;
typedef LCDBitmap*(void) Gfx_CopyFrameBufferBitmapFunc;
typedef void(int, int) Gfx_MarkUpdatedRowsFunc;
typedef void(void) Gfx_DisplayFunc;

typedef void(LCDColor*, LCDBitmap*, int, int) Gfx_SetColorToPatternFunc;
typedef int(LCDBitmap*, int, int, LCDBitmapFlip, LCDBitmap*, int, int, LCDBitmapFlip, LCDRect*) Gfx_CheckMaskCollisionFunc;

typedef void(int, int, int, int) Gfx_SetScreenClipRectFunc;

typedef void(int, int*, LCDColor, LCDPolygonFillRule) Gfx_FillPolygonFunc;
typedef int(LCDFont*) Gfx_GetFontHeightFunc;

typedef LCDBitmap*(void) Gfx_GetDisplayBufferBitmapFunc;
typedef void(LCDBitmap*, int, int, float, float, float, float, float) Gfx_DrawRotatedBitmapFunc;
typedef void(int) Gfx_SetTextLeadingFunc;

typedef int(LCDBitmap*, LCDBitmap*) Gfx_SetBitmapMaskFunc;
typedef LCDBitmap*(LCDBitmap*) Gfx_GetBitmapMaskFunc;

typedef void(LCDBitmap*, int) Gfx_SetStencilImageFunc;

typedef LCDFont*(LCDFontData*, int) Gfx_MakeFontFromDataFunc;

typedef int(void) Gfx_GetTextTrackingFunc;

typedef void(int, int, LCDColor) Gfx_SetPixelFunc;
typedef LCDSolidColor(LCDBitmap*, int, int) Gfx_GetBitmapPixelFunc;
typedef void(LCDBitmapTable*, int*, int*) Gfx_GetBitmapTableInfoFunc;

typedef void(int*, int, PDStringEncoding, int, int, int, int, PDTextWrappingMode, PDTextAlignment) Gfx_DrawTextInRectFunc;

typedef int(LCDFont*, int*, int, int, PDStringEncoding, PDTextWrappingMode, int, int) Gfx_GetTextHeightForMaxWidthFunc;
typedef void(int, int, int, int, int, int, LCDColor) Gfx_DrawRoundRectFunc;
typedef void(int, int, int, int, int, LCDColor) Gfx_FillRoundRectFunc;

// -----------------------------------------------------------------------------

struct playdate_graphics
{
    playdate_video* video;

    Gfx_ClearFunc* clear;
    Gfx_SetBackgroundColorFunc* setBackgroundColor;
    Gfx_SetStencilFunc* setStencil;
    Gfx_SetDrawModeFunc* setDrawMode;
    Gfx_SetDrawOffsetFunc* setDrawOffset;
    Gfx_SetClipRectFunc* setClipRect;
    Gfx_ClearClipRectFunc* clearClipRect;
    Gfx_SetLineCapStyleFunc* setLineCapStyle;
    Gfx_SetFontFunc* setFont;
    Gfx_SetTextTrackingFunc* setTextTracking;
    Gfx_PushContextFunc* pushContext;
    Gfx_PopContextFunc* popContext;

    Gfx_DrawBitmapFunc* drawBitmap;
    Gfx_TileBitmapFunc* tileBitmap;
    Gfx_DrawLineFunc* drawLine;
    Gfx_FillTriangleFunc* fillTriangle;
    Gfx_RectFunc* drawRect;
    Gfx_RectFunc* fillRect;
    Gfx_DrawEllipseFunc* drawEllipse;
    Gfx_FillEllipseFunc* fillEllipse;
    Gfx_DrawScaledBitmapFunc* drawScaledBitmap;
    Gfx_DrawTextFunc* drawText;

    Gfx_NewBitmapFunc* newBitmap;
    Gfx_FreeBitmapFunc* freeBitmap;
    Gfx_LoadBitmapFunc* loadBitmap;
    Gfx_CopyBitmapFunc* copyBitmap;
    Gfx_LoadIntoBitmapFunc* loadIntoBitmap;
    Gfx_GetBitmapDataFunc* getBitmapData;
    Gfx_ClearBitmapFunc* clearBitmap;
    Gfx_RotatedBitmapFunc* rotatedBitmap;

    Gfx_NewBitmapTableFunc* newBitmapTable;
    Gfx_FreeBitmapTableFunc* freeBitmapTable;
    Gfx_LoadBitmapTableFunc* loadBitmapTable;
    Gfx_LoadIntoBitmapTableFunc* loadIntoBitmapTable;
    Gfx_GetTableBitmapFunc* getTableBitmap;

    Gfx_LoadFontFunc* loadFont;
    Gfx_GetFontPageFunc* getFontPage;
    Gfx_GetPageGlyphFunc* getPageGlyph;
    Gfx_GetGlyphKerningFunc* getGlyphKerning;
    Gfx_GetTextWidthFunc* getTextWidth;

    Gfx_GetFrameFunc* getFrame;
    Gfx_GetFrameFunc* getDisplayFrame;
    Gfx_GetDebugBitmapFunc* getDebugBitmap;
    Gfx_CopyFrameBufferBitmapFunc* copyFrameBufferBitmap;
    Gfx_MarkUpdatedRowsFunc* markUpdatedRows;
    Gfx_DisplayFunc* display;

    Gfx_SetColorToPatternFunc* setColorToPattern;
    Gfx_CheckMaskCollisionFunc* checkMaskCollision;

    Gfx_SetScreenClipRectFunc* setScreenClipRect;

    Gfx_FillPolygonFunc* fillPolygon;
    Gfx_GetFontHeightFunc* getFontHeight;

    Gfx_GetDisplayBufferBitmapFunc* getDisplayBufferBitmap;
    Gfx_DrawRotatedBitmapFunc* drawRotatedBitmap;
    Gfx_SetTextLeadingFunc* setTextLeading;

    Gfx_SetBitmapMaskFunc* setBitmapMask;
    Gfx_GetBitmapMaskFunc* getBitmapMask;

    Gfx_SetStencilImageFunc* setStencilImage;

    Gfx_MakeFontFromDataFunc* makeFontFromData;

    Gfx_GetTextTrackingFunc* getTextTracking;

    Gfx_SetPixelFunc* setPixel;
    Gfx_GetBitmapPixelFunc* getBitmapPixel;
    Gfx_GetBitmapTableInfoFunc* getBitmapTableInfo;

    Gfx_DrawTextInRectFunc* drawTextInRect;

    Gfx_GetTextHeightForMaxWidthFunc* getTextHeightForMaxWidth;
    Gfx_DrawRoundRectFunc* drawRoundRect;
    Gfx_FillRoundRectFunc* fillRoundRect;

    playdate_tilemap* tilemap;
    playdate_videostream* videostream;
};


// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
