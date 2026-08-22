/* *****************************************************************************
*  games/retrotime/src/games/CGameBase.c                                      *
*  --------------------------------------------------------------------------- *
*  See CGameBase.h's own header comment.                                      *
***************************************************************************** */

int CGameBase_prevsubgamestate = -1;
float CGameBase_prevsubstatecounter = 0;
int CGameBase_selected = 0;
int CGameBase_selectedmenu = 0;
int CGameBase_maxmenus = 5;
int CGameBase_menutextsize = (int)(60.0 * yscale);
int CGameBase_menuspacing = (int)(85.0 * yscale);
bool CGameBase_readygoplayed = false;

CGameBase* Create_CGameBase( int aGameStateID, bool aUsesLevels )
{
	CGameBase* result = malloc( sizeof( CGameBase ) );

	result->UsesLevels = aUsesLevels;
	result->GameStateID = aGameStateID;
	result->level = 0;
	result->HealthPoints = 0;
	result->SubStateText[0] = 0;
	result->playfieldheight = 0;
	result->playfieldwidth = 0;
	result->screenbottom = 0;
	result->screentop = 0;
	result->screenleft = 0;
	result->screenright = 0;
	return result;
}

void Destroy_CGameBase( CGameBase* GameBase )
{
	free( GameBase );
}

