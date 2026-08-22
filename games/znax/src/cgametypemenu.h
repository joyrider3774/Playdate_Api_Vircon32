/* *****************************************************************************
*  games/znax/src/cgametypemenu.h                                             *
*  --------------------------------------------------------------------------- *
*  Port of the original cgametypemenu.h - dropped the redundant typedef line. *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef CGAMETYPEMENU_H
    #define CGAMETYPEMENU_H

struct CGameTypeMenu
{
    int Selection; //Holds what we currently selected in the main menu, 1 = new game, 2= credits, 3 = quit
};

CGameTypeMenu* CGameTypeMenu_Create( void ); // constructor
void CGameTypeMenu_Draw( CGameTypeMenu* GameTypeMenu ); //draw to a certain surface
void CGameTypeMenu_NextItem( CGameTypeMenu* GameTypeMenu ); //Select the next menuitem
void CGameTypeMenu_PreviousItem( CGameTypeMenu* GameTypeMenu ); //select the previous menuitem
int CGameTypeMenu_GetSelection( CGameTypeMenu* GameTypeMenu ); // return the current selection
void CGameTypeMenu_Destroy( CGameTypeMenu* GameTypeMenu ); // destructor

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
