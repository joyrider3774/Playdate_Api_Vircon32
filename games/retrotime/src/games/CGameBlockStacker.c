/* *****************************************************************************
*  games/retrotime/src/games/CGameBlockStacker.c                              *
*  --------------------------------------------------------------------------- *
*  Port of the original CGameBlockStacker.c - see CGameBlockStacker.h's own    *
*  header comment. `kColorGrey` cast uses the real-LCDPattern idiom (see       *
*  Common.h). Hard-drop control fix documented in CInput.c's own header        *
*  comment.                                                                   *
***************************************************************************** */

CGameBlockStacker* Create_CGameBlockStacker()
{
	CGameBlockStacker* BlockStacker = malloc( sizeof( CGameBlockStacker ) );
	BlockStacker->GameBase = Create_CGameBase( GSTetris, true );

	BlockStacker->MusMusic = -1;
	BlockStacker->SfxDie = -1;
	BlockStacker->SfxLineClear = -1;
	BlockStacker->SfxDrop = -1;
	BlockStacker->SfxRotate = -1;
	BlockStacker->GameBase->playfieldwidth = CGameBlockStacker_numcols * CGameBlockStacker_blocksize;
	BlockStacker->GameBase->playfieldheight = CGameBlockStacker_numrows * CGameBlockStacker_blocksize;
	BlockStacker->GameBase->screenleft = (ScreenWidth - BlockStacker->GameBase->playfieldwidth) / 2;
	BlockStacker->GameBase->screenright = BlockStacker->GameBase->screenleft + BlockStacker->GameBase->playfieldwidth;
	BlockStacker->GameBase->screentop = ScoreBarHeight + (ScreenHeight - BlockStacker->GameBase->playfieldheight) / 2;
	BlockStacker->GameBase->screenbottom = BlockStacker->GameBase->screentop + BlockStacker->GameBase->playfieldheight;

	return BlockStacker;
}

void Destroy_CGameBlockStacker( CGameBlockStacker* BlockStacker )
{
	Destroy_CGameBase( BlockStacker->GameBase );
	free( BlockStacker );
}

bool CGameBlockStacker_piecefits( CGameBlockStacker* BlockStacker, int tetrimo, int rotation, int posx, int posy )
{
	for (int x = 0; x < 4; x++)
	{
		for (int y = 0; y < 4; y++)
		{
			int piece = y * 4 + x;
			int field = (posy + y) * CGameBlockStacker_numcols + posx + x;

			if ((posx + x >= 0) && (posx + x < CGameBlockStacker_numcols) &&
				(posy + y >= 0) && (posy + y < CGameBlockStacker_numrows) &&
				(tstetrimos[tetrimo][rotation % 4][piece] && (BlockStacker->playfield[field] != -1)))
				return false;
		}
	}
	return true;
}

void CGameBlockStacker_updateplayer( CGameBlockStacker* BlockStacker )
{
	if (CInput_Buttons.ButLeft || CInput_Buttons.ButDpadLeft)
		if (CGameBlockStacker_piecefits( BlockStacker, BlockStacker->currpiece, BlockStacker->rotation, BlockStacker->plrx - 1, BlockStacker->plry ))
			BlockStacker->plrx -= 1;

	if (CInput_Buttons.ButRight || CInput_Buttons.ButDpadRight)
		if (CGameBlockStacker_piecefits( BlockStacker, BlockStacker->currpiece, BlockStacker->rotation, BlockStacker->plrx + 1, BlockStacker->plry ))
			BlockStacker->plrx += 1;

	if (CInput_Buttons.ButDown || CInput_Buttons.ButDpadDown)
		if (CGameBlockStacker_piecefits( BlockStacker, BlockStacker->currpiece, BlockStacker->rotation, BlockStacker->plrx, BlockStacker->plry + 1 ))
			BlockStacker->plry += 1;

	if (CInput_Buttons.ButA)
	{
		if (BlockStacker->rotateblock && CGameBlockStacker_piecefits( BlockStacker, BlockStacker->currpiece, BlockStacker->rotation + 1, BlockStacker->plrx, BlockStacker->plry ))
		{
			CAudio_PlaySound( BlockStacker->SfxRotate, 0 );
			BlockStacker->rotation += 1;
			BlockStacker->rotateblock = false;
		}
	}
	else
		BlockStacker->rotateblock = true;

	if (CInput_Buttons.ButB)
	{
		if (BlockStacker->dropblock)
		{
			while (CGameBlockStacker_piecefits( BlockStacker, BlockStacker->currpiece, BlockStacker->rotation, BlockStacker->plrx, BlockStacker->plry + 1 ))
				BlockStacker->plry += 1;
			BlockStacker->dropblock = false;
			BlockStacker->speedcount = 10000;
		}
	}
	else
		BlockStacker->dropblock = true;
}

