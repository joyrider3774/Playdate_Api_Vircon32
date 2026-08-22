/* *****************************************************************************
*  games/formula1/src/printfuncs.h                                            *
*  --------------------------------------------------------------------------- *
*  Port of the original printfuncs.h. `const char* amsg` -> `int* amsg`       *
*  (strings are `int[]`/`int*` here, see sound.h's own note on why `const`    *
*  is dropped rather than threaded through).                                  *
***************************************************************************** */
#ifndef PRINTFUNCS_H
#define PRINTFUNCS_H

void printNumber(LCDBitmapTable* fontBitmapTable, int ax, int ay, int tileSize, int aNumber, int maxDigits);
void printMessage(LCDBitmapTable* fontBitmapTable, int ax, int ay, int tileSize, int* amsg);

#endif
