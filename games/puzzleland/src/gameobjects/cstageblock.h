/* *****************************************************************************
*  games/puzzleland/src/gameobjects/cstageblock.h                             *
*  --------------------------------------------------------------------------- *
*  Port of the original cstageblock.h - bare `struct CStageBlock {...};`.     *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef CSTAGEBLOCK_H
    #define CSTAGEBLOCK_H

struct CStageBlock
{
    bool Hidden;
    int X, Y, Yi, Width, Height;
    LCDBitmap* Image;
};

void CStageBlock_destroy(CStageBlock* stageBlock);
int CStageBlock_GetHeight(CStageBlock* stageBlock);
int CStageBlock_GetY(CStageBlock* stageBlock);
void CStageBlock_Move(CStageBlock* stageBlock);
void CStageBlock_Draw(CStageBlock* stageBlock);
void CStageBlock_Load(CStageBlock* stageBlock, int BlockNr);
CStageBlock* CStageBlock_Create(void);

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
