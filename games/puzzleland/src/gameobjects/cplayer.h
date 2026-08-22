/* *****************************************************************************
*  games/puzzleland/src/gameobjects/cplayer.h                                 *
*  --------------------------------------------------------------------------- *
*  Port of the original cplayer.h - `typedef enum {...} PlayerStates;`        *
*  (anonymous enum + typedef) fails outright on this dialect (no `enum`       *
*  keyword at all, not even tagged - confirmed by probe during                *
*  games/playing-with-blocks) -> plain `#define` int constants, matching      *
*  this shim's own headers' convention. `Image` is `LCDBitmapTable*`, not     *
*  `LCDBitmap*` - see cplayer.c's own header comment.                        *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef CPLAYER_H
    #define CPLAYER_H

    #define Walking 0
    #define Waiting 1
    #define LookingUp 2
    #define EnterBuilding 3
    #define EnteredBuilding 4

struct CPlayer
{
    int State;
    LCDBitmapTable* Image;
    LCDBitmap* Shadow;
    int X, Y, AnimPhase, AnimCounter, Delay, Width, Height, MinX, MaxX;
};

void CPlayer_Move(CPlayer* Player);
void CPlayer_Destroy(CPlayer* Player);
int CPlayer_GetWidth(CPlayer* Player);
int CPlayer_GetY(CPlayer* Player);
int CPlayer_GetX(CPlayer* Player);
void CPlayer_Draw(CPlayer* Player);
CPlayer* CPlayer_Create(int Xin, int Yin, int MinXin, int MaxXin);

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
