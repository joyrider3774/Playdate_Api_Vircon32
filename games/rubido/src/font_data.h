/* *****************************************************************************
*  games/rubido/src/font_data.h                                               *
*  --------------------------------------------------------------------------- *
*  Per-glyph ADVANCE WIDTHS for Asheville-Sans-14-Bold, this game's own real   *
*  bundled font (Source/fonts/Asheville-Sans-14-Bold/*.fnt/.png) - extracted  *
*  via tools/fnt_to_widths.py (unmodified copy of the script from             *
*  games/bullethell/tools). ASCII 32 (space)..126 (~), 95 entries. A          *
*  genuinely proportional font, unlike games/playing-with-blocks's monospace  *
*  Public-Pixel font. Drawn as-is (black ink, no recoloring needed - unlike   *
*  games/worm's font, this game only ever draws this font as plain black     *
*  text on a white/light background, matching the font's own natural baked   *
*  ink color).                                                                *
***************************************************************************** */
    #ifndef RUBIDO_FONT_DATA_H
    #define RUBIDO_FONT_DATA_H

int[95] kFontGlyphWidths = {
    3, 2, 5, 9, 8, 12, 11, 3, 5, 5, 8, 8, 3, 6, 2, 6,
    9, 4, 9, 9, 9, 9, 9, 9, 10, 9, 2, 2, 7, 7, 7, 9,
    11, 10, 9, 9, 9, 8, 8, 9, 9, 2, 8, 10, 9, 12, 9, 9,
    9, 9, 9, 9, 10, 9, 10, 14, 8, 8, 8, 3, 6, 3, 6, 8,
    3, 8, 8, 8, 8, 8, 6, 8, 8, 2, 4, 8, 2, 12, 8, 8,
    8, 8, 6, 8, 6, 8, 8, 12, 9, 8, 8, 6, 2, 6, 10,
};

    #endif
