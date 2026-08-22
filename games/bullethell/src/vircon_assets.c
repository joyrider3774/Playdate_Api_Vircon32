// SPDX-License-Identifier: Unlicense
// NOT part of the original playdate-bullethell-c source. Bridges the
// build-time-baked font texture to the path key the (mildly-edited)
// game code passes to loadFont() - mirrors games/waternet/src/
// vircon_assets.c's own role, see that file's comment for the general
// reasoning. Must run before game_init() (which calls loadFont() by this
// same key) - called from main() before eventHandler(kEventInit).
// *****************************************************************************
#include "font_data.h"
// *****************************************************************************


void registerBullethellAssets()
{
    // Roobert-10-Bold-table-12-14.png (the real Playdate system font,
    // from Playdate_Api_SDL2's own bullethell port under Source_bullethell/
    // System/Fonts): 192x308, cell 12x14 -> 16 columns x 22 rows. Only the
    // first 95 cells (ASCII 32 space .. 126 ~, row-major) are ever
    // referenced as glyphs - the remaining ~257 cells in the table (extended/
    // accented characters this game's own text never uses) get real GPU
    // regions defined but are simply never looked up.
    // texture ID 0 = the only <texture> entry in bullethell.xml
    pd_impl_gfx_registerFont( "font", 0, 0, 32, 95, 16, 22, 0, 0, 12, 14, kFontGlyphWidths );
}
