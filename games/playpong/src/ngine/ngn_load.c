/* *****************************************************************************
*  games/playpong/src/ngine/ngn_load.c                                        *
*  --------------------------------------------------------------------------- *
*  Port of the original ngn_load.c. Dialect changes:                          *
*   - `const char* path` -> `int* path`.                                     *
*   - `playdate->system->logToConsole("...%s...%s...", path, error)`         *
*     (variadic, doesn't exist on this platform - pd_api_sys.h's own header   *
*     comment) -> manual `strcpy`/`strcat` concatenation into a fixed stack   *
*     buffer, same pattern as every other port in this project.             *
*   - `if (!bitmap) return;` needed no change - `NULL` is a real value on     *
*     this platform (`-1`, not address 0 - VIRCON32_C_DIALECT.md SS12), and    *
*     `if(ptr)` still tests "ptr != NULL" correctly.                         *
***************************************************************************** */

// Ngine
#include "ngn_load.h"

// Loads a bitmap from the filesystem (build-time asset registry lookup)
LCDBitmap* NGN_Load_Bitmap(int* path)
{
    int* error = NULL;

    LCDBitmap* bitmap = playdate->graphics->loadBitmap(path, &error);

    if (error) {
        int[256] msg;
        strcpy(msg, "[NGN_Load] Error loading image at path: ");
        strcat(msg, path);
        strcat(msg, ". Error: ");
        strcat(msg, error);
        playdate->system->logToConsole(msg);
    }

    return bitmap;
}

// Frees a previously loaded bitmap
void NGN_Unload_Bitmap(LCDBitmap* bitmap)
{
    if (!bitmap) return;

    playdate->graphics->freeBitmap(bitmap);
    bitmap = NULL;
}
