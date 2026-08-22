/* *****************************************************************************
*  Playdate_Api_Vircon32: "shim/pd_impl_text.h"                                *
*  --------------------------------------------------------------------------- *
*  Real implementation of text drawing: setFont/loadFont/drawText/            *
*  getTextWidth/getFontHeight/setTextTracking/setTextLeading/drawTextInRect/  *
*  getTextHeightForMaxWidth, PLUS (session 6) a real glyph-atlas font         *
*  pipeline, mirroring pd_impl_bitmap.h's asset-registration bridge exactly:  *
*  `pd_impl_gfx_registerFont()` (NOT part of the real PlaydateAPI) bakes a     *
*  PNG glyph grid (png2vircon + a `<texture>` XML entry, same build step as    *
*  any bitmap) into a set of texture regions - one per glyph, contiguous      *
*  ASCII codes starting at `firstChar` - with an optional per-glyph advance    *
*  width array for proportional fonts. `loadFont(path)` then becomes a table  *
*  lookup, same shape as `loadBitmap`.                                        *
*                                                                              *
*  This is NOT a parser for Panic's actual proprietary `.fnt`/`.pft` binary   *
*  format - that format isn't documented anywhere in this project's reference *
*  material, and guessing at an undocumented binary layout would produce      *
*  code that LOOKS like it works while being silently wrong. This gives a     *
*  real, working, build-time-baked custom font instead, using exactly the     *
*  same proven asset-bridge pattern as bitmaps and sounds - a game ports its  *
*  own font by re-exporting the glyphs as one PNG grid and calling            *
*  registerFont() once at startup, the same way it already registers bitmaps. *
*                                                                              *
*  Two font "modes" both live behind the same `LCDFont*`:                     *
*   - `isCustom == false`: the ORIGINAL fallback - the Vircon32 BIOS's own     *
*     built-in font (video.h's print_at machinery, fixed-width). `loadFont()` *
*     on an unregistered path still resolves to this, matching the original   *
*     "always succeeds" behavior rather than a hard failure - some existing   *
*     demos/probes depend on this fallback existing unconditionally.          *
*   - `isCustom == true`: a real registered glyph atlas, drawn via            *
*     select_texture+select_region+draw_region_at exactly like               *
*     pd_impl_bitmap.h's ROM-texture bitmaps (because that IS what each       *
*     glyph is - one small texture region).                                  *
*                                                                              *
*  FIX (found while adding this, not by a probe this time - a code-reading    *
*  catch): the ORIGINAL pd_impl_text_printLen advanced by                     *
*  `bios_character_width` only - it never added `g_pd_text_tracking` between  *
*  glyphs or `g_pd_text_leading` between lines, while getTextWidth's formula   *
*  DID include tracking. That meant a game setting tracking>0 got a WIDER     *
*  reported width than what was actually drawn - anything computed from       *
*  getTextWidth (centering, cursor placement) would misalign against the      *
*  real glyph positions. Fixed by making printLen add both, and by making     *
*  getTextWidth compute the actual per-glyph SUM (needed anyway for           *
*  proportional custom fonts, where "N glyphs times one width" isn't valid)   *
*  and the WIDEST LINE for multi-line text instead of a flat char-count       *
*  formula that didn't understand '\n' at all.                                *
*                                                                              *
*  Text color: drawText always draws in black (kColorBlack) regardless of     *
*  the graphics context's actual draw mode/pattern - real drawText should     *
*  respect the current draw mode the same way drawBitmap does, not            *
*  implemented here (documented gap, not silently wrong).                     *
***************************************************************************** */

// *****************************************************************************
    #ifndef PD_IMPL_TEXT_H
    #define PD_IMPL_TEXT_H

    #include "../include/pd_api.h"
    #include "video.h"
    #include "misc.h"
    #include "string.h"
// *****************************************************************************


#ifndef PD_SCREEN_OFFSET_X
int g_pd_drawOffsetX = 0;
int g_pd_drawOffsetY = 0;

