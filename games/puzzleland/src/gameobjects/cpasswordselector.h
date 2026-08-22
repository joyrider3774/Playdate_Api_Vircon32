/* *****************************************************************************
*  games/puzzleland/src/gameobjects/cpasswordselector.h                       *
*  --------------------------------------------------------------------------- *
*  Port of the original cpasswordselector.h - bare `struct                    *
*  CPasswordSelector {...};`.                                                 *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef CPASSWORDSELECTOR_H
    #define CPASSWORDSELECTOR_H

struct CPasswordSelector
{
    LCDBitmap* Image;
    int X, Y;
};

void CPasswordSelector_Destroy(CPasswordSelector* Selector);
int CPasswordSelector_GetY(CPasswordSelector* Selector);
int CPasswordSelector_GetX(CPasswordSelector* Selector);
void CPasswordSelector_MoveUp(CPasswordSelector* Selector);
void CPasswordSelector_MoveRight(CPasswordSelector* Selector);
void CPasswordSelector_MoveLeft(CPasswordSelector* Selector);
void CPasswordSelector_MoveDown(CPasswordSelector* Selector);
void CPasswordSelector_Draw(CPasswordSelector* Selector);
CPasswordSelector* CPasswordSelector_Create(void);

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
