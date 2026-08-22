/* *****************************************************************************
*  games/retrotime/src/CImage.c                                               *
*  --------------------------------------------------------------------------- *
*  See CImage.h's own header comment for the AnimTile/LCDBitmapTable redesign. *
*  `CImage_LoadImage` strips the `.png` extension and prefixes `graphics/`     *
*  exactly like the original, then does a table lookup via                    *
*  `loadBitmapTableAtPath` - EVERY registered image in this port is a real     *
*  `LCDBitmapTable` (see vircon_assets.c), even single-frame ones (frame 0     *
*  is just the whole image), so this one path covers both cases with no       *
*  special-casing.                                                           *
***************************************************************************** */

CTexture*[GFX_Max] CImage_Images;
bool CImage_ImgEnabled = false;
bool CImage_DebugInfo = false;

void CImage_Init( bool ADebugInfo )
{
	CImage_ImgEnabled = true;
	CImage_DebugInfo = ADebugInfo;
	pd->system->logToConsole( "Images Succesfully initialised!" );

	for (int i = 0; i < GFX_Max; i++)
		CImage_Images[i] = NULL;
}

void CImage_DeInit()
{
	CImage_UnloadImages();
}

int CImage_LoadImage( int* FileName )
{
	int result = -1;

	int[300] BaseFileName;
	int* PBase = BaseFileName;
	*PBase = 0;
	PBase = faststrcat( PBase, "graphics/" );
	PBase = faststrcat( PBase, FileName );

	for (int j = strlen( BaseFileName ) - 1; j > 0; j--)
		if (BaseFileName[j] == '.')
		{
			BaseFileName[j] = 0;
			break;
		}

	if (CImage_ImgEnabled)
		for (int i = 0; i < GFX_Max; i++)
		{
			if (CImage_Images[i] == NULL)
			{
				LCDBitmapTable* Table = loadBitmapTableAtPath( BaseFileName );
				if (Table)
				{
					CImage_Images[i] = malloc( sizeof( CTexture ) );
					CImage_Images[i]->Table = Table;
					LCDBitmap* frame0 = pd->graphics->getTableBitmap( Table, 0 );
					int w, h;
					int* rowbytes = NULL;
					int** mask = NULL;
					int** data = NULL;
					pd->graphics->getBitmapData( frame0, &w, &h, rowbytes, mask, data );
					CImage_Images[i]->CellWidth = w;
					CImage_Images[i]->CellHeight = h;
					if (CImage_DebugInfo)
						pd->system->logToConsole( "Loaded Graphic" );
					result = i;
				}
				break;
			}
		}

	if (result == -1)
		if (CImage_DebugInfo)
			pd->system->logToConsole( "Failed Loading Graphic" );

	return result;
}

void CImage_UnLoadImage( int GFXID )
{
	if (!CImage_ImgEnabled)
		return;

	if ((GFXID < 0) || (GFXID >= GFX_Max))
		return;

	if (CImage_Images[GFXID] != NULL)
	{
		free( CImage_Images[GFXID] );
		CImage_Images[GFXID] = NULL;
	}
}

void CImage_UnloadImages()
{
	for (int i = 0; i < GFX_Max; i++)
		CImage_UnLoadImage( i );
}

void CImage_DrawImageTex( LCDBitmapTable* aTable, int AnimTile, SDL_Rect* Src, SDL_Rect* Dst )
{
	if (!CImage_ImgEnabled)
		return;

	if (aTable == NULL)
		return;

	LCDBitmap* frame = pd->graphics->getTableBitmap( aTable, AnimTile );
	if (frame == NULL)
		return;

	int texw, texh;
	int* rowbytes = NULL;
	int** mask = NULL;
	int** data = NULL;
	pd->graphics->getBitmapData( frame, &texw, &texh, rowbytes, mask, data );

	if ((Src == NULL) && (Dst == NULL))
	{
		if ((ScreenWidth == texw) && (ScreenHeight == texh))
			pd->graphics->drawBitmap( frame, 0, 0, kBitmapUnflipped );
		else
			pd->graphics->drawScaledBitmap( frame, 0, 0, (float)ScreenWidth / texw, (float)ScreenHeight / texh );
	}
	else if ((Src == NULL) && (Dst != NULL))
	{
		if ((Dst->w == texw) && (Dst->h == texh))
			pd->graphics->drawBitmap( frame, Dst->x, Dst->y, kBitmapUnflipped );
		else
			pd->graphics->drawScaledBitmap( frame, Dst->x, Dst->y, (float)Dst->w / texw, (float)Dst->h / texh );
	}
	else if ((Src != NULL) && (Dst != NULL))
	{
		// upstream only ever calls this with Src==Dst (both describing the
		// SAME rect - "copy this on-screen region back to itself", see
		// CGamePang.c's own header comment for the one real call site and
		// why this port skips it) - a straight passthrough draw at Dst
		// covers that case exactly.
		if ((Dst->w == texw) && (Dst->h == texh))
			pd->graphics->drawBitmap( frame, Dst->x, Dst->y, kBitmapUnflipped );
		else
			pd->graphics->drawScaledBitmap( frame, Dst->x, Dst->y, (float)Dst->w / texw, (float)Dst->h / texh );
	}
}

