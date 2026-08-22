/* *****************************************************************************
*  games/puzzleland/src/font_data.h                                           *
*  --------------------------------------------------------------------------- *
*  Per-glyph ADVANCE WIDTHS for this game's three real bundled Playdate       *
*  fonts, ASCII 32 (space)..126 (~), 95 entries each.                        *
*                                                                              *
*  `kAshWidths` (Asheville-Sans-14-Bold) - the .fnt file already lists its    *
*  glyphs in contiguous ASCII order, extracted with an unmodified copy of     *
*  games/rubido's own `tools/fnt_to_widths.py` (values match rubido's own     *
*  copy of this exact same font byte-for-byte, a useful sanity check).       *
*                                                                              *
*  `kMiniWidths`/`kMini2XWidths` (Mini Sans / Mini Sans 2X) are DIFFERENT:    *
*  their .fnt files list glyphs in a CUSTOM, non-ASCII order (space, ., A,    *
*  B, T, a, b, c, ...) - these widths were extracted by                       *
*  tools/reorder_font.py, the same tool that rebuilt their glyph-table PNGs   *
*  into real contiguous ASCII order (see that script's own header comment    *
*  for the full "why" - shim/pd_impl_text.h's registerFont only understands   *
*  a contiguous-ASCII-range table, not an arbitrary per-glyph mapping).       *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef PUZZLELAND_FONT_DATA_H
    #define PUZZLELAND_FONT_DATA_H

int[95] kAshWidths = {
    3, 2, 5, 9, 8, 12, 11, 3, 5, 5, 8, 8, 3, 6, 2, 6,
    9, 4, 9, 9, 9, 9, 9, 9, 10, 9, 2, 2, 7, 7, 7, 9,
    11, 10, 9, 9, 9, 8, 8, 9, 9, 2, 8, 10, 9, 12, 9, 9,
    9, 9, 9, 9, 10, 9, 10, 14, 8, 8, 8, 3, 6, 3, 6, 8,
    3, 8, 8, 8, 8, 8, 6, 8, 8, 2, 4, 8, 2, 12, 8, 8,
    8, 8, 6, 8, 6, 8, 8, 12, 9, 8, 8, 6, 2, 6, 10,
};

int[95] kMiniWidths = {
    4, 2, 5, 9, 6, 7, 6, 2, 3, 3, 6, 6, 2, 5, 2, 6,
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 2, 2, 5, 5, 5, 6,
    9, 6, 6, 6, 6, 6, 6, 6, 6, 2, 6, 7, 6, 7, 7, 6,
    6, 6, 6, 6, 6, 6, 7, 7, 6, 6, 6, 3, 6, 3, 6, 5,
    4, 6, 6, 6, 6, 6, 4, 6, 6, 2, 2, 6, 2, 8, 6, 6,
    6, 6, 6, 6, 4, 6, 6, 8, 6, 6, 6, 4, 2, 4, 8,
};

int[95] kMini2XWidths = {
    8, 4, 10, 18, 12, 14, 12, 4, 6, 6, 12, 12, 4, 10, 4, 12,
    12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 4, 4, 10, 10, 10, 12,
    18, 12, 12, 12, 12, 12, 12, 12, 12, 4, 12, 14, 12, 14, 14, 12,
    12, 12, 12, 12, 12, 12, 14, 14, 12, 12, 12, 6, 12, 6, 12, 10,
    8, 12, 12, 12, 12, 12, 8, 12, 12, 4, 4, 12, 4, 16, 12, 12,
    12, 12, 12, 12, 8, 12, 12, 16, 12, 12, 12, 8, 4, 8, 16,
};

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
