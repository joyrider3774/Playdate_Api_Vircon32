/* *****************************************************************************
*  games/blips/src/font_data.h                                                *
*  --------------------------------------------------------------------------- *
*  NOT part of the original blips_playdate source. Per-glyph advance-width     *
*  tables for the game's own three real bundled fonts (Roboto-Black at 12/16/24*
*  point). blips_playdate bundles the EXACT SAME font family/point sizes as    *
*  games/sokoban did (confirmed byte-identical by direct pixel diff of both     *
*  games' `-table-WxH.png` glyph atlases, cropped-region-for-cropped-region -   *
*  same source font, same build), so this file is copied verbatim from         *
*  `games/sokoban/src/font_data.h` rather than re-parsed from                  *
*  `blips_playdate/Source/fonts/Roboto-Black-*.fnt` (a plain UTF-8 text         *
*  `<char><TAB><width>` format, confirmed by direct inspection - NOT Panic's    *
*  proprietary binary `.pft` glyph format) - same data either way, no need to   *
*  re-derive it. See vircon_assets.c's own `registerFont()` calls for the      *
*  exact grid/cell parameters used with these three arrays. ASCII 32 (space)   *
*  .. 126 (~), 95 glyphs, row-major.                                          *
***************************************************************************** */

int[95] kFont12Widths = {
3, 4, 4, 7, 7, 9, 9, 2, 5, 5, 6, 7, 4, 6, 4, 5, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 4, 4, 7, 8, 7, 7, 11, 9, 8, 8, 8, 7, 7, 9, 9, 4, 7, 8, 7, 11, 9, 9, 8, 9, 8, 8, 8, 8, 8, 11, 8, 8, 8, 4, 6, 4, 6, 6, 5, 7, 7, 7, 7, 7, 5, 7, 7, 4, 4, 7, 4, 11, 7, 7, 7, 7, 5, 7, 5, 7, 7, 9, 7, 7, 7, 4, 4, 4, 8
};

int[95] kFont16Widths = {
4, 5, 6, 10, 10, 12, 11, 3, 6, 6, 8, 9, 5, 8, 5, 6, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 5, 5, 9, 10, 9, 9, 15, 11, 11, 11, 11, 9, 9, 11, 12, 5, 9, 11, 9, 15, 12, 12, 11, 12, 11, 11, 11, 11, 11, 14, 11, 11, 10, 5, 7, 5, 8, 8, 6, 9, 10, 9, 9, 9, 6, 10, 10, 5, 5, 9, 5, 14, 10, 9, 10, 9, 7, 9, 6, 10, 9, 12, 9, 9, 9, 6, 5, 6, 11
};

int[95] kFont24Widths = {
6, 7, 8, 14, 14, 18, 17, 4, 9, 9, 12, 13, 7, 11, 8, 9, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 8, 7, 13, 15, 13, 13, 22, 17, 16, 16, 16, 14, 14, 17, 17, 8, 14, 16, 14, 22, 17, 17, 16, 17, 16, 16, 16, 16, 16, 21, 16, 16, 15, 7, 11, 7, 11, 11, 9, 13, 14, 13, 14, 14, 9, 14, 14, 7, 7, 14, 7, 21, 14, 14, 14, 14, 10, 13, 9, 14, 13, 18, 13, 13, 13, 8, 7, 8, 16
};
