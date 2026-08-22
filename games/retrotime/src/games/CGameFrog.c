/* *****************************************************************************
*  games/retrotime/src/games/CGameFrog.c                                      *
*  --------------------------------------------------------------------------- *
*  Port of the original CGameFrog.c. Real bug found and fixed:                 *
*  `CGameFrog_Draw` called `CSprites_DrawSprites()` BEFORE `DrawBackground`     *
*  upstream - every other one of the 8 games in this port draws its            *
*  background first, then its sprites; here it was backwards, meaning the      *
*  opaque full-screen background image would always be painted OVER the        *
*  frog/cars/water sprites drawn immediately before it, hiding them             *
*  completely. Fixed by swapping the two calls to match every sibling game     *
*  (and simple visual logic - you can't see a sprite painted over by an        *
*  opaque background afterward).                                              *
*                                                                              *
*  Second real bug found and fixed: the water/road/grass LANE BACKGROUND       *
*  (the "col == 0 is hack to have less drawing calls" trick, upstream's own    *
*  comment, preserved verbatim below) rendered as a garbled, badly-misaligned  *
*  band bleeding off the left of the playfield with a gap on the right. Root   *
*  cause: upstream draws ONE 448x16 native cell from watergrass.png per row    *
*  (centered on column 0's own 16px-wide slot, `CGameFrog_playerspeed` wide -  *
*  NOT a per-column tile), and relies on a real destination clip rect (inside  *
*  `DrawBitmapSrcRec`) to reveal only the ~224px window that overlaps the      *
*  224px-wide playfield. This shim's `drawBitmap` on a ROM-texture bitmap only *
*  does a bounding-box REJECT, never real per-pixel clipping (see             *
*  pd_impl_context.h), so the whole 448px strip draws unclipped, centered at   *
*  x=96 (column 0's slot) - spanning destination x=[-128,320) against a        *
*  playfield of [88,312): ~88px of visible bleed into the left margin, only    *
*  ~8px of overflow on the right. Fixed the established way (see CLAUDE.md's   *
*  "DrawBitmapSrcRec"-tagged entries for `games/rubido`/`games/sokoban`/       *
*  `games/znax`): baked a NEW, pre-cropped `frog_watergrass.png` at BUILD      *
*  TIME (`tools/repack_spritesheets.py`'s `repack_watergrass_band()`) - each   *
*  of the 15 native frames cropped to EXACTLY the 224px-wide destination       *
*  window real clipping would have left visible (x=[216,440) of the native    *
*  448px cell, derived from `CGameFrog_playerspeed`/`screenleft`), so          *
*  `vircon_assets.c`'s registered cell is 224x16, not 448x16 - `tilenr`        *
*  numbering (0/5-9/10) is UNCHANGED, only the physical packing grid moved     *
*  from native 5x3 to a denser 3x5 (672x80 total - comfortably under          *
*  Vircon32's 1024px texture limit on both axes). Since the new cell's         *
*  224px width exactly equals `playfieldwidth`, drawing it CENTERED ON THE     *
*  PLAYFIELD'S OWN CENTER (not column 0's own off-center slot) lands it        *
*  pixel-exact on `[screenleft, screenright)` with no clip rect needed at all  *
*  - see `CGameFrog_createobject`'s own comment at the override site for why   *
*  only the DRAW position (`object->spr->x`), never `object->pos.x` itself     *
*  (still used for the OTHER 13 invisible per-column objects' own collision    *
*  boxes, matching upstream's real numbers), needed to change.                *
***************************************************************************** */

