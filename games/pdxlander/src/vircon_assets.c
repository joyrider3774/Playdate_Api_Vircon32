// SPDX-License-Identifier: Unlicense
// NOT part of the original pdxlander source. Bridges the build-time-baked
// font texture to the path key the (mildly-edited) game code passes to
// loadFont() - mirrors games/bullethell/src/vircon_assets.c's own role
// exactly (same font asset, same registration shape). Must run before
// eventHandler(kEventInit)'s own loadFont() call - main.c calls this first.
#include "font_data.h"


void registerPdxlanderAssets(void)
{
    // Roobert-10-Bold-table-12-14.png (the real Playdate system font, from
    // Playdate_Api_SDL2's own pdxlander port under Source_pdxlander/System/
    // Fonts - the exact font pdxlander.c's loadFont() asks for by path,
    // "/System/Fonts/Roobert-10-Bold"): 192x308, cell 12x14 -> 16 columns x
    // 22 rows. Only the first 95 cells (ASCII 32 space .. 126 ~, row-major)
    // are ever referenced as glyphs - the remaining ~257 cells (extended/
    // accented characters this game's own text never uses) get real GPU
    // regions defined but are simply never looked up.
    // texture ID 0 = the only <texture> entry in pdxlander.xml
    pd_impl_gfx_registerFont( "/System/Fonts/Roobert-10-Bold", 0, 0, 32, 95, 16, 22, 0, 0, 12, 14, kFontGlyphWidths );
}