#define PD_SCREEN_OFFSET_X (((screen_width  - LCD_COLUMNS) / 2) + g_pd_drawOffsetX)
#define PD_SCREEN_OFFSET_Y (((screen_height - LCD_ROWS) / 2) + g_pd_drawOffsetY)
#endif

struct LCDFont
{
    bool isCustom;      // false = the BIOS fallback font (see file header)
    int textureID;
    int firstRegionID;
    int firstChar;      // ASCII code of the first glyph in the atlas
    int numChars;
    int cellWidth;       // uniform fallback advance width, and the region cell size
    int cellHeight;
    int* glyphWidths;    // malloc'd int[numChars], or NULL for uniform cellWidth (fixed-width font)
};

LCDFont g_pd_bios_font;
LCDFont* g_pd_current_font = &g_pd_bios_font;
int g_pd_text_tracking = 0;
int g_pd_text_leading = 0;


// =============================================================================
//   FONT ASSET REGISTRATION (bridges build-time texture IDs to runtime path
//   strings - NOT part of the real PlaydateAPI, see file header)
// =============================================================================


#define PD_MAX_FONT_ASSETS 8
#define PD_FONT_PATH_MAXLEN 64

struct FontAssetEntry
{
    bool inUse;
    int[PD_FONT_PATH_MAXLEN] path;
    LCDFont font;
};

FontAssetEntry[PD_MAX_FONT_ASSETS] g_pd_fontAssets;
int g_pd_fontAssetCount = 0;

// call once at startup per font asset. Glyphs are laid out as a
// `columns`x`rows` GRID (define_region_matrix, same as
// pd_impl_bitmap.h's registerBitmapTable - session: bullethell port
// generalized this from the original single-row-strip-only version for
// the exact same reason registerBitmapTable needed the same fix during
// the waternet port: a strip long enough for a full 95-glyph ASCII font
// at any real cell width exceeds Vircon32's 1024px max texture dimension,
// e.g. 95 glyphs * 12px = 1140px - a grid is the only way a real font
// texture fits at all) of `numChars` contiguous ASCII codes starting at
// `firstChar` (`numChars` may be LESS than `columns*rows` - a source
// table image often has more cells than the ASCII range actually used;
// the unused trailing cells still get real regions defined, just never
// referenced), each `cellWidth`x`cellHeight`, starting at (minX,minY) in
// the texture. `glyphWidths`, if not NULL, must point to `numChars` ints
// (one advance width per glyph, for a proportional font) - it is COPIED
// into this registry, the caller's array can be freed/reused immediately
// after this call returns.
void pd_impl_gfx_registerFont( int* path, int textureID, int firstRegionID, int firstChar, int numChars, int columns, int rows, int minX, int minY, int cellWidth, int cellHeight, int* glyphWidths )
{
    if( g_pd_fontAssetCount >= PD_MAX_FONT_ASSETS ) return;

    FontAssetEntry* e = &g_pd_fontAssets[g_pd_fontAssetCount];
    e->inUse = true;
    strncpy( e->path, path, PD_FONT_PATH_MAXLEN - 1 );

    e->font.isCustom = true;
    e->font.textureID = textureID;
    e->font.firstRegionID = firstRegionID;
    e->font.firstChar = firstChar;
    e->font.numChars = numChars;
    e->font.cellWidth = cellWidth;
    e->font.cellHeight = cellHeight;

    if( glyphWidths != NULL )
    {
        e->font.glyphWidths = (int*)malloc( numChars );
        memcpy( e->font.glyphWidths, glyphWidths, numChars );
    }
    else
    {
        e->font.glyphWidths = NULL;
    }

    select_texture( textureID );
    define_region_matrix( firstRegionID, minX, minY, minX + cellWidth - 1, minY + cellHeight - 1, minX, minY, columns, rows, 0 );

    g_pd_fontAssetCount++;
}


// =============================================================================
//   CORE DRAWING (length-bounded, unlike video.h's print_at) - dispatches on
//   the CURRENT font (g_pd_current_font), same pattern as pd_impl_bitmap.h
//   dispatching drawBitmap on whether a bitmap is ROM-texture or pixel-buffer
// =============================================================================


