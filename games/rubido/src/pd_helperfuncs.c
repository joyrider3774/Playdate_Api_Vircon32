/* *****************************************************************************
*  games/rubido/src/pd_helperfuncs.c                                          *
*  --------------------------------------------------------------------------- *
*  Port of the original pd_helperfuncs.c. Dialect changes from upstream:      *
*   - `const char*` -> `int*`, `unsigned int` -> `int` throughout.            *
*   - `pd->system->error(...)`/`logToConsole(...)` (variadic, doesn't exist   *
*     on this platform at all) -> manual strcpy/strcat concatenation.         *
*   - `pd->graphics->pushContext`/`setClipRect`/`setDrawOffset`/`drawBitmap`/ *
*     `drawScaledBitmap`/`clearClipRect`/`popContext` in `DrawBitmapSrcRec`/  *
*     `DrawBitmapScaledSrcRec` needed NO changes at all - every one of those  *
*     is a real, working primitive on this shim (setDrawOffset confirmed     *
*     real since the waternet port; pushContext(NULL) explicitly documented  *
*     to re-select the real screen, matching real Playdate's own contract),  *
*     so this game's whole "crop a sub-region out of a sprite-sheet via      *
*     clip-rect + negative draw-offset" trick - used by every CPeg_Draw call  *
*     in this game - just works unmodified.                                  *
*   - `logPower()`'s `pd->system->formatString(&line, "%d, %f, %f\n", ...)`  *
*     (doesn't exist on this platform) was simplified to integer-only        *
*     output (seconds since epoch, no battery %/voltage floats) rather than  *
*     writing a general float-to-string formatter - this whole function is   *
*     genuinely UNREACHABLE in practice: it's only ever called when          *
*     `BatteryMonitoring` is true, and that global is hardcoded `false` in   *
*     `commonvars.c` and never set anywhere else in the entire upstream      *
*     source (confirmed by grep) - a debug flag left in, never wired to any  *
*     menu/button. Kept the function itself (so nothing breaks if a future   *
*     change ever does flip that flag) but didn't invest in exactly          *
*     reproducing its dead CSV float columns. Also dropped the               *
*     `#ifndef _WIN32` around the `pd->file->flush()` call - always taken on *
*     this target (never "_WIN32") anyway, so the conditional was always a   *
*     no-op here; simplified to just always calling flush.                   *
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
        strcpy( msg, "Error loading image at path '" );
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

void DrawBitmapSrcRec( LCDBitmap* Bitmap, int dstX, int dstY, int srcX, int srcY, int srcW, int srcH, LCDBitmapFlip FlipMode )
{
    pd->graphics->pushContext( Bitmap );
    pd->graphics->setClipRect( srcX, srcY, srcW, srcH );
    pd->graphics->pushContext( NULL );
    pd->graphics->setClipRect( dstX, dstY, srcW, srcH );
    pd->graphics->setDrawOffset( -srcX + dstX, -srcY + dstY );
    pd->graphics->drawBitmap( Bitmap, 0, 0, FlipMode );
    pd->graphics->setDrawOffset( 0, 0 );
    pd->graphics->clearClipRect();
    pd->graphics->popContext();
    pd->graphics->popContext();
}

void DrawBitmapScaledSrcRec( LCDBitmap* Bitmap, float xscale, float yscale, int dstX, int dstY, int srcX, int srcY, int srcW, int srcH )
{
    pd->graphics->setClipRect( dstX, dstY, (int)( srcW * xscale ), (int)( srcH * yscale ) );
    pd->graphics->setDrawOffset( (int)( -srcX * xscale ) + dstX, (int)( -srcY * yscale ) + dstY );
    pd->graphics->drawScaledBitmap( Bitmap, 0, 0, xscale, yscale );
    pd->graphics->setDrawOffset( 0, 0 );
    pd->graphics->clearClipRect();
}

int logPower( int* filename, int logIntervalSeconds, int prevLogTime )
{
    int s = pd->system->getSecondsSinceEpoch( NULL );
    if( s - prevLogTime >= logIntervalSeconds )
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
    return prevLogTime;
}