void CGameBlockStacker_createplayfield( CGameBlockStacker* BlockStacker )
{
	for (int y = 0; y < CGameBlockStacker_numrows; y++)
		for (int x = 0; x < CGameBlockStacker_numcols; x++)
			if ((x == 0) || (x == CGameBlockStacker_numcols - 1) || (y == CGameBlockStacker_numrows - 1))
				BlockStacker->playfield[y * CGameBlockStacker_numcols + x] = -2;
			else
				BlockStacker->playfield[y * CGameBlockStacker_numcols + x] = -1;
}

void CGameBlockStacker_updateplayfield( CGameBlockStacker* BlockStacker, bool force )
{
	if (BlockStacker->lineclear > -1)
	{
		BlockStacker->lineclear -= 1;

		if (BlockStacker->lineclear == 0)
		{
			int y = CGameBlockStacker_numrows - 2;
			while (y > 0)
			{
				if (BlockStacker->playfield[y * CGameBlockStacker_numcols + 1] == -3)
				{
					int y2 = y;
					while (y2 > 0)
					{
						for (int x = 1; x < CGameBlockStacker_numcols - 1; x++)
							BlockStacker->playfield[y2 * CGameBlockStacker_numcols + x] = BlockStacker->playfield[(y2 - 1) * CGameBlockStacker_numcols + x];
						y2 -= 1;
					}
					for (int x = 1; x < CGameBlockStacker_numcols - 1; x++)
						BlockStacker->playfield[x] = -1;
					y += 1;
				}
				y -= 1;
			}
		}
	}
	else
	{
		BlockStacker->speedcount += 1;

		if (BlockStacker->speedcount % CGameBlockStacker_ticksinputidle == 0)
			CGameBlockStacker_updateplayer( BlockStacker );

		if (force || (BlockStacker->speedcount >= BlockStacker->speed * CGameBlockStacker_ticksidle))
		{
			BlockStacker->speedcount = 0;
			BlockStacker->piececount += 1;
			if (BlockStacker->piececount % 40 == 0)
				if (BlockStacker->speed >= 5)
				{
					BlockStacker->speed -= 1;
					BlockStacker->GameBase->level += 1;
				}

			if (CGameBlockStacker_piecefits( BlockStacker, BlockStacker->currpiece, BlockStacker->rotation, BlockStacker->plrx, BlockStacker->plry + 1 ))
				BlockStacker->plry += 1;
			else
			{
				if (!force)
					CAudio_PlaySound( BlockStacker->SfxDrop, 0 );

				for (int x = 0; x < 4; x++)
					for (int y = 0; y < 4; y++)
					{
						int piece = y * 4 + x;
						if (tstetrimos[BlockStacker->currpiece][BlockStacker->rotation % 4][piece])
							BlockStacker->playfield[(BlockStacker->plry + y) * CGameBlockStacker_numcols + BlockStacker->plrx + x] = BlockStacker->currpiece;
					}

				int numlines = 0;
				bool linedone = true;
				for (int y = 0; y < 4; y++)
				{
					if (BlockStacker->plry + y < CGameBlockStacker_numrows - 1)
					{
						linedone = true;
						for (int x = 1; x < CGameBlockStacker_numcols - 1; x++)
							linedone = linedone && (BlockStacker->playfield[(BlockStacker->plry + y) * CGameBlockStacker_numcols + x] > -1);

						if (linedone)
						{
							numlines += 1;
							for (int x = 1; x < CGameBlockStacker_numcols - 1; x++)
								BlockStacker->playfield[(BlockStacker->plry + y) * CGameBlockStacker_numcols + x] = -3;
						}
					}
				}
				CGame_AddToScore( 7 );

				if (numlines > 0)
				{
					CGame_AddToScore( (1 << numlines) * 20 );
					BlockStacker->lineclear = 30;
					CAudio_PlaySound( BlockStacker->SfxLineClear, 0 );
				}

				BlockStacker->plrx = CGameBlockStacker_numcols / 2 - 2;
				BlockStacker->plry = 0;
				BlockStacker->rotation = 0;
				BlockStacker->currpiece = rand() % 7;

				if (!CGameBlockStacker_piecefits( BlockStacker, BlockStacker->currpiece, BlockStacker->rotation, BlockStacker->plrx, BlockStacker->plry ))
				{
					CAudio_PlaySound( BlockStacker->SfxDie, 0 );
					if (GameMode == GMGame)
					{
						BlockStacker->GameBase->HealthPoints -= 1;
						if (BlockStacker->GameBase->HealthPoints > 0)
						{
							CGameBlockStacker_createplayfield( BlockStacker );
							SubGameState = SGReadyGo;
							SubStateTime = pd->system->getCurrentTimeMilliseconds() + 500;
						}
					}
					else
					{
						CGame_AddToScore( -250 );
						CGameBlockStacker_createplayfield( BlockStacker );
						SubGameState = SGReadyGo;
						SubStateTime = pd->system->getCurrentTimeMilliseconds() + 500;
					}
				}
			}
		}
	}
}

