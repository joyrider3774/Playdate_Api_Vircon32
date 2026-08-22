/* *****************************************************************************
*  games/retrotime/src/CFont.c                                                *
*  --------------------------------------------------------------------------- *
*  Port of the original CFont.c - font cache unchanged in shape. `ColorIn` is  *
*  accepted (call-site fidelity - every game passes `color_white`/            *
*  `kColorWhite`/`kColorBlack` here) but not applied: a registered custom      *
*  font on this shim always draws its own baked ink color regardless of the    *
*  requested draw mode/color (the same limitation documented across every      *
*  prior port using a registered font, e.g. games/playing-with-blocks'/        *
*  games/worm's README). This game's own fonts are baked white-on-transparent  *
*  (matching the real bundled `.fnt`/`-table` assets, see vircon_assets.c's    *
*  own header comment) so plain `drawText()` already looks correct for every   *
*  actual call site (all white text) without needing any runtime recolor       *
*  trick.  `NrOfChars`/`YSpacing` dropped from every signature - grepped the   *
*  whole game: every real call site passes `strlen(text)` for the former, and  *
*  `YSpacing` was dead code even in the original `CFont_WriteTextBitmap` (the  *
*  parameter existed but was never read in its body).                        *
***************************************************************************** */

#define FontCacheMax 20

struct FontCacheItem {
	LCDFont* Font;
	int[100] Filename;
};

FontCacheItem[FontCacheMax] CFont_FontCache;
int fontCacheItems = 0;
bool CFont_GlobalFontEnabled = true;

void CFont_Init( bool DebugInfo )
{
	CFont_GlobalFontEnabled = true;
	fontCacheItems = 0;
	for (int i = 0; i < FontCacheMax; i++)
	{
		CFont_FontCache[i].Font = NULL;
		CFont_FontCache[i].Filename[0] = 0;
	}
}

void CFont_DeInit()
{
}

LCDFont* CFont_GetFont( int* Font, int FontSize )
{
	int[100] FontNameSize;
	int* P = FontNameSize;
	*P = 0;
	P = faststrcat( P, Font );
	P = faststrcat( P, "_" );
	P = appendInt( P, FontSize );

	for (int i = 0; i < fontCacheItems; i++)
		if (strcmp( CFont_FontCache[i].Filename, FontNameSize ) == 0)
			return CFont_FontCache[i].Font;

	if (fontCacheItems >= FontCacheMax)
		return NULL;

	int[120] Filename;
	P = Filename;
	*P = 0;
	P = faststrcat( P, "fonts/" );
	P = faststrcat( P, FontNameSize );

	LCDFont* FontIn = loadFontAtPath( Filename );
	if (!FontIn)
		return NULL;

	CFont_FontCache[fontCacheItems].Font = FontIn;
	strcpy( CFont_FontCache[fontCacheItems].Filename, FontNameSize );
	fontCacheItems++;
	return FontIn;
}

void CFont_TextSize( SDL_Point* out, int* Font, int FontSize, int* Tekst )
{
	out->x = 0;
	out->y = 0;
	if (!CFont_GlobalFontEnabled || (strlen( Tekst ) == 0))
		return;

	LCDFont* FontIn = CFont_GetFont( Font, FontSize );
	if (!FontIn)
		return;

	int Lines = 1;
	int i = 0;
	while (Tekst[i] != 0)
	{
		if (Tekst[i] == '\n')
			Lines++;
		i++;
	}
	out->y = Lines * pd->graphics->getFontHeight( FontIn );
	out->x = pd->graphics->getTextWidth( FontIn, Tekst, strlen( Tekst ), kASCIIEncoding, 0 );
}

int CFont_TextWidth( int* Font, int FontSize, int* Tekst )
{
	SDL_Point Tmp;
	CFont_TextSize( &Tmp, Font, FontSize, Tekst );
	return Tmp.x;
}

void CFont_WriteText( int* Font, int FontSize, int* Tekst, int X, int Y, LCDColor ColorIn )
{
	if (!CFont_GlobalFontEnabled || (strlen( Tekst ) == 0))
		return;

	LCDFont* FontIn = CFont_GetFont( Font, FontSize );
	if (FontIn)
		drawText( FontIn, Tekst, strlen( Tekst ), X, Y );
}
