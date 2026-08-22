/* *****************************************************************************
*  games/retrotime/src/pd_helperfuncs.c                                       *
*  --------------------------------------------------------------------------- *
*  See pd_helperfuncs.h's own header comment for what was dropped and why.    *
***************************************************************************** */

PlaydateAPI* pd;

void drawText( LCDFont* font, int* text, int len, int x, int y )
{
	pd->graphics->setFont( font );
	pd->graphics->drawText( text, len, kASCIIEncoding, x, y );
}

LCDBitmap* loadImageAtPath( int* path )
{
	int* outErr = NULL;
	return pd->graphics->loadBitmap( path, &outErr );
}

LCDBitmapTable* loadBitmapTableAtPath( int* path )
{
	int* outErr = NULL;
	return pd->graphics->loadBitmapTable( path, &outErr );
}

LCDFont* loadFontAtPath( int* path )
{
	int* outErr = NULL;
	return pd->graphics->loadFont( path, &outErr );
}

void setPDPtr( PlaydateAPI* p )
{
	pd = p;
}