void CGameBlockStacker_drawplayfieldcell( CGameBlockStacker* BlockStacker, int x, int y, int piece )
{
	LCDColor color = kColorWhite;

	if (piece != -1)
	{
		if (piece == -2)
			color = (LCDColor)&kColorGrey[0];

		if (piece == -3)
			color = (LCDColor)&kColorGrey[0];

		int rx = BlockStacker->GameBase->screenleft + x * CGameBlockStacker_blocksize;
		int ry = BlockStacker->GameBase->screentop + y * CGameBlockStacker_blocksize;
		pd->graphics->fillRect( rx, ry, CGameBlockStacker_blocksize, CGameBlockStacker_blocksize, kColorBlack );

		pd->graphics->fillRect( rx + 1, ry + 1, CGameBlockStacker_blocksize - 2, CGameBlockStacker_blocksize - 2, color );
	}
}

void CGameBlockStacker_drawplayfield( CGameBlockStacker* BlockStacker )
{
	for (int x = 0; x < CGameBlockStacker_numcols; x++)
		for (int y = 0; y < CGameBlockStacker_numrows; y++)
		{
			int piece = BlockStacker->playfield[y * CGameBlockStacker_numcols + x];
			CGameBlockStacker_drawplayfieldcell( BlockStacker, x, y, piece );
		}

	for (int x = 0; x < 4; x++)
		for (int y = 0; y < 4; y++)
		{
			int piece = y * 4 + x;
			if (tstetrimos[BlockStacker->currpiece][BlockStacker->rotation % 4][piece])
				CGameBlockStacker_drawplayfieldcell( BlockStacker, BlockStacker->plrx + x, BlockStacker->plry + y, BlockStacker->currpiece );
		}
}

void CGameBlockStacker_DrawBackground( CGameBlockStacker* BlockStacker )
{
	CImage_DrawImage( BlockStacker->background, 0, NULL, NULL );
}

