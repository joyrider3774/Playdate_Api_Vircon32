/* *****************************************************************************
*  games/kaesugaesu/src/vircon_assets.c                                        *
*  --------------------------------------------------------------------------- *
*  NOT part of the real PlaydateAPI, and NOT part of the original かえすがえす   *
*  (KaesuGaesu) source - added for this port, nothing upstream was edited to    *
*  need it. Bridges this port's build-time-baked textures/sounds to the exact   *
*  path strings the (mildly-edited, see src/App.c's/Game.c's own comments)      *
*  game code passes to loadBitmap()/loadBitmapTable()/sound->sample->load() at  *
*  runtime - see pd_impl_bitmap.h/pd_impl_sound.h for why this asset-           *
*  registration bridge exists on this platform at all (no runtime file         *
*  loading of images/sounds is possible; everything must be baked into the ROM  *
*  at build time and addressed by a fixed integer ID).                          *
*                                                                                *
*  The "panel3/backNN" / "panel4/backNN" tables are the interesting part -      *
*  they are NOT separate texture assets. Vircon32's region system lets many     *
*  independently-addressable regions be defined on the SAME texture             *
*  (`select_texture` + `define_region_*`, unlimited per texture up to the       *
*  region-ID range), so each backNN.png's texture gets THREE region groups      *
*  layered on top of the one already-loaded PNG: region 0 = the full 400x240    *
*  image, regions 1-9 = a 3x3 grid of 56x56 panel-picture crops (level 0's      *
*  field layout), regions 10-25 = a 4x4 grid (levels 1-3's layout) - see        *
*  games/kaesugaesu/README.md for why this replaces the original's runtime      *
*  `cut_bitmap`/`pushContext` cropping entirely. Texture IDs below match        *
*  kaesugaesu.xml's <texture> declaration order exactly - keep the two in sync   *
*  if either changes.                                                          *
***************************************************************************** */

