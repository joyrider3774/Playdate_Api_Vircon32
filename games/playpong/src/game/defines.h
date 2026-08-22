/* *****************************************************************************
*  games/playpong/src/game/defines.h                                          *
*  --------------------------------------------------------------------------- *
*  Port of the original defines.h. `enum { PLAYER_ID_LEFT, PLAYER_ID_RIGHT,   *
*  PLAYER_ID_NEUTRAL };` -> plain `#define` int constants - this dialect has  *
*  no `enum` keyword at all, not even tagged (established since               *
*  games/playing-with-blocks), matching this shim's own header convention.   *
***************************************************************************** */

#ifndef DEFINES_H_INCLUDED
#define DEFINES_H_INCLUDED

// Player IDs
#define PLAYER_ID_LEFT    0
#define PLAYER_ID_RIGHT   1
#define PLAYER_ID_NEUTRAL 2

#endif // DEFINES_H_INCLUDED
