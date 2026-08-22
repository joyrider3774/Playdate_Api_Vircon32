/* *****************************************************************************
*  games/retrotime/src/games/CGameSnake.c                                     *
*  --------------------------------------------------------------------------- *
*  Port of the original CGameSnake.c - see CGameSnake.h's own header comment.  *
***************************************************************************** */

CGameSnake* Create_CGameSnake()
{
	CGameSnake* GameSnake = malloc( sizeof( CGameSnake ) );
	GameSnake->GameBase = Create_CGameBase( GSSnake, false );
	GameSnake->MusMusic = -1;
	GameSnake->SfxFood = -1;
	GameSnake->SfxDie = -1;
	GameSnake->playerdeathtime = 0;
	GameSnake->GameBase->playfieldwidth = CGameSnake_cols * CGameSnake_snakesize;
	GameSnake->GameBase->playfieldheight = CGameSnake_rows * CGameSnake_snakesize;
	GameSnake->GameBase->screenleft = (ScreenWidth - GameSnake->GameBase->playfieldwidth) / 2;
	GameSnake->GameBase->screenright = GameSnake->GameBase->screenleft + GameSnake->GameBase->playfieldwidth;
	GameSnake->GameBase->screentop = (ScreenHeight - GameSnake->GameBase->playfieldheight + ScoreBarHeight) / 2;
	GameSnake->GameBase->screenbottom = GameSnake->GameBase->screentop + GameSnake->GameBase->playfieldheight;
	GameSnake->snakeheadcolor = (LCDColor)&kColorGrey[0];
	GameSnake->snakebodycolor = kColorWhite;
	GameSnake->snakefoodcolor = kColorWhite;

	return GameSnake;
}

void Destroy_CGameSnake( CGameSnake* GameSnake )
{
	Destroy_CGameBase( GameSnake->GameBase );
	free( GameSnake );
}

void CGameSnake_createfood( CGameSnake* GameSnake )
{
	bool bok = false;
	while (!bok)
	{
		GameSnake->food.x = GameSnake->GameBase->screenleft + (rand() % CGameSnake_cols) * CGameSnake_snakesize;
		GameSnake->food.y = GameSnake->GameBase->screentop + (rand() % CGameSnake_rows) * CGameSnake_snakesize;
		bok = !((GameSnake->food.x == GameSnake->head.x) && (GameSnake->food.y == GameSnake->head.y));
		for (int i = 0; i < GameSnake->snakelength; i++)
		{
			bok = bok && !((GameSnake->food.x == GameSnake->body[i].x) && (GameSnake->food.y == GameSnake->body[i].y));
			if (!bok)
				break;
		}
	}
}

void CGameSnake_drawfood( CGameSnake* GameSnake )
{
	pd->graphics->fillRect( GameSnake->food.x, GameSnake->food.y, CGameSnake_snakesize, CGameSnake_snakesize, GameSnake->snakefoodcolor );
}

void CGameSnake_updatefood( CGameSnake* GameSnake )
{
	if ((GameSnake->head.x == GameSnake->food.x) && (GameSnake->head.y == GameSnake->food.y))
	{
		CAudio_PlaySound( GameSnake->SfxFood, 0 );
		GameSnake->snakelength += 1;
		CGameSnake_createfood( GameSnake );
		CGame_AddToScore( GameSnake->snakelength * 2 );
	}
}

void CGameSnake_createsnake( CGameSnake* GameSnake )
{
	GameSnake->playerdeath = false;
	GameSnake->playerdeathtime = 0;
	GameSnake->snakelength = 0;
	GameSnake->head.x = GameSnake->GameBase->screenleft + (CGameSnake_cols / 2) * CGameSnake_snakesize;
	GameSnake->head.y = GameSnake->GameBase->screentop + (CGameSnake_rows / 2) * CGameSnake_snakesize;
	GameSnake->dir.x = 1;
	GameSnake->dir.y = 0;
	GameSnake->ticks = 0;
}

void CGameSnake_drawsnake( CGameSnake* GameSnake )
{
	for (int i = 0; i < GameSnake->snakelength; i++)
		pd->graphics->fillRect( GameSnake->body[i].x, GameSnake->body[i].y, CGameSnake_snakesize, CGameSnake_snakesize, GameSnake->snakebodycolor );

	pd->graphics->fillRect( GameSnake->head.x, GameSnake->head.y, CGameSnake_snakesize, CGameSnake_snakesize, GameSnake->snakeheadcolor );
}