void pd_impl_text_printLenCustom( LCDFont* font, int drawing_x, int drawing_y, int* text, int len )
{
    select_texture( font->textureID );

    // a custom glyph atlas texture already contains real black/white pixel
    // content (unlike the BIOS font's white-alpha regions, which NEED a
    // black multiply-tint to become visible ink - see the BIOS branch in
    // pd_impl_text_printLen below) - draw it untinted (white = identity
    // multiply) so those real pixels aren't blackened. Explicit, not
    // relying on whatever the GPU's multiply color was last left at by a
    // preceding fillRect/drawLine/etc - found the hard way (session 6):
    // without this, EVERY glyph rendered as one undifferentiated solid
    // black block, because drawText() used to force color_black
    // unconditionally before dispatching here.
    set_multiply_color( color_white );

    int initial_x = drawing_x;

    for( int i = 0; i < len; i++ )
    {
        int c = text[i];

        if( c == '\n' )
        {
            drawing_x = initial_x;
            drawing_y = drawing_y + font->cellHeight + g_pd_text_leading;
            continue;
        }

        // a literal NUL byte is a real terminator, not an unknown
        // printable glyph - zero advance, don't fall through to the
        // "unregistered character" cellWidth default below. See
        // pd_impl_gfx_getTextWidth's identical fix (same file) for the
        // full story - a caller reading one byte past its own real string
        // (games/spaceshipment's own upstream-inherited `+1` off-by-one)
        // used to get a full extra glyph cell of invisible advance here.
        if( c == 0 ) continue;

        int glyphIndex = c - font->firstChar;
        int advance = font->cellWidth;

        if( glyphIndex >= 0 && glyphIndex < font->numChars )
        {
            select_region( font->firstRegionID + glyphIndex );
            draw_region_at( drawing_x, drawing_y );

            if( font->glyphWidths != NULL )
              advance = font->glyphWidths[glyphIndex];
        }
        // a character outside the registered range has no glyph to draw,
        // but still advances by the uniform cell width so text doesn't
        // visually collapse on an unregistered character

        drawing_x = drawing_x + advance + g_pd_text_tracking;
    }
}

void pd_impl_text_printLen( int drawing_x, int drawing_y, int* text, int len )
{
    if( g_pd_current_font != NULL && g_pd_current_font->isCustom )
    {
        pd_impl_text_printLenCustom( g_pd_current_font, drawing_x, drawing_y, text, len );
        return;
    }

    int previous_texture = get_selected_texture();
    select_texture( -1 );
    set_multiply_color( color_black ); // BIOS font regions are white/alpha - need this tint to show as ink
    int initial_x = drawing_x;

    for( int i = 0; i < len; i++ )
    {
        if( text[i] == '\n' )
        {
            drawing_x = initial_x;
            drawing_y = drawing_y + bios_character_height + g_pd_text_leading;
            continue;
        }

        select_region( text[i] );
        draw_region_at( drawing_x, drawing_y );
        drawing_x = drawing_x + bios_character_width + g_pd_text_tracking;
    }

    select_texture( previous_texture );
}


// =============================================================================
//   FONT OBJECT / METRICS
// =============================================================================


// falls back to the BIOS font on an unregistered path rather than failing -
// see file header for why (existing callers relied on loadFont() always
// succeeding before a real font pipeline existed)
LCDFont* pd_impl_gfx_loadFont( int* path, int** outErr )
{
    for( int i = 0; i < g_pd_fontAssetCount; i++ )
    {
        if( g_pd_fontAssets[i].inUse && strcmp( g_pd_fontAssets[i].path, path ) == 0 )
        {
            if( outErr != NULL ) *outErr = NULL;
            return &g_pd_fontAssets[i].font;
        }
    }

    if( outErr != NULL ) *outErr = NULL;
    return &g_pd_bios_font;
}

void pd_impl_gfx_setFont( LCDFont* font )
{
    g_pd_current_font = font;
}

// same NULL="current font" gap as getTextWidth's own fix just above -
// found in the same audit pass, not independently reported, but the
// identical bug pattern
int pd_impl_gfx_getFontHeight( LCDFont* font )
{
    if( font == NULL ) font = g_pd_current_font;
    if( font != NULL && font->isCustom ) return font->cellHeight;
    return bios_character_height;
}

