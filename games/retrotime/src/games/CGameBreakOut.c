/* *****************************************************************************
*  games/retrotime/src/games/CGameBreakOut.c                                  *
*  --------------------------------------------------------------------------- *
*  Port of the original CGameBreakOut.c - see CGameBreakOut.h's own header     *
*  comment. `createtween`/`updatetween`/`CImage_ImageSize`/`CSprites_TileSize`  *
*  by-value returns all converted to the out-pointer idiom (VIRCON32_C_        *
*  DIALECT.md SS15.1) at every call site here.                                  *
***************************************************************************** */

CGameBreakOut* Create_CGameBreakOut()
{
	CGameBreakOut* GameBreakOut = malloc( sizeof( CGameBreakOut ) );
	GameBreakOut->GameBase = Create_CGameBase( GSBreakout, false );
	GameBreakOut->MusMusic = -1;
	GameBreakOut->SfxSucces = -1;
	GameBreakOut->SfxDie = -1;
	GameBreakOut->SfxBrick = -1;
	GameBreakOut->SfxBat = -1;
	GameBreakOut->GameBase->screenleft = 0;
	GameBreakOut->GameBase->screenright = ScreenWidth;
	GameBreakOut->GameBase->screentop = ScoreBarHeight;
	GameBreakOut->GameBase->screenbottom = ScreenHeight;

	GameBreakOut->background = -1;
	GameBreakOut->spritesheetblocks = 0;
	GameBreakOut->spritesheetbat = 0;
	GameBreakOut->spritesheetball = 0;
	GameBreakOut->backgroundtz.x = 0;
	GameBreakOut->backgroundtz.y = 0;

	GameBreakOut->curballspeed = 0.0;
	GameBreakOut->pattern = 0;
	GameBreakOut->blockinfo.mostbottom = 0;
	GameBreakOut->blockinfo.mostleft = 0;
	GameBreakOut->blockinfo.mostright = 0;

	GameBreakOut->spritescale.x = 2.5 * xscale;
	GameBreakOut->spritescale.y = 2.5 * yscale;
	GameBreakOut->blockspritecale.x = 1.0 * xscale;
	GameBreakOut->blockspritecale.y = 2.0 * yscale;

	for (int i = 0; i < CGameBreakOut_numblocks; i++)
	{
		Initialize_CSpriteObject( &GameBreakOut->blocks[i] );
		initialize_CTweenInfo( &GameBreakOut->tweens[i][0] );
		initialize_CTweenInfo( &GameBreakOut->tweens[i][1] );
	}

	Initialize_CSpriteObject( &GameBreakOut->player );
	Initialize_CSpriteObject( &GameBreakOut->ball );

	return GameBreakOut;
}

void Destroy_CGameBreakOut( CGameBreakOut* GameBreakOut )
{
	Destroy_CGameBase( GameBreakOut->GameBase );
	free( GameBreakOut );
}

void CGameBreakOut_updateblockinfo( CGameBreakOut* GameBreakOut )
{
	GameBreakOut->blockinfo.mostleft = -1;
	GameBreakOut->blockinfo.mostright = -1;
	GameBreakOut->blockinfo.mostbottom = -1;

	float x1 = (float)(GameBreakOut->GameBase->screenright + 1);
	float x2 = (float)(GameBreakOut->GameBase->screenleft - 1);
	float y = (float)GameBreakOut->GameBase->screentop - 1;
	for (int i = 0; i < CGameBreakOut_numblocks; i++)
	{
		if (GameBreakOut->blocks[i].alive)
		{
			if (GameBreakOut->blocks[i].pos.x < x1)
			{
				x1 = GameBreakOut->blocks[i].pos.x;
				GameBreakOut->blockinfo.mostleft = i;
			}
			if (GameBreakOut->blocks[i].pos.x > x2)
			{
				x2 = GameBreakOut->blocks[i].pos.x;
				GameBreakOut->blockinfo.mostright = i;
			}
			if (GameBreakOut->blocks[i].pos.y > y)
			{
				y = GameBreakOut->blocks[i].pos.y;
				GameBreakOut->blockinfo.mostbottom = i;
			}
		}
	}
}

void CGameBreakOut_destroyblock( CGameBreakOut* GameBreakOut, int index )
{
	if (GameBreakOut->blocks[index].alive)
	{
		CSprites_RemoveSprite( GameBreakOut->blocks[index].spr );
		GameBreakOut->blocks[index].alive = false;
	}
}

