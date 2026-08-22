/* *****************************************************************************
*  games/sokoban/src/CHistory.h                                               *
*  --------------------------------------------------------------------------- *
*  Port of the original CHistory.h - dropped the redundant `typedef struct X   *
*  X;` lines, added a bare `struct CWorldPart;` forward declare in its place.  *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef CHISTORY_H
    #define CHISTORY_H

struct CWorldPart;

struct SPrevPoint
{
    int X,Y;
};

struct CHistory
{
    SPrevPoint[MaxHistory] Items;
    CWorldPart *Part;
    int ItemCount;
};

CHistory* CHistory_Create( CWorldPart *Partin );
void CHistory_Add( CHistory* History, int X, int Y );
void CHistory_GoBack( CHistory* History );
void CHistory_Destroy( CHistory* History );

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
