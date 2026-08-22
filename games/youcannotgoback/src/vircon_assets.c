/* *****************************************************************************
*  games/youcannotgoback/src/vircon_assets.c                                  *
*  --------------------------------------------------------------------------- *
*  NOT part of the real PlaydateAPI, and NOT part of the original You Cannot   *
*  Go Back source - added for this port. Bridges this port's build-time-baked  *
*  textures/sounds to the exact path strings the (largely unmodified) game     *
*  code passes to loadBitmap()/loadBitmapTable()/loadFont()/AudioSample::load()/*
*  FilePlayer::loadIntoPlayer() at runtime - see pd_impl_bitmap.h/             *
*  pd_impl_text.h/pd_impl_sound.h for why this asset-registration bridge      *
*  exists on this platform at all (no runtime file loading of any kind is     *
*  possible; everything must be baked into the ROM at build time and          *
*  addressed by a fixed integer ID). Texture/sound IDs below match            *
*  youcannotgoback.xml's <texture>/<sound> declaration order exactly - keep    *
*  both in sync if either changes.                                            *
*                                                                              *
*  No native (non-Playdate) Vircon32 sibling port of this game exists         *
*  anywhere in this environment (checked first, per this project's own        *
*  established practice) - original asset-layout work.                       *
*                                                                              *
*  Font ink: all 3 real bundled fonts bake BLACK-ink-on-transparent (confirmed *
*  by direct pixel sampling) - every real call site in this game already      *
*  draws them over a WHITE background requesting kDrawModeFillBlack (matches   *
*  the font's own real ink color, no recolor-at-bake-time needed, unlike       *
*  several prior ports in this project) - see this game's own README for the   *
*  one small exception (renderGameFrame's version-text) that needed a white    *
*  background box instead.                                                    *
*                                                                              *
*  Greek font: registered from a NEW atlas (tools/gen_greek_font.py's own      *
*  output, assets/fonts/greek-ascii-table-10-12.png) mapping the 45 real       *
*  glyphs this level's own puzzle text ever uses onto a private ASCII          *
*  placeholder codepoint range (40..84) instead of their real Greek Unicode    *
*  codepoints - see src/levels/greek.c's own header comment for the full       *
*  reasoning (this dialect's source charset is documented CP1252/Latin-1, not  *
*  Unicode - a raw UTF-8 literal in source was a real, untested risk this      *
*  port declined to take on).                                                 *
***************************************************************************** */

