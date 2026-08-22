/* *****************************************************************************
*  games/playing-with-blocks/src/scenes/board/assets.h                        *
*  --------------------------------------------------------------------------- *
*  Port of the original src/scenes/board/assets.h. No real logic here - just  *
*  the two typedef'd-anonymous-struct definitions dropped in favor of bare,   *
*  non-typedef'd tags (this dialect's "struct is a definition-only keyword"   *
*  rule, see src/game.c's header comment).                                    *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef SCENES_BOARD_ASSETS_H
    #define SCENES_BOARD_ASSETS_H

struct BoardSceneBitmapAssets
{
    // Background image
    LCDBitmap* background;

    // Outer walls and game over blocks
    LCDBitmap* column;

    // Block piece cells
    LCDBitmap* blockChessboard;
    LCDBitmap* blockEye;
    LCDBitmap* blockBox;
    LCDBitmap* blockTargetOpen;
    LCDBitmap* blockTargetClosed;
    LCDBitmap* blockTracks;
    LCDBitmap* blockTracksReversed;

    // Gameover animation steps
    LCDBitmap* gameOverOne;
    LCDBitmap* gameOverTwo;
    LCDBitmap* gameOverThree;
    LCDBitmap* gameOverFour;
};

struct BoardSceneSampleAssets
{
    // Whoop used for piece rotation
    AudioSample* whoop;

    // Kick used for pieces settling & game over
    AudioSample* kick;

    // Perc used for line clear
    AudioSample* perc;
};

// Load all bitmap assets for board scene
BoardSceneBitmapAssets* loadBitmapAssets( void );

// Load all audio sample assets for board scene
BoardSceneSampleAssets* loadSampleAssets( void );

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
