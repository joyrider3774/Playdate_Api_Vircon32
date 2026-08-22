/* *****************************************************************************
*  games/playpong/src/vircon_assets.c                                         *
*  --------------------------------------------------------------------------- *
*  NOT part of the real PlaydateAPI, and NOT part of the original PlayPong    *
*  source - added for this port, nothing upstream was edited to need it.      *
*  Bridges this port's build-time-baked textures/sounds to the exact path     *
*  strings the (mildly-edited, see src/game/*.c's own header comments) game   *
*  code passes to loadBitmap()/sample->load()/fileplayer->loadIntoPlayer() at *
*  runtime - see pd_impl_bitmap.h/pd_impl_sound.h for why this asset-         *
*  registration bridge exists on this platform at all. Texture/sound IDs      *
*  below match playpong.xml's <texture>/<sound> declaration order exactly -   *
*  keep the two in sync if either changes. No custom font is registered -     *
*  this game never calls setFont()/drawText() anywhere (every piece of text  *
*  - title, score digits, win messages - is a pre-rendered image or sprite,  *
*  see games/playpong/README.md).                                            *
***************************************************************************** */

void registerPlayPongAssets(void)
{
    // Splash-screen images (full 400x240 screens)
    pd_impl_gfx_registerBitmap("graphics/ngine", 0, 0, 0, 0, 400, 240);
    pd_impl_gfx_registerBitmap("graphics/nightfoxandco", 1, 0, 0, 0, 400, 240);

    // Menu screens (full 400x240 screens)
    pd_impl_gfx_registerBitmap("graphics/title_bg", 2, 0, 0, 0, 400, 240);
    pd_impl_gfx_registerBitmap("graphics/title_players", 3, 0, 0, 0, 400, 240);
    pd_impl_gfx_registerBitmap("graphics/title_points", 4, 0, 0, 0, 400, 240);
    pd_impl_gfx_registerBitmap("graphics/title_credits", 5, 0, 0, 0, 400, 240);

    // Gameplay background
    pd_impl_gfx_registerBitmap("graphics/background", 6, 0, 0, 0, 400, 240);

    // Win messages
    pd_impl_gfx_registerBitmap("graphics/msg_left_wins", 7, 0, 0, 0, 234, 87);
    pd_impl_gfx_registerBitmap("graphics/msg_right_wins", 8, 0, 0, 0, 255, 87);

    // Sprites
    pd_impl_gfx_registerBitmap("graphics/cursor", 9, 0, 0, 0, 16, 16);
    pd_impl_gfx_registerBitmap("graphics/paddle", 10, 0, 0, 0, 16, 64);
    pd_impl_gfx_registerBitmap("graphics/ball", 11, 0, 0, 0, 16, 16);

    // Scoreboard digits (0-9)
    pd_impl_gfx_registerBitmap("graphics/n0", 12, 0, 0, 0, 39, 55);
    pd_impl_gfx_registerBitmap("graphics/n1", 13, 0, 0, 0, 39, 55);
    pd_impl_gfx_registerBitmap("graphics/n2", 14, 0, 0, 0, 39, 55);
    pd_impl_gfx_registerBitmap("graphics/n3", 15, 0, 0, 0, 39, 55);
    pd_impl_gfx_registerBitmap("graphics/n4", 16, 0, 0, 0, 39, 55);
    pd_impl_gfx_registerBitmap("graphics/n5", 17, 0, 0, 0, 39, 55);
    pd_impl_gfx_registerBitmap("graphics/n6", 18, 0, 0, 0, 39, 55);
    pd_impl_gfx_registerBitmap("graphics/n7", 19, 0, 0, 0, 39, 55);
    pd_impl_gfx_registerBitmap("graphics/n8", 20, 0, 0, 0, 39, 55);
    pd_impl_gfx_registerBitmap("graphics/n9", 21, 0, 0, 0, 39, 55);

    // Sound effects
    pd_impl_snd_registerSound("sounds/ngine_voice", 0);
    pd_impl_snd_registerSound("sounds/menu_select", 1);
    pd_impl_snd_registerSound("sounds/menu_ok", 2);
    pd_impl_snd_registerSound("sounds/play_pong_voice", 3);
    pd_impl_snd_registerSound("sounds/paddle_hit", 4);
    pd_impl_snd_registerSound("sounds/ball_hit", 5);
    pd_impl_snd_registerSound("sounds/game_point", 6);
    pd_impl_snd_registerSound("sounds/player_left_wins", 7);
    pd_impl_snd_registerSound("sounds/player_right_wins", 8);

    // Music (converted from the upstream .mp3 tracks to .wav at asset-prep
    // time - Vircon32's wav2vircon only accepts WAV, see README)
    pd_impl_snd_registerSound("music/menu", 9);
    pd_impl_snd_registerSound("music/game", 10);
}
