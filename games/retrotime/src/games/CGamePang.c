/* *****************************************************************************
*  games/retrotime/src/games/CGamePang.c                                      *
*  --------------------------------------------------------------------------- *
*  Port of the original CGamePang.c. `CGamePang_drawbullet`'s screen-capture    *
*  trick (`pushContext(TexTmp)` + `drawBitmap` of `getDisplayBufferBitmap()`   *
*  to snapshot the screen, then redraw a strip of it back over the bullet's    *
*  bottom overflow to fake "the chain emerges from the ground") is dropped -   *
*  `drawBitmap` while a context is pushed is a documented no-op on this shim   *
*  for exactly this kind of composite (see CImage.h's own header comment on    *
*  the framebuffer/pushContext limitations) - the bullet sprite is drawn        *
*  plainly instead. A small, purely cosmetic simplification (the chain-bullet   *
*  visual doesn't get its bottom-edge cleanup), not a gameplay change -         *
*  collision/scoring/timing are all identical to upstream.                     *
***************************************************************************** */

CGamePang* Create_CGamePang()
{
	CGamePang* GamePang = malloc( sizeof( CGamePang ) );
	GamePang->GameBase = Create_CGameBase( GSPang, true );

	GamePang->MusMusic = -1;
	GamePang->SfxSucces = -1;
	GamePang->SfxDie = -1;
	GamePang->SfxShoot = -1;
	GamePang->SfxPop = -1;
	GamePang->GameBase->screenleft = 0;
	GamePang->GameBase->screenright = ScreenWidth;
	GamePang->GameBase->screentop = 0;
	GamePang->GameBase->screenbottom = ScreenHeight;

	GamePang->playerscale.x = 2.0 * yscale;
	GamePang->playerscale.y = 2.0 * yscale;
	GamePang->bulletscale.x = 1.0 * yscale;
	GamePang->bulletscale.y = 0.8 * yscale;
	GamePang->ballscale.x = 1.5 * yscale;
	GamePang->ballscale.y = 1.5 * yscale;

	GamePang->deaths = 0;
	GamePang->levelcleared = false;

	for (int i = 0; i < CGamePang_maxballs; i++)
		Initialize_CSpriteObject( &GamePang->balls[i] );

	Initialize_CSpriteObject( &GamePang->player );
	Initialize_CSpriteObject( &GamePang->bullet );

	return GamePang;
}

void Destroy_CGamePang( CGamePang* GamePang )
{
	Destroy_CGameBase( GamePang->GameBase );
	free( GamePang );
}

void CGamePang_destroyball( CGamePang* GamePang, int index, bool nocreate )
{
	if (!nocreate)
	{
		if (GamePang->balls[index].id > CGamePang_ballsmall)
		{
			CGamePang_createball( GamePang, GamePang->balls[index].id - 1, GamePang->balls[index].pos.x - 25 * yscale, GamePang->balls[index].pos.y, -10.0 * yscale );
			CGamePang_createball( GamePang, GamePang->balls[index].id - 1, GamePang->balls[index].pos.x + 25 * yscale, GamePang->balls[index].pos.y, 10.0 * yscale );
		}
	}
	if (GamePang->balls[index].alive)
	{
		CSprites_RemoveSprite( GamePang->balls[index].spr );
		GamePang->balls[index].alive = false;
	}
}

void CGamePang_destroyallballs( CGamePang* GamePang )
{
	for (int i = 0; i < CGamePang_maxballs; i++)
		CGamePang_destroyball( GamePang, i, true );
}