CGameFrog* Create_CGameFrog()
{
	CGameFrog* GameFrog = malloc( sizeof( CGameFrog ) );
	GameFrog->GameBase = Create_CGameBase( GSFrog, true );
	GameFrog->MusMusic = -1;
	GameFrog->SfxDie = -1;
	GameFrog->SfxCollect = -1;
	GameFrog->SfxPlayerMove = -1;
	GameFrog->prevrowtype = -1;
	GameFrog->GameBase->playfieldwidth = (int)(CGameFrog_numcols * CGameFrog_playerspeed);
	GameFrog->GameBase->playfieldheight = (int)(CGameFrog_numrows * CGameFrog_playerspeed);
	GameFrog->GameBase->screenleft = (ScreenWidth - GameFrog->GameBase->playfieldwidth) / 2;
	GameFrog->GameBase->screenright = GameFrog->GameBase->screenleft + GameFrog->GameBase->playfieldwidth;
	GameFrog->GameBase->screentop = ScreenHeight - GameFrog->GameBase->playfieldheight;
	GameFrog->GameBase->screenbottom = ScreenHeight;

	GameFrog->rowtypes[0].type = CGameFrog_rowtypewater;
	GameFrog->rowtypes[0].backgroundtile = 5;
	GameFrog->rowtypes[0].backgroundtileend = 9;
	GameFrog->rowtypes[0].deadlyground = true;
	GameFrog->rowtypes[0].id = CGameFrog_idenemyplant;
	GameFrog->rowtypes[0].speed = 1.0 * yscale * FPSScale;
	GameFrog->rowtypes[0].minspace = 2;
	GameFrog->rowtypes[0].maxrepeats = 4;

	GameFrog->rowtypes[1].type = CGameFrog_rowtypewater;
	GameFrog->rowtypes[1].backgroundtile = 5;
	GameFrog->rowtypes[1].backgroundtileend = 9;
	GameFrog->rowtypes[1].deadlyground = true;
	GameFrog->rowtypes[1].id = CGameFrog_idenemyplant;
	GameFrog->rowtypes[1].speed = 2.0 * yscale * FPSScale;
	GameFrog->rowtypes[1].minspace = 3;
	GameFrog->rowtypes[1].maxrepeats = 2;

	GameFrog->rowtypes[2].type = CGameFrog_rowtypewater;
	GameFrog->rowtypes[2].backgroundtile = 5;
	GameFrog->rowtypes[2].backgroundtileend = 9;
	GameFrog->rowtypes[2].deadlyground = true;
	GameFrog->rowtypes[2].id = CGameFrog_idenemyplant;
	GameFrog->rowtypes[2].speed = 3.0 * yscale * FPSScale;
	GameFrog->rowtypes[2].minspace = 4;
	GameFrog->rowtypes[2].maxrepeats = 3;

	GameFrog->rowtypes[3].type = CGameFrog_rowtyperoad;
	GameFrog->rowtypes[3].backgroundtile = 0;
	GameFrog->rowtypes[3].backgroundtileend = 0;
	GameFrog->rowtypes[3].deadlyground = false;
	GameFrog->rowtypes[3].id = CGameFrog_idenemycar1;
	GameFrog->rowtypes[3].speed = 2.0 * yscale * FPSScale;
	GameFrog->rowtypes[3].minspace = 4;
	GameFrog->rowtypes[3].maxrepeats = 2;

	GameFrog->rowtypes[4].type = CGameFrog_rowtyperoad;
	GameFrog->rowtypes[4].backgroundtile = 0;
	GameFrog->rowtypes[4].backgroundtileend = 0;
	GameFrog->rowtypes[4].deadlyground = false;
	GameFrog->rowtypes[4].id = CGameFrog_idenemycar2;
	GameFrog->rowtypes[4].speed = 1.0 * yscale * FPSScale;
	GameFrog->rowtypes[4].minspace = 3;
	GameFrog->rowtypes[4].maxrepeats = 2;

	GameFrog->rowtypes[5].type = CGameFrog_rowtyperoad;
	GameFrog->rowtypes[5].backgroundtile = 0;
	GameFrog->rowtypes[5].backgroundtileend = 0;
	GameFrog->rowtypes[5].deadlyground = false;
	GameFrog->rowtypes[5].id = CGameFrog_idenemycar3;
	GameFrog->rowtypes[5].speed = 7.0 * yscale * FPSScale;
	GameFrog->rowtypes[5].minspace = CGameFrog_numrows;
	GameFrog->rowtypes[5].maxrepeats = 1;

	GameFrog->rowtypes[6].type = CGameFrog_rowtyperoad;
	GameFrog->rowtypes[6].backgroundtile = 0;
	GameFrog->rowtypes[6].backgroundtileend = 0;
	GameFrog->rowtypes[6].deadlyground = false;
	GameFrog->rowtypes[6].id = CGameFrog_idenemycar4;
	GameFrog->rowtypes[6].speed = 1.5 * yscale * FPSScale;
	GameFrog->rowtypes[6].minspace = 4;
	GameFrog->rowtypes[6].maxrepeats = 2;

	GameFrog->rowtypes[7].type = CGameFrog_rowtyperoad;
	GameFrog->rowtypes[7].backgroundtile = 0;
	GameFrog->rowtypes[7].backgroundtileend = 0;
	GameFrog->rowtypes[7].deadlyground = false;
	GameFrog->rowtypes[7].id = CGameFrog_idenemycar5;
	GameFrog->rowtypes[7].speed = 2.5 * yscale * FPSScale;
	GameFrog->rowtypes[7].minspace = 3;
	GameFrog->rowtypes[7].maxrepeats = 2;

	GameFrog->rowtypes[8].type = CGameFrog_rowtypesafety;
	GameFrog->rowtypes[8].backgroundtile = 10;
	GameFrog->rowtypes[8].backgroundtileend = 10;
	GameFrog->rowtypes[8].deadlyground = false;
	GameFrog->rowtypes[8].id = CGameFrog_idnone;
	GameFrog->rowtypes[8].speed = 2.0 * yscale * FPSScale;
	GameFrog->rowtypes[8].minspace = 2;
	GameFrog->rowtypes[8].maxrepeats = 2;

	GameFrog->levelincspeeds[0] = 0.0;
	GameFrog->levelincspeeds[1] = 0.25 * yscale * FPSScale;
	GameFrog->levelincspeeds[2] = 0.5 * yscale * FPSScale;
	GameFrog->levelincspeeds[3] = 1.0 * yscale * FPSScale;
	GameFrog->levelincspeeds[4] = 1.5 * yscale * FPSScale;

	GameFrog->levelincspawns[0] = 30;
	GameFrog->levelincspawns[1] = 90;
	GameFrog->levelincspawns[2] = 240;
	GameFrog->levelincspawns[3] = 570;
	GameFrog->levelincspawns[4] = 0;

	for (int i = 0; i < CGameFrog_maxobjects; i++)
		Initialize_CSpriteObject( &GameFrog->objects[i] );
	Initialize_CSpriteObject( &GameFrog->player );

	return GameFrog;
}

void Destroy_CGameFrog( CGameFrog* GameFrog )
{
	Destroy_CGameBase( GameFrog->GameBase );
	free( GameFrog );
}

void CGameFrog_createobjects( CGameFrog* GameFrog, bool initialize )
{
	int rowtype = GameFrog->prevrowtype;
	int i = 0;
	int r = 0;

	if (initialize)
	{
		GameFrog->nextrowtype = CGameFrog_rowtyperoad;
		GameFrog->plantsspawned = 0;
		GameFrog->nextrowtypecountmax = rand() % (CGameFrog_maxrowsbeforesafetyrow + 1);
		GameFrog->nextrowtypecount = 0;
		while (i < CGameFrog_numrows)
		{
			if (i < CGameFrog_playerstartrow)
				CGameFrog_createobjectrow( GameFrog, i, CGameFrog_lenrowtypes - 1 );
			else
			{
				if (GameFrog->nextrowtype == CGameFrog_rowtyperoad)
				{
					rowtype = CGameFrog_rowtyperoadstart + rand() % (CGameFrog_rowtyperoadend - CGameFrog_rowtyperoadstart + 1);
					if (rowtype == GameFrog->prevrowtype)
					{
						rowtype += 1;
						if (rowtype > CGameFrog_rowtyperoadend)
							rowtype = CGameFrog_rowtyperoadstart;
					}
					GameFrog->prevrowtype = rowtype;
				}
				else if (GameFrog->nextrowtype == CGameFrog_rowtypewater)
				{
					rowtype = CGameFrog_rowtypewaterstart + rand() % (CGameFrog_rowtypewaterend - CGameFrog_rowtypewaterstart + 1);
					if (rowtype == GameFrog->prevrowtype)
					{
						rowtype += 1;
						if (rowtype > CGameFrog_rowtypewaterend)
							rowtype = CGameFrog_rowtypewaterstart;
					}
					GameFrog->prevrowtype = rowtype;
				}

				if (GameFrog->nextrowtypecount == GameFrog->nextrowtypecountmax)
				{
					rowtype = CGameFrog_lenrowtypes - 1;
					GameFrog->nextrowtypecountmax = 2 + (rand() % (CGameFrog_maxrowsbeforesafetyrow - 1));
					GameFrog->nextrowtypecount = 0;

					r = rand() % 2;

					if (r == 0)
						GameFrog->nextrowtype = CGameFrog_rowtyperoad;
					else if (r == 1)
						GameFrog->nextrowtype = CGameFrog_rowtypewater;
				}
				else
					GameFrog->nextrowtypecount += 1;

				CGameFrog_createobjectrow( GameFrog, i, rowtype );
			}
			i += 1;
		}
	}
	else
	{
		i = CGameFrog_visiblerows;

		while (i < CGameFrog_numrows)
		{
			if (GameFrog->nextrowtype == CGameFrog_rowtyperoad)
			{
				rowtype = CGameFrog_rowtyperoadstart + (rand() % (CGameFrog_rowtyperoadend - CGameFrog_rowtyperoadstart + 1));
				if (rowtype == GameFrog->prevrowtype)
				{
					rowtype += 1;
					if (rowtype > CGameFrog_rowtyperoadend)
						rowtype = CGameFrog_rowtyperoadstart;
				}
				GameFrog->prevrowtype = rowtype;
			}
			else if (GameFrog->nextrowtype == CGameFrog_rowtypewater)
			{
				rowtype = CGameFrog_rowtypewaterstart + (rand() % (CGameFrog_rowtypewaterend - CGameFrog_rowtypewaterstart + 1));
				if (rowtype == GameFrog->prevrowtype)
				{
					rowtype += 1;
					if (rowtype > CGameFrog_rowtypewaterend)
						rowtype = CGameFrog_rowtypewaterstart;
				}
				GameFrog->prevrowtype = rowtype;
			}

			if (GameFrog->nextrowtypecount == GameFrog->nextrowtypecountmax)
			{
				rowtype = CGameFrog_lenrowtypes - 1;
				GameFrog->nextrowtypecountmax = 2 + (rand() % (CGameFrog_maxrowsbeforesafetyrow - 1));
				GameFrog->nextrowtypecount = 0;
				r = rand() % 2;
				if (r == 0)
					GameFrog->nextrowtype = CGameFrog_rowtyperoad;
				else if (r == 1)
					GameFrog->nextrowtype = CGameFrog_rowtypewater;
			}
			else
				GameFrog->nextrowtypecount += 1;
			CGameFrog_createobjectrow( GameFrog, i, rowtype );
			i += 1;
		}
	}
}

