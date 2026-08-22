/* *****************************************************************************
*  games/retrotime/src/CImage.h                                               *
*  --------------------------------------------------------------------------- *
*  Rewritten port of the original CImage.h/.c - the single biggest            *
*  architectural change in this whole port, and the reason this game needed   *
*  more than mechanical dialect fixes. See CImage.c's own header comment for  *
*  the full "why" - short version: every sprite in this game is a frame       *
*  cropped out of a shared strip/grid PNG (`explosion.png` 560x80, 7 frames;  *
*  `Character_character_run.png` 265x2555, 7 frames; etc - dozens of these    *
*  across all 8 games), and upstream cropped them at runtime via              *
*  `DrawBitmapSrcRec()` (pushContext+setClipRect+setDrawOffset+drawBitmap) -   *
*  which this shim's `drawBitmap`, for a ROM-texture bitmap, only bounding-    *
*  box-TESTS against a clip rect before issuing ONE UNCLIPPED GPU blit of the  *
*  bitmap's full extent (the same class of bug already found and fixed in     *
*  games/rubido/sokoban/znax's own sprite-strip code). Rather than patch that   *
*  one call site 40+ times over, this port follows the real, already-shipped  *
*  native Vircon32 sibling of this exact game (`retrotime_vircon32`, found    *
*  and used as a reference per the user's own instruction): every sprite      *
*  sheet is registered as a real `LCDBitmapTable` (one region per grid cell,  *
*  baked at BUILD time - `pd_impl_gfx_registerBitmapTable`, see               *
*  vircon_assets.c) and drawn by FRAME INDEX (`AnimTile`, always a flat        *
*  index - `getTableBitmap(table, frame)`) instead of by pixel SrcRect.       *
*  This is a straight signature match to `retrotime_vircon32`'s own           *
*  `CImage_DrawImageFuzeTex(Texture*, int AnimTile, ...)` redesign - not a    *
*  simplification unique to this port, a proven-working prior solution to     *
*  the identical problem reused directly.                                    *
*                                                                              *
*  A second, related desktop-only feature dropped entirely: upstream's        *
*  `CImage_LoadScaledImage`/`ScaledImages` cache (pre-rendering/loading a      *
*  whole separate scaled COPY of a sprite sheet whenever a sprite's scale      *
*  changes, `loadDumpedScaledBitmaps` reading pre-baked `_WxHpx` variant       *
*  files from disk). That whole system exists because SDL2/desktop blitting    *
*  has no free hardware scale - Vircon32's GPU scales/rotates any region for   *
*  free via `set_drawing_scale`/`draw_region_zoomed_at` (this shim's           *
*  `drawScaledBitmap`/`drawRotatedBitmap`), so every sprite is drawn at its    *
*  natural per-frame size and scaled/rotated AT DRAW TIME instead - matches    *
*  `retrotime_vircon32`'s own design (it never had this cache at all).        *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef CIMAGE_H
    #define CIMAGE_H

struct CTexture {
	LCDBitmapTable* Table;
	// per-frame (cell) size - what upstream's own tileSizeX/tileSizeY meant.
	// For a single-frame image (the common "background"/"icon" case) this is
	// simply the whole image's size.
	int CellWidth;
	int CellHeight;
};

#define GFX_Max 100

void CImage_Init( bool ADebugInfo );
void CImage_DeInit();
int CImage_LoadImage( int* FileName );
void CImage_UnLoadImage( int GFXID );
void CImage_UnloadImages();
// AnimTile is a flat frame index into the registered LCDBitmapTable (0 for
// any single-frame image - every direct, non-CSprites call site in this
// game only ever draws frame 0, confirmed by grep - see CImage.c)
void CImage_DrawImage( int GFXID, int AnimTile, SDL_Rect* Src, SDL_Rect* Dst );
void CImage_DrawImageTex( LCDBitmapTable* aTable, int AnimTile, SDL_Rect* Src, SDL_Rect* Dst );
// tint (TintR/TintG/TintB/Alpha) is accepted but NOT applied to the draw -
// matches real upstream Playdate behaviour exactly (checked against the real
// pd_api CImage_DrawImageFuzeTex: it computes these into 0-255 ints but never
// actually passes them to any drawBitmap/drawScaledBitmap/drawRotatedBitmap
// call - real Playdate hardware has no bitmap tint/alpha-blend API at all,
// so this was already a visual no-op on a real Playdate device, not a gap
// this port introduces)
void CImage_DrawImageFuzeSrcRectTintFloat( int GFXID, int AnimTile, bool CenterImagePos, SDL_Point* Pos, float Angle, Vec2F* Scale, float TintR, float TintG, float TintB, float Alpha );
void CImage_DrawImageFuzeSrcRectTintFloatTex( LCDBitmapTable* Table, int AnimTile, bool CenterImagePos, SDL_Point* Pos, float Angle, Vec2F* Scale, float TintR, float TintG, float TintB, float Alpha );
void CImage_DrawImageFuzeTintFloat( int GFXID, int AnimTile, bool CenterImagePos, SDL_Point* Pos, float Angle, Vec2F* Scale, float TintR, float TintG, float TintB, float Alpha );
void CImage_DrawImageFuzeTintFloatTex( LCDBitmapTable* Table, int AnimTile, bool CenterImagePos, SDL_Point* Pos, float Angle, Vec2F* Scale, float TintR, float TintG, float TintB, float Alpha );
void CImage_DrawImageFuze( int GFXID, int AnimTile, bool CenterImagePos, SDL_Point* Pos, float Angle, Vec2F* Scale, int TintR, int TintG, int TintB, int Alpha );
void CImage_DrawImageFuzeTex( LCDBitmapTable* Table, int AnimTile, bool CenterImagePos, SDL_Point* Pos, float Angle, Vec2F* Scale, int TintR, int TintG, int TintB, int Alpha );
void CImage_ImageSize( int GFXID, SDL_Point* out );
void CImage_ImageSizeTex( LCDBitmapTable* Table, SDL_Point* out );
int CImage_ImageSlotsUsed();
int CImage_ImageSlotsMax();
LCDBitmapTable* CImage_GetImage( int GFXID );

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
