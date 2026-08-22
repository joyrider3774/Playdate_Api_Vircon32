/* *****************************************************************************
*  games/playing-with-blocks/src/asset.c                                      *
*  --------------------------------------------------------------------------- *
*  Port of the original src/asset.c. `const char*` -> `int*` throughout. The  *
*  two "%s: %s"-style error logs are rebuilt into a single concatenated       *
*  string (strcpy/strcat) since this shim's logToConsole takes one           *
*  already-formatted string, not a printf-style format + varargs (see        *
*  games/playing-with-blocks/README.md). These loadBitmap/loadFont/          *
*  sample->load calls still succeed exactly like upstream for every asset    *
*  this game actually registers (src/vircon_assets.c) - the error path only  *
*  fires for a path that was never baked into the ROM at build time.         *
***************************************************************************** */

// Load an image file into a Bitmap reference
LCDBitmap* assetLoadBitmap( int* path )
{
    LCDBitmap* bitmap = NULL;
    int* error = NULL;

    bitmap = GFX->loadBitmap( path, &error );

    if( error != NULL )
    {
        int[256] msg;
        strcpy( msg, "Error loading asset at path '" );
        strcat( msg, path );
        strcat( msg, "': " );
        strcat( msg, error );
        SYS->logToConsole( msg );
    }

    return bitmap;
}

// Load a font file into a Font reference
LCDFont* assetLoadFont( int* path )
{
    LCDFont* font = NULL;
    int* error = NULL;

    font = GFX->loadFont( path, &error );

    if( error != NULL )
    {
        int[256] msg;
        strcpy( msg, "Error loading asset at path '" );
        strcat( msg, path );
        strcat( msg, "': " );
        strcat( msg, error );
        SYS->logToConsole( msg );
    }

    return font;
}

// Load an audio file into an AudioSample reference
AudioSample* assetLoadSample( int* path )
{
    AudioSample* sample = SND->sample->load( path );

    if( sample == NULL )
    {
        int[256] msg;
        strcpy( msg, "Error loading asset at path '" );
        strcat( msg, path );
        strcat( msg, "'" );
        SYS->logToConsole( msg );
    }

    return sample;
}
