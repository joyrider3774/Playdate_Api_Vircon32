/* *****************************************************************************
*  games/blips/src/CWorldParts.h                                              *
*  --------------------------------------------------------------------------- *
*  Port of the original CWorldParts.h. Dropped `CWorldParts_Save`/             *
*  `_Save_vircon`/`_Load` (file-based level persistence, used only by the      *
*  level editor's "test-play"/restart-from-temp-file flow, cut along with the  *
*  editor - see Common.h's own header comment), `CWorldParts_DrawFloor`/       *
*  `FloodFill`/`CWorldParts_ItemExists` (already `#ifdef SDL2API`-only dead     *
*  code in the ORIGINAL Playdate build - never compiled there either,          *
*  confirmed by grep, not a cut this port made - same finding as               *
*  games/sokoban's own `CWorldParts_DrawFloor`), and                          *
*  `CWorldParts_LoadFromLevelPackFile` (the original's runtime `.bip`-text-    *
*  pack loader) in favor of `CWorldParts_LoadFromLevels()` (NOT part of        *
*  upstream - loads directly from `Levels.h`'s baked, fixed-size binary        *
*  level arrays, see CWorldParts.c's own header comment for the full           *
*  reasoning). Dropped the redundant `typedef struct X X;` lines.             *
***************************************************************************** */

#ifndef CWORLDPARTS_H
#define CWORLDPARTS_H

struct CWorldPart;

struct CWorldParts
{
    CViewPort* ViewPort;
    CWorldPart*[NrOfRows*NrOfCols*2] Items;
    CWorldPart*[NrOfRows * NrOfCols * 2] MoveAbleItems;
    CWorldPart* Player;
    CWorldPart* Player1;
    CWorldPart* Player2;
    int ActivePlayer;
    int ItemCount, MoveAbleItemCount, ActivePlayerFlicker;
    bool DisableSorting;
};

CWorldParts* CWorldParts_Create( void );
void CWorldParts_Sort( CWorldParts* WorldParts );
void CWorldParts_SwitchPlayers( CWorldParts* WorldParts );
void CWorldParts_Add( CWorldParts* WorldParts, CWorldPart* WorldPart );
void CWorldParts_CenterVPOnPlayer( CWorldParts* WorldParts );
void CWorldParts_LimitVPLevel( CWorldParts* WorldParts );
void CWorldParts_Move( CWorldParts* WorldParts );
void CWorldParts_Draw( CWorldParts* WorldParts );
void CWorldParts_Remove( CWorldParts* WorldParts, int PlayFieldXin, int PlayFieldYin );
void CWorldParts_Remove_Type( CWorldParts* WorldParts, int PlayFieldXin, int PlayFieldYin, int Type );
void CWorldParts_RemoveAll( CWorldParts* WorldParts );

// NOT part of upstream - see this file's own header comment / CWorldParts.c's
// header comment for why this replaces `CWorldParts_LoadFromLevelPackFile`.
bool CWorldParts_LoadFromLevels( CWorldParts* WorldParts, int PackIdx, int Level );

void CWorldParts_Destroy( CWorldParts* WorldParts );

#endif