void CImage_DrawImage( int GFXID, int AnimTile, SDL_Rect* Src, SDL_Rect* Dst )
{
	if ((GFXID < 0) || (GFXID >= GFX_Max))
		return;
	if (CImage_Images[GFXID] == NULL)
		return;

	CImage_DrawImageTex( CImage_Images[GFXID]->Table, AnimTile, Src, Dst );
}

void CImage_DrawImageFuzeTex( LCDBitmapTable* Table, int AnimTile, bool CenterImagePos, SDL_Point* Pos, float Angle, Vec2F* Scale, int TintR, int TintG, int TintB, int Alpha )
{
	if (!CImage_ImgEnabled)
		return;
	if (Table == NULL)
		return;

	LCDBitmap* frame = pd->graphics->getTableBitmap( Table, AnimTile );
	if (frame == NULL)
		return;

	int cellw, cellh;
	int* rowbytes = NULL;
	int** mask = NULL;
	int** data = NULL;
	pd->graphics->getBitmapData( frame, &cellw, &cellh, rowbytes, mask, data );

	float dstW = cellw * fabs( Scale->x );
	float dstH = cellh * fabs( Scale->y );

	int drawX, drawY;
	if (CenterImagePos)
	{
		drawX = (int)( Pos->x - (dstW / 2) );
		drawY = (int)( Pos->y - (dstH / 2) );
	}
	else
	{
		drawX = Pos->x;
		drawY = Pos->y;
	}

	bool needRotation = (fabs( Angle ) >= epsilion);
	bool needScale = (fabs( fabs( Scale->x ) - 1.0 ) >= epsilion) || (fabs( fabs( Scale->y ) - 1.0 ) >= epsilion);

	if (needRotation)
	{
		// drawRotatedBitmap rotates/scales around a center point given as a
		// 0..1 fraction of the bitmap - matches CenterImagePos math above
		// (drawX/drawY already account for centering, so we hand it the
		// same top-left position and ask it to rotate around its own
		// middle, at the requested scale directly - real hardware GPU scale,
		// see CImage.h's own header comment for why no pre-scaled bitmap
		// cache is needed here).
		pd->graphics->drawRotatedBitmap( frame, (int)( drawX + dstW / 2 ), (int)( drawY + dstH / 2 ), Angle, 0.5, 0.5, Scale->x, Scale->y );
	}
	else if (needScale)
	{
		pd->graphics->drawScaledBitmap( frame, drawX, drawY, Scale->x, Scale->y );
	}
	else
	{
		LCDBitmapFlip flip = kBitmapUnflipped;
		if ((Scale->x < 0) && (Scale->y < 0))
			flip = kBitmapFlippedXY;
		else if (Scale->x < 0)
			flip = kBitmapFlippedX;
		else if (Scale->y < 0)
			flip = kBitmapFlippedY;
		pd->graphics->drawBitmap( frame, drawX, drawY, flip );
	}
}

void CImage_DrawImageFuzeSrcRectTintFloat( int GFXID, int AnimTile, bool CenterImagePos, SDL_Point* Pos, float Angle, Vec2F* Scale, float TintR, float TintG, float TintB, float Alpha )
{
	if ((GFXID < 0) || (GFXID >= GFX_Max))
		return;
	if (CImage_Images[GFXID] == NULL)
		return;
	CImage_DrawImageFuzeTex( CImage_Images[GFXID]->Table, AnimTile, CenterImagePos, Pos, Angle, Scale, (int)floor( 255.0 * TintR ), (int)floor( 255.0 * TintG ), (int)floor( 255.0 * TintB ), (int)floor( 255.0 * Alpha ) );
}

