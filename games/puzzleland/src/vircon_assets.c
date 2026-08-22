/* *****************************************************************************
*  games/puzzleland/src/vircon_assets.c                                       *
*  --------------------------------------------------------------------------- *
*  NOT part of the real PlaydateAPI, and NOT part of the original             *
*  puzzleland_playdate source - added for this port, matching every other     *
*  port in this project's own asset-registration-bridge pattern (see          *
*  games/rubido/src/vircon_assets.c). Bridges this port's build-time-baked    *
*  textures/sounds to the exact path strings the (mildly-edited) game code    *
*  passes to loadBitmap()/loadBitmapTable()/loadFont()/sample->load() at      *
*  runtime. Texture/sound IDs below match puzzleland.xml's <texture>/         *
*  <sound> declaration order exactly - keep the two in sync if either         *
*  changes.                                                                   *
*                                                                              *
*  Two assets here are NOT plain bitmaps, converted from upstream's runtime-  *
*  crop tricks (see cplayer.c/cfairy.c/nextstage.c's own header comments):    *
*   - "graphics/ryf-player" / "graphics/ryf-fairy" -> real LCDBitmapTables    *
*     (pre-existing sprite-strip animation frames).                          *
*   - "graphics/bridge-frames" -> a SYNTHESIZED 24-frame LCDBitmapTable       *
*     (tools/gen_bridge_frames.py), not an upstream asset at all - the        *
*     progressive bridge-reveal effect baked to discrete frames at build      *
*     time. "graphics/bridge" is ALSO registered as a plain bitmap (used      *
*     once the reveal is complete, drawn in full).                           *
***************************************************************************** */

#include "font_data.h"