void CGamePang_createball( CGamePang* GamePang, int size, float x, float y, float speed )
{
	for (int i = 0; i < CGamePang_maxballs; i++)
	{
		if (!GamePang->balls[i].alive)
		{
			GamePang->balls[i].spr = CSprites_CreateSprite();
			CSprites_SetSpriteImage( GamePang->balls[i].spr, &GamePang->spritesheetball );
			CSprites_SetSpriteCollisionShape( GamePang->balls[i].spr, SHAPE_CIRCLE, 35, 35, 0, 0, 0 );
			CSprites_SetSpriteColour( GamePang->balls[i].spr, 1, 1, 1, 0.7 );
			Vec2F Scale = GamePang->ballscale;
			Scale.x = Scale.x * size;
			Scale.y = Scale.y * size;
			CSprites_SetSpriteScale( GamePang->balls[i].spr, &Scale );
			CSprites_SetSpriteDepth( GamePang->balls[i].spr, 6 );
			CImage_ImageSize( GamePang->spritesheetball, &GamePang->balls[i].tz );
			GamePang->balls[i].tz.x = (int)(GamePang->balls[i].tz.x * Scale.x);
			GamePang->balls[i].tz.x = (int)(GamePang->balls[i].tz.y * Scale.y);
			GamePang->balls[i].pos.x = x;
			GamePang->balls[i].pos.y = y;
			CSprites_SetSpriteLocation( GamePang->balls[i].spr, &GamePang->balls[i].pos );
			GamePang->balls[i].alive = true;
			GamePang->balls[i].speed = speed * 0.1;
			GamePang->balls[i].force = -fabs( speed );
			GamePang->balls[i].curforce = GamePang->balls[i].force / 3;
			GamePang->balls[i].id = size;
			break;
		}
	}
}

void CGamePang_updateballs( CGamePang* GamePang )
{
	GamePang->levelcleared = true;
	for (int i = 0; i < CGamePang_maxballs; i++)
	{
		if (GamePang->balls[i].alive)
		{
			GamePang->levelcleared = false;
			if (GamePang->balls[i].pos.x + GamePang->balls[i].speed > GamePang->GameBase->screenright)
				if (GamePang->balls[i].speed > 0)
					GamePang->balls[i].speed = -fabs( GamePang->balls[i].speed );

			if (GamePang->balls[i].pos.x + GamePang->balls[i].speed < GamePang->GameBase->screenleft)
				if (GamePang->balls[i].speed < 0)
					GamePang->balls[i].speed = fabs( GamePang->balls[i].speed );

			GamePang->balls[i].pos.x += GamePang->balls[i].speed * 2;

			if (GamePang->balls[i].id == CGamePang_ballbig)
				GamePang->balls[i].curforce += 0.1 * yscale;
			else if (GamePang->balls[i].id == CGamePang_ballmedium)
				GamePang->balls[i].curforce += 0.15 * yscale;
			else if (GamePang->balls[i].id == CGamePang_ballsmall)
				GamePang->balls[i].curforce += 0.25 * yscale;

			GamePang->balls[i].pos.y += GamePang->balls[i].curforce;

			if (GamePang->balls[i].id == CGamePang_ballbig)
				if (GamePang->balls[i].pos.y >= GamePang->GameBase->screenbottom - 135.0 * yscale)
					GamePang->balls[i].curforce = GamePang->balls[i].force;

			if (GamePang->balls[i].id == CGamePang_ballmedium)
				if (GamePang->balls[i].pos.y >= GamePang->GameBase->screenbottom - 100.0 * yscale)
					GamePang->balls[i].curforce = GamePang->balls[i].force;

			if (GamePang->balls[i].id == CGamePang_ballsmall)
				if (GamePang->balls[i].pos.y >= GamePang->GameBase->screenbottom - 75.0 * yscale)
					GamePang->balls[i].curforce = GamePang->balls[i].force;

			CSprites_SetSpriteLocation( GamePang->balls[i].spr, &GamePang->balls[i].pos );

			if (!CGamePang_playerstate( GamePang, CGamePang_playerstatereviving ) && CSprites_DetectSpriteCollision( GamePang->balls[i].spr, GamePang->player.spr ))
			{
				if (!(GameMode == GMGame))
					CGame_AddToScore( -25 );
				GamePang->GameBase->HealthPoints -= 1;
				CGamePang_addplayerstate( GamePang, CGamePang_playerstatereviving );
				CGamePang_remplayerstate( GamePang, CGamePang_playerstateshoot );
				GamePang->player.stateticks = 90;
				CAudio_PlaySound( GamePang->SfxDie, 0 );
			}

			if (GamePang->bullet.alive && (GamePang->bullet.freeze == 0))
			{
				if (CSprites_DetectSpriteCollision( GamePang->balls[i].spr, GamePang->bullet.spr ))
				{
					CGame_AddToScore( GamePang->balls[i].id * 7 );
					CGamePang_destroyball( GamePang, i, false );
					GamePang->bullet.freeze = 4;
					CSprites_SetSpriteAnimation( GamePang->bullet.spr, 0, 1, 10 );
					CAudio_PlaySound( GamePang->SfxPop, 0 );
				}
			}
		}
	}
	if (GamePang->levelcleared)
	{
		if (GamePang->GameBase->level < CGamePang_maxbigballs)
			GamePang->GameBase->level += 1;
		CAudio_PlaySound( GamePang->SfxSucces, 0 );
		CGame_AddToScore( 100 );
		CGamePang_createballs( GamePang );
	}
}

