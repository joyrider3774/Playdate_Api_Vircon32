/* *****************************************************************************
*  games/retrotime/src/CSprites.c                                             *
*  --------------------------------------------------------------------------- *
*  Rewritten port of the original CSprites.c. The one real architectural       *
*  change is `CSprites_DrawSprite`: upstream built a pixel `SrcRect` from      *
*  `animTile`/`tilesX`/`tileSizeX` and cropped it out of a full-size bitmap    *
*  via `DrawBitmapSrcRec` (broken on this shim for ROM-texture bitmaps - see   *
*  CImage.h's own header comment). This version just hands `Spr->animTile`     *
*  straight through to `CImage_DrawImageFuzeSrcRectTintFloatTex` as a FRAME    *
*  INDEX into the sprite's registered `LCDBitmapTable` - `tilesX`/`tileSizeX`   *
*  are computed once in `CSprites_SetSpriteImageTiles` exactly like upstream   *
*  (kept for structural fidelity / collision-box defaults) but no longer feed  *
*  into any pixel-cropping math.                                              *
*                                                                              *
*  `CSprites_UpdateImage`/`prevxscale`/`prevyscale`/the whole "duplicate the   *
*  bitmap pre-scaled" dance are gone entirely - Vircon32's GPU scales/rotates  *
*  any region for free at draw time (`drawScaledBitmap`/`drawRotatedBitmap`),   *
*  so `CSprites_SetSpriteScale` is now just two field writes, matching the     *
*  real, already-shipped `retrotime_vircon32` sibling's own design exactly.    *
*                                                                              *
*  `r`/`g`/`b`/`a` tint fields are kept (structural fidelity - every game      *
*  still calls `CSprites_SetSpriteColour`) but have no visual effect, same as   *
*  real Playdate hardware itself - see CImage.h's own header comment.         *
***************************************************************************** */

#define SPR_Max 400

CSprite*[SPR_Max] CSprites_Sprites;
bool CSprites_ForceShowCollisionShape;
bool CSprites_needSpriteSorting;

void CSprites_Init()
{
	CSprites_ForceShowCollisionShape = false;
	CSprites_needSpriteSorting = false;
	for (int i = 0; i < SPR_Max; i++)
		CSprites_Sprites[i] = NULL;
}

void CSprites_DeInit()
{
	for (int i = 0; i < SPR_Max; i++)
		CSprites_RemoveSprite( CSprites_Sprites[i] );
}

void CSprites_SetForceShowCollisionShape( bool val )
{
	CSprites_ForceShowCollisionShape = val;
}

CSprite* CSprites_CreateSprite()
{
	for (int i = 0; i < SPR_Max; i++)
	{
		if (CSprites_Sprites[i] == NULL)
		{
			CSprite* Spr = malloc( sizeof( CSprite ) );
			Spr->index = i;
			Spr->animInc = 0;
			Spr->animTimer = 0;
			Spr->rotation = 0;
			Spr->imageID = NULL;
			Spr->sxscale = 1;
			Spr->syscale = 1;
			Spr->xscale_speed = 0;
			Spr->yscale_speed = 0;
			Spr->xspeed = 0;
			Spr->yspeed = 0;
			Spr->tileSizeX = 0;
			Spr->tileSizeY = 0;
			Spr->animStartTile = 0;
			Spr->animEndTile = 0;
			Spr->animSpeed = 0;
			Spr->animTile = 0;
			Spr->collisionShape = SHAPE_BOX;
			Spr->collisionAngle = 0;
			Spr->collisionWidth = 0;
			Spr->collisionHeight = 0;
			Spr->collisionxoffset = 0;
			Spr->collisionyoffset = 0;
			Spr->depth = 0;
			Spr->show = true;
			Spr->r = 1.0;
			Spr->g = 1.0;
			Spr->b = 1.0;
			Spr->a = 1.0;
			Spr->tilesX = 1;
			Spr->tilesY = 1;
			Spr->rotation_speed = 0.0;
			Spr->Img = NULL;
			Spr->x = 0.0;
			Spr->y = 0.0;
			Spr->show_collision_shape = false;
			CSprites_Sprites[i] = Spr;
			return Spr;
		}
	}
	return NULL;
}

void CSprites_RemoveSprite( CSprite* Spr )
{
	if (Spr == NULL)
		return;
	if ((Spr->index < 0) || (Spr->index >= SPR_Max))
		return;

	CSprites_Sprites[Spr->index] = NULL;
	free( Spr );
}