void CGameBase_PauseMenu( CGameBase* GameBase )
{
	if ((CGameBase_prevsubgamestate > -1) && ((SubGameState == SGFrame) || (SubGameState == SGPauseMenu) || (SubGameState == SGGameHelp)))
	{
		CGameBase_selectedmenu = GPGamePauseMenus[Game].menus[CGameBase_selected];

		SDL_Point FramePos = { ScreenWidth / 2, ScreenHeight / 2 };
		Vec2F FrameScale = { 16.0 / 4 * xscale, 12.8 * yscale };
		CImage_DrawImageFuze( GFXFrameID, 0, true, &FramePos, 0, &FrameScale, 255, 255, 255, 255 );
		int[500] Text;
		int* P;

		if (SubGameState == SGPauseMenu)
		{
			P = Text; *P = 0; P = faststrcat( P, "Paused" );
			CFont_WriteText( "Roboto-Regular", (int)(80.0 * yscale), Text, (int)(510.0 * xscale), (int)(50.0 * yscale), kColorWhite );

			for (int i = 0; i < CGameBase_maxmenus; i++)
			{
				int menu = GPGamePauseMenus[Game].menus[i];
				P = Text; *P = 0;
				if (menu == CGameBase_selectedmenu)
					P = faststrcat( P, "> " );
				if (menu == PMSoundVol)
				{
					P = faststrcat( P, PMPauseMenus[menu].name );
					P = appendInt( P, (int)(CAudio_GetVolumeSound() * 100.0 / 128.0) );
					P = faststrcat( P, " %" );
				}
				else if (menu == PMMusicVol)
				{
					P = faststrcat( P, PMPauseMenus[menu].name );
					P = appendInt( P, (int)(CAudio_GetVolumeMusic() * 100.0 / 128.0) );
					P = faststrcat( P, " %" );
				}
				else
					P = faststrcat( P, PMPauseMenus[menu].name );
				CFont_WriteText( "Roboto-Regular", CGameBase_menutextsize, Text, (int)(300.0 * xscale), (int)(185.0 * yscale + i * CGameBase_menuspacing), kColorWhite );
			}

			P = Text; *P = 0; P = faststrcat( P, "Use dpad to switch between options. (A) to select and (B) for back" );
			CFont_WriteText( "Roboto-Regular", (int)(34.0 * yscale), Text, (int)(90.0 * xscale), (int)(630.0 * yscale), kColorWhite );
		}

		if (SubGameState == SGGameHelp)
		{
			P = Text; *P = 0; P = faststrcat( P, "Game Help" );
			CFont_WriteText( "Roboto-Regular", (int)(80.0 * yscale), Text, (int)(485.0 * xscale), (int)(50.0 * yscale), kColorWhite );

			P = Text; *P = 0; P = faststrcat( P, GSGames[Game].name );
			CFont_WriteText( "Roboto-Regular", (int)(50.0 * yscale), Text, (int)(75.0 * xscale), (int)(150.0 * yscale), kColorWhite );

			P = Text; *P = 0; P = faststrcat( P, GSGames[Game].name ); P = faststrcat( P, " " ); P = faststrcat( P, GMModes[GameMode].name );
			P = faststrcat( P, " High Score: " ); P = appendInt( P, HighScores[Game][GameMode] );
			CFont_WriteText( "Roboto-Regular", (int)(38.0 * yscale), Text, (int)(75.0 * xscale), (int)(210.0 * yscale), kColorWhite );

			P = Text; *P = 0; P = faststrcat( P, GSGames[Game].description );
			CFont_WriteText( "Roboto-Regular", (int)(38.0 * yscale), Text, (int)(75.0 * xscale), (int)(255.0 * yscale), kColorWhite );

			P = Text; *P = 0; P = faststrcat( P, "Press (A) or (B) for back" );
			CFont_WriteText( "Roboto-Regular", (int)(34.0 * yscale), Text, (int)(485.0 * xscale), (int)(630.0 * yscale), kColorWhite );
		}

		if (SubGameState == SGGameHelp)
		{
			if ((CInput_Buttons.ButB && !CInput_PrevButtons.ButB) ||
				(CInput_Buttons.ButA && !CInput_PrevButtons.ButA) ||
				(!CInput_PrevButtons.ButBack && CInput_Buttons.ButBack) ||
				(!CInput_PrevButtons.ButStart && CInput_Buttons.ButStart))
			{
				CAudio_PlaySound( SfxBack, 0 );
				SubGameState = SGPauseMenu;
				CGame_StartFade();
				CInput_ResetButtons();
			}
		}

		if (SubGameState == SGPauseMenu)
		{
			if ((!CInput_PrevButtons.ButLeft && CInput_Buttons.ButLeft) || (!CInput_PrevButtons.ButDpadLeft && CInput_Buttons.ButDpadLeft))
			{
				CAudio_PlaySound( SfxSelect, 0 );
				if (CGameBase_selectedmenu == PMSoundVol)
					CAudio_DecVolumeSound();
				else if (CGameBase_selectedmenu == PMMusicVol)
				{
					bool wasplaying = CAudio_IsMusicPlaying();
					CAudio_DecVolumeMusic();
					if (!wasplaying)
						CAudio_PlayMusic( CurrentGameMusicID, -1 );
				}
			}

			if ((!CInput_PrevButtons.ButRight && CInput_Buttons.ButRight) || (!CInput_PrevButtons.ButDpadRight && CInput_Buttons.ButDpadRight))
			{
				CAudio_PlaySound( SfxSelect, 0 );
				if (CGameBase_selectedmenu == PMSoundVol)
					CAudio_IncVolumeSound();
				else if (CGameBase_selectedmenu == PMMusicVol)
				{
					bool wasplaying = CAudio_IsMusicPlaying();
					CAudio_IncVolumeMusic();
					if (!wasplaying)
						CAudio_PlayMusic( CurrentGameMusicID, -1 );
				}
			}

			if ((!CInput_PrevButtons.ButDown && CInput_Buttons.ButDown) || (!CInput_PrevButtons.ButDpadDown && CInput_Buttons.ButDpadDown))
			{
				CAudio_PlaySound( SfxSelect, 0 );
				CGameBase_selected += 1;
				if (CGameBase_selected == CGameBase_maxmenus)
					CGameBase_selected = 0;
			}

			if ((!CInput_PrevButtons.ButUp && CInput_Buttons.ButUp) || (!CInput_PrevButtons.ButDpadUp && CInput_Buttons.ButDpadUp))
			{
				CAudio_PlaySound( SfxSelect, 0 );
				CGameBase_selected -= 1;
				if (CGameBase_selected == -1)
					CGameBase_selected = CGameBase_maxmenus - 1;
			}

			if (!CInput_PrevButtons.ButBack && CInput_Buttons.ButBack)
			{
				CAudio_PlaySound( SfxConfirm, 0 );
				CInput_ResetButtons();
				SubGameState = CGameBase_prevsubgamestate;
				SubStateCounter = CGameBase_prevsubstatecounter;
				CGameBase_prevsubgamestate = -1;
				CGame_StartFade();
			}

			if ((!CInput_PrevButtons.ButA && CInput_Buttons.ButA) || (!CInput_PrevButtons.ButStart && CInput_Buttons.ButStart))
			{
				CAudio_PlaySound( SfxConfirm, 0 );

				if (CGameBase_selectedmenu == PMContinue)
				{
					SubGameState = CGameBase_prevsubgamestate;
					SubStateCounter = CGameBase_prevsubstatecounter;
					CGameBase_prevsubgamestate = -1;
					CInput_ResetButtons();
					CGame_StartFade();
				}
				else if (CGameBase_selectedmenu == PMQuit)
				{
					CGameBase_prevsubgamestate = -1;
					CGame_StartCrossFade( GSTitleScreenInit, SGNone, 3, 500 );
				}
				else if (CGameBase_selectedmenu == PMSoundVol)
					CAudio_IncVolumeSound();
				else if (CGameBase_selectedmenu == PMMusicVol)
				{
					bool wasplaying = CAudio_IsMusicPlaying();
					CAudio_IncVolumeMusic();
					if (!wasplaying)
						CAudio_PlayMusic( CurrentGameMusicID, -1 );
				}
				else if (CGameBase_selectedmenu == PMGameHelp)
				{
					SubGameState = SGGameHelp;
					CInput_ResetButtons();
					CGame_StartFade();
				}
			}
		}
	}
}