// real per-glyph sum (not "N times one width" - a proportional custom font
// has different widths per glyph) and the WIDEST LINE for multi-line text
// (the original formula didn't understand '\n' at all - see file header)
int pd_impl_gfx_getTextWidth( LCDFont* font, int* text, int len, PDStringEncoding encoding, int tracking )
{
    if( text == NULL || len <= 0 ) return 0;

    // REAL BUG, found via a direct user report during games/spaceshipment's
    // port: real Playdate documents `font == NULL` as "use the currently
    // active font" (the same convention drawText's own internal call to
    // this function already relies on, passing g_pd_current_font
    // explicitly - see this file's own drawText below). A GAME calling
    // getTextWidth(NULL, ...) directly hit a gap this shim never covered:
    // the check below fell straight through to bios_character_width,
    // silently measuring against the (usually much narrower) BIOS font's
    // metrics instead of whatever font was actually active. Fixed by
    // substituting the tracked current font here too, matching drawText's
    // own already-correct behavior.
    if( font == NULL ) font = g_pd_current_font;

    bool isCustom = (font != NULL && font->isCustom);

    int maxWidth = 0;
    int lineWidth = 0;
    int lineCount = 0;

    for( int i = 0; i <= len; i++ )
    {
        bool endOfString = (i == len);
        bool isNewline = (!endOfString && text[i] == '\n');

        if( endOfString || isNewline )
        {
            if( lineWidth > maxWidth ) maxWidth = lineWidth;
            lineWidth = 0;
            lineCount = 0;
        }
        else if( text[i] == 0 )
        {
            // REAL BUG, found via a direct user report against
            // games/spaceshipment's level-select text boxes ("draws the
            // boxes too long"): a literal NUL byte (codepoint 0) isn't a
            // real printable character - it's this game's own upstream
            // source reading one byte PAST its real string (`(percentage
            // * strlen(text)) + 1`, faithfully ported unmodified - at full
            // reveal this always includes the string's own NUL
            // terminator). Real Playdate hardware apparently absorbs this
            // harmlessly; this shim's fallback for ANY out-of-range
            // codepoint used to be `font->cellWidth` - the WIDEST possible
            // glyph, meant for a genuinely unregistered but real character
            // (see the `else` branch below, unchanged) - which is exactly
            // the wrong assumption for a NUL specifically, inflating the
            // measured (and drawn-cursor-advanced) width by one full glyph
            // cell for no visible reason. Fixed by treating an embedded
            // NUL as a real terminator (zero advance, stop contributing to
            // the line width) instead of an unknown printable glyph -
            // matches pd_impl_text_printLenCustom's own identical fix
            // right below in this file.
        }
        else
        {
            int advance = bios_character_width;

            if( isCustom )
            {
                advance = font->cellWidth;
                int glyphIndex = text[i] - font->firstChar;
                if( font->glyphWidths != NULL && glyphIndex >= 0 && glyphIndex < font->numChars )
                  advance = font->glyphWidths[glyphIndex];
            }

            if( lineCount > 0 ) lineWidth = lineWidth + tracking;
            lineWidth = lineWidth + advance;
            lineCount = lineCount + 1;
        }
    }

    if( maxWidth < 0 ) maxWidth = 0;
    return maxWidth;
}

void pd_impl_gfx_setTextTracking( int tracking )
{
    g_pd_text_tracking = tracking;
}

int pd_impl_gfx_getTextTracking()
{
    return g_pd_text_tracking;
}

void pd_impl_gfx_setTextLeading( int leading )
{
    g_pd_text_leading = leading;
}


// =============================================================================
//   drawText
// =============================================================================


