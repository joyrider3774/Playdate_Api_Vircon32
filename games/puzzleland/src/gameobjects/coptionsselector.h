/* *****************************************************************************
*  games/puzzleland/src/gameobjects/coptionsselector.h                        *
*  --------------------------------------------------------------------------- *
*  Port of the original coptionsselector.h - bare `struct COptionsSelector    *
*  {...};`.                                                                   *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef COPTIONSSELECTOR_H
    #define COPTIONSSELECTOR_H

struct COptionsSelector
{
    LCDBitmap* Image;
    int Selection;
};

void COptionsSelector_Destroy(COptionsSelector* Selector);
void COptionsSelector_MoveUp(COptionsSelector* Selector);
void COptionsSelector_MoveDown(COptionsSelector* Selector);
int COptionsSelector_GetSelection(COptionsSelector* Selector);
void COptionsSelector_Draw(COptionsSelector* Selector);
COptionsSelector* COptionsSelector_Create(void);

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
