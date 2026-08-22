/* *****************************************************************************
*  games/blips/src/CWorldPart.h                                               *
*  --------------------------------------------------------------------------- *
*  Port of the original CWorldPart.h. Dropped the redundant `typedef struct    *
*  X X;`/`typedef struct X Y;` lines (`struct CWorldParts` and                *
*  `struct CWorldPart` on a typedef's right-hand side are both USE sites,      *
*  illegal under this dialect's "struct is a definition-only keyword" rule -   *
*  confirmed since the pdxlander port) in favor of a bare forward declare      *
*  (`struct CWorldParts;`) plus the real struct definition directly.           *
*  `const int` params -> plain `int` (this dialect drops `const` on scalar     *
*  params project-wide). `Image` (`LCDBitmap*`) gained a sibling `ImageTable`  *
*  (`LCDBitmapTable*`) field - see CWorldPart.c's own header comment for why    *
*  (the Player/Player2/Box/Wall/Explosion animation-frame crop this game       *
*  relies on doesn't work on this shim's `drawBitmap`, same bug/fix class as    *
*  games/rubido's `peg.png`/games/sokoban's `player.png`/`box.png`).           *
***************************************************************************** */

#ifndef CWORLDPART_H
#define CWORLDPART_H

struct CWorldParts;

struct CWorldPart
{
    int MoveDelayCounter;
    bool FirstArriveEventFired, PNeedToKill;
    int Type, MoveSpeed, MoveDelay, Xi, Yi, X, Y, AnimPhase, PlayFieldX, PlayFieldY, Z, Group;
    bool BHide;
    int AnimBase, AnimCounter, AnimDelay, AnimDelayCounter, AnimPhases;
    LCDBitmap* Image;
    LCDBitmapTable* ImageTable;

    CWorldParts* ParentList;
    bool IsMoving;
    bool Selected;
    bool IsDeath;
};

CWorldPart* CWorldPart_Create( int PlayFieldXin, int PlayFieldYin, int TypeId );
void CWorldPart_Hide( CWorldPart* WorldPart );

void CWorldPart_Kill( CWorldPart* WorldPart );
bool CWorldPart_NeedToKill( CWorldPart* WorldPart );
int CWorldPart_GetGroup( CWorldPart* WorldPart );
int CWorldPart_GetType( CWorldPart* WorldPart );
int CWorldPart_GetX( CWorldPart* WorldPart );
int CWorldPart_GetY( CWorldPart* WorldPart );
int CWorldPart_GetPlayFieldX( CWorldPart* WorldPart );
int CWorldPart_GetPlayFieldY( CWorldPart* WorldPart );
int CWorldPart_GetZ( CWorldPart* WorldPart );
int CWorldPart_GetAnimPhase( CWorldPart* WorldPart );
void CWorldPart_SetAnimPhase( CWorldPart* WorldPart, int AnimPhaseIn );
void CWorldPart_SetPosition( CWorldPart* WorldPart, int PlayFieldXin, int PlayFieldYin );

void CWorldPart_Event_ArrivedOnNewSpot( CWorldPart* WorldPart );
void CWorldPart_Event_BeforeDraw( CWorldPart* WorldPart );
void CWorldPart_Event_LeaveCurrentSpot( CWorldPart* WorldPart );
void CWorldPart_Event_Moving( CWorldPart* WorldPart, int ScreenPosX, int ScreenPosY, int ScreenXi, int ScreenYi );
void CWorldPart_MoveTo( CWorldPart* WorldPart, int PlayFieldXin, int PlayFieldYin, bool BackWards );
bool CWorldPart_CanMoveTo( CWorldPart* WorldPart, int PlayFieldXin, int PlayFieldYin );
void CWorldPart_Move( CWorldPart* WorldPart );
void CWorldPart_Draw( CWorldPart* WorldPart );

void CWorldPart_Destroy( CWorldPart* WorldPart );

#endif