void CGameBreakOut_destroyallblocks( CGameBreakOut* GameBreakOut )
{
	for (int i = 0; i < CGameBreakOut_numblocks; i++)
		CGameBreakOut_destroyblock( GameBreakOut, i );
}

void CGameBreakOut_createblocks( CGameBreakOut* GameBreakOut, bool setlocation )
{
	GameBreakOut->pattern = rand() % 5;
	for (int x = 0; x < CGameBreakOut_blockcols; x++)
	{
		for (int y = 0; y < CGameBreakOut_blockrows; y++)
		{
			int idx = x + y * CGameBreakOut_blockcols;
			createtween( &GameBreakOut->tweens[idx][CGameBreakOut_tweenblockpositions], CGameBreakOut_tweenblockpositions, 1.0 + ((rand() % 6) / 10), funcsmoothstop, 1, true, 30 );
			GameBreakOut->blocks[idx].spr = CSprites_CreateSprite();
			GameBreakOut->blocks[idx].state = 0;
			GameBreakOut->blocks[idx].alive = true;
			CSprites_SetSpriteImageTiles( GameBreakOut->blocks[idx].spr, &GameBreakOut->spritesheetblocks, 6, 1 );
			SDL_Point tz;
			CSprites_TileSize( &tz, GameBreakOut->blocks[idx].spr );
			tz.x = (int)(tz.x * GameBreakOut->blockspritecale.x);
			tz.y = (int)(tz.y * GameBreakOut->blockspritecale.y);
			GameBreakOut->blocks[idx].tz = tz;
			CSprites_SetSpriteAnimation( GameBreakOut->blocks[idx].spr, y % 6, y % 6, 0 );

			CSprites_SetSpriteScale( GameBreakOut->blocks[idx].spr, &GameBreakOut->blockspritecale );
			GameBreakOut->blocks[idx].pos.x = GameBreakOut->GameBase->screenleft + CGameBreakOut_blockxoffset + (x * tz.x);
			GameBreakOut->blocks[idx].pos.y = GameBreakOut->GameBase->screentop + CGameBreakOut_blockyoffset + y * tz.y;
			if (setlocation)
				CSprites_SetSpriteLocation( GameBreakOut->blocks[idx].spr, &GameBreakOut->blocks[idx].pos );
		}
	}
	CGameBreakOut_updateblockinfo( GameBreakOut );
}

void CGameBreakOut_updateblocks( CGameBreakOut* GameBreakOut )
{
	for (int x = 0; x < CGameBreakOut_blockcols; x++)
	{
		for (int y = 0; y < CGameBreakOut_blockrows; y++)
		{
			int idx = x + y * CGameBreakOut_blockcols;
			if (GameBreakOut->blocks[idx].alive)
			{
				if (GameBreakOut->tweens[idx][CGameBreakOut_tweenblockpositions].active)
				{
					updatetween( &GameBreakOut->tweens[idx][CGameBreakOut_tweenblockpositions] );
					Vec2F pos = GameBreakOut->blocks[idx].pos;
					float funcval = GameBreakOut->tweens[idx][CGameBreakOut_tweenblockpositions].funcval;
					if (GameBreakOut->pattern == 0)
					{
						if (x < CGameBreakOut_blockcols / 3)
							pos.x = pos.x * funcval;
						else if (x > CGameBreakOut_blockcols * 2 / 3)
							pos.x = GameBreakOut->GameBase->screenright - (GameBreakOut->GameBase->screenright - pos.x) * funcval;

						if (y < CGameBreakOut_blockrows / 2)
							pos.y = pos.y * funcval;
					}
					else if (GameBreakOut->pattern == 1)
						pos.y = pos.y * funcval;
					else if (GameBreakOut->pattern == 2)
					{
						if (x < CGameBreakOut_blockcols / 2)
							pos.x = pos.x * funcval;
						else
							pos.x = GameBreakOut->GameBase->screenright - (GameBreakOut->GameBase->screenright - pos.x) * funcval;
					}
					else if (GameBreakOut->pattern == 3)
						pos.x = pos.x * funcval;
					else if (GameBreakOut->pattern == 4)
						pos.x = GameBreakOut->GameBase->screenright - (GameBreakOut->GameBase->screenright - pos.x) * funcval;

					GameBreakOut->blocks[idx].spr->x = (float)(int)pos.x;
					GameBreakOut->blocks[idx].spr->y = (float)(int)pos.y;
				}
				if (GameBreakOut->blocks[idx].state == CGameBreakOut_blockstatedeath)
				{
					if (GameBreakOut->tweens[idx][CGameBreakOut_tweenblockdeath].active)
					{
						updatetween( &GameBreakOut->tweens[idx][CGameBreakOut_tweenblockdeath] );
						float funcval = GameBreakOut->tweens[idx][CGameBreakOut_tweenblockdeath].funcval;
						Vec2F pos = GameBreakOut->blocks[idx].pos;
						pos.y = pos.y + (50 * funcval);
						pos.x = pos.x + (30 * funcval);
						GameBreakOut->blocks[idx].spr->x = (float)(int)pos.x;
						GameBreakOut->blocks[idx].spr->y = (float)(int)pos.y;
						CSprites_SetSpriteRotation( GameBreakOut->blocks[idx].spr, 720 * funcval );
						CSprites_SetSpriteColour( GameBreakOut->blocks[idx].spr, 1, 1, 1, 1 - funcval );
					}
					else
					{
						CGameBreakOut_destroyblock( GameBreakOut, idx );
						CGameBreakOut_updateblockinfo( GameBreakOut );
					}
				}
			}
		}
	}

	if (GameBreakOut->blockinfo.mostleft == -1)
	{
		CGame_AddToScore( 500 );
		CGameBreakOut_createblocks( GameBreakOut, false );
		CAudio_PlaySound( GameBreakOut->SfxSucces, 0 );
	}
}

