/* *****************************************************************************
*  games/puzzleland/src/gameobjects/ctitlescreenselector.h                    *
*  --------------------------------------------------------------------------- *
*  Port of the original ctitlescreenselector.h - bare `struct                 *
*  CTitleScreenSelector {...};`.                                              *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef CTITLESCREENSELECTOR_H
    #define CTITLESCREENSELECTOR_H

struct CTitleScreenSelector
{
    int X, Selection;
    LCDBitmap* Image;
};

CTitleScreenSelector* CTitleScreenSelector_Create(void);
void CTitleScreenSelector_MoveUp(CTitleScreenSelector* selector);
void CTitleScreenSelector_MoveDown(CTitleScreenSelector* selector);
void CTitleScreenSelector_Draw(CTitleScreenSelector* selector);
void CTitleScreenSelector_destroy(CTitleScreenSelector* selector);

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