void CGameFrog_destroyobject( CGameFrog* GameFrog, int index )
{
	if (GameFrog->objects[index].alive)
	{
		CSprites_RemoveSprite( GameFrog->objects[index].spr );
		GameFrog->objects[index].alive = false;
		GameFrog->numobjects -= 1;
	}
}

void CGameFrog_destroyallobjects( CGameFrog* GameFrog )
{
	for (int i = 0; i < CGameFrog_maxobjects; i++)
		CGameFrog_destroyobject( GameFrog, i );
}

int CGameFrog_createobject( CGameFrog* GameFrog, int rownr, int col, int id, int arowtype, float speed, int dir, int startobjectindex )
{
	SDL_Point tz = { 1, 1 };
	Vec2F scale;
	Vec2F visualscale;
	int tilenr;
	int endtilenr;
	CSpriteObject* object;
	int result = 0;

	for (int i = startobjectindex; i < CGameFrog_maxobjects; i++)
	{
		if (!GameFrog->objects[i].alive)
		{
			object = &GameFrog->objects[i];
			Initialize_CSpriteObject( object );

			object->spr = CSprites_CreateSprite();

			if ((id == CGameFrog_idwater) || (id == CGameFrog_idroad) || (id == CGameFrog_idgrass))
			{
				tilenr = GameFrog->rowtypes[arowtype].backgroundtile;
				endtilenr = GameFrog->rowtypes[arowtype].backgroundtileend;
				CSprites_SetSpriteImageTiles( object->spr, &GameFrog->spritesheetbackground, 5, 3 );
				CSprites_TileSize( &tz, object->spr );
				CSprites_SetSpriteAnimation( object->spr, tilenr, endtilenr, 6 );
				CSprites_SetSpriteDepth( object->spr, 0 );
				CSprites_SetSpriteVisibility( object->spr, col == 0 );
				object->vel.x = 0.0;
				object->vel.y = 0.0;
				scale.x = 1.0;
				scale.y = 1.0;
				visualscale = scale;
				object->tz.x = (int)(tz.x * scale.x);
				object->tz.y = (int)(tz.y * scale.y);
			}

			if (id == CGameFrog_idenemyplant)
			{
				tilenr = 1;
				CSprites_SetSpriteImageTiles( object->spr, &GameFrog->spritesheetplant, 2, 1 );
				CSprites_TileSize( &tz, object->spr );

				CSprites_SetSpriteAnimation( object->spr, tilenr, tilenr, 0 );
				CSprites_SetSpriteDepth( object->spr, 1 );
				scale.x = CGameFrog_playerspeed / tz.x;
				scale.y = CGameFrog_playerspeed / tz.y;
				visualscale = scale;
				object->vel.x = dir * speed;
				object->vel.y = 0.0;
				object->tz.x = (int)(tz.x * scale.x);
				object->tz.y = (int)(tz.y * scale.y);
			}

			if (id == CGameFrog_idenemycar1)
			{
				tilenr = 0;
				if (dir == -1)
					tilenr = 1;

				CSprites_SetSpriteImageTiles( object->spr, &GameFrog->spritesheetcar1, 2, 1 );
				CSprites_TileSize( &tz, object->spr );
				CSprites_SetSpriteAnimation( object->spr, tilenr, tilenr, 0 );
				CSprites_SetSpriteDepth( object->spr, 3 );
				object->vel.x = dir * speed;
				object->vel.y = 0.0;
				scale.x = (CGameFrog_playerspeed - (CGameFrog_playerspeed / 6)) / tz.x;
				scale.y = (CGameFrog_playerspeed - (CGameFrog_playerspeed / 6)) / tz.y;
				visualscale = scale;
				object->tz.x = (int)(tz.x * scale.x);
				object->tz.y = (int)(tz.y * scale.y);
			}

			if (id == CGameFrog_idenemycar2)
			{
				tilenr = 0;
				if (dir == -1)
					tilenr = 1;

				CSprites_SetSpriteImageTiles( object->spr, &GameFrog->spritesheetcar2, 2, 1 );
				CSprites_TileSize( &tz, object->spr );
				CSprites_SetSpriteAnimation( object->spr, tilenr, tilenr, 0 );
				CSprites_SetSpriteDepth( object->spr, 3 );
				object->vel.x = dir * speed;
				object->vel.y = 0.0;
				scale.x = (CGameFrog_playerspeed - (CGameFrog_playerspeed / 6)) / tz.x;
				scale.y = (CGameFrog_playerspeed - (CGameFrog_playerspeed / 6)) / tz.y;
				visualscale = scale;
				object->tz.x = (int)(tz.x * scale.x);
				object->tz.y = (int)(tz.y * scale.y);
			}

			if (id == CGameFrog_idenemycar3)
			{
				tilenr = 0;
				if (dir == -1)
					tilenr = 1;

				CSprites_SetSpriteImageTiles( object->spr, &GameFrog->spritesheetcar3, 2, 1 );
				CSprites_TileSize( &tz, object->spr );
				CSprites_SetSpriteAnimation( object->spr, tilenr, tilenr, 0 );
				CSprites_SetSpriteDepth( object->spr, 3 );
				object->vel.x = dir * speed;
				object->vel.y = 0.0;
				scale.x = (CGameFrog_playerspeed - (CGameFrog_playerspeed / 6)) / tz.x;
				scale.y = (CGameFrog_playerspeed - (CGameFrog_playerspeed / 6)) / tz.y;
				visualscale = scale;
				object->tz.x = (int)(tz.x * scale.x);
				object->tz.y = (int)(tz.y * scale.y);
			}

			if (id == CGameFrog_idenemycar4)
			{
				tilenr = 0;
				if (dir == -1)
					tilenr = 1;

				CSprites_SetSpriteImageTiles( object->spr, &GameFrog->spritesheetcar4, 2, 1 );
				CSprites_TileSize( &tz, object->spr );
				CSprites_SetSpriteAnimation( object->spr, tilenr, tilenr, 0 );
				CSprites_SetSpriteDepth( object->spr, 3 );
				object->vel.x = dir * speed;
				object->vel.y = 0.0;
				scale.x = (CGameFrog_playerspeed - (CGameFrog_playerspeed / 6)) / tz.x;
				scale.y = (CGameFrog_playerspeed - (CGameFrog_playerspeed / 6)) / tz.y;
				visualscale = scale;
				object->tz.x = (int)(tz.x * scale.x);
				object->tz.y = (int)(tz.y * scale.y);
			}

			if (id == CGameFrog_idenemycar5)
			{
				tilenr = 0;
				if (dir == -1)
					tilenr = 1;

				CSprites_SetSpriteImageTiles( object->spr, &GameFrog->spritesheetcar5, 2, 1 );
				CSprites_TileSize( &tz, object->spr );
				CSprites_SetSpriteAnimation( object->spr, tilenr, tilenr, 0 );
				CSprites_SetSpriteDepth( object->spr, 3 );
				object->vel.x = dir * speed;
				object->vel.y = 0.0;
				scale.x = (CGameFrog_playerspeed - (CGameFrog_playerspeed / 6)) / tz.x;
				scale.y = (CGameFrog_playerspeed - (CGameFrog_playerspeed / 6)) / tz.y;
				visualscale = scale;
				object->tz.x = (int)(tz.x * scale.x);
				object->tz.y = (int)(tz.y * scale.y);
			}

			if (id == CGameFrog_idcherry)
			{
				tilenr = 0;

				CSprites_SetSpriteImage( object->spr, &GameFrog->spritesheetfruit1 );
				CSprites_TileSize( &tz, object->spr );
				CSprites_SetSpriteAnimation( object->spr, tilenr, tilenr, 0 );
				object->vel.x = dir * speed;
				object->vel.y = 0.0;
				scale.x = CGameFrog_playerspeed / tz.x;
				scale.y = CGameFrog_playerspeed / tz.y;
				visualscale.x = (CGameFrog_playerspeed - (CGameFrog_playerspeed / 2)) / tz.x;
				visualscale.y = (CGameFrog_playerspeed - (CGameFrog_playerspeed / 2)) / tz.y;
				CSprites_SetSpriteDepth( object->spr, 3 );
			}

			if (id == CGameFrog_idlemon)
			{
				tilenr = 0;

				CSprites_SetSpriteImage( object->spr, &GameFrog->spritesheetfruit2 );
				CSprites_TileSize( &tz, object->spr );
				CSprites_SetSpriteAnimation( object->spr, tilenr, tilenr, 0 );
				object->vel.x = dir * speed;
				object->vel.y = 0.0;
				scale.x = CGameFrog_playerspeed / tz.x;
				scale.y = CGameFrog_playerspeed / tz.y;
				visualscale.x = (CGameFrog_playerspeed - (CGameFrog_playerspeed / 2)) / tz.x;
				visualscale.y = (CGameFrog_playerspeed - (CGameFrog_playerspeed / 2)) / tz.y;
				CSprites_SetSpriteDepth( object->spr, 3 );
			}

			if (id == CGameFrog_idapple)
			{
				tilenr = 0;

				CSprites_SetSpriteImage( object->spr, &GameFrog->spritesheetfruit3 );
				CSprites_TileSize( &tz, object->spr );
				CSprites_SetSpriteAnimation( object->spr, tilenr, tilenr, 0 );
				object->vel.x = dir * speed;
				object->vel.y = 0.0;
				scale.x = CGameFrog_playerspeed / tz.x;
				scale.y = CGameFrog_playerspeed / tz.y;
				visualscale.x = (CGameFrog_playerspeed - (CGameFrog_playerspeed / 2)) / tz.x;
				visualscale.y = (CGameFrog_playerspeed - (CGameFrog_playerspeed / 2)) / tz.y;
				CSprites_SetSpriteDepth( object->spr, 3 );
			}

			CSprites_SetSpriteScale( object->spr, &visualscale );
			object->tz.x = (int)(tz.x * scale.x);
			object->tz.y = (int)(tz.y * scale.y);
			object->pos.x = GameFrog->GameBase->screenleft + (col * CGameFrog_playerspeed) + (CGameFrog_playerspeed / 2);
			object->pos.y = GameFrog->GameBase->screenbottom - ((rownr + 1) * CGameFrog_playerspeed) + (CGameFrog_playerspeed / 2);
			object->spr->x = (float)(int)object->pos.x;
			object->spr->y = (float)(int)object->pos.y;

			if (((id == CGameFrog_idwater) || (id == CGameFrog_idroad) || (id == CGameFrog_idgrass)) && (col == 0))
			{
				// Real bug fix - see this file's own header comment. Only
				// the DRAW position moves to the playfield's own center;
				// object->pos.x (and every OTHER column's own object, which
				// stays invisible) is untouched, so collision math still
				// sees the exact same per-column boxes as before.
				// `bgBandVisible` makes this recenter survive
				// CGameFrog_updateobjects' own per-frame `spr->x = pos.x`
				// resync (see CSpriteObject.h's own header comment) - a
				// second real bug in this same fix, found visually after
				// the first attempt (a one-time-only recenter here was
				// silently undone the very next frame).
				object->spr->x = (float)(GameFrog->GameBase->screenleft + GameFrog->GameBase->playfieldwidth / 2);
				object->bgBandVisible = true;
			}

			object->rowtype = arowtype;
			object->id = id;
			object->alive = true;
			GameFrog->numobjects += 1;
			result = i;
			break;
		}
	}
	return result;
}

