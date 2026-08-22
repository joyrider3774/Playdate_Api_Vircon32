/* *****************************************************************************
*  games/sokoban/src/CWorldParts.h                                            *
*  --------------------------------------------------------------------------- *
*  Port of the original CWorldParts.h. Dropped `CWorldParts_Save`/`_Load`      *
*  (file-based level persistence - used only by the level editor's "test-     *
*  play"/restart-from-temp-file flow, cut along with the editor, see          *
*  Common.h's own header comment) and `CWorldParts_DrawFloor` (already        *
*  `#ifdef SDL2API`-only dead code in the ORIGINAL Playdate build - never      *
*  compiled there either, confirmed by grep - not a cut this port made).      *
*  Dropped the redundant `typedef struct X X;` lines.                        *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef CWORLDPARTS_H
    #define CWORLDPARTS_H

struct CWorldPart;
struct CLevelPackFile;

struct CWorldParts
{
    bool DisableSorting;
    CWorldPart*[NrOfRows*NrOfCols*3] Items;
    CWorldPart *Player;
    int Pushes, Moves;
    bool isLevelPackFileLevel;
    int ItemCount;
};

CWorldParts* CWorldParts_Create( void );
void CWorldParts_Destroy( CWorldParts* WorldParts );
bool CWorldParts_CenterLevel( CWorldParts* WorldParts );
void CWorldParts_Add( CWorldParts* WorldParts, CWorldPart *WorldPart );
void CWorldParts_Move( CWorldParts* WorldParts );
void CWorldParts_HistoryAdd( CWorldParts* WorldParts );
void CWorldParts_HistoryGoBack( CWorldParts* WorldParts );
void CWorldParts_Draw( CWorldParts* WorldParts );
void CWorldParts_Remove( CWorldParts* WorldParts, int PlayFieldXin, int PlayFieldYin );
void CWorldParts_RemoveType( CWorldParts* WorldParts, int PlayFieldXin, int PlayFieldYin, int Type );
void CWorldParts_RemoveAll( CWorldParts* WorldParts );
bool CWorldParts_LoadFromLevelPackFile( CWorldParts* WorldParts, CLevelPackFile* LPFile, int level, bool doCenterLevel );
bool CWorldParts_ItemExists( CWorldParts* WorldParts, int PlayFieldXin, int PlayFieldYin, int Type );
void CWorldParts_Sort( CWorldParts* WorldParts );

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
