/* *****************************************************************************
*  games/puzzleland/src/pd_helperfuncs.c                                      *
*  --------------------------------------------------------------------------- *
*  Port of the original pd_helperfuncs.c. Dialect changes from upstream:      *
*   - `const char*` -> `int*` throughout.                                     *
*   - `pd->system->error(...)`/`logToConsole(...)` (variadic, doesn't exist   *
*     on this platform at all - see pd_api_sys.h's own header comment) ->     *
*     manual strcpy/strcat concatenation, matching every other port in this   *
*     project (e.g. games/rubido's own pd_helperfuncs.c).                     *
*   - `logPower()`'s `formatString(&line, "%d, %f, %f\n", ...)` -> integer-   *
*     only output (seconds since epoch only, no battery %/voltage floats) -   *
*     this function is genuinely UNREACHABLE (BatteryMonitoring is hardcoded  *
*     `false` in commonvars.h and never set anywhere else, confirmed by grep) *
*     but kept defined, matching games/rubido's own precedent for the exact   *
*     same dead flag in the exact same upstream game family.                  *
***************************************************************************** */

LCDBitmap* loadImageAtPath( int* path )
{
    int* outErr = NULL;
    LCDBitmap* img = pd->graphics->loadBitmap( path, &outErr );
    if( outErr != NULL )
    {
        int[128] msg;
        strcpy( msg, "Error loading image at path '" );
        strcat( msg, path );
        strcat( msg, "': " );
        strcat( msg, outErr );
        pd->system->error( msg );
        pd->system->logToConsole( msg );
    }
    return img;
}

LCDBitmapTable* loadBitmapTableAtPath( int* path )
{
    int* outErr = NULL;
    LCDBitmapTable* table = pd->graphics->loadBitmapTable( path, &outErr );
    if( outErr != NULL )
    {
        int[128] msg;
        strcpy( msg, "Error loading bitmap table at path '" );
        strcat( msg, path );
        strcat( msg, "': " );
        strcat( msg, outErr );
        pd->system->error( msg );
        pd->system->logToConsole( msg );
    }
    return table;
}

LCDFont* loadFontAtPath( int* path )
{
    int* outErr = NULL;
    LCDFont* fnt = pd->graphics->loadFont( path, &outErr );
    if( outErr != NULL )
    {
        int[128] msg;
        strcpy( msg, "Error loading font at path '" );
        strcat( msg, path );
        strcat( msg, "': " );
        strcat( msg, outErr );
        pd->system->error( msg );
        pd->system->logToConsole( msg );
    }
    return fnt;
}

int logPower( int* filename, int logIntervalSeconds, int prevLogTimeIn )
{
    int s = pd->system->getSecondsSinceEpoch( NULL );
    if( s - prevLogTimeIn >= logIntervalSeconds )
    {
        SDFile* file = pd->file->open( filename, kFileAppend );
        if( file )
        {
            int[32] num;
            int[64] line;
            itoa( s, num, 10 );
            strcpy( line, num );
            strcat( line, "\n" );
            pd->file->write( file, line, strlen( line ) );
            pd->file->flush( file );
            pd->file->close( file );
        }
        return s;
    }
    return prevLogTimeIn;
}
