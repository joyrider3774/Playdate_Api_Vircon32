/* *****************************************************************************
*  games/puzzleland/src/gameobjects/cfairy.h                                  *
*  --------------------------------------------------------------------------- *
*  Port of the original cfairy.h - bare `struct CFairy {...};` (see           *
*  chand.h's own header comment). `Image` is an `LCDBitmapTable*`, not        *
*  `LCDBitmap*` - see cfairy.c's own header comment for why.                  *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef CFAIRY_H
    #define CFAIRY_H

struct CFairy
{
    bool Hidden;
    int X, Y, Width, Height, Delay, AnimPhase, AnimDelay;
    LCDBitmapTable* Image;
};

void CFairy_Destroy(CFairy* Fairy);
int CFairy_GetX(CFairy* Fairy);
void CFairy_Draw(CFairy* Fairy);
CFairy* CFairy_Create(int XIn, int YIn, int AnimDelayIn);

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