void CSprites_UpdateSprites()
{
	CSprites_SortSprites();
	for (int i = 0; i < SPR_Max; i++)
	{
		if (CSprites_Sprites[i] == NULL)
			continue;

		if (CSprites_Sprites[i]->animSpeed != 0)
		{
			if (pd->system->getCurrentTimeMilliseconds() > CSprites_Sprites[i]->animTimer)
			{
				CSprites_Sprites[i]->animTile += CSprites_Sprites[i]->animInc;
				if (CSprites_Sprites[i]->animInc > 0)
				{
					if (CSprites_Sprites[i]->animTile > CSprites_Sprites[i]->animEndTile)
						CSprites_Sprites[i]->animTile = CSprites_Sprites[i]->animStartTile;
				}
				else if (CSprites_Sprites[i]->animInc < 0)
				{
					if (CSprites_Sprites[i]->animTile < CSprites_Sprites[i]->animEndTile)
						CSprites_Sprites[i]->animTile = CSprites_Sprites[i]->animStartTile;
				}
				CSprites_Sprites[i]->animTimer = pd->system->getCurrentTimeMilliseconds() + (int)floor( 1000 / CSprites_Sprites[i]->animSpeed );
			}
		}

		CSprites_Sprites[i]->x += CSprites_Sprites[i]->xspeed;
		CSprites_Sprites[i]->y += CSprites_Sprites[i]->yspeed;
		CSprites_Sprites[i]->sxscale += CSprites_Sprites[i]->xscale_speed;
		CSprites_Sprites[i]->syscale += CSprites_Sprites[i]->yscale_speed;
		CSprites_Sprites[i]->rotation += CSprites_Sprites[i]->rotation_speed;
		CSprites_Sprites[i]->collisionAngle += CSprites_Sprites[i]->rotation_speed;
		CSprites_Sprites[i]->collisionWidth += CSprites_Sprites[i]->xscale_speed;
		CSprites_Sprites[i]->collisionHeight += CSprites_Sprites[i]->yscale_speed;
	}
}

void CSprites_swap( int ai, int bi )
{
	CSprite* t = CSprites_Sprites[ai];
	CSprites_Sprites[ai] = CSprites_Sprites[bi];
	if (CSprites_Sprites[ai])
		CSprites_Sprites[ai]->index = ai;
	CSprites_Sprites[bi] = t;
	if (CSprites_Sprites[bi])
		CSprites_Sprites[bi]->index = bi;
}

int CSprites_partition( int low, int high )
{
	int pivot = INT_MAX;
	if (CSprites_Sprites[high] != NULL)
		pivot = CSprites_Sprites[high]->depth;

	int i = low - 1;
	for (int j = low; j < high; j++)
	{
		int d = INT_MAX;
		if (CSprites_Sprites[j] != NULL)
			d = CSprites_Sprites[j]->depth;
		if (d < pivot)
		{
			i++;
			CSprites_swap( i, j );
		}
	}
	CSprites_swap( i + 1, high );
	return i + 1;
}

void CSprites_quickSort( int low, int high )
{
	if (low < high)
	{
		int pidx = CSprites_partition( low, high );
		CSprites_quickSort( low, pidx - 1 );
		CSprites_quickSort( pidx + 1, high );
	}
}

void CSprites_SortSprites()
{
	if (CSprites_needSpriteSorting)
	{
		CSprites_quickSort( 0, SPR_Max - 1 );
		CSprites_needSpriteSorting = false;
	}
}

void CSprites_DrawSprite( CSprite* Spr )
{
	if (Spr == NULL)
		return;

	CSprites_SortSprites();

	if (Spr->show && (*Spr->imageID > -1) && (Spr->Img != NULL) && (*Spr->imageID < CImage_ImageSlotsMax()))
	{
		SDL_Point pos = { (int)Spr->x, (int)Spr->y };
		Vec2F scale = { Spr->sxscale, Spr->syscale };

		CImage_DrawImageFuzeSrcRectTintFloatTex( Spr->Img, Spr->animTile, true, &pos, Spr->rotation, &scale, Spr->r, Spr->g, Spr->b, Spr->a );

		if (Spr->show_collision_shape || CSprites_ForceShowCollisionShape)
		{
			if (Spr->collisionShape == SHAPE_BOX)
			{
				int rx = (int)( Spr->x + Spr->collisionxoffset - (Spr->collisionWidth * fabs( Spr->sxscale ) / 2) );
				int ry = (int)( Spr->y + Spr->collisionyoffset - (Spr->collisionHeight * fabs( Spr->syscale ) / 2) );
				int rw = (int)( Spr->collisionWidth * fabs( Spr->sxscale ) );
				int rh = (int)( Spr->collisionHeight * fabs( Spr->syscale ) );
				pd->graphics->drawRect( rx, ry, rw, rh, kColorXOR );
			}
			else if (Spr->collisionShape == SHAPE_CIRCLE)
			{
				if ((Spr->collisionWidth == Spr->collisionHeight) && (Spr->sxscale == Spr->syscale))
				{
					int rx = (int)( Spr->x + Spr->collisionxoffset - (Spr->collisionWidth * fabs( Spr->sxscale ) / 2) );
					int ry = (int)( Spr->y + Spr->collisionyoffset - (Spr->collisionHeight * fabs( Spr->syscale ) / 2) );
					int rw = (int)( Spr->collisionWidth * fabs( Spr->sxscale ) );
					pd->graphics->drawEllipse( rx, ry, rw, rw, 1, 0, 360, kColorXOR );
				}
			}
		}
	}
}

