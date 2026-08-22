/* *****************************************************************************
*  games/worm/src/vircon_assets.c                                             *
*  --------------------------------------------------------------------------- *
*  NOT part of the real PlaydateAPI, and NOT part of the original worm        *
*  source - added for this port, nothing upstream was edited to need it.      *
*  Bridges this port's build-time-baked font texture to the exact path        *
*  string the (unmodified) game code passes to loadFont() at runtime - see    *
*  pd_impl_text.h for why this asset-registration bridge exists on this       *
*  platform at all.                                                           *
*                                                                              *
*  The glyph-table PNG here (assets/fonts/) is NOT a byte-for-byte copy of    *
*  the game's own real Source/fonts/SpaceMono-Bold-table-24-29.png - its ink  *
*  was recolored from opaque black to opaque white (alpha channel/            *
*  transparency untouched) before baking. This is load-bearing, not          *
*  cosmetic: upstream's own `drawTextColor()` helper (src/Worm.c) built       *
*  colored text by rendering black text into a pushContext'd mask bitmap and  *
*  compositing it - but this shim's pushContext target does NOT support       *
*  drawText at all (a documented, deliberate no-op - drawing into a CPU-side  *
*  pixel buffer needs its own software text-rendering path this shim doesn't  *
*  have, see shim/pd_impl_context.h's own header comment for the full list    *
*  of what does/doesn't work while a context is pushed). Since every single   *
*  call site in this game asks for the SAME thing - plain white text on a    *
*  black background, never inverted - `drawTextColor()` was rewritten (see    *
*  src/Worm.c's own header comment) to just call `drawText()` directly using  *
*  a REGISTERED custom font, which always draws in its own baked ink color    *
*  regardless of draw mode (`pd_impl_text.h`'s own documented behavior) - so  *
*  baking the ink as white in the first place is what makes plain drawText()  *
*  produce the right on-screen color, with no runtime masking trick needed    *
*  at all.                                                                    *
*                                                                              *
*  Only 6 rows (96 cells >= 95 ASCII glyphs actually used) of the source      *
*  table PNG's real 38 rows are registered, matching the same "register      *
*  only what's looked up" convention as every other font in this project.    *
***************************************************************************** */

#include "font_data.h"

void registerWormAssets( void )
{
    // texture ID 0, 16 columns x 6 rows, cell 24x29, ASCII 32..126
    pd_impl_gfx_registerFont( "fonts/SpaceMono-Bold", 0, 0, 32, 95, 16, 6, 0, 0, 24, 29, kFontGlyphWidths );
}