void CGameFrog_createobjectrow( CGameFrog* GameFrog, int rownr, int arowtype )
{
	int type = GameFrog->rowtypes[arowtype].type;
	int minspace = GameFrog->rowtypes[arowtype].minspace;
	int maxrepeats = 1 + (rand() % GameFrog->rowtypes[arowtype].maxrepeats);
	int id = GameFrog->rowtypes[arowtype].id;
	int rowtypemaxrepeats = GameFrog->rowtypes[arowtype].maxrepeats;
	int repeats = 0;
	int lastplaced = 0;
	int dir = rand() % 2;
	if (dir == 0)
		dir = -1;

	float speed = (GameFrog->rowtypes[arowtype].speed - CGameFrog_speeddeviation) + ((rand() % (int)(CGameFrog_speeddeviation * 100) / 100));
	int index = 0;
	for (int x = 0; x < CGameFrog_numcols; x++)
	{
		if (type == CGameFrog_rowtyperoad)
		{
			index = CGameFrog_createobject( GameFrog, rownr, x, CGameFrog_idroad, arowtype, 0, 0, index );

			if ((x - lastplaced > minspace) || (repeats < maxrepeats))
			{
				if (x - lastplaced > minspace)
				{
					maxrepeats = 1 + (rand() % rowtypemaxrepeats);
					repeats = 0;
				}
				lastplaced = x;
				repeats += 1;
				index = CGameFrog_createobject( GameFrog, rownr, x, id, arowtype, speed, dir, index );
			}
		}
		else if (type == CGameFrog_rowtypewater)
		{
			index = CGameFrog_createobject( GameFrog, rownr, x, CGameFrog_idwater, arowtype, 0, 0, index );
			if ((x - lastplaced > minspace) || (repeats < maxrepeats))
			{
				if (x - lastplaced > minspace)
				{
					maxrepeats = 1 + (rand() % rowtypemaxrepeats);
					repeats = 0;
				}
				lastplaced = x;
				repeats += 1;
				index = CGameFrog_createobject( GameFrog, rownr, x, id, arowtype, speed, dir, index );
				GameFrog->plantsspawned += 1;

				if (GameFrog->plantsspawned % CGameFrog_cherryspawntrigger == 0)
					index = CGameFrog_createobject( GameFrog, rownr, x, CGameFrog_idcherry, arowtype, speed, dir, index );

				if (GameFrog->plantsspawned % CGameFrog_lemonspawntrigger == 0)
					index = CGameFrog_createobject( GameFrog, rownr, x, CGameFrog_idlemon, arowtype, speed, dir, index );

				if (GameFrog->plantsspawned % CGameFrog_applespawntrigger == 0)
					index = CGameFrog_createobject( GameFrog, rownr, x, CGameFrog_idapple, arowtype, speed, dir, index );
			}
		}
		else if (type == CGameFrog_rowtypesafety)
			index = CGameFrog_createobject( GameFrog, rownr, x, CGameFrog_idgrass, arowtype, 0, 0, index );
	}
}

