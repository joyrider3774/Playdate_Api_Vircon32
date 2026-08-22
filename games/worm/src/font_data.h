/* *****************************************************************************
*  games/worm/src/font_data.h                                                 *
*  --------------------------------------------------------------------------- *
*  Per-glyph ADVANCE WIDTHS for SpaceMono-Bold, this game's own real bundled   *
*  font (Source/fonts/SpaceMono-Bold.fnt/.png) - extracted via                *
*  tools/fnt_to_widths.py (unmodified copy of the script from                 *
*  games/bullethell/tools). ASCII 32 (space)..126 (~), 95 entries. Space Mono  *
*  is (as its name says) a genuinely monospace font - every glyph is 12px     *
*  wide - but the widths are still wired in as real per-glyph data rather      *
*  than assumed uniform, matching every other font in this project.           *
*                                                                              *
*  See src/vircon_assets.c's own header comment for why this port's copy of   *
*  the glyph-table PNG has its ink recolored from black to white before       *
*  baking - not part of upstream, but load-bearing for this shim.             *
***************************************************************************** */
    #ifndef WORM_FONT_DATA_H
    #define WORM_FONT_DATA_H

int[95] kFontGlyphWidths = {
    12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12,
    12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12,
    12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12,
    12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12,
    12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12,
    12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12,
};

    #endif