void CGameBreakOut_destroyplayer( CGameBreakOut* GameBreakOut )
{
	if (GameBreakOut->player.alive)
	{
		CSprites_RemoveSprite( GameBreakOut->player.spr );
		GameBreakOut->player.alive = false;
	}
}

void CGameBreakOut_createplayer( CGameBreakOut* GameBreakOut )
{
	GameBreakOut->player.spr = CSprites_CreateSprite();
	CSprites_SetSpriteImage( GameBreakOut->player.spr, &GameBreakOut->spritesheetbat );
	CSprites_SetSpriteScale( GameBreakOut->player.spr, &GameBreakOut->spritescale );
	CImage_ImageSize( GameBreakOut->spritesheetbat, &GameBreakOut->player.tz );
	GameBreakOut->player.tz.x = (int)(GameBreakOut->player.tz.x * GameBreakOut->spritescale.x);
	GameBreakOut->player.tz.y = (int)(GameBreakOut->player.tz.y * GameBreakOut->spritescale.y);
	GameBreakOut->player.pos.x = (float)(GameBreakOut->GameBase->screenright - GameBreakOut->GameBase->screenleft) / 2;
	GameBreakOut->player.pos.y = (float)GameBreakOut->GameBase->screenbottom - 20 * yscale - (GameBreakOut->player.tz.y / 2);
	GameBreakOut->GameBase->HealthPoints = 5;
	CSprites_SetSpriteLocation( GameBreakOut->player.spr, &GameBreakOut->player.pos );
	GameBreakOut->player.alive = true;
}

void CGameBreakOut_updateplayer( CGameBreakOut* GameBreakOut )
{
	CSprites_SetSpriteVisibility( GameBreakOut->player.spr, GameBreakOut->player.alive );
	if (GameBreakOut->player.alive)
	{
		float speedmultiplier = 1;
		if (CInput_Buttons.ButA)
			speedmultiplier = 2;

		if (CInput_Buttons.ButLeft || CInput_Buttons.ButDpadLeft)
		{
			if (GameBreakOut->player.pos.x - GameBreakOut->player.tz.x / 2 - (CGameBreakOut_playerspeed * speedmultiplier) > GameBreakOut->GameBase->screenleft)
				GameBreakOut->player.pos.x -= CGameBreakOut_playerspeed * speedmultiplier;
			else
				GameBreakOut->player.pos.x = (float)(GameBreakOut->GameBase->screenleft + GameBreakOut->player.tz.x / 2.0);
		}

		if (CInput_Buttons.ButRight || CInput_Buttons.ButDpadRight)
		{
			if (GameBreakOut->player.pos.x + GameBreakOut->player.tz.x / 2 + (CGameBreakOut_playerspeed * speedmultiplier) < GameBreakOut->GameBase->screenright)
				GameBreakOut->player.pos.x += CGameBreakOut_playerspeed * speedmultiplier;
			else
				GameBreakOut->player.pos.x = (float)(GameBreakOut->GameBase->screenright - GameBreakOut->player.tz.x / 2.0);
		}

		GameBreakOut->player.spr->x = (float)(int)GameBreakOut->player.pos.x;
		GameBreakOut->player.spr->y = (float)(int)GameBreakOut->player.pos.y;
	}
	else
	{
		if (GameBreakOut->player.freeze > 0)
			GameBreakOut->player.freeze -= 1;
		else
			GameBreakOut->player.alive = true;
	}
}

