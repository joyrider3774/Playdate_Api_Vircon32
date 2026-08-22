#include "string.h"

#include "commonvars.h"
#include "printfuncs.h"
#include "helperfuncs.h"

// function provided by @Pharap
// If the array is not big enough,
int formatInteger(char *array, int integer)
{
    int maxDigits = 10;
    int maxCharacters = (maxDigits + 1);
    int lastIndex = (maxCharacters - 1);

    // NOTE (Vircon32 port): this compiler's lexer doesn't recognize the
    // `\0` escape at all - it silently parses '\0' as the plain character
    // '0' (value 48), NOT the null character (value 0). Confirmed by
    // inspecting the actual emitted assembly, not a guess. That's a real,
    // silent miscompile risk here specifically: this function uses '\0' as
    // an end-of-digits SENTINEL in an array that also stores real '0'
    // digit characters (also value 48) - if left as '\0', the sentinel and
    // a legitimate '0' digit would be indistinguishable, corrupting any
    // printed number containing a 0 digit. Fixed by using the literal
    // integer 0 as the sentinel instead (never collides with a real digit
    // char, which are always in the '0'..'9' i.e. 48..57 range) - the
    // genuine '0' character literals elsewhere in this file (formatting an
    // actual "0" digit) are correctly left as '0', not touched.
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
void printNumber(int ax, int ay, int aNumber, int maxDigits)
{
    const int buffSize = 10;
    char[10 + 1] number; //buffsize + 1
    int digits = formatInteger(number, aNumber);
    int maxFor = digits;
    if (digits > maxDigits)
        maxFor = maxDigits;
    for (int c = 0; c < maxFor; c++)
    {
        if (number[buffSize - digits + c] == 0) // see formatInteger's comment on the '\0' sentinel fix
            return;

        set_bkg_tile_xy(ax + (maxDigits - digits) + c, ay, number[buffSize - digits + c] + 32);
    }
}

//print a message on the title screen on ax,ay, the tileset from titlescreen contains an alphabet
void printMessage(int ax, int ay, const char* amsg)
{
    // based on input from @Pharap
    const char *p = amsg;
    int index = 0;

    while (1)
    {
        char fChar = *(p++);
        int tile = 61;
        // NOTE (Vircon32 port): rewritten from switch(fChar) to if/else-if -
        // see mainLoop's own conversion in maingameloop.c for why
        if (fChar == 0) // string terminator - see formatInteger's comment on '\0' in this file
            return;
        else if (fChar == '[')
            tile = 70;
        else if (fChar == ']')
            tile = 64;
        else if (fChar == '<')
            tile = 73;
        else if (fChar == '>')
            tile = 67;
        else if (fChar == '+')
            tile = 63;
        else if (fChar == '*')
            tile = 62;
        else if (fChar == '|')
            tile = 69;
        else if (fChar == '#')
            tile = 65;
        else if (fChar == ':')
            tile = 116;
        else if (fChar == 'a')
            tile = 119;
        else if (fChar == 'b')
            tile = 117;
        else
        {
            if ((fChar >= 'A') && (fChar <= 'Z'))
                tile = fChar + 25;

            if ((fChar >= '0') && (fChar <= '9'))
                tile = fChar + 32;
        }
        set_bkg_tile_xy(ax + index, ay, tile);
        ++index;
    }
}


void printCongratsScreen(int ax, int ay, const char* amsg)
{
    const char* p = amsg;
    int index = 0;
    while (1)
    {
        char fChar = *(p++);
        int tile = 64;
        switch (fChar)
        {
            case 0: // string terminator - see formatInteger's comment on '\0' in this file
                return;

            default:
                if ((fChar >= 'A') && (fChar <= 'Z'))
                    tile = fChar;
                break;
        }
        set_bkg_tile_xy(ax + index, ay, tile);
        ++index;
    }
}