void CSprites_DrawSprites()
{
	for (int i = 0; i < SPR_Max; i++)
		if (CSprites_Sprites[i] != NULL)
			CSprites_DrawSprite( CSprites_Sprites[i] );
}

void CSprites_SetSpriteRotationSpeed( CSprite* Spr, float rotationSpeed )
{
	Spr->rotation_speed = rotationSpeed;
}

void CSprites_SetSpriteColour( CSprite* Spr, float red, float green, float blue, float alpha )
{
	Spr->r = red;
	Spr->g = green;
	Spr->b = blue;
	Spr->a = alpha;
}

void CSprites_SetSpriteVisibility( CSprite* Spr, bool visibility )
{
	Spr->show = visibility;
}

void CSprites_GetSpriteLocation( Vec2F* out, CSprite* Spr )
{
	out->x = Spr->x;
	out->y = Spr->y;
}

void CSprites_SetSpriteImage( CSprite* Spr, int* AImageID )
{
	CSprites_SetSpriteImageTiles( Spr, AImageID, 1, 1 );
}

void CSprites_SetSpriteImageTiles( CSprite* Spr, int* AImageID, int TilesX, int TilesY )
{
	Spr->imageID = AImageID;
	Spr->Img = CImage_GetImage( *AImageID );
	SDL_Point Tz;
	CImage_ImageSize( *AImageID, &Tz );

	// Tz already IS the per-frame (cell) size on this port (see CImage.h's
	// own header comment) - upstream divided the FULL image size by
	// TilesX/TilesY here; this shim's registered LCDBitmapTable already
	// stores frames pre-cut to that same cell size, so TilesX/TilesY are
	// kept only for structural fidelity, not used for this division anymore.
	Spr->tileSizeX = Tz.x;
	Spr->tileSizeY = Tz.y;
	Spr->tilesX = TilesX;
	Spr->tilesY = TilesY;
	if ((Spr->collisionHeight == 0) && (Spr->collisionWidth == 0))
	{
		Spr->collisionHeight = (float)Spr->tileSizeY;
		Spr->collisionWidth = (float)Spr->tileSizeX;
	}
}

void CSprites_SetSpriteScale( CSprite* Spr, Vec2F* AScale )
{
	Spr->sxscale = AScale->x;
	Spr->syscale = AScale->y;
}

void CSprites_SetSpriteRotation( CSprite* Spr, float AAngle )
{
	float diffAngle = AAngle - Spr->rotation;
	Spr->collisionAngle += diffAngle;
	Spr->rotation = AAngle;
}

void CSprites_SetSpriteAnimation( CSprite* Spr, int StartTile, int EndTile, int animSpeed )
{
	Spr->animStartTile = StartTile;
	Spr->animEndTile = EndTile;
	Spr->animSpeed = animSpeed;
	Spr->animTile = StartTile;
	if (animSpeed != 0)
	{
		Spr->animTimer = pd->system->getCurrentTimeMilliseconds() + (int)floor( 1000 / animSpeed );

		if (EndTile < StartTile)
			Spr->animInc = -1;
		else if (EndTile > StartTile)
			Spr->animInc = 1;
		else
			Spr->animInc = 0;
	}
}

void CSprites_SetSpriteCollisionShape( CSprite* Spr, int shape, float width, float height, float rotation, float xoffset, float yoffset )
{
	Spr->collisionShape = shape;
	Spr->collisionWidth = width;
	Spr->collisionHeight = height;
	Spr->collisionAngle = rotation;
	Spr->collisionxoffset = xoffset;
	Spr->collisionyoffset = yoffset;
}

void CSprites_SetSpriteLocation( CSprite* Spr, Vec2F* pos )
{
	Spr->x = pos->x;
	Spr->y = pos->y;
}

void CSprites_SetSpriteDepth( CSprite* Spr, int depth )
{
	Spr->depth = depth;
	CSprites_needSpriteSorting = true;
}

int CSprites_GetSpriteAnimFrameCount( CSprite* Spr )
{
	int hi = Spr->animEndTile;
	if (Spr->animStartTile > hi)
		hi = Spr->animStartTile;
	int lo = Spr->animEndTile;
	if (Spr->animStartTile < lo)
		lo = Spr->animStartTile;
	return hi - lo + 1;
}

