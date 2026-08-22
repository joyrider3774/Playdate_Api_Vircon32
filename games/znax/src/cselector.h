/* *****************************************************************************
*  games/znax/src/cselector.h                                                 *
*  --------------------------------------------------------------------------- *
*  Port of the original cselector.h - dropped the redundant typedef line,     *
*  `const int` -> `int`, dropped `#include "Sdl_helpertypes.h"` (entirely     *
*  unused/vestigial - grepped the whole source tree to confirm `SDL_Point`/   *
*  `SDL_Rect` are never referenced anywhere outside that one header itself)   *
*  and `#include "defines.h"` (relies on amalgamation ordering instead).      *
*  Unlike games/rubido's own `CSelector`, this game's `CSelector_GetSelection`/ *
*  `CSelector_GetPosition` getters don't exist at all - callers read          *
*  `Selector->CurrentPoint.X`/`.Y` directly through the struct pointer, so     *
*  there was no by-value `SPoint` return to convert here.                     *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef CSELECTOR_H
    #define CSELECTOR_H

struct CSelector
{
    SPoint SelectedPoint,CurrentPoint; //variables to hold the current position and the selected position
    bool HasSelection;
};

// constructor, parameters define the starting position
CSelector* CSelector_Create( int PlayFieldXin, int PlayFieldYin );

// Select will set the current position as the selected position
void CSelector_Select( CSelector* Selector );

void CSelector_SetPosition( CSelector* Selector, int PlayFieldXin, int PlayFieldYin );

// Deselect selection
void CSelector_DeSelect( CSelector* Selector );

// Draw the blue box on the current position, with the offsets in mind
void CSelector_Draw( CSelector* Selector );

//destructor
void CSelector_Destroy( CSelector* Selector );

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
