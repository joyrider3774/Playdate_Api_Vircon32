/* *****************************************************************************
*  games/znax/src/znax.h                                                      *
*  --------------------------------------------------------------------------- *
*  Direct port of the original znax.h - trivial, no changes needed beyond      *
*  naming every parameter (`void*` on mainLoop already named upstream).       *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef ZNAX_H
    #define ZNAX_H

int mainLoop( void* userdata );
void setupGame( void );
void terminateGame( void );

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
