/* *****************************************************************************
*  games/blockdude/src/CWorldPart.h                                           *
*  --------------------------------------------------------------------------- *
*  Port of the original cworldpart.h. Dialect fixes: bare `struct X;` forward  *
*  declares instead of `typedef struct X X;` (illegal here - "struct" is a     *
*  definition-only keyword on this platform, confirmed by every earlier port   *
*  in this project) for both SPoint and the cross-referenced                   *
*  CWorldParts/CWorldPart pair, avoiding the original's circular               *
*  `#include "cworldparts.h"` entirely - each header just forward-declares     *
*  the other's tag instead. `MoveQue` becomes `SPoint*[MOVEQUESIZE]` (an array  *
*  of malloc'd SPoint POINTERS, not value structs) and                        *
*  `MoveQuePushBack`/`MoveQueInsert` take `SPoint*` instead of `SPoint` by     *
*  value - SPoint is 2 words (two `int`s), over this dialect's 1-word         *
*  function-boundary limit (VIRCON32_C_DIALECT.md sec 15.1) - matches the      *
*  exact fix the real, already-shipped `blockdude_vircon32` native port       *
*  already used for this identical problem                                    *
*  (`C:\github\blockdude_vircon32\src\cworldparts.h`).                        *
***************************************************************************** */

#ifndef CWORLDPART_H
#define CWORLDPART_H

#define MOVEQUESIZE 100

struct SPoint {
    int X, Y;
};

struct CWorldParts;

struct CWorldPart {
	CWorldPart* AttachedPart;
	int MoveDelayCounter;
	bool FirstArriveEventFired;
	int Type, MoveSpeed, MoveDelay, Xi, Yi, X, Y, AnimPhase, PlayFieldX, PlayFieldY, Z, Group;
	int MoveQueBack;
	int MoveQueFront;
	SPoint*[MOVEQUESIZE] MoveQue;
	bool PickupLeft, PickupRight;
	CWorldPart* Player;
	CWorldParts* ParentList;
	bool IsMoving;
	bool Selected;
	bool NeedToMoveLeft;
	bool ItemAttached;
	bool NeedToMoveRight;
	bool Dirty;
	int PrevDrawPlayFieldX;
	int PrevDrawPlayFieldY;
	int PrevDrawX;
	int PrevDrawY;
	int PrevDrawAnimPhase;
	int AnimCounter, AnimBase, AnimDelay, AnimDelayCounter, AnimPhases;
};

CWorldPart* CWorldPart_create(int PlayFieldXin, int PlayFieldYin, int Typein, int GroupIn);
void CWorldPart_MoveQueClear(CWorldPart* self);
void CWorldPart_MoveQuePopBack(CWorldPart* self);
void CWorldPart_MoveQuePushBack(CWorldPart* self, SPoint* point);
void CWorldPart_MoveQueInsert(CWorldPart* self, int pos, SPoint* point);
void CWorldPart_AddToMoveQue(CWorldPart* self, int PlayFieldXIn, int PlayFieldYIn);
bool CWorldPart_MovesInQue(CWorldPart* self);
void CWorldPart_AttachToPlayer(CWorldPart* self, CWorldPart* PlayerIn);
void CWorldPart_DeattachFromPlayer(CWorldPart* self, CWorldPart* PlayerIn);
void CWorldPart_SetAnimPhase(CWorldPart* self, int AnimPhaseIn);
bool CWorldPart_MoveTo(CWorldPart* self, int PlayFieldXin, int PlayFieldYin);
void CWorldPart_Event_ArrivedOnNewSpot(CWorldPart* self);
void CWorldPart_Event_BeforeDraw(CWorldPart* self);
void CWorldPart_Event_Moving(CWorldPart* self, int ScreenPosX, int ScreenPosY);
bool CWorldPart_SetPosition(CWorldPart* self, int PlayFieldXin, int PlayFieldYin);
bool CWorldPart_CanMoveTo(CWorldPart* self, int PlayFieldXin, int PlayFieldYin);
bool CWorldPart_Move(CWorldPart* self);
void CWorldPart_Draw(CWorldPart* self, bool ClearPrevDrawPosition, bool BlackBackGround, bool UseRealPosition);

#endif
