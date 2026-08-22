/* *****************************************************************************
*  games/znax/src/defines.h                                                   *
*  --------------------------------------------------------------------------- *
*  Port of the original defines.h. Dialect changes from upstream:             *
*   - Dropped `#include <stdint.h>` (unused - no fixed-width integer types    *
*     on this platform at all, see below).                                    *
*   - `#pragma pack(push, 1)`/`#pragma pack(pop)` (packing `SaveData` to a     *
*     specific byte layout) dropped entirely - this dialect has no #pragma    *
*     support, and there's no cross-platform save-file compatibility to       *
*     preserve anyway (this is a brand new, independent Vircon32 memory-card  *
*     save, not read by real Playdate hardware or vice versa) - an ordinary,  *
*     unpacked struct layout is exactly as valid for this port's own          *
*     self-consistent save format.                                            *
*   - `uint16_t`/`uint8_t` -> `int` (no fixed-width integer types on this      *
*     platform - every int is a plain signed 32-bit word).                    *
*   - `char PName[N]` -> `int[N] PName` (strings are plain int-arrays on this  *
*     platform), `long PScore` -> `int PScore` (no `long` distinct from       *
*     `int` here either).                                                    *
*   - `typedef struct SHighScore SHighScore;` / `typedef struct SPoint        *
*     SPoint;` / `typedef struct SaveData SaveData;` (the standard ANSI-C     *
*     "typedef the tag onto itself" idiom, confirmed broken by a probe        *
*     during the rubido port - `struct Name` is a USE site, illegal under     *
*     this dialect's "struct is a definition-only keyword" rule regardless    *
*     of whether the struct is already fully defined) -> dropped; the bare    *
*     tag is directly usable as a type once defined, no typedef needed at     *
*     all.                                                                    *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef DEFINES_H
    #define DEFINES_H

    #define WINDOW_WIDTH 320
    #define WINDOW_HEIGHT 240
    #define FPS 30.0

    //gamestates
    #define GSQuit 0
    #define GSIntro 1
    #define GSGame 2
    #define GSTitleScreen 3
    #define GSTimeOver 4
    #define GSReadyGo 5
    #define GSCredits 6
    #define GSGameTypeMenu 7
    #define GSShowHighScores 8
    #define GSGetHighScoreName 9

    #define GSIntroInit 11
    #define GSGameInit 12
    #define GSTitleScreenInit 13
    #define GSTimeOverInit 14
    #define GSReadyGoInit 15
    #define GSCreditsInit 16
    #define GSGameTypeMenuInit 17
    #define GSShowHighScoresInit 18
    #define GSGetHighScoreNameInit 19

    //gametypes
    #define Fixed 0
    #define Relative 1

    #define NrOfRows 10
    #define NrOfCols 10
    #define NrOfBlockColors 5
    #define BlockBlue 0
    #define BlockYellow 1
    #define BlockOrange 2
    #define BlockGreen 3
    #define BlockRed 4
    #define MaxMusicFiles 26
    #define TileWidth 23
    #define TileHeight 23

    #define MAXLENHISCORENAME 8

struct SHighScore
{
    int[MAXLENHISCORENAME+1] PName;
    int PScore;
};

struct SPoint
{
    int X,Y;
};

struct SaveData
{
    int magic;  // always first
    SHighScore[2][10] HighScores;
    int crc;
};

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
