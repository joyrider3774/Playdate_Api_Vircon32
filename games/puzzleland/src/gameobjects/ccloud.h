/* *****************************************************************************
*  games/puzzleland/src/gameobjects/ccloud.h                                  *
*  --------------------------------------------------------------------------- *
*  Port of the original ccloud.h - `typedef enum {Big,Small} CloudStyles;`    *
*  (anonymous enum + typedef, not even tagged) fails outright on this         *
*  dialect (no `enum` keyword at all) -> plain `#define` int constants.       *
*  Bare `struct CCloud {...};`.                                               *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef CCLOUD_H
    #define CCLOUD_H

    #define Big 0
    #define Small 1

struct CCloud
{
    float X, Xi;
    int Y, Width, Height;
    LCDBitmap* Image;
};

void CCloud_Destroy(CCloud* Cloud);
void CCloud_Move(CCloud* Cloud);
void CCloud_Draw(CCloud* Cloud);
CCloud* CCloud_Create(int XIn, int YIn, float XiIn, int Style);

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