int pd_impl_gfx_drawText( int* text, int len, PDStringEncoding encoding, int x, int y )
{
    if( text == NULL || len <= 0 ) return 0;

    // multiply-color tint is chosen per-font (BIOS vs custom atlas) inside
    // pd_impl_text_printLen/printLenCustom now - see their comments; used
    // to be forced to black here unconditionally, which blackened custom
    // glyph atlas textures too (session 6 bug, see printLenCustom's comment)
    pd_impl_text_printLen( x + PD_SCREEN_OFFSET_X, y + PD_SCREEN_OFFSET_Y, text, len );

    return pd_impl_gfx_getTextWidth( g_pd_current_font, text, len, encoding, g_pd_text_tracking );
}


// =============================================================================
//   drawTextInRect / getTextHeightForMaxWidth (word wrap)
// =============================================================================


// shared by drawTextInRect (draw=true) and getTextHeightForMaxWidth
// (draw=false, just counts lines) so the wrapping decision can't drift
// between the two - the real API guarantees they agree on where lines break.
// charWidth here is a representative UNIFORM width used only to estimate how
// many characters fit per line - for a proportional custom font this is an
// approximation (real per-glyph width varies), same tradeoff real word-wrap
// implementations usually make for a fast estimate; the actual DRAWING
// (pd_impl_text_printLen) still uses each glyph's real width regardless.
// REAL BUG, found in the same audit that fixed getTextWidth/getFontHeight's
// own NULL-fallback gap: this function never took a font parameter at all
// and always measured against the GLOBAL g_pd_current_font, silently
// ignoring whatever explicit font a caller passed in. Harmless for
// drawTextInRect (the real API gives it no font parameter at all - it's
// documented to always use whatever's currently set, so g_pd_current_font
// was always the right answer there), but wrong for
// getTextHeightForMaxWidth, whose real signature DOES take an explicit
// LCDFont* - a game measuring a font that ISN'T the currently-active one
// got the wrong answer silently. Fixed by threading a real `font`
// parameter through - the actual DRAWING path (pd_impl_text_printLen,
// only ever reached when draw=true, i.e. only from drawTextInRect's own
// call) is untouched and still follows g_pd_current_font exactly as
// before, since drawTextInRect passes it through explicitly now rather
// than this function reading the global directly.
int pd_impl_text_layout( LCDFont* font, int* text, int len, int maxWidth, PDTextWrappingMode wrap, int tracking, int extraLeading, int drawX, int drawY, bool draw )
{
    bool isCustom = (font != NULL && font->isCustom);

    int glyphWidth = bios_character_width;
    int glyphHeight = bios_character_height;
    if( isCustom )
    {
        glyphWidth = font->cellWidth;
        glyphHeight = font->cellHeight;
    }

    int charWidth = glyphWidth + tracking;
    if( charWidth < 1 ) charWidth = 1;
    int lineHeight = glyphHeight + g_pd_text_leading + extraLeading;

    int charsPerLine = maxWidth / charWidth;
    if( charsPerLine < 1 ) charsPerLine = 1;

    if( wrap == kWrapClip )
    {
        int drawLen = len;
        if( drawLen > charsPerLine ) drawLen = charsPerLine;
        if( draw ) pd_impl_text_printLen( drawX, drawY, text, drawLen );
        return lineHeight;
    }

    int lineStart = 0;
    int col = 0;
    int lastSpace = -1;
    int lineCount = 0;
    int y = drawY;

    for( int i = 0; i <= len; i++ )
    {
        bool endOfString = (i == len);
        bool isNewline = (!endOfString && text[i] == '\n');
        bool isSpace = (!endOfString && text[i] == ' ');

        if( !endOfString && !isNewline )
        {
            col = col + 1;
            if( isSpace ) lastSpace = i;
        }

        bool shouldWrap = (col > charsPerLine);
        bool mustBreak = endOfString || isNewline;

        if( mustBreak || shouldWrap )
        {
            int lineEnd = i;

            if( shouldWrap && !mustBreak && wrap == kWrapWord && lastSpace > lineStart )
              lineEnd = lastSpace;

            int lineLen = lineEnd - lineStart;
            if( lineLen > 0 && draw )
              pd_impl_text_printLen( drawX, y, &text[lineStart], lineLen );

            lineCount = lineCount + 1;
            y = y + lineHeight;

            lineStart = lineEnd;
            if( lineStart < len && (text[lineStart] == ' ' || text[lineStart] == '\n') )
              lineStart = lineStart + 1;

            // once the i==len "flush the last line" branch has run, looping
            // back would land on i==len again forever (still <= len) - see
            // CLAUDE.md's session-4 entry on this exact bug for the full story
            if( endOfString ) break;

            i = lineStart - 1;
            col = 0;
            lastSpace = -1;
        }
    }

    return lineCount * lineHeight;
}