void CGameBase_DrawScoreBar( CGameBase* GameBase )
{
	int[1000] Text;
	int* P = Text;
	*P = 0;
	pd->graphics->fillRect( 0, 0, ScreenWidth, ScoreBarHeight, kColorBlack );

	if (GameBase->UsesLevels)
	{
		P = faststrcat( P, "Lev:" );
		P = appendInt( P, GameBase->level );
		P = faststrcat( P, " " );
	}

	if (GameMode == GMGame)
	{
		P = faststrcat( P, "Lives:" ); P = appendInt( P, GameBase->HealthPoints );
		P = faststrcat( P, " Score:" ); P = appendInt( P, Scores[Game][GameMode] );
		P = faststrcat( P, " High:" ); P = appendInt( P, HighScores[Game][GameMode] );
		P = faststrcat( P, " " );
	}
	else if (GameMode == GMRetroCarousel)
	{
		P = faststrcat( P, "Tmr:" ); P = appendInt( P, (int)Timer );
		P = faststrcat( P, " Tot Score:" ); P = appendInt( P, RetroCarouselScore );
		P = faststrcat( P, " Score:" ); P = appendInt( P, Scores[Game][GameMode] );
		P = faststrcat( P, " Prev Tot high:" ); P = appendInt( P, RetroCarouselHighScore );
		P = faststrcat( P, " Prev High:" ); P = appendInt( P, HighScores[Game][GameMode] );
	}
	else
	{
		P = faststrcat( P, "Tmr:" ); P = appendInt( P, (int)Timer );
		P = faststrcat( P, " Score:" ); P = appendInt( P, Scores[Game][GameMode] );
		P = faststrcat( P, " Prev High:" ); P = appendInt( P, HighScores[Game][GameMode] );
		P = faststrcat( P, " " );
	}
	CFont_WriteText( "Roboto-Regular", 11, Text, 0, 0, kColorWhite );
}