void CImage_DrawImageFuzeSrcRectTintFloatTex( LCDBitmapTable* Table, int AnimTile, bool CenterImagePos, SDL_Point* Pos, float Angle, Vec2F* Scale, float TintR, float TintG, float TintB, float Alpha )
{
	if (Table == NULL)
		return;
	CImage_DrawImageFuzeTex( Table, AnimTile, CenterImagePos, Pos, Angle, Scale, (int)floor( 255.0 * TintR ), (int)floor( 255.0 * TintG ), (int)floor( 255.0 * TintB ), (int)floor( 255.0 * Alpha ) );
}

void CImage_DrawImageFuzeTintFloat( int GFXID, int AnimTile, bool CenterImagePos, SDL_Point* Pos, float Angle, Vec2F* Scale, float TintR, float TintG, float TintB, float Alpha )
{
	if ((GFXID < 0) || (GFXID >= GFX_Max))
		return;
	if (CImage_Images[GFXID] == NULL)
		return;
	CImage_DrawImageFuzeTex( CImage_Images[GFXID]->Table, AnimTile, CenterImagePos, Pos, Angle, Scale, (int)floor( 255.0 * TintR ), (int)floor( 255.0 * TintG ), (int)floor( 255.0 * TintB ), (int)floor( 255.0 * Alpha ) );
}

void CImage_DrawImageFuzeTintFloatTex( LCDBitmapTable* Table, int AnimTile, bool CenterImagePos, SDL_Point* Pos, float Angle, Vec2F* Scale, float TintR, float TintG, float TintB, float Alpha )
{
	if (Table == NULL)
		return;
	CImage_DrawImageFuzeTex( Table, AnimTile, CenterImagePos, Pos, Angle, Scale, (int)floor( 255.0 * TintR ), (int)floor( 255.0 * TintG ), (int)floor( 255.0 * TintB ), (int)floor( 255.0 * Alpha ) );
}

void CImage_DrawImageFuze( int GFXID, int AnimTile, bool CenterImagePos, SDL_Point* Pos, float Angle, Vec2F* Scale, int TintR, int TintG, int TintB, int Alpha )
{
	if ((GFXID < 0) || (GFXID >= GFX_Max))
		return;
	if (CImage_Images[GFXID] == NULL)
		return;
	CImage_DrawImageFuzeTex( CImage_Images[GFXID]->Table, AnimTile, CenterImagePos, Pos, Angle, Scale, TintR, TintG, TintB, Alpha );
}

void CImage_ImageSizeTex( LCDBitmapTable* Table, SDL_Point* out )
{
	out->x = -1;
	out->y = -1;
	if (!CImage_ImgEnabled)
		return;
	if (Table == NULL)
		return;

	LCDBitmap* frame = pd->graphics->getTableBitmap( Table, 0 );
	if (frame == NULL)
		return;
	int* rowbytes = NULL;
	int** mask = NULL;
	int** data = NULL;
	pd->graphics->getBitmapData( frame, &out->x, &out->y, rowbytes, mask, data );
}

void CImage_ImageSize( int GFXID, SDL_Point* out )
{
	out->x = -1;
	out->y = -1;
	if ((GFXID < 0) || (GFXID >= GFX_Max))
		return;
	if (CImage_Images[GFXID] == NULL)
		return;

	CImage_ImageSizeTex( CImage_Images[GFXID]->Table, out );
}

int CImage_ImageSlotsUsed()
{
	int c = 0;
	for (int i = 0; i < GFX_Max; i++)
		if (CImage_Images[i] != NULL)
			c++;
	return c;
}

int CImage_ImageSlotsMax()
{
	return GFX_Max;
}

LCDBitmapTable* CImage_GetImage( int GFXID )
{
	if ((GFXID < 0) || (GFXID >= GFX_Max))
		return NULL;
	if (CImage_Images[GFXID] == NULL)
		return NULL;
	return CImage_Images[GFXID]->Table;
}