void registerPuzzlelandAssets(void)
{
    pd_impl_gfx_registerBitmap("graphics/betweenstage", 0, 0, 0, 0, 320, 240);
    pd_impl_gfx_registerBitmap("graphics/betweenstagelevel1", 1, 0, 0, 0, 320, 240);
    pd_impl_gfx_registerBitmap("graphics/blockactiveimage", 2, 0, 0, 0, 12, 12);
    pd_impl_gfx_registerBitmap("graphics/blockimage", 3, 0, 0, 0, 12, 12);
    pd_impl_gfx_registerBitmap("graphics/border1", 4, 0, 0, 0, 12, 12);
    pd_impl_gfx_registerBitmap("graphics/border2", 5, 0, 0, 0, 12, 12);
    pd_impl_gfx_registerBitmap("graphics/border3", 6, 0, 0, 0, 12, 12);
    pd_impl_gfx_registerBitmap("graphics/border4", 7, 0, 0, 0, 12, 12);
    pd_impl_gfx_registerBitmap("graphics/border5", 8, 0, 0, 0, 12, 12);
    pd_impl_gfx_registerBitmap("graphics/border6", 9, 0, 0, 0, 12, 12);
    pd_impl_gfx_registerBitmap("graphics/border7", 10, 0, 0, 0, 12, 12);
    pd_impl_gfx_registerBitmap("graphics/bridge", 11, 0, 0, 0, 113, 16);
    // synthesized 24-frame reveal-width table (tools/gen_bridge_frames.py), 6x4 grid, 113x16 cells
    pd_impl_gfx_registerBitmapTable("graphics/bridge-frames", 12, 0, 6, 4, 0, 0, 113, 16);
    pd_impl_gfx_registerBitmap("graphics/hand", 13, 0, 0, 0, 26, 14);
    pd_impl_gfx_registerBitmap("graphics/intro", 14, 0, 0, 0, 320, 240);
    pd_impl_gfx_registerBitmap("graphics/oldman", 15, 0, 0, 0, 320, 240);
    pd_impl_gfx_registerBitmap("graphics/optionsselect", 16, 0, 0, 0, 26, 26);
    pd_impl_gfx_registerBitmap("graphics/paper", 17, 0, 0, 0, 320, 240);
    pd_impl_gfx_registerBitmap("graphics/roombackground", 18, 0, 0, 0, 320, 240);
    pd_impl_gfx_registerBitmap("graphics/ryf-cloud", 19, 0, 0, 0, 60, 28);
    // 2-frame horizontal strip, 27x33 cells - see cfairy.c's own header comment
    pd_impl_gfx_registerBitmapTable("graphics/ryf-fairy", 20, 0, 2, 1, 0, 0, 27, 33);
    // 19-frame horizontal strip, 23x28 cells - see cplayer.c's own header comment
    pd_impl_gfx_registerBitmapTable("graphics/ryf-player", 21, 0, 19, 1, 0, 0, 23, 28);
    pd_impl_gfx_registerBitmap("graphics/ryf-shadow", 22, 0, 0, 0, 20, 4);
    pd_impl_gfx_registerBitmap("graphics/ryf-smallcloud", 23, 0, 0, 0, 30, 14);
    pd_impl_gfx_registerBitmap("graphics/select", 24, 0, 0, 0, 26, 26);
    pd_impl_gfx_registerBitmap("graphics/spaceship", 25, 0, 0, 0, 53, 38);
    pd_impl_gfx_registerBitmap("graphics/stageblock1", 26, 0, 0, 0, 25, 37);
    pd_impl_gfx_registerBitmap("graphics/stageblock2", 27, 0, 0, 0, 62, 12);
    pd_impl_gfx_registerBitmap("graphics/stageblock3", 28, 0, 0, 0, 37, 37);
    pd_impl_gfx_registerBitmap("graphics/stageblock4", 29, 0, 0, 0, 37, 25);
    pd_impl_gfx_registerBitmap("graphics/stageblock5", 30, 0, 0, 0, 50, 25);
    pd_impl_gfx_registerBitmap("graphics/stageblock6", 31, 0, 0, 0, 37, 37);
    pd_impl_gfx_registerBitmap("graphics/stageblock7", 32, 0, 0, 0, 37, 37);
    pd_impl_gfx_registerBitmap("graphics/stageblock8", 33, 0, 0, 0, 37, 37);
    pd_impl_gfx_registerBitmap("graphics/stageblock9", 34, 0, 0, 0, 37, 37);
    pd_impl_gfx_registerBitmap("graphics/stageblock10", 35, 0, 0, 0, 25, 25);
    pd_impl_gfx_registerBitmap("graphics/stageclearkader", 36, 0, 0, 0, 210, 80);
    pd_impl_gfx_registerBitmap("graphics/title", 37, 0, 0, 0, 320, 240);
    pd_impl_gfx_registerBitmap("graphics/titleselector", 38, 0, 0, 0, 185, 14);

    // texture 39, 16 cols x 6 rows, cell 20x20, ASCII 32..126 (already contiguous ASCII order upstream)
    pd_impl_gfx_registerFont("fonts/Asheville-Sans-14-Bold/Asheville-Sans-14-Bold", 39, 0, 32, 95, 16, 6, 0, 0, 20, 20, kAshWidths);
    // texture 40, 16 cols x 6 rows, cell 9x10 - rebuilt into ASCII order by tools/reorder_font.py
    pd_impl_gfx_registerFont("fonts/Mini Sans/Mini Sans", 40, 0, 32, 95, 16, 6, 0, 0, 9, 10, kMiniWidths);
    // texture 41, 16 cols x 6 rows, cell 18x20 - rebuilt into ASCII order by tools/reorder_font.py
    pd_impl_gfx_registerFont("fonts/Mini Sans 2X/Mini Sans 2X", 41, 0, 32, 95, 16, 6, 0, 0, 18, 20, kMini2XWidths);
    // "fonts/Nano Sans/Nano Sans" is loaded by the game but never actually
    // selected via setFont() anywhere (confirmed by grep against upstream's
    // whole src tree) - left unregistered on purpose; loadFont() on an
    // unmatched path falls back to this shim's BIOS font, which is never
    // drawn either way since nothing ever selects it.

    pd_impl_snd_registerSound("sounds/bridge", 0);
    pd_impl_snd_registerSound("sounds/drop", 1);
    pd_impl_snd_registerSound("sounds/elf", 2);
    pd_impl_snd_registerSound("sounds/error", 3);
    pd_impl_snd_registerSound("sounds/menu", 4);
    pd_impl_snd_registerSound("sounds/pickup", 5);
    pd_impl_snd_registerSound("sounds/rotate", 6);
    pd_impl_snd_registerSound("sounds/select", 7);
    pd_impl_snd_registerSound("sounds/stageend", 8);
    pd_impl_snd_registerSound("sounds/text", 9);
    pd_impl_snd_registerSound("music/game1", 10);
    pd_impl_snd_registerSound("music/game2", 11);
    pd_impl_snd_registerSound("music/oldman", 12);
    pd_impl_snd_registerSound("music/stage", 13);
    pd_impl_snd_registerSound("music/title", 14);
}