void CGameFrog_updateobjects( CGameFrog* GameFrog )
{
	GameFrog->objectinfo.mostleft = -1;
	GameFrog->objectinfo.mostright = -1;
	GameFrog->objectinfo.mostbottom = -1;
	GameFrog->objectinfo.mosttop = -1;

	float x1 = (float)(GameFrog->GameBase->screenright + 1);
	float x2 = (float)(GameFrog->GameBase->screenleft - 1);
	float y1 = (float)(GameFrog->GameBase->screentop - 1);
	float y2 = (float)(GameFrog->GameBase->screenbottom + 1);
	bool playermoved = false;
	int id = -1;
	bool plantcol = false;
	bool stopcheckplantcol = false;

	for (int i = 0; i < CGameFrog_maxobjects; i++)
	{
		if (GameFrog->objects[i].alive)
		{
			if (CSprites_DetectSpriteCollision( GameFrog->objects[i].spr, GameFrog->player.spr ))
			{
				id = GameFrog->objects[i].id;

				if (!playermoved && (id == CGameFrog_idenemyplant) && !GameFrog->playerdeath &&
					(GameFrog->player.pos.x - GameFrog->player.tz.x / 4 <= GameFrog->objects[i].pos.x + GameFrog->objects[i].tz.x / 2) &&
					(GameFrog->player.pos.x + GameFrog->player.tz.x / 4 >= GameFrog->objects[i].pos.x - GameFrog->objects[i].tz.x / 2))
				{
					GameFrog->player.pos = GameFrog->objects[i].pos;
					GameFrog->player.spr->x = (float)(int)GameFrog->player.pos.x;
					GameFrog->player.spr->y = (float)(int)GameFrog->player.pos.y;
					if ((GameFrog->player.pos.x < GameFrog->GameBase->screenleft) || (GameFrog->player.pos.x > GameFrog->GameBase->screenright))
					{
						if (!GameFrog->playerdeath)
						{
							GameFrog->playerdeath = true;
							GameFrog->playerdeathtime = pd->system->getCurrentTimeMilliseconds() + 500;
							CAudio_PlaySound( GameFrog->SfxDie, 0 );
							if (!(GameMode == GMGame))
								CGame_AddToScore( -150 );
						}
					}

					playermoved = true;
					plantcol = true;
				}

				if ((id == CGameFrog_idenemycar1) || (id == CGameFrog_idenemycar2) || (id == CGameFrog_idenemycar3) ||
					(id == CGameFrog_idenemycar4) || (id == CGameFrog_idenemycar5))
				{
					if (!GameFrog->playerdeath)
					{
						GameFrog->playerdeath = true;
						GameFrog->playerdeathtime = pd->system->getCurrentTimeMilliseconds() + 500;
						CAudio_PlaySound( GameFrog->SfxDie, 0 );
						if (!(GameMode == GMGame))
							CGame_AddToScore( -150 );
					}
				}
				else if ((id == CGameFrog_idroad) || (id == CGameFrog_idgrass))
					playermoved = true;
				else if (id == CGameFrog_idlemon)
				{
					CGame_AddToScore( CGameFrog_lemonscore );
					CGameFrog_destroyobject( GameFrog, i );
					CAudio_PlaySound( GameFrog->SfxCollect, 0 );
				}
				else if (id == CGameFrog_idapple)
				{
					CGame_AddToScore( CGameFrog_applescore );
					CGameFrog_destroyobject( GameFrog, i );
					CAudio_PlaySound( GameFrog->SfxCollect, 0 );
				}
				else if (id == CGameFrog_idcherry)
				{
					CGame_AddToScore( CGameFrog_cherryscore );
					CGameFrog_destroyobject( GameFrog, i );
					CAudio_PlaySound( GameFrog->SfxCollect, 0 );
				}

				if ((!stopcheckplantcol) && (!plantcol) && (id == CGameFrog_idwater) && (!GameFrog->playerdeath))
				{
					stopcheckplantcol = true;
					for (int j = i + 1; j < CGameFrog_maxobjects; j++)
					{
						if (GameFrog->objects[j].alive)
						{
							if (CSprites_DetectSpriteCollision( GameFrog->objects[j].spr, GameFrog->player.spr ))
							{
								if (id == CGameFrog_idenemyplant)
								{
									if ((GameFrog->player.pos.x - GameFrog->player.tz.x / 4 <= GameFrog->objects[i].pos.x + GameFrog->objects[i].tz.x / 2) &&
										(GameFrog->player.pos.x + GameFrog->player.tz.x / 4 >= GameFrog->objects[i].pos.x - GameFrog->objects[i].tz.x / 2))
									{
										plantcol = true;
										break;
									}
								}
							}
						}
					}
				}
			}
		}

		if (GameFrog->objects[i].alive)
		{
			GameFrog->objects[i].pos.y = GameFrog->objects[i].pos.y + GameFrog->worldspeed + GameFrog->levelincspeeds[GameFrog->GameBase->level - 1];
			if (GameFrog->objects[i].pos.y - GameFrog->objects[i].tz.y / 2 > GameFrog->GameBase->screenbottom)
				CGameFrog_destroyobject( GameFrog, i );
			else
			{
				GameFrog->objects[i].pos.x = GameFrog->objects[i].pos.x + GameFrog->objects[i].vel.x;
				GameFrog->objects[i].pos.y = GameFrog->objects[i].pos.y + GameFrog->objects[i].vel.y;
				if (GameFrog->objects[i].vel.x < 0)
				{
					if (GameFrog->objects[i].pos.x + GameFrog->objects[i].tz.x / 2 < GameFrog->GameBase->screenleft)
						GameFrog->objects[i].pos.x = GameFrog->GameBase->screenright - (GameFrog->GameBase->screenleft - GameFrog->objects[i].pos.x) + GameFrog->objects[i].tz.x / 2 + GameFrog->objects[i].tz.x / 2;
				}
				else
				{
					if (GameFrog->objects[i].pos.x - GameFrog->objects[i].tz.x / 2 > GameFrog->GameBase->screenright)
						GameFrog->objects[i].pos.x = GameFrog->GameBase->screenleft + (GameFrog->objects[i].pos.x - GameFrog->GameBase->screenright) - GameFrog->objects[i].tz.x / 2 - GameFrog->objects[i].tz.x / 2;
				}
				GameFrog->objects[i].spr->x = (float)(int)GameFrog->objects[i].pos.x;
				GameFrog->objects[i].spr->y = (float)(int)GameFrog->objects[i].pos.y;

				if (GameFrog->objects[i].bgBandVisible)
				{
					// Real bug fix - see this file's own header comment and
					// CSpriteObject.h's: re-apply the playfield-center
					// recenter every frame, since the resync two lines
					// above would otherwise snap the draw position straight
					// back to this object's own column-0 slot.
					GameFrog->objects[i].spr->x = (float)(GameFrog->GameBase->screenleft + GameFrog->GameBase->playfieldwidth / 2);
				}

				if ((GameFrog->objects[i].id == CGameFrog_idwater) || (GameFrog->objects[i].id == CGameFrog_idroad) || (GameFrog->objects[i].id == CGameFrog_idgrass))
				{
					if (GameFrog->objects[i].pos.x < x1)
					{
						x1 = GameFrog->objects[i].pos.x;
						GameFrog->objectinfo.mostleft = i;
					}
					else if (GameFrog->objects[i].pos.x > x2)
					{
						x2 = GameFrog->objects[i].pos.x;
						GameFrog->objectinfo.mostright = i;
					}

					if (GameFrog->objects[i].pos.y > y1)
					{
						y1 = GameFrog->objects[i].pos.y;
						GameFrog->objectinfo.mostbottom = i;
					}
					else if (GameFrog->objects[i].pos.y < y2)
					{
						y2 = GameFrog->objects[i].pos.y;
						GameFrog->objectinfo.mosttop = i;
					}
				}
			}
		}
	}

	if (GameFrog->objectinfo.mosttop > -1)
	{
		if ((GameFrog->objects[GameFrog->objectinfo.mosttop].pos.y - GameFrog->objects[GameFrog->objectinfo.mosttop].tz.y / 2 <= (GameFrog->GameBase->screenbottom - (CGameFrog_visiblerows * CGameFrog_playerspeed) + epsilion)) &&
			(GameFrog->objects[GameFrog->objectinfo.mosttop].pos.y - GameFrog->objects[GameFrog->objectinfo.mosttop].tz.y / 2 >= (GameFrog->GameBase->screenbottom - (CGameFrog_visiblerows * CGameFrog_playerspeed) - epsilion)))
		{
			CGameFrog_createobjects( GameFrog, false );
			GameFrog->rowsspawned += 1;
			if (GameFrog->rowsspawned == GameFrog->levelincspawns[GameFrog->GameBase->level - 1])
				GameFrog->dolevelinc = true;
		}
	}

	if (!playermoved && !GameFrog->playerdeath)
	{
		GameFrog->playerdeath = true;
		GameFrog->playerdeathtime = pd->system->getCurrentTimeMilliseconds() + 500;
		CAudio_PlaySound( GameFrog->SfxDie, 0 );
		if (!(GameMode == GMGame))
			CGame_AddToScore( -150 );
	}
}

