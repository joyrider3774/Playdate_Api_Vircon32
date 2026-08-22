/* *****************************************************************************
*  games/znax/src/cworldparts.h                                               *
*  --------------------------------------------------------------------------- *
*  Port of the original cworldparts.h - dropped `#include "common.h"`         *
*  (relies on amalgamation ordering instead) and the redundant `typedef       *
*  struct CBlock CBlock;`/`typedef struct CWorldParts CWorldParts;` lines.    *
*  `uint32_t Time;` -> `int Time;`, `long CWorldParts_Select` -> `int`.       *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef CWORLDPARTS_H
    #define CWORLDPARTS_H

struct CBlock
{
    int Color,AnimCounter,AnimBase,AnimDelay,AnimDelayCounter,AnimPhases,AnimPhase,PlayFieldX,PlayFieldY;
    bool bNeedToKill,bSelected;
};

CBlock* CBlock_Create( int PlayFieldXin, int PlayFieldYin, int ColorIn );
void CBlock_Select( CBlock* Block );
void CBlock_DeSelect( CBlock* Block );
void CBlock_Kill( CBlock* Block );
void CBlock_Draw( CBlock* Block );
void CBlock_Destroy( CBlock* Block );

struct CWorldParts
{
    CBlock*[NrOfCols][NrOfRows] Items;
    SPoint[4] Selects;
    int NumSelected,SelectedColor;
    int Time;
    bool NeedToKillBlocks,NeedToAddBlocks;
};


CWorldParts* CWorldParts_Create( void );
void CWorldParts_Destroy( CWorldParts* WorldParts );
void CWorldParts_KillBlocks( CWorldParts* WorldParts );
void CWorldParts_AddBlocks( CWorldParts* WorldParts );
void CWorldParts_NewGame( CWorldParts* WorldParts );
void CWorldParts_Draw( CWorldParts* WorldParts );
void CWorldParts_DeSelect( CWorldParts* WorldParts, bool PlaySound );
int CWorldParts_Select( CWorldParts* WorldParts, int PlayFieldX, int PlayFieldY );
int CWorldParts_MovesLeft( CWorldParts* WorldParts );

extern CWorldParts* World;

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