void pd_impl_gfx_drawTextInRect( int* text, int len, PDStringEncoding encoding, int x, int y, int width, int height, PDTextWrappingMode wrap, PDTextAlignment align )
{
    if( text == NULL || len <= 0 ) return;

    // NOTE: alignment (align) is not honored - always left-aligned (documented gap)
    // multiply-color tint chosen per-font inside printLen/printLenCustom, see there
    pd_impl_text_layout( g_pd_current_font, text, len, width, wrap, g_pd_text_tracking, 0, x + PD_SCREEN_OFFSET_X, y + PD_SCREEN_OFFSET_Y, true );
}

int pd_impl_gfx_getTextHeightForMaxWidth( LCDFont* font, int* text, int len, int maxwidth, PDStringEncoding encoding, PDTextWrappingMode wrap, int tracking, int extraLeading )
{
    if( text == NULL || len <= 0 ) return 0;
    if( font == NULL ) font = g_pd_current_font; // same NULL="current font" convention as getTextWidth
    return pd_impl_text_layout( font, text, len, maxwidth, wrap, tracking, extraLeading, 0, 0, false );
}


// =============================================================================
//   WIRING
// =============================================================================


// safe no-op stubs (session 7 audit pass, see CLAUDE.md's setDrawMode entry
// for why every declared field is wired to something now): a real
// implementation would need per-glyph-page/kerning metadata this registry
// doesn't track, and a raw in-memory font-data format nothing in this
// project's reference material documents - out of scope, but no longer a
// live NULL-pointer trap. Matches this shim's real, working "one BIOS font
// or one registered glyph-atlas" scope (see this file's own header) - a
// game that never calls these (the common case) is unaffected either way.
LCDFontPage* pd_impl_gfx_getFontPage( LCDFont* font, int c )
{
    return NULL;
}

LCDFontGlyph* pd_impl_gfx_getPageGlyph( LCDFontPage* page, int c, LCDBitmap** bitmap, int* advance )
{
    if( bitmap != NULL ) *bitmap = NULL;
    if( advance != NULL ) *advance = 0;
    return NULL;
}

int pd_impl_gfx_getGlyphKerning( LCDFontGlyph* glyph, int glyphcode, int nextcode )
{
    return 0;
}

LCDFont* pd_impl_gfx_makeFontFromData( LCDFontData* data, int wide )
{
    return NULL;
}

void pd_impl_text_init( PlaydateAPI* api )
{
    api->graphics->loadFont = &pd_impl_gfx_loadFont;
    api->graphics->setFont = &pd_impl_gfx_setFont;
    api->graphics->getFontHeight = &pd_impl_gfx_getFontHeight;
    api->graphics->getTextWidth = &pd_impl_gfx_getTextWidth;
    api->graphics->setTextTracking = &pd_impl_gfx_setTextTracking;
    api->graphics->getTextTracking = &pd_impl_gfx_getTextTracking;
    api->graphics->setTextLeading = &pd_impl_gfx_setTextLeading;
    api->graphics->drawText = &pd_impl_gfx_drawText;
    api->graphics->drawTextInRect = &pd_impl_gfx_drawTextInRect;
    api->graphics->getTextHeightForMaxWidth = &pd_impl_gfx_getTextHeightForMaxWidth;

    api->graphics->getFontPage = &pd_impl_gfx_getFontPage;
    api->graphics->getPageGlyph = &pd_impl_gfx_getPageGlyph;
    api->graphics->getGlyphKerning = &pd_impl_gfx_getGlyphKerning;
    api->graphics->makeFontFromData = &pd_impl_gfx_makeFontFromData;
}


// *****************************************************************************
    #endif
// *****************************************************************************
