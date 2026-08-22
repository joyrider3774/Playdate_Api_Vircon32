/* *****************************************************************************
*  games/sokoban/src/CWorldPart.h                                             *
*  --------------------------------------------------------------------------- *
*  Port of the original CWorldPart.h. Dropped the redundant `typedef struct    *
*  X X;` lines. `const int` params -> plain `int` (this dialect drops const    *
*  on scalar params project-wide). `Image` (`LCDBitmap*`) gained a sibling     *
*  `ImageTable` (`LCDBitmapTable*`) field - see CWorldPart.c's own header      *
*  comment for why (the Player/Box animation-frame crop this game relies on    *
*  doesn't work on this shim's `drawBitmap`, same bug/fix class as             *
*  games/rubido's `peg.png`).                                                 *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef CWORLDPART_H
    #define CWORLDPART_H

struct CWorldParts;
struct CHistory;

struct CWorldPart
{
    int MoveDelayCounter;
    bool FirstArriveEventFired;
    int AnimCounter,AnimBase,AnimDelay,AnimDelayCounter,AnimPhases;
    int Type,MoveSpeed,MoveDelay,Xi,Yi,X,Y,AnimPhase,PlayFieldX,PlayFieldY,Z;
    bool BHistory;
    LCDBitmap *Image;
    LCDBitmapTable *ImageTable;
    CWorldParts *ParentList;
    bool IsMoving;
    CHistory *History;
    bool Selected;
};

CWorldPart* CWorldPart_Create( int PlayFieldXin, int PlayFieldYin, bool CreateHistory, int aType );
void CWorldPart_Destroy( CWorldPart* WorldPart );
int CWorldPart_GetType( CWorldPart* WorldPart );
int CWorldPart_GetX( CWorldPart* WorldPart );
int CWorldPart_GetY( CWorldPart* WorldPart );
int CWorldPart_GetPlayFieldX( CWorldPart* WorldPart );
int CWorldPart_GetPlayFieldY( CWorldPart* WorldPart );
int CWorldPart_GetZ( CWorldPart* WorldPart );
int CWorldPart_GetAnimPhase( CWorldPart* WorldPart );
bool CWorldPart_HasHistory( CWorldPart* WorldPart );
void CWorldPart_HistoryAdd( CWorldPart* WorldPart );
void CWorldPart_HistoryGoBack( CWorldPart* WorldPart );
void CWorldPart_SetAnimPhase( CWorldPart* WorldPart, int AnimPhaseIn );
void CWorldPart_Event_ArrivedOnNewSpot( CWorldPart* WorldPart );
void CWorldPart_Event_BeforeDraw( CWorldPart* WorldPart );
void CWorldPart_Event_LeaveCurrentSpot( CWorldPart* WorldPart );
void CWorldPart_SetPosition( CWorldPart* WorldPart, int PlayFieldXin, int PlayFieldYin );
void CWorldPart_MoveTo( CWorldPart* WorldPart, int PlayFieldXin, int PlayFieldYin, bool BackWards );
bool CWorldPart_CanMoveTo( CWorldPart* WorldPart, int PlayFieldXin, int PlayFieldYin );
void CWorldPart_Move( CWorldPart* WorldPart );
void CWorldPart_Draw( CWorldPart* WorldPart );

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
