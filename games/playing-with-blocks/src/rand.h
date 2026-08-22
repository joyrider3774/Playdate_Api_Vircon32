/* *****************************************************************************
*  games/playing-with-blocks/src/rand.h                                       *
*  --------------------------------------------------------------------------- *
*  Port of the original src/rand.h - see rand.c for why the implementation    *
*  needed real changes even though these two prototypes didn't.               *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef RAND_H
    #define RAND_H

void rand_seed( int s );
int rand_next( void );

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