void CGameBreakOut_destroyball( CGameBreakOut* GameBreakOut )
{
	if (GameBreakOut->ball.alive)
	{
		CSprites_RemoveSprite( GameBreakOut->ball.spr );
		GameBreakOut->ball.alive = false;
	}
}

void CGameBreakOut_createball( CGameBreakOut* GameBreakOut )
{
	GameBreakOut->ball.spr = CSprites_CreateSprite();
	CSprites_SetSpriteImage( GameBreakOut->ball.spr, &GameBreakOut->spritesheetball );
	Vec2F scale = { xscale, yscale };
	CSprites_SetSpriteScale( GameBreakOut->ball.spr, &scale );
	CImage_ImageSize( GameBreakOut->spritesheetball, &GameBreakOut->ball.tz );
	GameBreakOut->ball.tz.x = (int)(GameBreakOut->ball.tz.x * xscale);
	GameBreakOut->ball.tz.y = (int)(GameBreakOut->ball.tz.y * yscale);

	CSprites_SetSpriteCollisionShape( GameBreakOut->ball.spr, SHAPE_BOX, 4 / xscale, 4 / yscale, 0, 0, 0 );
	GameBreakOut->ball.pos.x = (float)((GameBreakOut->GameBase->screenright - GameBreakOut->GameBase->screenleft) / 2) + 250 * xscale;
	GameBreakOut->ball.pos.y = (float)GameBreakOut->GameBase->screenbottom - 250 * yscale - 20 * yscale;
	GameBreakOut->ball.vel.x = -0.5;
	GameBreakOut->ball.vel.y = 0.5;
	GameBreakOut->curballspeed = CGameBreakOut_ballspeed;
	GameBreakOut->ball.alive = true;
	CSprites_SetSpriteLocation( GameBreakOut->ball.spr, &GameBreakOut->ball.pos );
}