void CGamePang_drawballs( CGamePang* GamePang )
{
	for (int i = 0; i < CGamePang_maxballs; i++)
		if (GamePang->balls[i].alive)
			CSprites_DrawSprite( GamePang->balls[i].spr );
}

void CGamePang_createballs( CGamePang* GamePang )
{
	int added = 0;
	float speed = 10.0 * yscale;
	int step = (int)((GamePang->GameBase->screenright - GamePang->GameBase->screenleft) / (GamePang->GameBase->level + 1)) + 1;
	for (int i = GamePang->GameBase->screenleft; i < GamePang->GameBase->screenright; i += step)
	{
		if ((i > GamePang->GameBase->screenleft) && (i < GamePang->GameBase->screenright))
		{
			CGamePang_createball( GamePang, CGamePang_ballbig, (float)i, 160.0 * yscale, speed );
			speed *= -1;
			added += 1;
			if (added >= GamePang->GameBase->level)
				break;
		}
	}
}

void CGamePang_destroybullet( CGamePang* GamePang )
{
	if (GamePang->bullet.alive)
	{
		CSprites_RemoveSprite( GamePang->bullet.spr );
		GamePang->bullet.alive = false;
	}
}

void CGamePang_createbullet( CGamePang* GamePang )
{
	GamePang->bullet.spr = CSprites_CreateSprite();
	CSprites_SetSpriteImageTiles( GamePang->bullet.spr, &GamePang->spritesheetbullet, 1, 2 );
	CSprites_SetSpriteAnimation( GamePang->bullet.spr, 0, 0, 0 );
	SDL_Point bulletTile;
	CSprites_TileSize( &bulletTile, GamePang->bullet.spr );
	CSprites_SetSpriteCollisionShape( GamePang->bullet.spr, SHAPE_BOX, bulletTile.y - 18.0, bulletTile.x + 160.0, 0, 0, 0 );

	CSprites_SetSpriteRotation( GamePang->bullet.spr, 90 );
	CSprites_SetSpriteScale( GamePang->bullet.spr, &GamePang->bulletscale );
	CSprites_SetSpriteDepth( GamePang->bullet.spr, 3 );
	CSprites_TileSize( &GamePang->bullet.tz, GamePang->bullet.spr );
	GamePang->bullet.tz.x = (int)(GamePang->bullet.tz.x * GamePang->bulletscale.x);
	GamePang->bullet.tz.y = (int)(GamePang->bullet.tz.y * GamePang->bulletscale.y);
	int tmpx = GamePang->bullet.tz.x;
	GamePang->bullet.tz.x = GamePang->bullet.tz.y;
	GamePang->bullet.tz.y = tmpx;
	GamePang->bullet.pos.x = GamePang->player.pos.x;
	GamePang->bullet.pos.y = GamePang->player.pos.y - GamePang->player.tz.y + (GamePang->bullet.tz.y / 2);
	GamePang->bullet.vel.x = 0;
	GamePang->bullet.vel.y = -CGamePang_bulletspeed;
	CSprites_SetSpriteLocation( GamePang->bullet.spr, &GamePang->bullet.pos );
	GamePang->bullet.alive = true;
}

