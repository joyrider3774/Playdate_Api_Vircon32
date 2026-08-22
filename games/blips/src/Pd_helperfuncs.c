/* *****************************************************************************
*  games/blips/src/Pd_helperfuncs.c                                           *
*  --------------------------------------------------------------------------- *
*  Matching implementation for the trimmed-down Pd_helperfuncs.h - see that    *
*  file's own header comment for what was cut and why.                       *
***************************************************************************** */

PlaydateAPI* pd;

void drawText( LCDFont* fontIn, int* text, int len, int encoding, int x, int y )
{
    pd->graphics->setFont( fontIn );
    pd->graphics->drawText( text, len, encoding, x, y );
}

LCDBitmap* loadImageAtPath( int* path )
{
    int* outErr = NULL;
    LCDBitmap* img = pd->graphics->loadBitmap( path, &outErr );
    return img;
}

LCDBitmapTable* loadBitmapTableAtPath( int* path )
{
    int* outErr = NULL;
    LCDBitmapTable* table = pd->graphics->loadBitmapTable( path, &outErr );
    return table;
}

LCDFont* loadFontAtPath( int* path )
{
    int* outErr = NULL;
    LCDFont* fnt = pd->graphics->loadFont( path, &outErr );
    return fnt;
}

void setPDPtr( PlaydateAPI* p )
{
    pd = p;
}