void CGameBreakOut_updateball( CGameBreakOut* GameBreakOut )
{
	if (!GameBreakOut->ball.alive)
		return;
	if (GameBreakOut->ball.freeze > 0)
	{
		GameBreakOut->ball.freeze -= 1;
		return;
	}

	float steps = GameBreakOut->curballspeed / CGameBreakOut_ballvelsegments;

	for (int j = 1; j < CGameBreakOut_ballvelsegments + 1; j++)
	{
		GameBreakOut->ball.pos.x += steps * GameBreakOut->ball.vel.x;
		GameBreakOut->ball.pos.y += steps * GameBreakOut->ball.vel.y;

		if (GameBreakOut->ball.pos.x < GameBreakOut->GameBase->screenleft)
		{
			GameBreakOut->ball.vel.x *= -1;
			GameBreakOut->ball.pos.x = (float)GameBreakOut->GameBase->screenleft;
		}

		if (GameBreakOut->ball.pos.x > GameBreakOut->GameBase->screenright)
		{
			GameBreakOut->ball.vel.x *= -1;
			GameBreakOut->ball.pos.x = (float)GameBreakOut->GameBase->screenright;
		}

		if (GameBreakOut->ball.pos.y < GameBreakOut->GameBase->screentop)
		{
			GameBreakOut->ball.pos.y = (float)GameBreakOut->GameBase->screentop;
			GameBreakOut->ball.vel.y *= -1;
		}

		CSprites_SetSpriteLocation( GameBreakOut->ball.spr, &GameBreakOut->ball.pos );

		if (GameBreakOut->ball.pos.y >= GameBreakOut->GameBase->screenbottom)
		{
			CGameBreakOut_destroyball( GameBreakOut );
			CGameBreakOut_createball( GameBreakOut );
			GameBreakOut->ball.freeze = 15;
			if (GameMode == GMGame)
				GameBreakOut->GameBase->HealthPoints -= 1;
			else
				CGame_AddToScore( -100 );
			CAudio_PlaySound( GameBreakOut->SfxDie, 0 );
			if (GameBreakOut->GameBase->HealthPoints > 0)
			{
				SubGameState = SGReadyGo;
				SubStateTime = pd->system->getCurrentTimeMilliseconds() + 500;
			}
		}

		for (int k = 0; k < CGameBreakOut_numblocks; k++)
		{
			if (GameBreakOut->blocks[k].alive && (GameBreakOut->blocks[k].state != CGameBreakOut_blockstatedeath))
			{
				if (CSprites_DetectSpriteCollision( GameBreakOut->ball.spr, GameBreakOut->blocks[k].spr ))
				{
					float dx = (GameBreakOut->ball.pos.x - GameBreakOut->blocks[k].pos.x) / GameBreakOut->blocks[k].tz.x;
					float dy = (GameBreakOut->ball.pos.y - GameBreakOut->blocks[k].pos.y) / GameBreakOut->blocks[k].tz.y;
					if (fabs( dx ) > fabs( dy ))
						GameBreakOut->ball.vel.x = fabs( GameBreakOut->ball.vel.x ) * dx / fabs( dx );
					else
						GameBreakOut->ball.vel.y = fabs( GameBreakOut->ball.vel.y ) * dy / fabs( dy );

					CGame_AddToScore( 20 );
					GameBreakOut->curballspeed += CGameBreakOut_ballspeedinc;
					CAudio_PlaySound( GameBreakOut->SfxBrick, 0 );
					GameBreakOut->blocks[k].state = CGameBreakOut_blockstatedeath;
					CSprites_SetSpriteDepth( GameBreakOut->blocks[k].spr, 5 );
					createtween( &GameBreakOut->tweens[k][CGameBreakOut_tweenblockdeath], CGameBreakOut_tweenblockdeath, 1, funcsmoothstep, 1, true, 30 );
				}
			}
		}

		if (GameBreakOut->player.alive)
		{
			if (CSprites_DetectSpriteCollision( GameBreakOut->ball.spr, GameBreakOut->player.spr ))
			{
				if (GameBreakOut->ball.pos.y < GameBreakOut->player.pos.y + GameBreakOut->player.tz.y / 3)
				{
					GameBreakOut->ball.pos.y = GameBreakOut->player.pos.y - GameBreakOut->player.tz.y / 2 - 1;
					CSprites_SetSpriteLocation( GameBreakOut->ball.spr, &GameBreakOut->ball.pos );

					GameBreakOut->ball.vel.y = -GameBreakOut->ball.vel.y;
					if (GameBreakOut->ball.pos.x >= GameBreakOut->player.pos.x + ((GameBreakOut->player.tz.x / 2) * 5 / 7))
					{
						if (GameBreakOut->ball.vel.x < 0)
						{
							GameBreakOut->ball.vel.x = -GameBreakOut->ball.vel.x;
							int rnd = (rand() % 100) / 500;
							if (rand() % 2 == 0)
								rnd *= -1;
							GameBreakOut->ball.vel.x += rnd;
						}
					}
					else if (GameBreakOut->ball.pos.x <= GameBreakOut->player.pos.x - ((GameBreakOut->player.tz.x / 2) * 5 / 7))
					{
						if (GameBreakOut->ball.vel.x > 0)
						{
							GameBreakOut->ball.vel.x = -GameBreakOut->ball.vel.x;
							int rnd = (rand() % 100) / 500;
							if (rand() % 2 == 0)
								rnd *= -1;
							GameBreakOut->ball.vel.x += rnd;
						}
					}
				}
				else
				{
					if (GameBreakOut->ball.pos.x > GameBreakOut->player.pos.x)
					{
						if (GameBreakOut->ball.vel.x < 0)
							GameBreakOut->ball.vel.x = -GameBreakOut->ball.vel.x;
					}
					else
					{
						if (GameBreakOut->ball.vel.x > 0)
							GameBreakOut->ball.vel.x = -GameBreakOut->ball.vel.x;
					}
				}

				GameBreakOut->curballspeed += CGameBreakOut_ballspeedinc;

				while (CSprites_DetectSpriteCollision( GameBreakOut->ball.spr, GameBreakOut->player.spr ))
				{
					GameBreakOut->ball.pos.x += steps * GameBreakOut->ball.vel.x;
					GameBreakOut->ball.pos.y += steps * GameBreakOut->ball.vel.y;
					CSprites_SetSpriteLocation( GameBreakOut->ball.spr, &GameBreakOut->ball.pos );
				}

				CAudio_PlaySound( GameBreakOut->SfxBat, 0 );
			}
		}
	}
}

void CGameBreakOut_DrawBackground( CGameBreakOut* GameBreakOut )
{
	pd->graphics->fillRect( GameBreakOut->GameBase->screenleft, GameBreakOut->GameBase->screentop,
		GameBreakOut->GameBase->screenright - GameBreakOut->GameBase->screenleft,
		GameBreakOut->GameBase->screenbottom - GameBreakOut->GameBase->screentop, kColorBlack );
}