void CGamePang_updatebullet( CGamePang* GamePang )
{
	if (GamePang->bullet.alive)
	{
		if (GamePang->bullet.freeze > 0)
		{
			GamePang->bullet.freeze -= 1;
			if (GamePang->bullet.freeze == 0)
			{
				CGamePang_remplayerstate( GamePang, CGamePang_playerstateshoot );
				CGamePang_destroybullet( GamePang );
			}
		}
		else
		{
			GamePang->bullet.pos.x += GamePang->bullet.vel.x;
			GamePang->bullet.pos.y += GamePang->bullet.vel.y;
			if (GamePang->bullet.pos.y - GamePang->bullet.tz.y / 2 <= GamePang->GameBase->screentop)
			{
				GamePang->bullet.freeze = 6;
				CSprites_SetSpriteAnimation( GamePang->bullet.spr, 0, 1, 10 );
			}
			CSprites_SetSpriteLocation( GamePang->bullet.spr, &GamePang->bullet.pos );
		}
	}
}

void CGamePang_drawbullet( CGamePang* GamePang )
{
	if (GamePang->bullet.alive)
		CSprites_DrawSprite( GamePang->bullet.spr );
}

void CGamePang_destroyplayer( CGamePang* GamePang )
{
	if (GamePang->player.alive)
	{
		CSprites_RemoveSprite( GamePang->player.spr );
		GamePang->player.alive = false;
	}
}

void CGamePang_createplayer( CGamePang* GamePang )
{
	GamePang->player.spr = CSprites_CreateSprite();
	CSprites_SetSpriteImageTiles( GamePang->player.spr, &GamePang->spritesheetplayer, 12, 8 );
	CSprites_SetSpriteAnimation( GamePang->player.spr, 37, 37, 0 );
	SDL_Point playerTile;
	CSprites_TileSize( &playerTile, GamePang->player.spr );
	CSprites_SetSpriteCollisionShape( GamePang->player.spr, SHAPE_BOX, playerTile.x - 24.0, playerTile.y - 14.0, 0, 0, 14 * yscale );

	CSprites_SetSpriteScale( GamePang->player.spr, &GamePang->playerscale );
	CSprites_SetSpriteDepth( GamePang->player.spr, 37 );
	GamePang->player.state = CGamePang_playerstateidle;
	CSprites_TileSize( &GamePang->player.tz, GamePang->player.spr );
	GamePang->player.tz.x = (int)(GamePang->player.tz.x * GamePang->playerscale.x);
	GamePang->player.tz.y = (int)(GamePang->player.tz.y * GamePang->playerscale.y);
	GamePang->player.pos.x = (float)(GamePang->GameBase->screenright - GamePang->GameBase->screenleft) / 2;
	GamePang->player.pos.y = (float)GamePang->GameBase->screenbottom - 10 - GamePang->player.tz.y / 2;
	GamePang->GameBase->HealthPoints = 3;
	CSprites_SetSpriteLocation( GamePang->player.spr, &GamePang->player.pos );
	GamePang->player.alive = true;
	GamePang->player.state = CGamePang_playerstateidle;
}

void CGamePang_addplayerstate( CGamePang* GamePang, int state )
{
	GamePang->player.state |= state;
}

bool CGamePang_playerstate( CGamePang* GamePang, int state )
{
	return (GamePang->player.state & state) == state;
}

void CGamePang_remplayerstate( CGamePang* GamePang, int state )
{
	if ((GamePang->player.state & state) == state)
		GamePang->player.state -= state;
}

