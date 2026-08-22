/* *****************************************************************************
*  games/retrotime/src/CFont.h                                                *
*  --------------------------------------------------------------------------- *
*  Port of the original CFont.h/.c - a font cache keyed by "name_size"        *
*  string, backed by `playdate->graphics->loadFont`. `drawTextColor()`'s      *
*  color parameter is accepted (for call-site fidelity) but not applied -     *
*  see CFont.c's own header comment for why (matches every other port in      *
*  this project using a registered custom font).                             *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef CFONT_H
    #define CFONT_H

void CFont_Init( bool DebugInfo );
void CFont_DeInit();
int CFont_TextWidth( int* Font, int FontSize, int* Tekst );
void CFont_TextSize( SDL_Point* out, int* Font, int FontSize, int* Tekst );
void CFont_WriteText( int* Font, int FontSize, int* Tekst, int X, int Y, LCDColor ColorIn );

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
