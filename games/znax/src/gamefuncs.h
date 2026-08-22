/* *****************************************************************************
*  games/znax/src/gamefuncs.h                                                 *
*  --------------------------------------------------------------------------- *
*  Direct port of the original gamefuncs.h - `char chr(int ascii);`/`int      *
*  ord(char chr);` -> plain `int` (no separate `char` type on this platform,  *
*  strings are int-arrays throughout this project) - both become effectively  *
*  identity functions, kept for structural fidelity since every call site     *
*  still calls them the same way.                                            *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef GAMEFUNCS_H
    #define GAMEFUNCS_H

void DrawStatusBar( void );
void ResetHighScores( void );
void SaveHighScores( void );
void LoadHighScores( void );
void SaveSettings( void );
void LoadSettings( void );
int chr( int ascii );
int ord( int ch );
void loadGraphics( void );
void unloadGraphics( void );

// NOT part of upstream - manual replacements for `pd->system->formatString`'s
// "%2d"/"%07ld"-style width specifiers, which don't exist on this platform
// (see gamefuncs.c's own header comment). Shared by state_showhighscores.c/
// state_gethighscorename.c as well as gamefuncs.c itself.
void formatZeroPad2( int value, int* dest );
void formatZeroPad3( int value, int* dest );
void formatSpacePad2( int value, int* dest );
void formatZeroPad7( int value, int* dest );

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
