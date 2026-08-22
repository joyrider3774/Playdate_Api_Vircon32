// games/witches/src/vircon_assets.c
// -----------------------------------------------------------------------------
// NOT part of the real PlaydateAPI, and NOT part of the original upstream
// witches-playdate source - added for this port, matching every other
// port in this project's own asset-registration-bridge pattern (see
// shim/pd_impl_bitmap.h's/pd_impl_text.h's/pd_impl_sound.h's own header
// comments). Texture/sound IDs below match witches.xml's <texture>/<sound>
// declaration order exactly - keep the two in sync if either changes.
//
// The 11 sprite atlas textures (aim/back/cat/crystal/fade/logo/magic/
// notice/rival/status/you, texture IDs 0-10) are registered per-FRAME by
// sprite_data.h's generated Aspr_RegisterAllFrames() - see that file and
// Aseprite.c's own header comment for why no image repacking was needed at
// all (Aseprite's own JSON export already describes each frame as an
// arbitrary packed rect within one shared atlas, and this shim's
// pd_impl_gfx_registerBitmap() already supports registering an arbitrary
// rect within a texture, not just a uniform grid).
//
// Fonts: only "fonts/font-0" and "fonts/font-game" are ever actually
// SELECTED via IocsSetFont() anywhere in this game's own source (confirmed
// by grep) - "fonts/misaki_gothic" (a ~3700px-tall real Japanese glyph
// table, wildly over Vircon32's 1024px max texture dimension) is loaded by
// Iocs.c but never drawn through, so it's deliberately left unregistered;
// loadFont() on an unmatched path falls back to this shim's BIOS font,
// which is likewise never actually drawn since nothing selects it either.
// "fonts/font-1".."fonts/font-5" aren't even loaded by this game's own
// fontPaths[] array (only font-0/misaki_gothic/font-game are) - not
// copied into assets/ at all.
// -----------------------------------------------------------------------------

// font-game.fnt's own real per-glyph advance widths (ASCII 32.."_"=95,
// contiguous, matches this shim's registerFont() ASCII-range requirement) -
// transcribed directly from assets/fonts/font-game.fnt, not estimated.
int[64] kFontGameWidths = {
    8, 7, 6, 11, 13, 16, 13, 4, 7, 7, 8, 10, 4, 7, 4, 13,
    13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 5, 5, 8, 10, 8, 8,
    16, 17, 11, 11, 16, 12, 13, 16, 14, 8, 14, 15, 13, 18, 13, 15,
    12, 15, 13, 13, 13, 11, 17, 17, 17, 15, 13, 6, 14, 6, 6, 16,
};

void WitchesRegisterAssets(void)
{
    // 11 sprite atlases - one pd_impl_gfx_registerBitmap() call per Aseprite
    // frame (121 total), generated from the real, unmodified
    // assets/images/*.json exports. See sprite_data.h.
    Aspr_RegisterAllFrames();

    // fonts - texture 11 = font-0 (16x16 cell, 16 cols x 4 rows, uniform
    // width - font-0.fnt lists every glyph as width 16), texture 12 =
    // font-game (same grid shape, real proportional widths above).
    pd_impl_gfx_registerFont("fonts/font-0", 11, 0, 32, 64, 16, 4, 0, 0, 16, 16, NULL);
    pd_impl_gfx_registerFont("fonts/font-game", 12, 0, 32, 64, 16, 4, 0, 0, 16, 16, kFontGameWidths);

    // sounds - texture-analogous <sound> declaration order in witches.xml
    pd_impl_snd_registerSound("sounds/bgm", 0);
    pd_impl_snd_registerSound("sounds/cat", 1);
    pd_impl_snd_registerSound("sounds/hit", 2);
    pd_impl_snd_registerSound("sounds/jump", 3);
    pd_impl_snd_registerSound("sounds/lose", 4);
    pd_impl_snd_registerSound("sounds/null", 5);
    pd_impl_snd_registerSound("sounds/pi", 6);
    pd_impl_snd_registerSound("sounds/pipo", 7);
    pd_impl_snd_registerSound("sounds/po", 8);
    pd_impl_snd_registerSound("sounds/win", 9);
}
