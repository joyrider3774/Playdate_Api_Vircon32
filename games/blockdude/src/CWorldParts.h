/* *****************************************************************************
*  games/blockdude/src/CWorldParts.h                                          *
*  --------------------------------------------------------------------------- *
*  Port of the original cworldparts.h. The one real architectural change:      *
*  `LevelBitmap` and everything that only exists to support it are DROPPED     *
*  entirely rather than carried as an always-false `UseLevelBitmapMode`         *
*  parameter (which the original code already supports as a real, working,     *
*  no-offscreen-buffer code path - see CWorldParts.c's own header comment for  *
*  exactly why this shim can't support the LevelBitmap mode at all: it needs   *
*  `pushContext` + `drawBitmap` of a ROM-texture bitmap, a documented no-op    *
*  on this platform). `CWorldParts_Load`/`_Save`/`_SavePositional` (real       *
*  Playdate `SDFile*` I/O) are replaced by `CWorldParts_LoadFromArray` (reads  *
*  a baked `embedded int[]` level - see leveldata.h) - save-to-file only ever   *
*  existed to support the level editor, cut in this port (see README).        *
***************************************************************************** */

#ifndef CWORLDPARTS_H
#define CWORLDPARTS_H

struct CWorldPart;

struct CWorldParts {
	bool DisableSorting;
	bool AllDirty;
	bool AttchedBoxQuedOrMoving;
	CViewPort* ViewPort;
	CWorldPart* [NrOfRows*NrOfCols] Items;
	CWorldPart* [NrOfGroups][NrOfRows][NrOfCols] PositionalItems;
	CWorldPart* Player;
	CWorldPart* IgnorePart;
	CWorldPart* [NrOfRows * NrOfCols] DirtyList;
	int[NrOfGroups] PositionalItemsCount;
	int ItemCount;
	int DirtyCount;
	int AllDirtyCount;
	int DirtyClearedCount;
	int DrawCount;
	int NumPartsMoving;
	int NumPartsMovingQueued;
	int NumPartsAttachedToPlayer;
	int NumBoxesAttachedToPlayer;
};

CWorldParts* CWorldParts_Create(void);
void CWorldParts_ClearPositionalItems(CWorldParts* self);
void CWorldParts_CenterVPOnPlayer(CWorldParts* self);
void CWorldParts_LimitVPLevel(CWorldParts* self);
void CWorldParts_RemoveAll(CWorldParts* self);
void CWorldParts_Sort(CWorldParts* self);
void CWorldParts_Add(CWorldParts* self, CWorldPart* WorldPart);
void CWorldParts_LoadFromArray(CWorldParts* self, int* Level);
bool CWorldParts_Move(CWorldParts* self);
int CWorldParts_ClearDirty(CWorldParts* self, bool BlackBackGround);
void CWorldParts_AddDirty(CWorldParts* self, CWorldPart* Part);
int CWorldParts_Draw(CWorldParts* self, bool BlackBackGround);
void CWorldParts_FindPlayer(CWorldParts* self);
void CWorldParts_deinit(CWorldParts* self);
int CWorldParts_GroupCount(CWorldParts* self, int GroupIn);
CWorldPart* CWorldParts_PartAtPosition(CWorldParts* self, int PlayFieldXin, int PlayFieldYin);
int CWorldParts_TypeAtPosition(CWorldParts* self, int PlayFieldXin, int PlayFieldYin);

#endif
