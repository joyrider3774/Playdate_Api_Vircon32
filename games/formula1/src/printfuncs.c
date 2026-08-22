/* *****************************************************************************
*  games/formula1/src/printfuncs.c                                            *
*  --------------------------------------------------------------------------- *
*  Port of the original printfuncs.c - this game already hand-rolls its own   *
*  digit-formatting helper (`formatInteger`, credited upstream to @Pharap)    *
*  instead of calling `formatString`, so this file needed NONE of the usual   *
*  variadic-format rewriting other ports have needed.                        *
*                                                                              *
*  Dialect changes from upstream:                                             *
*   - `#include <string.h>`/`<stdio.h>`/`<stdlib.h>` dropped (none of their   *
*     functions are actually used here; angle-bracket includes don't exist    *
*     on this platform anyway).                                               *
*   - `char number[10 + 1]` -> `int[11] number;` (array-declarator type/name  *
*     order, and the literal element count spelled out directly rather than  *
*     `10 + 1` inside the brackets, just to keep the declarator simple).      *
*   - `char *array`/`const char* amsg` -> `int* array`/`int* amsg` (strings   *
*     are `int[]`/`int*`, no `char` byte type here).                          *
*   - `'\0'`/`array[lastIndex] = '\0';` -> plain integer `0` (this dialect's  *
*     string terminator is just the value 0, no distinct null-char escape    *
*     needed - matches the native formula1_vircon32 rewrite's own            *
*     `array[lastIndex] = 0;`, confirmed against that project's own          *
*     `src/printfuncs.h`).                                                   *
*   - Font-table character-to-tile mapping (`':' -> 37`, `'a' -> 40`,        *
*     `'b' -> 38`, `'A'..'Z' -> fChar-54`, `'0'..'9' -> fChar-47`) is         *
*     UNCHANGED from upstream - it addresses `images/bigfont`/`images/lcdfont`*
*     (see src/vircon_assets.c), the exact same source PNGs upstream shipped, *
*     baked into this port's ROM with the identical single-column 41-frame   *
*     layout (see README.md).                                                *
***************************************************************************** */
#include "commonvars.h"
#include "printfuncs.h"

// function provided by @Pharap
// If the array is not big enough,
int formatInteger(int* array, int integer)
{
    int maxDigits = 10;
    int maxCharacters = (maxDigits + 1);
    int lastIndex = (maxCharacters - 1);

    array[lastIndex] = 0;

    if (integer == 0)
    {
        array[lastIndex - 1] = '0';
        return 1;
    }

    int digits = 0;

    do
    {
        int digit = integer % 10;
        integer /= 10;

        ++digits;

        array[lastIndex - digits] = ('0' + digit);
    } while (integer > 0);

    return digits;
}

//print a number on levelselect or game screen
void printNumber(LCDBitmapTable* fontBitmapTable, int ax, int ay, int tileSize, int aNumber, int maxDigits)
{
    int buffSize = 10;
    int[11] number; //buffsize + 1
    int digits = formatInteger(number, aNumber);
    int maxFor = digits;
    if (digits > maxDigits)
        maxFor = maxDigits;
    for (int c = 0; c < maxFor; c++)
    {
        if (number[buffSize - digits + c] == 0)
            return;

        LCDBitmap* bitmap = pd->graphics->getTableBitmap(fontBitmapTable, number[buffSize - digits + c] - 47);
        if (bitmap)
        {
            pd->graphics->drawBitmap(bitmap, (ax + (maxDigits - digits) + c) * tileSize, ay * tileSize, kBitmapUnflipped);
        }
    }
}

//print a message on the title screen on ax,ay, the tileset from titlescreen contains an alphabet
void printMessage(LCDBitmapTable* fontBitmapTable, int ax, int ay, int tileSize, int* amsg)
{
    // based on input from @Pharap
    int* p = amsg;
    int index = 0;

    while (1)
    {
        int fChar = *(p++);
        int tile = 61;
        switch (fChar)
        {
        case 0:
            return;

        case ':':
            tile = 37;
            break;

        case 'a':
            tile = 40;
            break;

        case 'b':
            tile = 38;
            break;

        default:
            if ((fChar >= 'A') && (fChar <= 'Z'))
                tile = fChar - 54;

            if ((fChar >= '0') && (fChar <= '9'))
                tile = fChar - 47;
            break;
        }
        LCDBitmap* bitmap = pd->graphics->getTableBitmap(fontBitmapTable, tile);
        if (bitmap)
        {
            pd->graphics->drawBitmap(bitmap, (ax + index) * tileSize, ay * tileSize, kBitmapUnflipped);
        }
        ++index;
    }
}
