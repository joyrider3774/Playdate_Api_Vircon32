/* *****************************************************************************
*  games/playing-with-blocks/src/scenes/board/assets.c                        *
*  --------------------------------------------------------------------------- *
*  Port of the original src/scenes/board/assets.c - unchanged logic, every    *
*  path string here matches exactly what src/vircon_assets.c registers, so    *
*  these loadBitmap/loadSample calls resolve to real baked assets exactly     *
*  like upstream's real file loads did.                                      *
***************************************************************************** */

// Load bitmap assets
BoardSceneBitmapAssets* loadBitmapAssets( void )
{
    BoardSceneBitmapAssets* assets = SYS->realloc( NULL, sizeof( BoardSceneBitmapAssets ) );

    if( assets != NULL )
    {
        assets->background = assetLoadBitmap( "images/background" );
        assets->column = assetLoadBitmap( "images/column" );
        assets->blockChessboard = assetLoadBitmap( "images/blocks/chessboard" );
        assets->blockEye = assetLoadBitmap( "images/blocks/eye" );
        assets->blockBox = assetLoadBitmap( "images/blocks/box" );
        assets->blockTargetClosed = assetLoadBitmap( "images/blocks/target-closed" );
        assets->blockTargetOpen = assetLoadBitmap( "images/blocks/target-open" );
        assets->blockTracks = assetLoadBitmap( "images/blocks/tracks" );
        assets->blockTracksReversed = assetLoadBitmap( "images/blocks/tracks-reversed" );
        assets->gameOverOne = assetLoadBitmap( "images/game-over/1" );
        assets->gameOverTwo = assetLoadBitmap( "images/game-over/2" );
        assets->gameOverThree = assetLoadBitmap( "images/game-over/3" );
        assets->gameOverFour = assetLoadBitmap( "images/game-over/4" );
    }

    return assets;
}

// Load audio sample assets
BoardSceneSampleAssets* loadSampleAssets( void )
{
    BoardSceneSampleAssets* assets = SYS->realloc( NULL, sizeof( BoardSceneSampleAssets ) );

    if( assets != NULL )
    {
        assets->kick = assetLoadSample( "sounds/8-bit_kick14" );
        assets->perc = assetLoadSample( "sounds/8-bit_perc" );
        assets->whoop = assetLoadSample( "sounds/8-bit_whoop" );
    }

    return assets;
}
