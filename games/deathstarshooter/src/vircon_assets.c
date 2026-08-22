/* *****************************************************************************
*  games/deathstarshooter/src/vircon_assets.c                                 *
*  --------------------------------------------------------------------------- *
*  NOT part of the real PlaydateAPI, and NOT part of the original             *
*  deathStarShooter source - added for this port. Bridges this port's         *
*  build-time-baked textures to the exact path strings the (unmodified) game  *
*  code passes to loadBitmap()/loadBitmapTable()/loadFont() at runtime - see  *
*  pd_impl_bitmap.h/pd_impl_text.h for why this asset-registration bridge     *
*  exists on this platform at all (no runtime file loading is possible;       *
*  everything must be baked into the ROM at build time and addressed by a     *
*  fixed integer texture ID). Texture IDs below match                        *
*  deathstarshooter.xml's <texture> declaration order exactly - keep both in  *
*  sync if either changes.                                                    *
*                                                                              *
*  No native (non-Playdate) Vircon32 sibling port of this game exists         *
*  anywhere in this environment (checked first, per this project's own        *
*  established practice - see e.g. games/spaceshipment's README) - this is    *
*  original asset-layout work, not a reuse of prior art.                     *
*                                                                              *
*  Font ink color: both bundled fonts (Asheville-Sans-14-Bold,               *
*  Nontendo-Bold-2x) are baked BLACK-ink-on-transparent in their real,        *
*  unmodified Source/fonts/*.png files (confirmed by direct pixel sampling)   *
*  - but every single place this game ever draws text is against a           *
*  kColorBlack-cleared background requesting kDrawModeFillWhite (white text). *
*  A registered custom font on this shim always draws its own baked ink       *
*  color regardless of the requested draw mode (a real, previously-documented *
*  limitation - see CLAUDE.md's games/worm/games/playing-with-blocks/         *
*  games/pdxlander/games/puzzleland/games/retrotime entries for the same bug  *
*  class hit repeatedly across this project) - black-on-black would be        *
*  completely invisible for every HUD/countdown/game-over text in this game.  *
*  Since EVERY use of both fonts here wants white text (unlike e.g.           *
*  games/puzzleland, which needed a white background box because only SOME    *
*  of its text needed to be readable over a dark strip), the simpler fix       *
*  already established by games/worm/games/retrotime applies directly:        *
*  recolor the glyph ink to white AT BAKE TIME (see this game's own README    *
*  for the exact one-off PIL script used) instead of touching graphics.c's    *
*  own draw calls at all.                                                    *
***************************************************************************** */

void registerDeathStarShooterAssets(void)
{
    pd_impl_gfx_registerBitmap( "images/welcome.png", 0, 0, 0, 0, 400, 240 );

    // useTheCrank.png is genuinely 420x240 in the real, unmodified source
    // asset (20px wider than Playdate's own 400px-wide screen) - baked and
    // registered at its real, full size; see this game's own README for
    // what that means on screen (real hardware would silently clip the
    // extra 20px at its own screen edge, this shim's ROM-texture drawBitmap
    // has no equivalent destination clipping so those 20px spill into the
    // Vircon32 letterbox margin instead - a cosmetic-only difference from
    // real hardware, not a bug introduced by this port).
    pd_impl_gfx_registerBitmap( "images/useTheCrank.png", 1, 0, 0, 0, 420, 240 );

    pd_impl_gfx_registerBitmap( "images/deathStar.png", 2, 0, 0, 0, 100, 100 );

    // ships-table-12-12.png: 120 wide x 12 tall = 10 stacked 12x12 frames,
    // 10 columns x 1 row (matches STARSHIP_TYPES=10 exactly)
    pd_impl_gfx_registerBitmapTable( "images/ships", 3, 0, 10, 1, 0, 0, 12, 12 );

    // Asheville-Sans-14-Bold-white.png (recolored copy of the real,
    // unmodified Source/fonts/Asheville-Sans-14-Bold-table-20-20.png - see
    // this file's own header comment): 320x380 = 16 cols x 19 rows, ASCII
    // order starting at space (32) - already contiguous ASCII, same
    // situation as games/bunnymark's own Asheville-Sans-14-Light. Only the
    // first 95 cells (ASCII 32..126) are ever referenced as glyphs, so only
    // 6 of the texture's 19 rows get real GPU regions defined (96 cells,
    // matching games/bunnymark's own rows=6 precedent) - the remaining 13
    // rows (accented/Japanese glyphs this game's text never uses) are simply
    // never looked up.
    pd_impl_gfx_registerFont( "fonts/Asheville-Sans-14-Bold.pft", 4, 0, 32, 95, 16, 6, 0, 0, 20, 20, kFontGlyphWidths );

    // Nontendo-Bold-2x-ascii-white.png (tools/reorder_font.py output, THEN
    // recolored - see this file's own header comment): 320x156 = 16 cols x
    // 6 rows, real ASCII 32..126 order (the real source .fnt file lists its
    // 78 real glyphs in a custom non-alphabetical order, same problem as
    // games/puzzleland's "Mini Sans" fonts - reorder_font.py rebuilt a real
    // ASCII-ordered table from it).
    pd_impl_gfx_registerFont( "fonts/Nontendo-Bold-2x.pft", 5, 0, 32, 95, 16, 6, 0, 0, 20, 26, kBigFontGlyphWidths );
}