void registerYouCannotGoBackAssets(void)
{
    // --- bitmap tables (real Playdate multi-frame image tables) ---
    // spritesheet-table-8-8.png: 256x128 = 32x32 cells @ 8x8 (SSHEET_X/Y)
    pd_impl_gfx_registerBitmapTable( "images/spritesheet", 0, 0, 32, 32, 0, 0, 8, 8 );
    // floorArrow-table-16-16.png: 128x16 = 8x1 cells @ 16x16
    pd_impl_gfx_registerBitmapTable( "images/floorArrow", 1, 0, 8, 1, 0, 0, 16, 16 );
    // clack-table-19-15.png: 38x15 = 2x1 cells @ 19x15
    pd_impl_gfx_registerBitmapTable( "images/clack", 2, 0, 2, 1, 0, 0, 19, 15 );
    // player-table-16-16.png: 96x16 = 6x1 cells @ 16x16 (MAX_FRAMES)
    pd_impl_gfx_registerBitmapTable( "images/player", 3, 0, 6, 1, 0, 0, 16, 16 );

    // --- single images ---
    pd_impl_gfx_registerBitmap( "images/gameover", 4, 0, 0, 0, 40, 68 );
    pd_impl_gfx_registerBitmap( "images/saw_a", 5, 0, 0, 0, 81, 80 );
    pd_impl_gfx_registerBitmap( "images/saw_b", 6, 0, 0, 0, 81, 80 );
    pd_impl_gfx_registerBitmap( "images/treasure_banner", 7, 0, 0, 0, 107, 76 );
    pd_impl_gfx_registerBitmap( "images/border_left", 8, 0, 0, 0, 128, 240 );
    pd_impl_gfx_registerBitmap( "images/border_right", 9, 0, 0, 0, 128, 240 );
    pd_impl_gfx_registerBitmap( "images/bomb0", 10, 0, 0, 0, 32, 32 );
    pd_impl_gfx_registerBitmap( "images/bomb1", 11, 0, 0, 0, 32, 32 );
    pd_impl_gfx_registerBitmap( "images/bomb2", 12, 0, 0, 0, 32, 32 );
    pd_impl_gfx_registerBitmap( "images/explosion", 13, 0, 0, 0, 64, 64 );
    pd_impl_gfx_registerBitmap( "images/spear", 14, 0, 0, 0, 16, 48 );
    pd_impl_gfx_registerBitmap( "images/rotate", 15, 0, 0, 0, 32, 32 );
    pd_impl_gfx_registerBitmap( "images/hole", 16, 0, 0, 0, 33, 36 );
    pd_impl_gfx_registerBitmap( "images/target", 17, 0, 0, 0, 32, 32 );
    pd_impl_gfx_registerBitmap( "images/ball", 18, 0, 0, 0, 32, 32 );
    pd_impl_gfx_registerBitmap( "images/danger", 19, 0, 0, 0, 92, 77 );
    pd_impl_gfx_registerBitmap( "images/parchment", 20, 0, 0, 0, 58, 27 );
    pd_impl_gfx_registerBitmap( "images/wheel_frame", 21, 0, 0, 0, 83, 99 );
    pd_impl_gfx_registerBitmap( "images/wheel_inner0", 22, 0, 0, 0, 79, 79 );
    pd_impl_gfx_registerBitmap( "images/wheel_inner1", 23, 0, 0, 0, 79, 79 );
    pd_impl_gfx_registerBitmap( "images/wheel_inner2", 24, 0, 0, 0, 79, 79 );
    pd_impl_gfx_registerBitmap( "images/ycgb", 25, 0, 0, 0, 77, 127 );

    // --- fonts ---
    // font-Bitmore-Medieval-Bold-table-8-11.png: 128x66 = 16x6 cells @ 8x11,
    // real ASCII order (space..~, contiguous - confirmed against the real
    // .fnt file's own listed order), proportional (real per-glyph widths
    // below, from the same .fnt - the kerning-PAIR lines further down that
    // same file are NOT per-glyph widths and are not used here, this shim
    // has no kerning-pair concept).
    int[95] kBitmoreWidths;
    kBitmoreWidths[0]=3; kBitmoreWidths[1]=3; kBitmoreWidths[2]=5; kBitmoreWidths[3]=7; kBitmoreWidths[4]=6;
    kBitmoreWidths[5]=8; kBitmoreWidths[6]=7; kBitmoreWidths[7]=3; kBitmoreWidths[8]=3; kBitmoreWidths[9]=3;
    kBitmoreWidths[10]=4; kBitmoreWidths[11]=5; kBitmoreWidths[12]=3; kBitmoreWidths[13]=4; kBitmoreWidths[14]=3;
    kBitmoreWidths[15]=5; kBitmoreWidths[16]=6; kBitmoreWidths[17]=2; kBitmoreWidths[18]=6; kBitmoreWidths[19]=6;
    kBitmoreWidths[20]=6; kBitmoreWidths[21]=6; kBitmoreWidths[22]=6; kBitmoreWidths[23]=6; kBitmoreWidths[24]=6;
    kBitmoreWidths[25]=6; kBitmoreWidths[26]=3; kBitmoreWidths[27]=4; kBitmoreWidths[28]=5; kBitmoreWidths[29]=6;
    kBitmoreWidths[30]=5; kBitmoreWidths[31]=7; kBitmoreWidths[32]=8; kBitmoreWidths[33]=6; kBitmoreWidths[34]=6;
    kBitmoreWidths[35]=6; kBitmoreWidths[36]=6; kBitmoreWidths[37]=6; kBitmoreWidths[38]=6; kBitmoreWidths[39]=6;
    kBitmoreWidths[40]=6; kBitmoreWidths[41]=4; kBitmoreWidths[42]=6; kBitmoreWidths[43]=6; kBitmoreWidths[44]=5;
    kBitmoreWidths[45]=8; kBitmoreWidths[46]=8; kBitmoreWidths[47]=6; kBitmoreWidths[48]=6; kBitmoreWidths[49]=7;
    kBitmoreWidths[50]=6; kBitmoreWidths[51]=6; kBitmoreWidths[52]=6; kBitmoreWidths[53]=6; kBitmoreWidths[54]=8;
    kBitmoreWidths[55]=8; kBitmoreWidths[56]=8; kBitmoreWidths[57]=6; kBitmoreWidths[58]=6; kBitmoreWidths[59]=3;
    kBitmoreWidths[60]=5; kBitmoreWidths[61]=3; kBitmoreWidths[62]=7; kBitmoreWidths[63]=6; kBitmoreWidths[64]=3;
    kBitmoreWidths[65]=7; kBitmoreWidths[66]=6; kBitmoreWidths[67]=6; kBitmoreWidths[68]=6; kBitmoreWidths[69]=6;
    kBitmoreWidths[70]=6; kBitmoreWidths[71]=6; kBitmoreWidths[72]=6; kBitmoreWidths[73]=4; kBitmoreWidths[74]=5;
    kBitmoreWidths[75]=6; kBitmoreWidths[76]=3; kBitmoreWidths[77]=8; kBitmoreWidths[78]=6; kBitmoreWidths[79]=6;
    kBitmoreWidths[80]=6; kBitmoreWidths[81]=6; kBitmoreWidths[82]=6; kBitmoreWidths[83]=6; kBitmoreWidths[84]=5;
    kBitmoreWidths[85]=6; kBitmoreWidths[86]=6; kBitmoreWidths[87]=6; kBitmoreWidths[88]=6; kBitmoreWidths[89]=6;
    kBitmoreWidths[90]=6; kBitmoreWidths[91]=5; kBitmoreWidths[92]=3; kBitmoreWidths[93]=5; kBitmoreWidths[94]=5;
    pd_impl_gfx_registerFont( "fonts/font-Bitmore-Medieval-Bold", 26, 0, 32, 95, 16, 6, 0, 0, 8, 11, kBitmoreWidths );

    // Roobert-9-Mono-Condensed-table-8-14.png: 128x84 = 16x6 cells @ 8x14,
    // real ASCII order, uniform width 8 (fixed-width font, matches the real
    // .fnt file exactly - no glyphWidths array needed, NULL = cellWidth).
    pd_impl_gfx_registerFont( "fonts/Roobert-9-Mono-Condensed", 27, 0, 32, 95, 16, 6, 0, 0, 8, 14, NULL );

    // Greek font: see this file's own header comment and
    // src/levels/greek.c's - a NEW 9x5 atlas (tools/gen_greek_font.py)
    // mapping the real Greek glyph shapes onto ASCII placeholder codepoints
    // 40..84, in the exact order levels/greek.c's own g_ycgb_greek_letters/
    // g_ycgb_greek_clues placeholder strings expect.
    int[45] kGreekWidths;
    kGreekWidths[0]=6; kGreekWidths[1]=5; kGreekWidths[2]=5; kGreekWidths[3]=7; kGreekWidths[4]=6;
    kGreekWidths[5]=7; kGreekWidths[6]=6; kGreekWidths[7]=7; kGreekWidths[8]=4; kGreekWidths[9]=5;
    kGreekWidths[10]=6; kGreekWidths[11]=6; kGreekWidths[12]=6; kGreekWidths[13]=7; kGreekWidths[14]=5;
    kGreekWidths[15]=5; kGreekWidths[16]=6; kGreekWidths[17]=6; kGreekWidths[18]=7; kGreekWidths[19]=6;
    kGreekWidths[20]=5; kGreekWidths[21]=6; kGreekWidths[22]=6; kGreekWidths[23]=6; kGreekWidths[24]=3;
    kGreekWidths[25]=5; kGreekWidths[26]=6; kGreekWidths[27]=5; kGreekWidths[28]=6; kGreekWidths[29]=6;
    kGreekWidths[30]=6; kGreekWidths[31]=6; kGreekWidths[32]=6; kGreekWidths[33]=6; kGreekWidths[34]=4;
    kGreekWidths[35]=5; kGreekWidths[36]=6; kGreekWidths[37]=7; kGreekWidths[38]=5; kGreekWidths[39]=5;
    kGreekWidths[40]=7; kGreekWidths[41]=6; kGreekWidths[42]=5; kGreekWidths[43]=6; kGreekWidths[44]=6;
    pd_impl_gfx_registerFont( "fonts/Greek-8", 28, 0, 40, 45, 9, 5, 0, 0, 10, 12, kGreekWidths );

    // --- sounds ---
    pd_impl_snd_registerSound( "sounds/8bitDungeonLevel", 0 );
    pd_impl_snd_registerSound( "sounds/8bitDungeonBoss", 1 );
    pd_impl_snd_registerSound( "sounds/explosion02", 2 );
    pd_impl_snd_registerSound( "sounds/open01", 3 );
    pd_impl_snd_registerSound( "sounds/jinglelose01", 4 );
    pd_impl_snd_registerSound( "sounds/jinglewin01", 5 );
    pd_impl_snd_registerSound( "sounds/jump00", 6 );
    pd_impl_snd_registerSound( "sounds/jump03", 7 );
    pd_impl_snd_registerSound( "sounds/jump01", 8 );
    pd_impl_snd_registerSound( "sounds/jump03mod", 9 );
    pd_impl_snd_registerSound( "sounds/menunavigate00", 10 );
    pd_impl_snd_registerSound( "sounds/menunavigate02", 11 );
    pd_impl_snd_registerSound( "sounds/herodeath00", 12 );
    pd_impl_snd_registerSound( "sounds/pickup03", 13 );
    pd_impl_snd_registerSound( "sounds/pickup02", 14 );
    pd_impl_snd_registerSound( "sounds/explosion03", 15 );
    pd_impl_snd_registerSound( "sounds/password", 16 );
    pd_impl_snd_registerSound( "sounds/hit02", 17 );
    pd_impl_snd_registerSound( "sounds/fuse", 18 );
    pd_impl_snd_registerSound( "sounds/buzzsaw", 19 );
    pd_impl_snd_registerSound( "sounds/walkdownstairs", 20 );
    pd_impl_snd_registerSound( "sounds/collectpoint02", 21 );
    pd_impl_snd_registerSound( "sounds/menunavigate03", 22 );
    pd_impl_snd_registerSound( "sounds/bell", 23 );
    pd_impl_snd_registerSound( "sounds/no", 24 );
    pd_impl_snd_registerSound( "sounds/footstep1", 25 );
    pd_impl_snd_registerSound( "sounds/footstep2", 26 );
    pd_impl_snd_registerSound( "sounds/footstep3", 27 );
    pd_impl_snd_registerSound( "sounds/footstep4", 28 );
}