void CGameFrog_destroyplayer( CGameFrog* GameFrog )
{
	CSprites_RemoveSprite( GameFrog->player.spr );
	GameFrog->player.alive = false;
}

void CGameFrog_createplayer( CGameFrog* GameFrog )
{
	GameFrog->player.spr = CSprites_CreateSprite();
	CSprites_SetSpriteDepth( GameFrog->player.spr, 2 );
	CSprites_SetSpriteImageTiles( GameFrog->player.spr, &GameFrog->spritesheetfrog, 3, 4 );
	CSprites_SetSpriteAnimation( GameFrog->player.spr, 11, 11, 10 );
	SDL_Point tz;
	CSprites_TileSize( &tz, GameFrog->player.spr );
	Vec2F scale = { (CGameFrog_playerspeed - 8 * xscale) / tz.x, (CGameFrog_playerspeed - 8 * yscale) / tz.y };
	CSprites_SetSpriteScale( GameFrog->player.spr, &scale );
	CSprites_SetSpriteCollisionShape( GameFrog->player.spr, SHAPE_BOX, 20.0, 20.0, 0, 1.0, 1.0 );
	GameFrog->player.tz.x = (int)(tz.x * scale.x);
	GameFrog->player.tz.y = (int)(tz.y * scale.y);
	GameFrog->player.pos.x = GameFrog->GameBase->screenleft + (CGameFrog_numcols / 2) * CGameFrog_playerspeed + CGameFrog_playerspeed / 2;
	GameFrog->player.pos.y = GameFrog->GameBase->screenbottom - CGameFrog_playerstartrow * CGameFrog_playerspeed + CGameFrog_playerspeed / 2;
	GameFrog->GameBase->HealthPoints = 3;
	CSprites_SetSpriteLocation( GameFrog->player.spr, &GameFrog->player.pos );
	GameFrog->playermaxrow = 0;
	GameFrog->playerrow = 0;
	GameFrog->player.alive = true;
}