void CGameSnake_updatesnake( CGameSnake* GameSnake )
{
	if (CInput_Buttons.ButLeft || CInput_Buttons.ButDpadLeft)
	{
		if (GameSnake->movedone && (GameSnake->dir.x == 0))
		{
			GameSnake->movedone = false;
			GameSnake->dir.x = -1;
			GameSnake->dir.y = 0;
		}
	}
	else if (CInput_Buttons.ButRight || CInput_Buttons.ButDpadRight)
	{
		if (GameSnake->movedone && (GameSnake->dir.x == 0))
		{
			GameSnake->movedone = false;
			GameSnake->dir.x = 1;
			GameSnake->dir.y = 0;
		}
	}
	else if (CInput_Buttons.ButUp || CInput_Buttons.ButDpadUp)
	{
		if (GameSnake->movedone && (GameSnake->dir.y == 0))
		{
			GameSnake->movedone = false;
			GameSnake->dir.x = 0;
			GameSnake->dir.y = -1;
		}
	}
	else if (CInput_Buttons.ButDown || CInput_Buttons.ButDpadDown)
	{
		if (GameSnake->movedone && (GameSnake->dir.y == 0))
		{
			GameSnake->movedone = false;
			GameSnake->dir.x = 0;
			GameSnake->dir.y = 1;
		}
	}

	GameSnake->ticks += 1;

	if (GameSnake->ticks >= CGameSnake_updateticks)
	{
		GameSnake->movedone = true;
		GameSnake->ticks = 0;
		int i = GameSnake->snakelength;
		while (i >= 1)
		{
			GameSnake->body[i] = GameSnake->body[i - 1];
			i -= 1;
		}
		GameSnake->body[0] = GameSnake->head;
		GameSnake->head.x += GameSnake->dir.x * CGameSnake_snakesize;
		GameSnake->head.y += GameSnake->dir.y * CGameSnake_snakesize;
		if ((GameSnake->head.x < GameSnake->GameBase->screenleft) || (GameSnake->head.x >= GameSnake->GameBase->screenright) ||
			(GameSnake->head.y < GameSnake->GameBase->screentop) || (GameSnake->head.y >= GameSnake->GameBase->screenbottom))
		{
			if (!GameSnake->playerdeath)
			{
				GameSnake->playerdeath = true;
				CAudio_PlaySound( GameSnake->SfxDie, 0 );
				if (!(GameMode == GMGame))
					CGame_AddToScore( -50 );
				GameSnake->playerdeathtime = pd->system->getCurrentTimeMilliseconds() + 500;
			}
		}

		for (int i = 0; i < GameSnake->snakelength; i++)
			if ((GameSnake->head.x == GameSnake->body[i].x) && (GameSnake->head.y == GameSnake->body[i].y))
				if (!GameSnake->playerdeath)
				{
					GameSnake->playerdeath = true;
					GameSnake->playerdeathtime = pd->system->getCurrentTimeMilliseconds() + 500;
				}
	}
}

void CGameSnake_DrawBackground( CGameSnake* GameSnake )
{
	pd->graphics->clear( kColorWhite );
	pd->graphics->fillRect( GameSnake->GameBase->screenleft, GameSnake->GameBase->screentop, GameSnake->GameBase->playfieldwidth, GameSnake->GameBase->playfieldheight, kColorBlack );
}

void CGameSnake_init( CGameSnake* GameSnake )
{
	CGameSnake_createsnake( GameSnake );
	CGameSnake_createfood( GameSnake );

	GameSnake->movedone = true;
	GameSnake->GameBase->HealthPoints = 2;
	CGameSnake_LoadSound( GameSnake );
	CurrentGameMusicID = GameSnake->MusMusic;
	CAudio_PlayMusic( GameSnake->MusMusic, -1 );
}

void CGameSnake_deinit( CGameSnake* GameSnake )
{
	CGameSnake_UnLoadSound( GameSnake );
	SubStateCounter = 0;
	SubGameState = SGNone;
	CurrentGameMusicID = -1;
}

void CGameSnake_LoadSound( CGameSnake* GameSnake )
{
	GameSnake->SfxFood = CAudio_LoadSound( "snakey/food" );
	GameSnake->SfxDie = CAudio_LoadSound( "common/die" );
	GameSnake->MusMusic = CAudio_LoadMusic( "snakey/music" );
}

void CGameSnake_UnLoadSound( CGameSnake* GameSnake )
{
	CAudio_StopMusic();
	CAudio_UnLoadMusic( GameSnake->MusMusic );
	CAudio_UnLoadSound( GameSnake->SfxFood );
	CAudio_UnLoadSound( GameSnake->SfxDie );
}

void CGameSnake_UpdateObjects( CGameSnake* GameSnake, bool IsGameState )
{
	if (IsGameState && !GameSnake->playerdeath)
	{
		CGameSnake_updatesnake( GameSnake );
		CGameSnake_updatefood( GameSnake );
	}
	else if (IsGameState)
	{
		if (GameSnake->GameBase->HealthPoints > 1)
		{
			if (GameSnake->playerdeathtime < pd->system->getCurrentTimeMilliseconds())
			{
				CGameSnake_createsnake( GameSnake );
				CGameSnake_createfood( GameSnake );
				if (GameMode == GMGame)
					GameSnake->GameBase->HealthPoints -= 1;
				SubGameState = SGReadyGo;
				SubStateTime = pd->system->getCurrentTimeMilliseconds() + 500;
			}
		}
		else if (GameMode == GMGame)
			if (GameSnake->GameBase->HealthPoints > 0)
				GameSnake->GameBase->HealthPoints -= 1;
	}
}

void CGameSnake_UpdateLogic( CGameSnake* GameSnake )
{
	CGameBase_UpdateLogic( GameSnake->GameBase );

	if ((GameState == GSTitleScreenInit) || (SubGameState == SGPauseMenu) || (SubGameState == SGFrame) || (SubGameState == SGGameHelp))
		return;

	CGameSnake_UpdateObjects( GameSnake, SubGameState == SGGame );
	if (SubGameState == SGGame)
		CSprites_UpdateSprites();
}

bool CGameSnake_DrawObjects( CGameSnake* GameSnake )
{
	CGameSnake_drawfood( GameSnake );
	CGameSnake_drawsnake( GameSnake );
	return false;
}

void CGameSnake_Draw( CGameSnake* GameSnake )
{
	if ((GameState == GSTitleScreenInit) || (SubGameState == SGPauseMenu) || (SubGameState == SGFrame) || (SubGameState == SGGameHelp))
		return;

	CGameSnake_DrawBackground( GameSnake );
	if (CGameSnake_DrawObjects( GameSnake ))
		CSprites_DrawSprites();
	CGameBase_DrawScoreBar( GameSnake->GameBase );
	CGameBase_DrawSubstateText( GameSnake->GameBase );
}
