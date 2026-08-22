/* *****************************************************************************
*  games/playing-with-blocks/src/text.h                                       *
*  --------------------------------------------------------------------------- *
*  Port of the original src/text.h. `typedef enum TextColor {...} TextColor;` *
*  (a real C enum, even tagged) is rejected outright by this compiler - see   *
*  src/game.c's header comment for the confirmed empirical finding. Replaced  *
*  with plain #define int constants. `const char*` -> `int*`, `size_t` ->    *
*  `int` (this dialect has one integer type, no size_t).                     *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef TEXT_H
    #define TEXT_H

    #define DEFAULT_FONT_SIZE 8

    #define kTextColorBlack 0
    #define kTextColorWhite 1

// Draw text on the screen at the given position
void textDraw( int* str, int x, int y, int fontSize, int textColor );

// Draw text on the screen in the given position centered within the bounds given
void textDrawCentered( int* str, int x, int y, int width, int height, int fontSize, int textColor );

// Get draw height of text in font used by the given font size
int textHeight( int fontSize );

// Get draw width of text in font used by the given font size
int textWidth( int* str, int len, int fontSize );

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
