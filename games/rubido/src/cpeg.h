/* *****************************************************************************
*  games/rubido/src/cpeg.h                                                    *
*  --------------------------------------------------------------------------- *
*  Port of the original cpeg.h - dropped the `typedef struct CBoardParts      *
*  CBoardParts; typedef struct CPeg CPeg;` lines (see commonvars.h's own      *
*  header comment) and `const int` params -> `int` (const dropped project-    *
*  wide).                                                                     *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef CPEG_H
    #define CPEG_H

//Base Class that defines a Cboardpart, it's only a peg
struct CPeg
{
    int Type,X,Y,PlayFieldX,PlayFieldY,AnimPhase; //Animphase holds the current selected frame of the tile
    LCDBitmapTable* Image; // see cpeg.c's own header comment for why this is a table, not a plain bitmap
    CBoardParts* ParentList; // the parentlist, points to a CBoardParts class
};

CPeg* CPeg_Create( int PlayFieldXin, int PlayFieldYin );
int CPeg_GetType( CPeg* Peg );
int CPeg_GetX( CPeg* Peg );
int CPeg_GetY( CPeg* Peg );
int CPeg_GetPlayFieldX( CPeg* Peg );
int CPeg_GetPlayFieldY( CPeg* Peg );
int CPeg_GetAnimPhase( CPeg* Peg );
void CPeg_SetAnimPhase( CPeg* Peg, int AnimPhaseIn );
void CPeg_SetPosition( CPeg* Peg, int PlayFieldXin, int PlayFieldYin );
bool CPeg_CanMoveTo( CPeg* Peg, int PlayFieldXin, int PlayFieldYin, bool erase );
void CPeg_Draw( CPeg* Peg );
void CPeg_Destroy( CPeg* Peg );

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
