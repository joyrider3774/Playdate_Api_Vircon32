/* *****************************************************************************
*  games/puzzleland/src/gameobjects/cstageselectselector.h                    *
*  --------------------------------------------------------------------------- *
*  Port of the original cstageselectselector.h - bare `struct                 *
*  CStageSelectSelector {...};`.                                              *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef CSTAGESELECTSELECTOR_H
    #define CSTAGESELECTSELECTOR_H

struct CStageSelectSelector
{
    int X, Y;
    LCDBitmap* Image;
};

CStageSelectSelector* CStageSelectSelector_Create(void);
void CStageSelectSelector_Draw(CStageSelectSelector* selector);
void CStageSelectSelector_MoveDown(CStageSelectSelector* selector);
void CStageSelectSelector_MoveLeft(CStageSelectSelector* selector);
void CStageSelectSelector_MoveRight(CStageSelectSelector* selector);
void CStageSelectSelector_MoveUp(CStageSelectSelector* selector);
int CStageSelectSelector_GetSelection(CStageSelectSelector* selector);
void CStageSelectSelector_destroy(CStageSelectSelector* selector);

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