void CGameBreakOut_init( CGameBreakOut* GameBreakOut )
{
	CGameBreakOut_LoadGraphics( GameBreakOut );
	CGameBreakOut_createblocks( GameBreakOut, false );
	CGameBreakOut_createplayer( GameBreakOut );
	CGameBreakOut_createball( GameBreakOut );

	CGameBreakOut_LoadSound( GameBreakOut );
	CurrentGameMusicID = GameBreakOut->MusMusic;
	CAudio_PlayMusic( GameBreakOut->MusMusic, -1 );
}

void CGameBreakOut_LoadSound( CGameBreakOut* GameBreakOut )
{
	GameBreakOut->SfxDie = CAudio_LoadSound( "common/die" );
	GameBreakOut->SfxSucces = CAudio_LoadSound( "common/succes" );
	GameBreakOut->SfxBat = CAudio_LoadSound( "breakout/bat" );
	GameBreakOut->SfxBrick = CAudio_LoadSound( "breakout/brick" );
	GameBreakOut->MusMusic = CAudio_LoadMusic( "breakout/music" );
}

void CGameBreakOut_UnLoadSound( CGameBreakOut* GameBreakOut )
{
	CAudio_StopMusic();
	CAudio_UnLoadMusic( GameBreakOut->MusMusic );
	CAudio_UnLoadSound( GameBreakOut->SfxSucces );
	CAudio_UnLoadSound( GameBreakOut->SfxDie );
	CAudio_UnLoadSound( GameBreakOut->SfxBrick );
	CAudio_UnLoadSound( GameBreakOut->SfxBat );
}

void CGameBreakOut_deinit( CGameBreakOut* GameBreakOut )
{
	CGameBreakOut_destroyplayer( GameBreakOut );
	CGameBreakOut_destroyallblocks( GameBreakOut );
	CGameBreakOut_destroyball( GameBreakOut );
	CGameBreakOut_UnLoadSound( GameBreakOut );
	SubStateCounter = 0;
	SubGameState = SGNone;
	CurrentGameMusicID = -1;
	CGameBreakOut_UnloadGraphics( GameBreakOut );
}

void CGameBreakOut_LoadGraphics( CGameBreakOut* GameBreakOut )
{
	GameBreakOut->spritesheetblocks = CImage_LoadImage( "breakout/blocks.png" );
	GameBreakOut->spritesheetbat = CImage_LoadImage( "breakout/paddle.png" );
	GameBreakOut->spritesheetball = CImage_LoadImage( "breakout/ball.png" );
	GameBreakOut->background = CImage_LoadImage( "breakout/background.png" );
}

void CGameBreakOut_UnloadGraphics( CGameBreakOut* GameBreakOut )
{
	CImage_UnLoadImage( GameBreakOut->spritesheetblocks );
	CImage_UnLoadImage( GameBreakOut->spritesheetbat );
	CImage_UnLoadImage( GameBreakOut->spritesheetball );
	CImage_UnLoadImage( GameBreakOut->background );
}

void CGameBreakOut_UpdateObjects( CGameBreakOut* GameBreakOut, bool IsGameState )
{
	CGameBreakOut_updateblocks( GameBreakOut );
	if (IsGameState)
	{
		CGameBreakOut_updateplayer( GameBreakOut );
		CGameBreakOut_updateball( GameBreakOut );
	}
}

void CGameBreakOut_UpdateLogic( CGameBreakOut* GameBreakOut )
{
	CGameBase_UpdateLogic( GameBreakOut->GameBase );

	if ((GameState == GSTitleScreenInit) || (SubGameState == SGPauseMenu) || (SubGameState == SGFrame) || (SubGameState == SGGameHelp))
		return;

	CGameBreakOut_UpdateObjects( GameBreakOut, SubGameState == SGGame );
	if (SubGameState == SGGame)
		CSprites_UpdateSprites();
}

void CGameBreakOut_Draw( CGameBreakOut* GameBreakOut )
{
	if ((GameState == GSTitleScreenInit) || (SubGameState == SGPauseMenu) || (SubGameState == SGFrame) || (SubGameState == SGGameHelp))
		return;

	CGameBreakOut_DrawBackground( GameBreakOut );
	CSprites_DrawSprites();
	CGameBase_DrawScoreBar( GameBreakOut->GameBase );
	CGameBase_DrawSubstateText( GameBreakOut->GameBase );
}