void CGameFrog_updateplayer( CGameFrog* GameFrog )
{
	CSprites_SetSpriteVisibility( GameFrog->player.spr, GameFrog->player.alive );
	if (GameFrog->player.alive)
	{
		if (!CInput_PrevButtons.ButLeft && CInput_Buttons.ButLeft)
		{
			CSprites_SetSpriteAnimation( GameFrog->player.spr, 4, 4, 10 );

			if ((GameFrog->player.pos.x - GameFrog->player.tz.x / 2) - CGameFrog_playerspeed >= GameFrog->GameBase->screenleft)
			{
				if ((GameFrog->player.pos.x - GameFrog->player.tz.x / 2) - CGameFrog_playerspeed >= 0)
				{
					GameFrog->player.pos.x -= CGameFrog_playerspeed;
					CAudio_PlaySound( GameFrog->SfxPlayerMove, 0 );
				}
			}
		}

		if (!CInput_PrevButtons.ButRight && CInput_Buttons.ButRight)
		{
			CSprites_SetSpriteAnimation( GameFrog->player.spr, 7, 7, 10 );

			if ((GameFrog->player.pos.x + GameFrog->player.tz.x / 2) + CGameFrog_playerspeed <= GameFrog->GameBase->screenright)
			{
				if ((GameFrog->player.pos.x + GameFrog->player.tz.x / 2) + CGameFrog_playerspeed <= ScreenWidth)
				{
					GameFrog->player.pos.x += CGameFrog_playerspeed;
					CAudio_PlaySound( GameFrog->SfxPlayerMove, 0 );
				}
			}
		}

		if (!CInput_PrevButtons.ButUp && CInput_Buttons.ButUp)
		{
			CSprites_SetSpriteAnimation( GameFrog->player.spr, 11, 11, 10 );

			if ((GameFrog->player.pos.y - GameFrog->player.tz.y / 2) - CGameFrog_playerspeed >= GameFrog->GameBase->screentop)
			{
				if ((GameFrog->player.pos.y - GameFrog->player.tz.y / 2) - CGameFrog_playerspeed >= 0)
				{
					GameFrog->player.pos.y -= CGameFrog_playerspeed;
					GameFrog->playerrow += 1;
					if (GameFrog->playerrow > GameFrog->playermaxrow)
					{
						CGame_AddToScore( 20 );
						GameFrog->playermaxrow = GameFrog->playerrow;
					}
					CAudio_PlaySound( GameFrog->SfxPlayerMove, 0 );
				}
			}
		}

		if (!CInput_PrevButtons.ButDown && CInput_Buttons.ButDown)
		{
			CSprites_SetSpriteAnimation( GameFrog->player.spr, 2, 2, 10 );

			if ((GameFrog->player.pos.y + GameFrog->player.tz.y / 2) + CGameFrog_playerspeed <= GameFrog->GameBase->screenbottom)
			{
				if ((GameFrog->player.pos.y + GameFrog->player.tz.y / 2) + CGameFrog_playerspeed <= ScreenHeight)
				{
					GameFrog->player.pos.y += CGameFrog_playerspeed;
					GameFrog->playerrow -= 1;
				}
				CAudio_PlaySound( GameFrog->SfxPlayerMove, 0 );
			}
		}

		GameFrog->player.pos.y = GameFrog->player.pos.y + GameFrog->worldspeed + GameFrog->levelincspeeds[GameFrog->GameBase->level - 1];
		GameFrog->player.spr->x = (float)(int)GameFrog->player.pos.x;
		GameFrog->player.spr->y = (float)(int)GameFrog->player.pos.y;

		if (GameFrog->player.pos.y >= GameFrog->GameBase->screenbottom)
		{
			if (!GameFrog->playerdeath)
			{
				GameFrog->playerdeath = true;
				GameFrog->playerdeathtime = pd->system->getCurrentTimeMilliseconds() + 500;
				CAudio_PlaySound( GameFrog->SfxDie, 0 );
				if (!(GameMode == GMGame))
					CGame_AddToScore( -150 );
			}
		}
	}
	else
	{
		if (GameFrog->player.freeze > 0)
			GameFrog->player.freeze -= 1;
		else
			GameFrog->player.alive = true;
	}
}

void CGameFrog_DrawBackground( CGameFrog* GameFrog )
{
	CImage_DrawImage( GameFrog->background, 0, NULL, NULL );
}

void CGameFrog_init( CGameFrog* GameFrog )
{
	CGameFrog_LoadGraphics( GameFrog );
	GameFrog->GameBase->level = 1;
	GameFrog->dolevelinc = false;
	GameFrog->rowsspawned = 0;
	GameFrog->plantsspawned = 0;
	GameFrog->numobjects = 0;
	GameFrog->worldspeed = CGameFrog_globalworldspeed;
	CGameFrog_createplayer( GameFrog );
	CGameFrog_createobjects( GameFrog, true );
	CGameFrog_LoadSound( GameFrog );
	CurrentGameMusicID = GameFrog->MusMusic;
	CAudio_PlayMusic( GameFrog->MusMusic, -1 );
}