void CGameBlockStacker_init( CGameBlockStacker* BlockStacker )
{
	CGameBlockStacker_LoadGraphics( BlockStacker );
	CGameBlockStacker_LoadSound( BlockStacker );
	CurrentGameMusicID = BlockStacker->MusMusic;
	CAudio_PlayMusic( BlockStacker->MusMusic, -1 );
	BlockStacker->GameBase->HealthPoints = 1;
	BlockStacker->currpiece = rand() % 7;
	BlockStacker->rotation = 0;
	BlockStacker->plrx = CGameBlockStacker_numcols / 2 - 2;
	BlockStacker->plry = 0;
	BlockStacker->speed = 20;
	BlockStacker->speedcount = 0;
	BlockStacker->piececount = 0;
	BlockStacker->rotateblock = true;
	BlockStacker->dropblock = true;
	BlockStacker->GameBase->level = 1;
	BlockStacker->lineclear = 0;
	CGameBlockStacker_createplayfield( BlockStacker );
}

void CGameBlockStacker_LoadGraphics( CGameBlockStacker* BlockStacker )
{
	BlockStacker->background = CImage_LoadImage( "blockstacker/background.png" );
	CImage_ImageSize( BlockStacker->background, &BlockStacker->backgroundtz );
}

void CGameBlockStacker_UnloadGraphics( CGameBlockStacker* BlockStacker )
{
	CImage_UnLoadImage( BlockStacker->background );
}

void CGameBlockStacker_LoadSound( CGameBlockStacker* BlockStacker )
{
	BlockStacker->SfxLineClear = CAudio_LoadSound( "blockstacker/lineclear" );
	BlockStacker->SfxDrop = CAudio_LoadSound( "blockstacker/drop" );
	BlockStacker->SfxRotate = CAudio_LoadSound( "blockstacker/rotate" );
	BlockStacker->MusMusic = CAudio_LoadMusic( "blockstacker/music" );
	BlockStacker->SfxDie = CAudio_LoadSound( "common/die" );
}

void CGameBlockStacker_UnLoadSound( CGameBlockStacker* BlockStacker )
{
	CAudio_StopMusic();
	CAudio_UnLoadMusic( BlockStacker->MusMusic );
	CAudio_UnLoadSound( BlockStacker->SfxLineClear );
	CAudio_UnLoadSound( BlockStacker->SfxDrop );
	CAudio_UnLoadSound( BlockStacker->SfxRotate );
	CAudio_UnLoadSound( BlockStacker->SfxDie );
}

void CGameBlockStacker_deinit( CGameBlockStacker* BlockStacker )
{
	CGameBlockStacker_UnLoadSound( BlockStacker );
	SubStateCounter = 0;
	SubGameState = SGNone;
	CurrentGameMusicID = -1;
	CGameBlockStacker_UnloadGraphics( BlockStacker );
}

void CGameBlockStacker_UpdateLogic( CGameBlockStacker* BlockStacker )
{
	CGameBase_UpdateLogic( BlockStacker->GameBase );

	if ((GameState == GSTitleScreenInit) || (SubGameState == SGPauseMenu) || (SubGameState == SGFrame) || (SubGameState == SGGameHelp))
		return;

	CGameBlockStacker_UpdateObjects( BlockStacker, SubGameState == SGGame );
	if (SubGameState == SGGame)
		CSprites_UpdateSprites();
}

void CGameBlockStacker_UpdateObjects( CGameBlockStacker* BlockStacker, bool IsGameState )
{
	if (IsGameState)
		CGameBlockStacker_updateplayfield( BlockStacker, false );
}

bool CGameBlockStacker_DrawObjects( CGameBlockStacker* BlockStacker )
{
	CGameBlockStacker_drawplayfield( BlockStacker );
	return false;
}

void CGameBlockStacker_Draw( CGameBlockStacker* BlockStacker )
{
	if ((GameState == GSTitleScreenInit) || (SubGameState == SGPauseMenu) || (SubGameState == SGFrame) || (SubGameState == SGGameHelp))
		return;

	CGameBlockStacker_DrawBackground( BlockStacker );
	if (CGameBlockStacker_DrawObjects( BlockStacker ))
		CSprites_DrawSprites();
	CGameBase_DrawScoreBar( BlockStacker->GameBase );
	CGameBase_DrawSubstateText( BlockStacker->GameBase );
}
