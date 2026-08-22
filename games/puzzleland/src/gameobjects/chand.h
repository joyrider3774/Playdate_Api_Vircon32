/* *****************************************************************************
*  games/puzzleland/src/gameobjects/chand.h                                   *
*  --------------------------------------------------------------------------- *
*  Port of the original chand.h - `typedef struct CHand CHand; struct CHand   *
*  {...};` (the standard ANSI-C opaque-forward-declare-with-typedef idiom)    *
*  fails outright on this dialect (`struct Name` at a USE site - the right-   *
*  hand side of that typedef - is illegal, VIRCON32_C_DIALECT.md's "struct is *
*  a definition-only keyword" rule, confirmed the hard way porting            *
*  games/pdxlander). Replaced with a bare `struct CHand {...};` - the tag     *
*  name becomes directly usable as a type the moment it's defined, no         *
*  typedef needed at all.                                                     *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef CHAND_H
    #define CHAND_H

struct CHand
{
    int X, Y, MoveCoolDown;
    bool Hidden;
    LCDBitmap* Image;
};

void CHand_Destroy(CHand* Hand);
void CHand_Show(CHand* Hand);
void CHand_Hide(CHand* Hand);
int CHand_GetPlayFieldY(CHand* Hand);
int CHand_GetPlayFieldX(CHand* Hand);
void CHand_SetPosition(CHand* Hand, int XIn, int YIn);
void CHand_Move(CHand* Hand);
void CHand_Draw(CHand* Hand);
CHand* CHand_Create(void);

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
