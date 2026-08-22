/* *****************************************************************************
*  games/sokoban/src/Crank.h                                                  *
*  --------------------------------------------------------------------------- *
*  Direct port of the original Crank.h - `unsigned int` -> `int` (no unsigned  *
*  types on this platform).                                                   *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef CRANK_H
    #define CRANK_H

    #define CRANKDOCKED 0
    #define CRANKMOVENONE 1
    #define CRANKMOVELEFT 2
    #define CRANKMOVERIGHT 3

int crankUpdate( void );
void setCrankMoveThreshold( float degrees );

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