void CGameBase_DrawSubstateText( CGameBase* GameBase )
{
	int w = CFont_TextWidth( "Roboto-Regular", 23, GameBase->SubStateText );
	int cx = (int)( GameBase->screenleft + ((GameBase->screenright - GameBase->screenleft) / 2.0) - w / 2.0 );
	int cy = (int)( GameBase->screentop + ((GameBase->screenbottom - GameBase->screentop) / 2.0) - 110.0 * xscale );
	CFont_WriteText( "Roboto-Regular", 23, GameBase->SubStateText, cx - 1, cy - 1, kColorBlack );
	CFont_WriteText( "Roboto-Regular", 23, GameBase->SubStateText, cx - 1, cy + 1, kColorBlack );
	CFont_WriteText( "Roboto-Regular", 23, GameBase->SubStateText, cx + 1, cy - 1, kColorBlack );
	CFont_WriteText( "Roboto-Regular", 23, GameBase->SubStateText, cx + 1, cy + 1, kColorBlack );
	CFont_WriteText( "Roboto-Regular", 23, GameBase->SubStateText, cx, cy, kColorWhite );
}

bool CGameBase_UpdateLogic( CGameBase* GameBase )
{
	bool result = false;
	if ((CGameBase_prevsubgamestate == -1) && (SubGameState == SGGame) && CInput_Buttons.ButBack && !CInput_PrevButtons.ButBack)
	{
		CAudio_PlaySound( SfxConfirm, 0 );
		CGameBase_selected = 0;
		CGameBase_selectedmenu = 0;
		CInput_ResetButtons();
		CGameBase_prevsubgamestate = SubGameState;
		CGameBase_prevsubstatecounter = SubStateCounter;
		SubGameState = SGPauseMenu;
		CGame_StartFade();
	}

	CGameBase_PauseMenu( GameBase );

	if (CGameBase_prevsubgamestate > -1)
		return result;

	if (GameMode == GMGame)
		if (SubGameState == SGGame)
			if (GameBase->HealthPoints == 0)
			{
				SubGameState = SGTimeUp;
				SubStateTime = pd->system->getCurrentTimeMilliseconds() + 750;
				SubStateCounter = 0;
			}

	GameBase->SubStateText[0] = 0;
	if (SubGameState != SGFadeIn)
	{
		if ((SubGameState == SGReadyGo) || (SubGameState == SGTimeUp))
		{
			if (SubStateTime > pd->system->getCurrentTimeMilliseconds())
			{
				if (SubStateCounter >= 0)
				{
					int* P = GameBase->SubStateText;
					*P = 0;
					appendInt( P, (int)SubStateCounter );
					if (SubStateCounter == 2)
						if (!CGameBase_readygoplayed)
						{
							CAudio_PlaySound( SfxReadyGo, 0 );
							CGameBase_readygoplayed = true;
						}

					if (SubStateCounter == 0)
					{
						CGameBase_readygoplayed = false;
						if (SubGameState == SGReadyGo)
							strcpy( GameBase->SubStateText, "GO" );
						else if (GameMode != GMGame)
							strcpy( GameBase->SubStateText, "Time Up" );
						else
							strcpy( GameBase->SubStateText, "Game Over" );
					}
				}
			}
			else
			{
				if (SubStateCounter > 0)
				{
					if (SubStateCounter > 1)
						SubStateTime = pd->system->getCurrentTimeMilliseconds() + 500;
					else
						SubStateTime = pd->system->getCurrentTimeMilliseconds() + 250;
					SubStateCounter -= 1;
				}
				else
				{
					if (SubGameState == SGReadyGo)
					{
						result = true;
						SubGameState = SGGame;
					}
					else
						GameState = GSSubScoreInit;
				}
			}
		}
	}
	return result;
}