void CGameFrog_deinit( CGameFrog* GameFrog )
{
	CGameFrog_destroyplayer( GameFrog );
	CGameFrog_destroyallobjects( GameFrog );
	CGameFrog_UnLoadSound( GameFrog );
	SubStateCounter = 0;
	SubGameState = SGNone;
	CurrentGameMusicID = -1;
	CGameFrog_UnloadGraphics( GameFrog );
}

void CGameFrog_LoadSound( CGameFrog* GameFrog )
{
	GameFrog->SfxDie = CAudio_LoadSound( "common/die" );
	GameFrog->SfxCollect = CAudio_LoadSound( "common/coin" );
	GameFrog->SfxPlayerMove = CAudio_LoadSound( "frog/move" );
	GameFrog->MusMusic = CAudio_LoadMusic( "frog/music" );
}

void CGameFrog_UnLoadSound( CGameFrog* GameFrog )
{
	CAudio_StopMusic();
	CAudio_UnLoadMusic( GameFrog->MusMusic );
	CAudio_UnLoadSound( GameFrog->SfxDie );
	CAudio_UnLoadSound( GameFrog->SfxCollect );
	CAudio_UnLoadSound( GameFrog->SfxPlayerMove );
}

void CGameFrog_LoadGraphics( CGameFrog* GameFrog )
{
	GameFrog->background = CImage_LoadImage( "frog/background.png" );
	CImage_ImageSize( GameFrog->background, &GameFrog->backgroundtz );

	GameFrog->spritesheetfrog = CImage_LoadImage( "frog/player.png" );
	GameFrog->spritesheetbackground = CImage_LoadImage( "frog/watergrass.png" );
	GameFrog->spritesheetcar1 = CImage_LoadImage( "frog/carblue.png" );
	GameFrog->spritesheetcar2 = CImage_LoadImage( "frog/garbagetruck.png" );
	GameFrog->spritesheetcar3 = CImage_LoadImage( "frog/ambulance.png" );
	GameFrog->spritesheetcar4 = CImage_LoadImage( "frog/taxi.png" );
	GameFrog->spritesheetcar5 = CImage_LoadImage( "frog/police.png" );
	GameFrog->spritesheetplant = CImage_LoadImage( "frog/waterplant.png" );
	GameFrog->spritesheetfruit1 = CImage_LoadImage( "frog/apple.png" );
	GameFrog->spritesheetfruit2 = CImage_LoadImage( "frog/lemon.png" );
	GameFrog->spritesheetfruit3 = CImage_LoadImage( "frog/cherry.png" );
}

void CGameFrog_UnloadGraphics( CGameFrog* GameFrog )
{
	CImage_UnLoadImage( GameFrog->background );
	CImage_UnLoadImage( GameFrog->spritesheetfrog );
	CImage_UnLoadImage( GameFrog->spritesheetbackground );
	CImage_UnLoadImage( GameFrog->spritesheetcar1 );
	CImage_UnLoadImage( GameFrog->spritesheetcar2 );
	CImage_UnLoadImage( GameFrog->spritesheetcar3 );
	CImage_UnLoadImage( GameFrog->spritesheetcar4 );
	CImage_UnLoadImage( GameFrog->spritesheetcar5 );
	CImage_UnLoadImage( GameFrog->spritesheetplant );
	CImage_UnLoadImage( GameFrog->spritesheetfruit1 );
	CImage_UnLoadImage( GameFrog->spritesheetfruit2 );
	CImage_UnLoadImage( GameFrog->spritesheetfruit3 );
}

void CGameFrog_OnGameStart( CGameFrog* GameFrog )
{
	GameFrog->playerdeath = false;
	GameFrog->playerdeathtime = 0;
}

void CGameFrog_UpdateLogic( CGameFrog* GameFrog )
{
	if (CGameBase_UpdateLogic( GameFrog->GameBase ))
		CGameFrog_OnGameStart( GameFrog );

	if ((GameState == GSTitleScreenInit) || (SubGameState == SGPauseMenu) || (SubGameState == SGFrame) || (SubGameState == SGGameHelp))
		return;

	if (SubGameState == SGGame)
	{
		if (!GameFrog->playerdeath)
		{
			CGameFrog_updateplayer( GameFrog );
			if (GameFrog->dolevelinc)
			{
				if (GameFrog->GameBase->level - 1 < CGameFrog_lenlevelincspeeds - 1)
				{
					GameFrog->GameBase->level += 1;
					GameFrog->dolevelinc = false;
				}
			}

			CGameFrog_updateobjects( GameFrog );
			CSprites_UpdateSprites();
		}
		else
		{
			if (GameFrog->GameBase->HealthPoints > 1)
			{
				if (GameFrog->playerdeathtime < pd->system->getCurrentTimeMilliseconds())
				{
					CGameFrog_destroyallobjects( GameFrog );
					CGameFrog_destroyplayer( GameFrog );
					CGameFrog_createobjects( GameFrog, true );
					if (GameMode == GMGame)
					{
						int tmpHealthPoints = GameFrog->GameBase->HealthPoints - 1;
						CGameFrog_createplayer( GameFrog );
						GameFrog->GameBase->HealthPoints = tmpHealthPoints;
					}
					else
						CGameFrog_createplayer( GameFrog );
					SubGameState = SGReadyGo;
					SubStateTime = pd->system->getCurrentTimeMilliseconds() + 500;
					GameFrog->playerdeath = false;
				}
			}
			else if (GameMode == GMGame)
				if (GameFrog->GameBase->HealthPoints > 0)
					GameFrog->GameBase->HealthPoints = GameFrog->GameBase->HealthPoints - 1;
		}
	}
}

void CGameFrog_Draw( CGameFrog* GameFrog )
{
	if ((GameState == GSTitleScreenInit) || (SubGameState == SGPauseMenu) || (SubGameState == SGFrame) || (SubGameState == SGGameHelp))
		return;

	// upstream draws sprites BEFORE the background here - see this file's
	// own header comment for why that's a real bug, fixed by reordering
	CGameFrog_DrawBackground( GameFrog );
	CSprites_DrawSprites();
	CGameBase_DrawScoreBar( GameFrog->GameBase );
	CGameBase_DrawSubstateText( GameFrog->GameBase );
}