void CGamePang_updateplayer( CGamePang* GamePang )
{
	CSprites_SetSpriteVisibility( GamePang->player.spr, GamePang->player.alive );

	if (GamePang->player.alive)
	{
		if (GamePang->player.stateticks > 0)
			GamePang->player.stateticks -= 1;
		else
		{
			if (CGamePang_playerstate( GamePang, CGamePang_playerstateshoot ))
				CGamePang_remplayerstate( GamePang, CGamePang_playerstateshoot );
			else if (CGamePang_playerstate( GamePang, CGamePang_playerstatereviving ))
				CGamePang_remplayerstate( GamePang, CGamePang_playerstatereviving );
		}

		if (!CGamePang_playerstate( GamePang, CGamePang_playerstateshoot ))
		{
			if (CInput_Buttons.ButLeft || CInput_Buttons.ButDpadLeft)
			{
				if (GamePang->player.pos.x - GamePang->player.tz.x / 2 - CGamePang_playerspeed > GamePang->GameBase->screenleft)
				{
					GamePang->player.pos.x -= CGamePang_playerspeed;
					if (!CGamePang_playerstate( GamePang, CGamePang_playerstatemoveleft ))
					{
						CGamePang_addplayerstate( GamePang, CGamePang_playerstatemoveleft );
						CSprites_SetSpriteAnimation( GamePang->player.spr, 12, 14, 10 );
					}
				}
				else
				{
					GamePang->player.pos.x = (float)(GamePang->GameBase->screenleft + GamePang->player.tz.x / 2.0);
					if (CGamePang_playerstate( GamePang, CGamePang_playerstatemoveleft ))
					{
						CGamePang_remplayerstate( GamePang, CGamePang_playerstatemoveleft );
						CSprites_SetSpriteAnimation( GamePang->player.spr, 37, 37, 0 );
					}
				}
			}
			else if (CInput_Buttons.ButRight || CInput_Buttons.ButDpadRight)
			{
				if (GamePang->player.pos.x + GamePang->player.tz.x / 2 + CGamePang_playerspeed < GamePang->GameBase->screenright)
				{
					GamePang->player.pos.x += CGamePang_playerspeed;
					if (!CGamePang_playerstate( GamePang, CGamePang_playerstatemoveright ))
					{
						CGamePang_addplayerstate( GamePang, CGamePang_playerstatemoveright );
						CSprites_SetSpriteAnimation( GamePang->player.spr, 24, 26, 10 );
					}
				}
				else
				{
					GamePang->player.pos.x = (float)(GamePang->GameBase->screenright - GamePang->player.tz.x / 2.0);
					if (CGamePang_playerstate( GamePang, CGamePang_playerstatemoveleft ))
					{
						CGamePang_remplayerstate( GamePang, CGamePang_playerstatemoveright );
						CSprites_SetSpriteAnimation( GamePang->player.spr, 37, 37, 0 );
					}
				}
			}
			else
			{
				CGamePang_remplayerstate( GamePang, CGamePang_playerstatemoveright );
				CGamePang_remplayerstate( GamePang, CGamePang_playerstatemoveleft );
				CSprites_SetSpriteAnimation( GamePang->player.spr, 37, 37, 0 );
			}

			if ((!CGamePang_playerstate( GamePang, CGamePang_playerstatereviving )) && (!CInput_PrevButtons.ButA && CInput_Buttons.ButA))
			{
				if (!GamePang->bullet.alive)
				{
					CGamePang_addplayerstate( GamePang, CGamePang_playerstateshoot );
					CGamePang_remplayerstate( GamePang, CGamePang_playerstatemoveright );
					CGamePang_remplayerstate( GamePang, CGamePang_playerstatemoveleft );
					CSprites_SetSpriteAnimation( GamePang->player.spr, 37, 37, 10 );
					GamePang->player.stateticks = 15;
					CGamePang_createbullet( GamePang );
					CAudio_PlaySound( GamePang->SfxShoot, 0 );
				}
			}
			CSprites_SetSpriteLocation( GamePang->player.spr, &GamePang->player.pos );
		}
	}
	else
	{
		if (GamePang->player.freeze > 0)
			GamePang->player.freeze -= 1;
		else
			GamePang->player.alive = true;
	}
}

void CGamePang_drawplayer( CGamePang* GamePang )
{
	if (GamePang->player.alive)
	{
		if (CGamePang_playerstate( GamePang, CGamePang_playerstatereviving ))
		{
			if (GamePang->player.stateticks % 3 == 0)
				CSprites_DrawSprite( GamePang->player.spr );
		}
		else
			CSprites_DrawSprite( GamePang->player.spr );
	}
}

void CGamePang_DrawBackground( CGamePang* GamePang )
{
	CImage_DrawImage( GamePang->background, 0, NULL, NULL );
}

