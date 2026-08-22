/* *****************************************************************************
*  games/waternet/src/vircon_assets.c                                          *
*  --------------------------------------------------------------------------- *
*  NOT part of the real PlaydateAPI, and NOT part of the original waternet_     *
*  playdate source (this file was added for the port, nothing upstream was      *
*  edited to need it). Bridges this port's build-time-baked textures/sounds to  *
*  the exact path strings the unmodified game code passes to loadBitmapTable-    *
*  AtPath()/loadImageAtPath()/loadSoundFile() at runtime - see pd_impl_bitmap.h  *
*  and pd_impl_sound.h for why this asset-registration bridge exists on this     *
*  platform at all (no runtime file loading of images/sounds is possible;        *
*  everything must be baked into the ROM at build time and addressed by a fixed  *
*  integer ID). Texture/sound IDs below match waternet.xml's <texture>/<sound>   *
*  declaration order exactly - keep the two in sync if either changes.           *
*                                                                                *
*  The 24 skins + selector + congrats tables were reflowed at build time from     *
*  their native Playdate "table-24-24" layout (a single column, 128 frames       *
*  stacked vertically = 24x3072 pixels) into a 16x8 grid (384x192) - Vircon32's   *
*  hardware max texture size is 1024x1024, so the native tall layout does not     *
*  fit. Frame index order is unaffected (row-major reflow, matches                *
*  define_region_matrix's own row-major region-ID iteration - see                *
*  pd_impl_gfx_registerBitmapTable's comment in shim/pd_impl_bitmap.h), so every   *
*  getTableBitmap(table, i) call in the unmodified game code addresses the same   *
*  frame it would on real hardware.                                              *
***************************************************************************** */

void registerWaternetAssets(void)
{
    pd_impl_gfx_registerBitmapTable( "images/blocktiles", 0, 0, 16, 8, 0, 0, 24, 24 );
    pd_impl_gfx_registerBitmapTable( "images/blocktiles2", 1, 0, 16, 8, 0, 0, 24, 24 );
    pd_impl_gfx_registerBitmapTable( "images/blocktiles3", 2, 0, 16, 8, 0, 0, 24, 24 );
    pd_impl_gfx_registerBitmapTable( "images/blocktiles4", 3, 0, 16, 8, 0, 0, 24, 24 );
    pd_impl_gfx_registerBitmapTable( "images/blocktiles5", 4, 0, 16, 8, 0, 0, 24, 24 );
    pd_impl_gfx_registerBitmapTable( "images/blocktiles6", 5, 0, 16, 8, 0, 0, 24, 24 );
    pd_impl_gfx_registerBitmapTable( "images/blocktiles7", 6, 0, 16, 8, 0, 0, 24, 24 );
    pd_impl_gfx_registerBitmapTable( "images/blocktiles8", 7, 0, 16, 8, 0, 0, 24, 24 );
    pd_impl_gfx_registerBitmapTable( "images/blocktiles9", 8, 0, 16, 8, 0, 0, 24, 24 );
    pd_impl_gfx_registerBitmapTable( "images/blocktiles10", 9, 0, 16, 8, 0, 0, 24, 24 );
    pd_impl_gfx_registerBitmapTable( "images/blocktiles11", 10, 0, 16, 8, 0, 0, 24, 24 );
    pd_impl_gfx_registerBitmapTable( "images/blocktiles12", 11, 0, 16, 8, 0, 0, 24, 24 );
    pd_impl_gfx_registerBitmapTable( "images/blocktiles13", 12, 0, 16, 8, 0, 0, 24, 24 );
    pd_impl_gfx_registerBitmapTable( "images/blocktiles14", 13, 0, 16, 8, 0, 0, 24, 24 );
    pd_impl_gfx_registerBitmapTable( "images/blocktiles15", 14, 0, 16, 8, 0, 0, 24, 24 );
    pd_impl_gfx_registerBitmapTable( "images/blocktiles16", 15, 0, 16, 8, 0, 0, 24, 24 );
    pd_impl_gfx_registerBitmapTable( "images/blocktiles17", 16, 0, 16, 8, 0, 0, 24, 24 );
    pd_impl_gfx_registerBitmapTable( "images/blocktiles18", 17, 0, 16, 8, 0, 0, 24, 24 );
    pd_impl_gfx_registerBitmapTable( "images/blocktiles19", 18, 0, 16, 8, 0, 0, 24, 24 );
    pd_impl_gfx_registerBitmapTable( "images/blocktiles20", 19, 0, 16, 8, 0, 0, 24, 24 );
    pd_impl_gfx_registerBitmapTable( "images/blocktiles21", 20, 0, 16, 8, 0, 0, 24, 24 );
    pd_impl_gfx_registerBitmapTable( "images/blocktiles22", 21, 0, 16, 8, 0, 0, 24, 24 );
    pd_impl_gfx_registerBitmapTable( "images/blocktiles23", 22, 0, 16, 8, 0, 0, 24, 24 );
    pd_impl_gfx_registerBitmapTable( "images/blocktiles24", 23, 0, 16, 8, 0, 0, 24, 24 );
    pd_impl_gfx_registerBitmapTable( "images/selectortiles", 24, 0, 16, 8, 0, 0, 24, 24 );
    pd_impl_gfx_registerBitmapTable( "images/congratstiles", 25, 0, 16, 8, 0, 0, 24, 24 );

    pd_impl_gfx_registerBitmap( "images/titlescreen", 26, 0, 0, 0, 384, 120 );
    pd_impl_gfx_registerBitmap( "images/congratsscreen", 27, 0, 0, 0, 384, 192 );

    pd_impl_snd_registerSound( "sound/gamemove", 0 );
    pd_impl_snd_registerSound( "sound/error", 1 );
    pd_impl_snd_registerSound( "sound/menuselect", 2 );
    pd_impl_snd_registerSound( "sound/menuback", 3 );
    pd_impl_snd_registerSound( "sound/gameaction", 4 );
    pd_impl_snd_registerSound( "sound/menuacknowledge", 5 );
    pd_impl_snd_registerSound( "music/title", 6 );
    pd_impl_snd_registerSound( "music/leveldone", 7 );
    pd_impl_snd_registerSound( "music/levelscleared", 8 );
    pd_impl_snd_registerSound( "music/game", 9 );
}
