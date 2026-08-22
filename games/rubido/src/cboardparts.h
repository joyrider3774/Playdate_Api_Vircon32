/* *****************************************************************************
*  games/rubido/src/cboardparts.h                                             *
*  --------------------------------------------------------------------------- *
*  Port of the original cboardparts.h - dropped the redundant `typedef        *
*  struct CBoardParts CBoardParts; typedef struct CPeg CPeg;` forward-        *
*  declare lines, `const int` -> `int`.                                       *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef CBOARDPARTS_H
    #define CBOARDPARTS_H

struct CBoardParts
{
    CPeg*[NrOfCols*NrOfRows*3] Items; // array of Cboardparts (nrofrows * norofcols*3)
    int ItemCount; //how many objects (pegs)
};

CBoardParts* CBoardParts_Create( void );
void CBoardParts_Add( CBoardParts* BoardParts, CPeg* BoardPart ); // Add a boardpart
void CBoardParts_Draw( CBoardParts* BoardParts ); // Draw all boardparts
CPeg* CBoardParts_GetPart( CBoardParts* BoardParts, int PlayFieldXin, int PlayFieldYin ); // return a boardpart given the coordinates
void CBoardParts_RemoveAll( CBoardParts* BoardParts ); // remove (free) all boardparts
void CBoardParts_Destroy( CBoardParts* BoardParts );

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
