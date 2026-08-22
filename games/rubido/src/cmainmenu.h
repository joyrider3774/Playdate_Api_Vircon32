/* *****************************************************************************
*  games/rubido/src/cmainmenu.h                                               *
*  --------------------------------------------------------------------------- *
*  Port of the original cmainmenu.h - dropped the `typedef struct CMainMenu    *
*  CMainMenu;` line (bare tag is directly usable once defined). Dropped the   *
*  `()`-style empty-parameter-list prototype for `CMainMenu_Create` in favor  *
*  of explicit `(void)`, matching this project's own convention elsewhere.    *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef CMAINMENU_H
    #define CMAINMENU_H

struct CMainMenu
{
    int Selection; //Holds what we currently selected in the main menu, 1 = new game, 2= credits, 3 = quit
    LCDBitmap* IMGCredits1;
    LCDBitmap* IMGCredits2;
    LCDBitmap* IMGNewGame1;
    LCDBitmap* IMGNewGame2;
    LCDBitmap* IMGTitle; // the surfaces needed for the graphics inside the game
};

CMainMenu* CMainMenu_Create( void ); // constructor
void CMainMenu_Draw( CMainMenu* MainMenu ); //draw to a certain surface
void CMainMenu_NextItem( CMainMenu* MainMenu ); //Select the next menuitem
void CMainMenu_PreviousItem( CMainMenu* MainMenu ); //select the previous menuitem
int CMainMenu_GetSelection( CMainMenu* MainMenu ); // return the current selection
void CMainMenu_Destroy( CMainMenu* MainMenu ); // destructor

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
