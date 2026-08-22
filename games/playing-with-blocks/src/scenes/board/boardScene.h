/* *****************************************************************************
*  games/playing-with-blocks/src/scenes/board/boardScene.h                    *
*  --------------------------------------------------------------------------- *
*  Port of the original - `unsigned int seed` -> `int seed` (no unsigned      *
*  types on this platform; see src/rand.c's header comment for why an        *
*  ordinary signed int is fine here, bit-pattern-for-bit-pattern).            *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef SCENES_BOARD_BOARDSCENE_H
    #define SCENES_BOARD_BOARDSCENE_H

// Create scene for Board scene
Scene* boardSceneCreate( int seed, int initialDifficulty, bool music, bool sounds );

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
