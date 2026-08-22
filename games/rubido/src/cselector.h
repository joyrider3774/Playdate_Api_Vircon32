/* *****************************************************************************
*  games/rubido/src/cselector.h                                               *
*  --------------------------------------------------------------------------- *
*  Port of the original cselector.h. `typedef struct SPoint SPoint; struct    *
*  SPoint {...};` / `typedef struct CSelector CSelector; struct CSelector     *
*  {...};` -> dropped the typedef lines (bare tag is directly usable once     *
*  defined). Dropped the `#include "commonvars.h"` (this file doesn't        *
*  actually need any of its macros/types - see commonvars.h's own header      *
*  comment for why every per-file #include of a sibling header was dropped    *
*  project-wide in favor of amalgamation ordering).                           *
*                                                                              *
*  `CSelector_GetSelection`/`CSelector_GetPosition` returning `SPoint` BY     *
*  VALUE (2 words) is a hard compile error on this platform                   *
*  (VIRCON32_C_DIALECT.md SS15.1) - converted to the out-pointer idiom,       *
*  `void CSelector_GetSelection(SPoint* out, CSelector* CSelector)`. This     *
*  ripples into every call site throughout rubido.c (see that file's own     *
*  header comment) - both functions were called dozens of times chained      *
*  with `.X`/`.Y` (`CSelector_GetPosition(GameSelector).X`), each needing a   *
*  local `SPoint` temporary introduced before use instead.                    *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef CSELECTOR_H
    #define CSELECTOR_H

// A struct that holds x & y coordinate
struct SPoint
{
    int X,Y;
};

struct CSelector
{
    SPoint SelectedPoint,CurrentPoint; //variables to hold the current position and the selected position
    bool HasSelection;
};

// constructor, parameters define the starting position
CSelector* CSelector_Create( int PlayFieldXin, int PlayFieldYin );
// Will set the position only if it layes within the board boundary
void CSelector_SetPosition( CSelector* CSelector, int PlayFieldXin, int PlayFieldYin );
// Select will set the current position as the selected position
void CSelector_Select( CSelector* CSelector );
// return the selected position (out-pointer - see this file's own header comment)
void CSelector_GetSelection( SPoint* out, CSelector* CSelector );
// return the current position (out-pointer - see this file's own header comment)
void CSelector_GetPosition( SPoint* out, CSelector* CSelector );
void CSelector_DeSelect( CSelector* CSelector );
// Draw the blue box on the current position, with the offsets in mind
void CSelector_Draw( CSelector* CSelector );
void CSelector_Destroy( CSelector* CSelector );

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