int CSprites_GetSpriteAnimFrame( CSprite* Spr )
{
	if (Spr->animEndTile < Spr->animStartTile)
		return Spr->animTile - Spr->animEndTile;
	return Spr->animTile - Spr->animStartTile;
}

void CSprites_TileSize( SDL_Point* out, CSprite* Spr )
{
	out->x = Spr->tileSizeX;
	out->y = Spr->tileSizeY;
}

bool CSprites_DetectRectCircleCollsion( CSprite* SprRect, CSprite* SprCircle )
{
	Vec2F center = { SprCircle->x + SprCircle->collisionxoffset / 2.0, SprCircle->y + SprCircle->collisionyoffset / 2.0 };
	Vec2F aabb_half_extents = { fabs( SprRect->collisionWidth ) * fabs( SprRect->sxscale ) / 2.0, fabs( SprRect->collisionHeight ) * fabs( SprRect->syscale ) / 2.0 };
	Vec2F aabb_center = { SprRect->x + SprRect->collisionxoffset / 2.0, SprRect->y + SprRect->collisionyoffset / 2.0 };

	Vec2F difference;
	difference.x = center.x - aabb_center.x;
	difference.y = center.y - aabb_center.y;
	Vec2F neg_half_extends;
	neg_half_extends.x = -aabb_half_extents.x;
	neg_half_extends.y = -aabb_half_extents.y;
	Vec2F clamped;
	clampVec2F( &difference, &neg_half_extends, &aabb_half_extents, &clamped );
	Vec2F closest;
	closest.x = aabb_center.x + clamped.x;
	closest.y = aabb_center.y + clamped.y;
	difference.x = closest.x - center.x;
	difference.y = closest.y - center.y;

	return length( &difference ) < (fabs( SprCircle->collisionWidth ) * fabs( SprCircle->sxscale ) / 2.0);
}

bool CSprites_DetectRectRectCollsion( CSprite* Spr, CSprite* SprOther )
{
	float widthA = fabs( Spr->collisionWidth ) * fabs( Spr->sxscale );
	float heightA = fabs( Spr->collisionHeight ) * fabs( Spr->syscale );
	float minAx = Spr->x + Spr->collisionxoffset - (fabs( Spr->collisionWidth ) * fabs( Spr->sxscale ) / 2);
	float minAy = Spr->y + Spr->collisionyoffset - (fabs( Spr->collisionHeight ) * fabs( Spr->syscale ) / 2);

	float widthB = fabs( SprOther->collisionWidth ) * fabs( SprOther->sxscale );
	float heightB = fabs( SprOther->collisionHeight ) * fabs( SprOther->syscale );
	float minBx = SprOther->x + SprOther->collisionxoffset - (fabs( SprOther->collisionWidth ) * fabs( SprOther->sxscale ) / 2);
	float minBy = SprOther->y + SprOther->collisionyoffset - (fabs( SprOther->collisionHeight ) * fabs( SprOther->syscale ) / 2);

	bool xOverlap = ((minAx >= minBx) && (minAx <= minBx + widthB)) || ((minBx >= minAx) && (minBx <= minAx + widthA));
	bool yOverlap = ((minAy >= minBy) && (minAy <= minBy + heightB)) || ((minBy >= minAy) && (minBy <= minAy + heightA));

	return xOverlap && yOverlap;
}

bool CSprites_DetectSpriteCollision( CSprite* Spr, CSprite* SprOther )
{
	if ((Spr == NULL) || (SprOther == NULL))
		return false;

	if (Spr->collisionShape == SHAPE_BOX)
	{
		if (SprOther->collisionShape == SHAPE_BOX)
			return CSprites_DetectRectRectCollsion( Spr, SprOther );
		if (SprOther->collisionShape == SHAPE_CIRCLE)
		{
			if ((SprOther->collisionWidth == SprOther->collisionHeight) && (SprOther->sxscale == SprOther->syscale))
				return CSprites_DetectRectCircleCollsion( Spr, SprOther );
			return false;
		}
		return false;
	}
	if (Spr->collisionShape == SHAPE_CIRCLE)
	{
		if (SprOther->collisionShape == SHAPE_BOX)
		{
			if ((Spr->collisionWidth == Spr->collisionHeight) && (Spr->sxscale == Spr->syscale))
				return CSprites_DetectRectCircleCollsion( SprOther, Spr );
			return false;
		}
		return false;
	}
	return false;
}

int CSprites_SpriteSlotsUsed()
{
	int c = 0;
	for (int i = 0; i < SPR_Max; i++)
		if (CSprites_Sprites[i] != NULL)
			c++;
	return c;
}

int CSprites_SpriteSlotsMax()
{
	return SPR_Max;
}