void registerKaesuGaesuAssets(void)
{
    pd_impl_gfx_registerBitmap( "images/base", 0, 0, 0, 0, 56, 56 );
    pd_impl_gfx_registerBitmap( "images/board", 1, 0, 0, 0, 160, 176 );
    pd_impl_gfx_registerBitmap( "images/select", 2, 0, 0, 0, 128, 32 );
    pd_impl_gfx_registerBitmapTable( "images/cursor", 3, 0, 4, 1, 0, 0, 32, 32 );
    pd_impl_gfx_registerBitmapTable( "images/clear", 4, 0, 22, 1, 0, 0, 8, 32 );
    pd_impl_gfx_registerBitmapTable( "images/logo", 5, 0, 4, 1, 0, 0, 56, 50 );
    pd_impl_gfx_registerBitmapTable( "images/level", 6, 0, 1, 4, 0, 0, 80, 24 );

    pd_impl_gfx_registerBitmap( "images/back00", 7, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmapTable( "images/panel3/back00", 7, 1, 3, 3, 112, 38, 56, 56 );
    pd_impl_gfx_registerBitmapTable( "images/panel4/back00", 7, 10, 4, 4, 88, 10, 56, 56 );
    pd_impl_gfx_registerBitmap( "images/back01", 8, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmapTable( "images/panel3/back01", 8, 1, 3, 3, 112, 38, 56, 56 );
    pd_impl_gfx_registerBitmapTable( "images/panel4/back01", 8, 10, 4, 4, 88, 10, 56, 56 );
    pd_impl_gfx_registerBitmap( "images/back02", 9, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmapTable( "images/panel3/back02", 9, 1, 3, 3, 112, 38, 56, 56 );
    pd_impl_gfx_registerBitmapTable( "images/panel4/back02", 9, 10, 4, 4, 88, 10, 56, 56 );
    pd_impl_gfx_registerBitmap( "images/back03", 10, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmapTable( "images/panel3/back03", 10, 1, 3, 3, 112, 38, 56, 56 );
    pd_impl_gfx_registerBitmapTable( "images/panel4/back03", 10, 10, 4, 4, 88, 10, 56, 56 );
    pd_impl_gfx_registerBitmap( "images/back04", 11, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmapTable( "images/panel3/back04", 11, 1, 3, 3, 112, 38, 56, 56 );
    pd_impl_gfx_registerBitmapTable( "images/panel4/back04", 11, 10, 4, 4, 88, 10, 56, 56 );
    pd_impl_gfx_registerBitmap( "images/back05", 12, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmapTable( "images/panel3/back05", 12, 1, 3, 3, 112, 38, 56, 56 );
    pd_impl_gfx_registerBitmapTable( "images/panel4/back05", 12, 10, 4, 4, 88, 10, 56, 56 );
    pd_impl_gfx_registerBitmap( "images/back06", 13, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmapTable( "images/panel3/back06", 13, 1, 3, 3, 112, 38, 56, 56 );
    pd_impl_gfx_registerBitmapTable( "images/panel4/back06", 13, 10, 4, 4, 88, 10, 56, 56 );
    pd_impl_gfx_registerBitmap( "images/back07", 14, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmapTable( "images/panel3/back07", 14, 1, 3, 3, 112, 38, 56, 56 );
    pd_impl_gfx_registerBitmapTable( "images/panel4/back07", 14, 10, 4, 4, 88, 10, 56, 56 );
    pd_impl_gfx_registerBitmap( "images/back08", 15, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmapTable( "images/panel3/back08", 15, 1, 3, 3, 112, 38, 56, 56 );
    pd_impl_gfx_registerBitmapTable( "images/panel4/back08", 15, 10, 4, 4, 88, 10, 56, 56 );
    pd_impl_gfx_registerBitmap( "images/back09", 16, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmapTable( "images/panel3/back09", 16, 1, 3, 3, 112, 38, 56, 56 );
    pd_impl_gfx_registerBitmapTable( "images/panel4/back09", 16, 10, 4, 4, 88, 10, 56, 56 );
    pd_impl_gfx_registerBitmap( "images/back10", 17, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmapTable( "images/panel3/back10", 17, 1, 3, 3, 112, 38, 56, 56 );
    pd_impl_gfx_registerBitmapTable( "images/panel4/back10", 17, 10, 4, 4, 88, 10, 56, 56 );
    pd_impl_gfx_registerBitmap( "images/back11", 18, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmapTable( "images/panel3/back11", 18, 1, 3, 3, 112, 38, 56, 56 );
    pd_impl_gfx_registerBitmapTable( "images/panel4/back11", 18, 10, 4, 4, 88, 10, 56, 56 );
    pd_impl_gfx_registerBitmap( "images/back12", 19, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmapTable( "images/panel3/back12", 19, 1, 3, 3, 112, 38, 56, 56 );
    pd_impl_gfx_registerBitmapTable( "images/panel4/back12", 19, 10, 4, 4, 88, 10, 56, 56 );
    pd_impl_gfx_registerBitmap( "images/back13", 20, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmapTable( "images/panel3/back13", 20, 1, 3, 3, 112, 38, 56, 56 );
    pd_impl_gfx_registerBitmapTable( "images/panel4/back13", 20, 10, 4, 4, 88, 10, 56, 56 );
    pd_impl_gfx_registerBitmap( "images/back14", 21, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmapTable( "images/panel3/back14", 21, 1, 3, 3, 112, 38, 56, 56 );
    pd_impl_gfx_registerBitmapTable( "images/panel4/back14", 21, 10, 4, 4, 88, 10, 56, 56 );
    pd_impl_gfx_registerBitmap( "images/back15", 22, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmapTable( "images/panel3/back15", 22, 1, 3, 3, 112, 38, 56, 56 );
    pd_impl_gfx_registerBitmapTable( "images/panel4/back15", 22, 10, 4, 4, 88, 10, 56, 56 );
    pd_impl_gfx_registerBitmap( "images/back16", 23, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmapTable( "images/panel3/back16", 23, 1, 3, 3, 112, 38, 56, 56 );
    pd_impl_gfx_registerBitmapTable( "images/panel4/back16", 23, 10, 4, 4, 88, 10, 56, 56 );
    pd_impl_gfx_registerBitmap( "images/back17", 24, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmapTable( "images/panel3/back17", 24, 1, 3, 3, 112, 38, 56, 56 );
    pd_impl_gfx_registerBitmapTable( "images/panel4/back17", 24, 10, 4, 4, 88, 10, 56, 56 );
    pd_impl_gfx_registerBitmap( "images/back18", 25, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmapTable( "images/panel3/back18", 25, 1, 3, 3, 112, 38, 56, 56 );
    pd_impl_gfx_registerBitmapTable( "images/panel4/back18", 25, 10, 4, 4, 88, 10, 56, 56 );
    pd_impl_gfx_registerBitmap( "images/back19", 26, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmapTable( "images/panel3/back19", 26, 1, 3, 3, 112, 38, 56, 56 );
    pd_impl_gfx_registerBitmapTable( "images/panel4/back19", 26, 10, 4, 4, 88, 10, 56, 56 );
    pd_impl_gfx_registerBitmap( "images/back20", 27, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmapTable( "images/panel3/back20", 27, 1, 3, 3, 112, 38, 56, 56 );
    pd_impl_gfx_registerBitmapTable( "images/panel4/back20", 27, 10, 4, 4, 88, 10, 56, 56 );
    pd_impl_gfx_registerBitmap( "images/back21", 28, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmapTable( "images/panel3/back21", 28, 1, 3, 3, 112, 38, 56, 56 );
    pd_impl_gfx_registerBitmapTable( "images/panel4/back21", 28, 10, 4, 4, 88, 10, 56, 56 );
    pd_impl_gfx_registerBitmap( "images/back22", 29, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmapTable( "images/panel3/back22", 29, 1, 3, 3, 112, 38, 56, 56 );
    pd_impl_gfx_registerBitmapTable( "images/panel4/back22", 29, 10, 4, 4, 88, 10, 56, 56 );
    pd_impl_gfx_registerBitmap( "images/back23", 30, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmapTable( "images/panel3/back23", 30, 1, 3, 3, 112, 38, 56, 56 );
    pd_impl_gfx_registerBitmapTable( "images/panel4/back23", 30, 10, 4, 4, 88, 10, 56, 56 );
    pd_impl_gfx_registerBitmap( "images/back24", 31, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmapTable( "images/panel3/back24", 31, 1, 3, 3, 112, 38, 56, 56 );
    pd_impl_gfx_registerBitmapTable( "images/panel4/back24", 31, 10, 4, 4, 88, 10, 56, 56 );

    pd_impl_snd_registerSound( "sounds/bgm_menu_adpcm", 0 );
    pd_impl_snd_registerSound( "sounds/bgm_game_adpcm", 1 );
    pd_impl_snd_registerSound( "sounds/se_click_adpcm", 2 );
    pd_impl_snd_registerSound( "sounds/se_forward_adpcm", 3 );
    pd_impl_snd_registerSound( "sounds/se_back_adpcm", 4 );
    pd_impl_snd_registerSound( "sounds/se_stop_adpcm", 5 );
    pd_impl_snd_registerSound( "sounds/se_clear_adpcm", 6 );
}
