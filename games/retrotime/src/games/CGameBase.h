/* *****************************************************************************
*  games/retrotime/src/games/CGameBase.h                                      *
*  --------------------------------------------------------------------------- *
*  Port of the original CGameBase.h/.c - shared pause-menu/HUD/countdown       *
*  machinery every one of the 8 mini-games builds on. Dropped the struct's     *
*  own function-pointer fields (`DrawScoreBar`/`PauseMenu`/etc, a small OOP     *
*  vtable-of-one upstream never actually varies) - every caller already only    *
*  ever called them through `GameBase->X(GameBase)` where X is always the      *
*  SAME one function, so this port just calls `CGameBase_X(GameBase)` directly,  *
*  matching every other function in this codebase. Every menu selection here    *
*  that upstream highlighted with a dimmed `kColorGrey` gets the same "> "      *
*  cursor-prefix substitute as TitleScreen.c (see that file's own header       *
*  comment for why).                                                          *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef CGAMEBASE_H
    #define CGAMEBASE_H

struct CGameBase {
	int[500] SubStateText;
	bool UsesLevels;
	int level;
	int screenleft, screenright, screentop, screenbottom, playfieldwidth, playfieldheight, HealthPoints;
	int GameStateID;
};

CGameBase* Create_CGameBase( int aGameStateID, bool aUsesLevels );
void Destroy_CGameBase( CGameBase* GameBase );
void CGameBase_PauseMenu( CGameBase* GameBase );
void CGameBase_DrawScoreBar( CGameBase* GameBase );
void CGameBase_DrawSubstateText( CGameBase* GameBase );
bool CGameBase_UpdateLogic( CGameBase* GameBase );

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