void CGamePang_init( CGamePang* GamePang )
{
	CGamePang_LoadGraphics( GamePang );
	GamePang->GameBase->level = 1;
	CGamePang_LoadSound( GamePang );
	CGamePang_createplayer( GamePang );
	CGamePang_createballs( GamePang );
	CurrentGameMusicID = GamePang->MusMusic;
	CAudio_PlayMusic( GamePang->MusMusic, -1 );
}

void CGamePang_deinit( CGamePang* GamePang )
{
	CGamePang_destroyplayer( GamePang );
	CGamePang_destroyallballs( GamePang );
	CGamePang_destroybullet( GamePang );
	CGamePang_UnLoadSound( GamePang );
	SubStateCounter = 0;
	SubGameState = SGNone;
	CurrentGameMusicID = -1;
	CGamePang_UnloadGraphics( GamePang );
}

void CGamePang_LoadSound( CGamePang* GamePang )
{
	GamePang->SfxDie = CAudio_LoadSound( "common/die" );
	GamePang->SfxSucces = CAudio_LoadSound( "common/succes" );
	GamePang->SfxShoot = CAudio_LoadSound( "pang/shoot" );
	GamePang->SfxPop = CAudio_LoadSound( "pang/pop" );
	GamePang->MusMusic = CAudio_LoadMusic( "pang/music" );
}

void CGamePang_UnLoadSound( CGamePang* GamePang )
{
	CAudio_StopMusic();
	CAudio_UnLoadMusic( GamePang->MusMusic );
	CAudio_UnLoadSound( GamePang->SfxDie );
	CAudio_UnLoadSound( GamePang->SfxSucces );
	CAudio_UnLoadSound( GamePang->SfxShoot );
	CAudio_UnLoadSound( GamePang->SfxPop );
}

void CGamePang_LoadGraphics( CGamePang* GamePang )
{
	GamePang->background = CImage_LoadImage( "pang/background.png" );
	GamePang->spritesheetplayer = CImage_LoadImage( "pang/character.png" );
	GamePang->spritesheetbullet = CImage_LoadImage( "pang/weapon.png" );
	GamePang->spritesheetball = CImage_LoadImage( "pang/ball.png" );

	CImage_ImageSize( GamePang->spritesheetball, &GamePang->spritesheetballtz );
}

void CGamePang_UnloadGraphics( CGamePang* GamePang )
{
	CImage_UnLoadImage( GamePang->spritesheetplayer );
	CImage_UnLoadImage( GamePang->spritesheetbullet );
	CImage_UnLoadImage( GamePang->spritesheetball );
	CImage_UnLoadImage( GamePang->background );
}

void CGamePang_UpdateObjects( CGamePang* GamePang, bool IsGameState )
{
	if (IsGameState)
	{
		CGamePang_updateplayer( GamePang );
		//2 times for double speed, game went from 60 fps to 30 fps
		CGamePang_updateballs( GamePang );
		CGamePang_updateballs( GamePang );
		CGamePang_updatebullet( GamePang );
	}
}

void CGamePang_UpdateLogic( CGamePang* GamePang )
{
	CGameBase_UpdateLogic( GamePang->GameBase );

	if ((GameState == GSTitleScreenInit) || (SubGameState == SGPauseMenu) || (SubGameState == SGFrame) || (SubGameState == SGGameHelp))
		return;

	CGamePang_UpdateObjects( GamePang, SubGameState == SGGame );
	if (SubGameState == SGGame)
		CSprites_UpdateSprites();
}

bool CGamePang_DrawObjects( CGamePang* GamePang )
{
	CGamePang_drawballs( GamePang );
	CGamePang_drawbullet( GamePang );
	CGamePang_drawplayer( GamePang );
	return false;
}

void CGamePang_Draw( CGamePang* GamePang )
{
	if ((GameState == GSTitleScreenInit) || (SubGameState == SGPauseMenu) || (SubGameState == SGFrame) || (SubGameState == SGGameHelp))
		return;

	CGamePang_DrawBackground( GamePang );
	if (CGamePang_DrawObjects( GamePang ))
		CSprites_DrawSprites();
	CGameBase_DrawScoreBar( GamePang->GameBase );
	CGameBase_DrawSubstateText( GamePang->GameBase );
}
