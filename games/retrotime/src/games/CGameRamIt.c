/* *****************************************************************************
*  games/retrotime/src/games/CGameRamIt.c                                     *
*  --------------------------------------------------------------------------- *
*  Port of the original CGameRamIt.c - the 10 `LCDPattern` bar colors used     *
*  `0b`-prefixed binary literals ("bad floating point literal" on this         *
*  dialect - same finding as games/pdxlander) - converted to hex.             *
***************************************************************************** */

int[16] kColor1 = { 0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
int[16] kColor2 = { 0x99, 0x66, 0x99, 0x66, 0x99, 0x66, 0x99, 0x66, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
int[16] kColor3 = { 0xEE, 0x77, 0xBB, 0xDC, 0xEE, 0x77, 0xBB, 0xDC, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
int[16] kColor4 = { 0xCC, 0x66, 0x33, 0x98, 0xCC, 0x66, 0x33, 0x98, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
int[16] kColor5 = { 0x88, 0x44, 0x22, 0x11, 0x88, 0x44, 0x22, 0x11, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
int[16] kColor6 = { 0x88, 0x11, 0x22, 0x44, 0x88, 0x11, 0x22, 0x44, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
int[16] kColor7 = { 0xC3, 0xED, 0xB9, 0x91, 0x91, 0xB9, 0xED, 0xC3, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
int[16] kColor8 = { 0xC6, 0xC6, 0xB1, 0xB1, 0x6C, 0x6C, 0x1B, 0x1B, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
int[16] kColor9 = { 0xE7, 0xDB, 0xE7, 0xDB, 0xE7, 0xDB, 0xE7, 0xDB, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
int[16] kColor10 = { 0x92, 0xDB, 0x6D, 0xDB, 0x92, 0xDB, 0x6D, 0xDB, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };

CGameRamIt* Create_CGameRamIt()
{
	CGameRamIt* GameRamIt = malloc( sizeof( CGameRamIt ) );
	GameRamIt->GameBase = Create_CGameBase( GSRamIt, true );
	GameRamIt->bulletalive = false;
	GameRamIt->speed = 0;
	GameRamIt->speedcount = 0;
	GameRamIt->SfxShoot = -1;
	GameRamIt->SfxHit = -1;
	GameRamIt->SfxDie = -1;
	GameRamIt->SfxSucces = -1;
	GameRamIt->MusMusic = -1;
	GameRamIt->riblocksize = (int)(((ScreenHeight - ScoreBarHeight) / (CGameRamIt_numblocks + 1)) - 2 * CGameRamIt_blockspacing);
	GameRamIt->riblocksizespacing = (int)(GameRamIt->riblocksize + 2 * CGameRamIt_blockspacing);
	GameRamIt->GameBase->playfieldwidth = ScreenWidth - GameRamIt->riblocksize;
	GameRamIt->segmentwidth = (int)(((GameRamIt->GameBase->playfieldwidth / 2) / CGameRamIt_blocksegments));
	GameRamIt->GameBase->playfieldheight = CGameRamIt_numblocks * GameRamIt->riblocksizespacing;
	GameRamIt->GameBase->screenleft = (ScreenWidth - GameRamIt->GameBase->playfieldwidth) / 2;
	GameRamIt->GameBase->screenright = GameRamIt->GameBase->screenleft + GameRamIt->GameBase->playfieldwidth;
	GameRamIt->GameBase->screentop = (ScreenHeight - GameRamIt->GameBase->playfieldheight + ScoreBarHeight) / 2;
	GameRamIt->GameBase->screenbottom = GameRamIt->GameBase->screentop + GameRamIt->GameBase->playfieldheight;

	return GameRamIt;
}

void Destroy_CGameRamIt( CGameRamIt* GameRamIt )
{
	Destroy_CGameBase( GameRamIt->GameBase );
	free( GameRamIt );
}

bool CGameRamIt_createbullet( CGameRamIt* GameRamIt )
{
	bool result = false;
	if (!GameRamIt->bulletalive)
	{
		GameRamIt->bulletalive = true;
		GameRamIt->bulletpos = GameRamIt->playerpos;
		GameRamIt->bulletvel.x = (int)(GameRamIt->playerdx * CGameRamIt_bulletspeed);
		GameRamIt->bulletvel.y = 0;
		result = true;
	}
	return result;
}

void CGameRamIt_updatebullet( CGameRamIt* GameRamIt )
{
	if (GameRamIt->bulletalive)
	{
		bool destroybullet = false;
		bool playaudiobullet = false;
		for (int steps = 0; steps < CGameRamIt_bulletsteps; steps++)
		{
			GameRamIt->bulletpos.x += GameRamIt->bulletvel.x;
			GameRamIt->bulletpos.y += GameRamIt->bulletvel.y;
			if (GameRamIt->bulletpos.x + GameRamIt->riblocksize / 2 < GameRamIt->GameBase->screenleft)
				destroybullet = true;
			if (GameRamIt->bulletpos.x - GameRamIt->riblocksize / 2 > GameRamIt->GameBase->screenright)
				destroybullet = true;

			for (int side = 0; side < CGameRamIt_sides; side++)
			{
				for (int block = 0; block < CGameRamIt_numblocks; block++)
				{
					if (GameRamIt->playfield[side][block].segments > 0)
					{
						if ((GameRamIt->bulletpos.y + GameRamIt->riblocksize / 6 >= GameRamIt->GameBase->screentop + block * GameRamIt->riblocksizespacing + CGameRamIt_blockspacing) &&
							(GameRamIt->bulletpos.y - GameRamIt->riblocksize / 6 <= GameRamIt->GameBase->screentop + block * GameRamIt->riblocksizespacing + CGameRamIt_blockspacing + GameRamIt->riblocksize))
						{
							if (side == 0)
							{
								if ((GameRamIt->bulletpos.x - GameRamIt->riblocksize / 2) <= GameRamIt->GameBase->screenleft + GameRamIt->playfield[side][block].segments * GameRamIt->segmentwidth)
								{
									GameRamIt->playfield[side][block].segments -= 1;
									if (GameRamIt->playfield[side][block].segments == 0)
										CGame_AddToScore( (GameRamIt->GameBase->level + 1) * 2 * GameRamIt->playfield[side][block].maxsegments );

									playaudiobullet = true;
									destroybullet = true;
								}
							}
							else
							{
								if ((GameRamIt->bulletpos.x - GameRamIt->riblocksize / 2) >= GameRamIt->GameBase->screenright - GameRamIt->playfield[side][block].segments * GameRamIt->segmentwidth)
								{
									GameRamIt->playfield[side][block].segments -= 1;
									if (GameRamIt->playfield[side][block].segments == 0)
										CGame_AddToScore( (GameRamIt->GameBase->level + 2) * 2 * GameRamIt->playfield[side][block].maxsegments );

									playaudiobullet = true;
									destroybullet = true;
								}
							}
						}
					}
				}
			}

			if (destroybullet)
			{
				if (playaudiobullet)
					CAudio_PlaySound( GameRamIt->SfxHit, 0 );
				GameRamIt->bulletalive = false;
				break;
			}
		}
	}
}

void CGameRamIt_drawbullet( CGameRamIt* GameRamIt )
{
	if (GameRamIt->bulletalive)
		pd->graphics->fillRect( GameRamIt->bulletpos.x - GameRamIt->riblocksize / 2, GameRamIt->bulletpos.y - GameRamIt->riblocksize / 6, GameRamIt->riblocksize, GameRamIt->riblocksize / 3, kColorWhite );
}

void CGameRamIt_createplayer( CGameRamIt* GameRamIt )
{
	GameRamIt->playerpos.x = GameRamIt->GameBase->screenleft + (GameRamIt->GameBase->screenright - GameRamIt->GameBase->screenleft) / 2;
	GameRamIt->playerpos.y = GameRamIt->GameBase->screentop + (GameRamIt->GameBase->screenbottom - GameRamIt->GameBase->screentop) / 2;
	GameRamIt->playerdx = 1;
}

void CGameRamIt_drawplayer( CGameRamIt* GameRamIt )
{
	int rx = (int)(GameRamIt->GameBase->screenleft + (GameRamIt->GameBase->screenright - GameRamIt->GameBase->screenleft - CGameRamIt_playerrailwidth) / 2);
	pd->graphics->fillRect( rx, GameRamIt->GameBase->screentop, (int)CGameRamIt_playerrailwidth, GameRamIt->GameBase->screenbottom - GameRamIt->GameBase->screentop, kColorWhite );

	pd->graphics->fillRect( GameRamIt->playerpos.x - GameRamIt->riblocksize / 2, GameRamIt->playerpos.y - GameRamIt->riblocksize / 2, GameRamIt->riblocksize, GameRamIt->riblocksize, kColorWhite );

	if (GameRamIt->playerdx == 1)
		pd->graphics->fillRect( GameRamIt->playerpos.x + GameRamIt->riblocksize / 2, GameRamIt->playerpos.y - GameRamIt->riblocksize / 4, GameRamIt->riblocksize / 2, GameRamIt->riblocksize / 2, kColorWhite );
	else
		pd->graphics->fillRect( GameRamIt->playerpos.x - GameRamIt->riblocksize, GameRamIt->playerpos.y - GameRamIt->riblocksize / 4, GameRamIt->riblocksize / 2, GameRamIt->riblocksize / 2, kColorWhite );
}

void CGameRamIt_updateplayer( CGameRamIt* GameRamIt )
{
	if (CInput_Buttons.ButLeft || CInput_Buttons.ButDpadLeft)
		GameRamIt->playerdx = -1;

	if (CInput_Buttons.ButRight || CInput_Buttons.ButDpadRight)
		GameRamIt->playerdx = 1;

	if (CInput_Buttons.ButDown || CInput_Buttons.ButDpadDown)
	{
		if (GameRamIt->playerpos.y + GameRamIt->riblocksize / 2 + CGameRamIt_playerspeed < GameRamIt->GameBase->screenbottom)
			GameRamIt->playerpos.y += (int)CGameRamIt_playerspeed;
		else
			GameRamIt->playerpos.y = GameRamIt->GameBase->screenbottom - GameRamIt->riblocksize / 2;
	}

	if (CInput_Buttons.ButUp || CInput_Buttons.ButDpadUp)
	{
		if (GameRamIt->playerpos.y - GameRamIt->riblocksize / 2 - CGameRamIt_playerspeed > GameRamIt->GameBase->screentop)
			GameRamIt->playerpos.y -= (int)CGameRamIt_playerspeed;
		else
			GameRamIt->playerpos.y = GameRamIt->GameBase->screentop + GameRamIt->riblocksize / 2;
	}

	if (CInput_Buttons.ButA && !CInput_PrevButtons.ButA)
		if (CGameRamIt_createbullet( GameRamIt ))
			CAudio_PlaySound( GameRamIt->SfxShoot, 0 );
}

void CGameRamIt_createplayfield( CGameRamIt* GameRamIt )
{
	int prevpiece = -1;
	int piece = -1;
	LCDColor color = kColorWhite;
	for (int side = 0; side < CGameRamIt_sides; side++)
	{
		for (int block = 0; block < CGameRamIt_numblocks; block++)
		{
			while (prevpiece == piece)
				piece = rand() % 17;

			prevpiece = piece;

			if (piece == 0)
				color = kColorWhite;
			else if (piece == 1)
				color = (LCDColor)&kColor1[0];
			else if (piece == 2)
				color = (LCDColor)&kColor2[0];
			else if (piece == 3)
				color = (LCDColor)&kColor3[0];
			else if (piece == 4)
				color = (LCDColor)&kColor4[0];
			else if (piece == 5)
				color = (LCDColor)&kColor5[0];
			else if (piece == 6)
				color = (LCDColor)&kColor6[0];
			else if (piece == 7)
				color = (LCDColor)&kColor7[0];
			else if (piece == 8)
				color = (LCDColor)&kColor8[0];
			else if (piece == 9)
				color = (LCDColor)&kColor9[0];
			else if (piece == 10)
				color = (LCDColor)&kColor10[0];
			else if (piece == 11)
				color = kColorWhite;
			else if (piece == 12)
				color = (LCDColor)&kColor1[0];
			else if (piece == 13)
				color = (LCDColor)&kColor2[0];
			else if (piece == 14)
				color = (LCDColor)&kColor3[0];
			else if (piece == 15)
				color = (LCDColor)&kColor4[0];
			else if (piece == 16)
				color = (LCDColor)&kColor5[0];

			GameRamIt->playfield[side][block].color = color;
			GameRamIt->playfield[side][block].segments = 2;
			GameRamIt->playfield[side][block].maxsegments = 2;
		}
	}
}

void CGameRamIt_updateplayfield( CGameRamIt* GameRamIt, bool force )
{
	GameRamIt->speedcount += 1;

	if (force || (GameRamIt->speedcount >= GameRamIt->speed - ((GameRamIt->GameBase->level - 1) * CGameRamIt_tickslevelmul)))
	{
		GameRamIt->speedcount = 0;
		bool stageclear = true;
		int numalive = 0;
		int side;
		int block;
		for (side = 0; side < CGameRamIt_sides; side++)
			for (block = 0; block < CGameRamIt_numblocks; block++)
				if (GameRamIt->playfield[side][block].segments != 0)
				{
					stageclear = false;
					numalive += 1;
				}

		if (stageclear)
		{
			CAudio_PlaySound( GameRamIt->SfxSucces, 0 );
			CGameRamIt_createplayfield( GameRamIt );
			GameRamIt->GameBase->level += 1;
			CGame_AddToScore( (GameRamIt->GameBase->level - 1) * 100 );
		}

		if (!stageclear)
		{
			int r = 1;
			if (numalive <= 5)
				r = rand() % 2;

			if (r == 1)
			{
				side = rand() % CGameRamIt_sides;
				block = rand() % CGameRamIt_numblocks;
				while (GameRamIt->playfield[side][block].segments == 0)
				{
					side = rand() % CGameRamIt_sides;
					block = rand() % CGameRamIt_numblocks;
				}
				GameRamIt->playfield[side][block].segments += 2;
				if (GameRamIt->playfield[side][block].segments > CGameRamIt_blocksegments)
					GameRamIt->playfield[side][block].segments = CGameRamIt_blocksegments;

				if (GameRamIt->playfield[side][block].segments > GameRamIt->playfield[side][block].maxsegments)
					GameRamIt->playfield[side][block].maxsegments = GameRamIt->playfield[side][block].segments;

				for (side = 0; side < CGameRamIt_sides; side++)
					for (block = 0; block < CGameRamIt_numblocks; block++)
						if (GameRamIt->playfield[side][block].segments == CGameRamIt_blocksegments)
						{
							GameRamIt->playerdeathtime = pd->system->getCurrentTimeMilliseconds() + 500;
							GameRamIt->playerdeath = true;
							CAudio_PlaySound( GameRamIt->SfxDie, 0 );
							break;
						}
			}
		}
	}
}

void CGameRamIt_drawplayfield( CGameRamIt* GameRamIt )
{
	for (int side = 0; side < CGameRamIt_sides; side++)
		for (int block = 0; block < CGameRamIt_numblocks; block++)
		{
			int rx, ry, rw, rh;
			ry = (int)(GameRamIt->GameBase->screentop + block * GameRamIt->riblocksizespacing + CGameRamIt_blockspacing);
			rh = GameRamIt->riblocksize;
			rw = GameRamIt->playfield[side][block].segments * GameRamIt->segmentwidth;
			if (side == 0)
				rx = GameRamIt->GameBase->screenleft;
			else
				rx = GameRamIt->GameBase->screenright - rw;
			pd->graphics->fillRect( rx, ry, rw, rh, GameRamIt->playfield[side][block].color );
		}
}

void CGameRamIt_DrawBackground( CGameRamIt* GameRamIt )
{
	pd->graphics->clear( kColorWhite );
	pd->graphics->fillRect( GameRamIt->GameBase->screenleft, GameRamIt->GameBase->screentop, GameRamIt->GameBase->playfieldwidth, GameRamIt->GameBase->playfieldheight, kColorBlack );
}

void CGameRamIt_init( CGameRamIt* GameRamIt )
{
	GameRamIt->bulletalive = false;
	GameRamIt->speed = CGameRamIt_ticksidle;
	GameRamIt->GameBase->level = 1;
	GameRamIt->playerdeath = false;
	GameRamIt->playerdeathtime = 0;
	CGameRamIt_createplayer( GameRamIt );
	CGameRamIt_createplayfield( GameRamIt );
	GameRamIt->GameBase->HealthPoints = 3;
	CGameRamIt_LoadSound( GameRamIt );
	CurrentGameMusicID = GameRamIt->MusMusic;
	CAudio_PlayMusic( GameRamIt->MusMusic, -1 );
}

void CGameRamIt_deinit( CGameRamIt* GameRamIt )
{
	CGameRamIt_UnLoadSound( GameRamIt );
	SubStateCounter = 0;
	SubGameState = SGNone;
	CurrentGameMusicID = -1;
}

void CGameRamIt_LoadSound( CGameRamIt* GameRamIt )
{
	GameRamIt->SfxShoot = CAudio_LoadSound( "ramit/shoot" );
	GameRamIt->SfxHit = CAudio_LoadSound( "ramit/hit" );
	GameRamIt->SfxDie = CAudio_LoadSound( "common/die" );
	GameRamIt->SfxSucces = CAudio_LoadSound( "common/succes" );
	GameRamIt->MusMusic = CAudio_LoadMusic( "ramit/music" );
}

void CGameRamIt_UnLoadSound( CGameRamIt* GameRamIt )
{
	CAudio_StopMusic();
	CAudio_UnLoadMusic( GameRamIt->MusMusic );
	CAudio_UnLoadSound( GameRamIt->SfxShoot );
	CAudio_UnLoadSound( GameRamIt->SfxHit );
	CAudio_UnLoadSound( GameRamIt->SfxDie );
	CAudio_UnLoadSound( GameRamIt->SfxSucces );
}

void CGameRamIt_UpdateObjects( CGameRamIt* GameRamIt, bool IsGameState )
{
	if (IsGameState)
	{
		if (!GameRamIt->playerdeath)
		{
			CGameRamIt_updateplayer( GameRamIt );
			CGameRamIt_updateplayfield( GameRamIt, false );
			CGameRamIt_updatebullet( GameRamIt );
		}
		else
		{
			if (GameRamIt->GameBase->HealthPoints > 1)
			{
				if (GameRamIt->playerdeathtime < pd->system->getCurrentTimeMilliseconds())
				{
					if (GameMode == GMGame)
						GameRamIt->GameBase->HealthPoints -= 1;

					CGameRamIt_createplayfield( GameRamIt );
					GameRamIt->playerdeath = false;
					SubGameState = SGReadyGo;
					SubStateTime = pd->system->getCurrentTimeMilliseconds() + 500;
				}
			}
			else if (GameMode == GMGame)
				if (GameRamIt->GameBase->HealthPoints > 0)
					GameRamIt->GameBase->HealthPoints -= 1;
		}
	}
}

void CGameRamIt_UpdateLogic( CGameRamIt* GameRamIt )
{
	CGameBase_UpdateLogic( GameRamIt->GameBase );

	if ((GameState == GSTitleScreenInit) || (SubGameState == SGPauseMenu) || (SubGameState == SGFrame) || (SubGameState == SGGameHelp))
		return;

	CGameRamIt_UpdateObjects( GameRamIt, SubGameState == SGGame );
	if (SubGameState == SGGame)
		CSprites_UpdateSprites();
}

bool CGameRamIt_DrawObjects( CGameRamIt* GameRamIt )
{
	CGameRamIt_drawbullet( GameRamIt );
	CGameRamIt_drawplayer( GameRamIt );
	CGameRamIt_drawplayfield( GameRamIt );
	return false;
}

void CGameRamIt_Draw( CGameRamIt* GameRamIt )
{
	if ((GameState == GSTitleScreenInit) || (SubGameState == SGPauseMenu) || (SubGameState == SGFrame) || (SubGameState == SGGameHelp))
		return;

	CGameRamIt_DrawBackground( GameRamIt );
	if (CGameRamIt_DrawObjects( GameRamIt ))
		CSprites_DrawSprites();
	CGameBase_DrawScoreBar( GameRamIt->GameBase );
	CGameBase_DrawSubstateText( GameRamIt->GameBase );
}
