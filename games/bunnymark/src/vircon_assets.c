/* *****************************************************************************
*  games/bunnymark/src/vircon_assets.c                                        *
*  --------------------------------------------------------------------------- *
*  NOT part of the real PlaydateAPI, and NOT part of the original Bunnymark   *
*  source - added for this port, nothing upstream was edited to need it.      *
*  Bridges this port's build-time-baked textures to the exact path strings    *
*  the (mildly-edited, see src/game.c's own header comment) game code passes  *
*  to loadBitmap()/loadFont() at runtime - see pd_impl_bitmap.h/pd_impl_text.h *
*  for why this asset-registration bridge exists on this platform at all (no  *
*  runtime file loading of images/fonts is possible; everything must be      *
*  baked into the ROM at build time and addressed by a fixed integer ID).     *
*  Texture IDs below match bunnymark.xml's <texture> declaration order        *
*  exactly - keep the two in sync if either changes.                          *
*                                                                              *
*  The font: upstream's game.c never calls setFont() anywhere, relying on     *
*  real Playdate hardware's own documented default system font for its       *
*  undecorated drawText()/drawFPS() calls - which, per Panic's SDK           *
*  convention, is Asheville-Sans-14-Light (confirmed by checking what's      *
*  actually bundled in this game's own real .pdx build, and in the           *
*  reference Playdate_Api_SDL2 project's own bunnymark port under            *
*  Source_bunnymark/System/Fonts - both ship this exact font even though     *
*  the game source itself never references a font path string at all). This  *
*  shim's own default (when no font is ever set) falls back to the Vircon32  *
*  BIOS font instead - a real, working default, but not what real Playdate   *
*  hardware would actually show here. Registered and explicitly selected via *
*  one added `setFont()` call in src/game.c's `setupGame()` (see that file's *
*  own header comment) so this port's text matches the real device's        *
*  appearance instead. Only 6 rows (96 cells >= 95 ASCII glyphs actually     *
*  used) of the source table PNG's real 20 rows are registered, matching the *
*  same "register only what's looked up" convention as every other font in  *
*  this project.                                                             *
***************************************************************************** */

#include "font_data.h"

void registerBunnymarkAssets( void )
{
    pd_impl_gfx_registerBitmap( "images/wabbit_alpha", 0, 0, 0, 0, 32, 32 );

    // texture ID 1, 16 columns x 6 rows, cell 20x20, ASCII 32..126
    pd_impl_gfx_registerFont( "fonts/Asheville-Sans-14-Light", 1, 0, 32, 95, 16, 6, 0, 0, 20, 20, kFontGlyphWidths );
}
