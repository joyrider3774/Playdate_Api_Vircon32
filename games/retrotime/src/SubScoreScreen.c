/* *****************************************************************************
*  games/retrotime/src/SubScoreScreen.c                                       *
*  --------------------------------------------------------------------------- *
*  See SubScoreScreen.h's own header comment for the QR-code removal.         *
***************************************************************************** */

bool wasnewhighscorecarousel;
bool wasnewhighscoregame;
int prevretrocarouselscore;

void DeInitSubScoreScreen()
{
}

void InitSubScoreScreen()
{
	SubGameState = SGFrame;
	SubStateCounter = 0;
	wasnewhighscorecarousel = false;
	wasnewhighscoregame = false;
	prevretrocarouselscore = RetroCarouselScore;
	if (GameMode == GMRetroCarousel)
		RetroCarouselScore += Scores[Game][GameMode];

	if (RetroCarouselScore > RetroCarouselHighScore)
	{
		RetroCarouselHighScore = RetroCarouselScore;
		wasnewhighscorecarousel = true;
	}

	if (Scores[Game][GameMode] > HighScores[Game][GameMode])
	{
		HighScores[Game][GameMode] = Scores[Game][GameMode];
		wasnewhighscoregame = true;
	}

	CAudio_PlaySound( SfxScore, 0 );
}

bool SubScoreScreen()
{
	bool result = false;
	if (GameState == GSSubScoreInit)
	{
		InitSubScoreScreen();
		GameState -= initDiff;
	}

	if (ActiveGameGameStateId == GSSnake)
		CGameSnake_Draw( GameSnake );
	else if (ActiveGameGameStateId == GSRamIt)
		CGameRamIt_Draw( GameRamIt );
	else if (ActiveGameGameStateId == GSPang)
		CGamePang_Draw( GamePang );
	else if (ActiveGameGameStateId == GSSpaceInvaders)
		CGameInvaders_Draw( GameInvaders );
	else if (ActiveGameGameStateId == GSEddy)
		CGameFastEddy_Draw( GameFastEddy );
	else if (ActiveGameGameStateId == GSBreakout)
		CGameBreakOut_Draw( GameBreakOut );
	else if (ActiveGameGameStateId == GSFrog)
		CGameFrog_Draw( GameFrog );
	else if (ActiveGameGameStateId == GSTetris)
		CGameBlockStacker_Draw( GameBlockStacker );

	if (SubGameState == SGFrame)
	{
		if (SubStateCounter < 16.0)
			SubStateCounter += 0.4;
		else
			SubGameState = SGCalcScore;
	}

	SDL_Point pos = { ScreenWidth / 2, ScreenHeight / 2 };
	float scaleY = SubStateCounter - 3.2;
	if (scaleY < 0.0)
		scaleY = 0.0;
	Vec2F Scale = { SubStateCounter / 4 * xscale, scaleY * yscale };
	CImage_DrawImageFuze( GFXFrameID, 0, true, &pos, 0, &Scale, 255, 255, 255, 240 );

	int[500] TextTmp;
	int* P;

	SDL_Point MedalTz;
	CImage_ImageSize( GFXMedal, &MedalTz );
	Vec2F MedalScale = { 50.0 / MedalTz.y * xscale, 50.0 / MedalTz.y * yscale };

	if (SubGameState == SGCalcScore)
	{
		if ((Game == Games - 1) && (GameMode == GMRetroCarousel))
		{
			P = TextTmp; *P = 0; P = faststrcat( P, "Final Results" );
			int Texw = CFont_TextWidth( "Roboto-Regular", (int)(80.0 * yscale), TextTmp );
			CFont_WriteText( "Roboto-Regular", (int)(80.0 * yscale), TextTmp, (int)((ScreenWidth - Texw) / 2.0), (int)(50.0 * yscale), kColorWhite );

			P = TextTmp; *P = 0; P = faststrcat( P, "-------------------------" );
			Texw = CFont_TextWidth( "Roboto-Regular", (int)(80.0 * yscale), TextTmp );
			CFont_WriteText( "Roboto-Regular", (int)(80.0 * yscale), TextTmp, (int)((ScreenWidth - Texw) / 2.0), (int)(85.0 * yscale), kColorWhite );
		}
		else
		{
			P = TextTmp; *P = 0; P = faststrcat( P, "Results" );
			int Texw = CFont_TextWidth( "Roboto-Regular", (int)(80.0 * yscale), TextTmp );
			CFont_WriteText( "Roboto-Regular", (int)(80.0 * yscale), TextTmp, (int)((ScreenWidth - Texw) / 2.0), (int)(50.0 * yscale), kColorWhite );

			P = TextTmp; *P = 0; P = faststrcat( P, "----------------" );
			Texw = CFont_TextWidth( "Roboto-Regular", (int)(80.0 * yscale), TextTmp );
			CFont_WriteText( "Roboto-Regular", (int)(80.0 * yscale), TextTmp, (int)((ScreenWidth - Texw) / 2.0), (int)(85.0 * yscale), kColorWhite );
		}

		P = TextTmp; *P = 0; P = faststrcat( P, "Game: " ); P = faststrcat( P, GSGames[Game].name );
		CFont_WriteText( "Roboto-Regular", (int)(50.0 * yscale), TextTmp, (int)(150.0 * xscale), (int)(180.0 * yscale), kColorWhite );

		P = TextTmp; *P = 0; P = faststrcat( P, "Game Mode: " ); P = faststrcat( P, GMModes[GameMode].name );
		CFont_WriteText( "Roboto-Regular", (int)(50.0 * yscale), TextTmp, (int)(150.0 * xscale), (int)(225.0 * yscale), kColorWhite );

		if (GameMode == GMRetroCarousel)
		{
			P = TextTmp; *P = 0; P = faststrcat( P, "Previous Rounds Score: " ); P = appendInt( P, prevretrocarouselscore );
			CFont_WriteText( "Roboto-Regular", (int)(50.0 * yscale), TextTmp, (int)(150.0 * xscale), (int)(285.0 * yscale), kColorWhite );

			P = TextTmp; *P = 0; P = faststrcat( P, "Game Score: " ); P = appendInt( P, Scores[Game][GameMode] );
			CFont_WriteText( "Roboto-Regular", (int)(50.0 * yscale), TextTmp, (int)(150.0 * xscale), (int)(330.0 * yscale), kColorWhite );

			P = TextTmp; *P = 0;
			if (Game < Games - 1)
				P = faststrcat( P, "New Total Rounds Score: " );
			else
				P = faststrcat( P, "Final Total Rounds Score: " );
			P = appendInt( P, RetroCarouselScore );
			CFont_WriteText( "Roboto-Regular", (int)(50.0 * yscale), TextTmp, (int)(150.0 * xscale), (int)(375.0 * yscale), kColorWhite );

			if (wasnewhighscoregame)
			{
				P = TextTmp; *P = 0; P = faststrcat( P, "New Game High Score: " ); P = appendInt( P, HighScores[Game][GameMode] );
				CFont_WriteText( "Roboto-Regular", (int)(50.0 * yscale), TextTmp, (int)(150.0 * xscale), (int)(425.0 * yscale), kColorWhite );
				SDL_Point mpos = { (int)(120.0 * xscale), (int)(425.0 * yscale) };
				CImage_DrawImageFuze( GFXMedal, 0, false, &mpos, 0, &MedalScale, 255, 255, 255, 255 );
			}
			else
			{
				P = TextTmp; *P = 0; P = faststrcat( P, "Game High Score: " ); P = appendInt( P, HighScores[Game][GameMode] );
				CFont_WriteText( "Roboto-Regular", (int)(50.0 * yscale), TextTmp, (int)(150.0 * xscale), (int)(425.0 * yscale), kColorWhite );
			}

			if (wasnewhighscorecarousel)
			{
				P = TextTmp; *P = 0; P = faststrcat( P, "New All Rounds High Score: " ); P = appendInt( P, RetroCarouselHighScore );
				CFont_WriteText( "Roboto-Regular", (int)(50.0 * yscale), TextTmp, (int)(150.0 * xscale), (int)(470.0 * yscale), kColorWhite );
				SDL_Point mpos = { (int)(120.0 * xscale), (int)(470.0 * yscale) };
				CImage_DrawImageFuze( GFXMedal, 0, false, &mpos, 0, &MedalScale, 255, 255, 255, 255 );
			}
			else
			{
				P = TextTmp; *P = 0; P = faststrcat( P, "All Rounds High Score: " ); P = appendInt( P, RetroCarouselHighScore );
				CFont_WriteText( "Roboto-Regular", (int)(50.0 * yscale), TextTmp, (int)(150.0 * xscale), (int)(470.0 * yscale), kColorWhite );
			}

			P = TextTmp; *P = 0;
			if (Game < Games - 1)
			{
				P = faststrcat( P, "Press (A) for next game: " );
				P = faststrcat( P, GSGames[Game + 1].name );
			}
			else
				P = faststrcat( P, "Press (A) for titlescreen" );
			int Texw = CFont_TextWidth( "Roboto-Regular", (int)(34.0 * yscale), TextTmp );
			CFont_WriteText( "Roboto-Regular", (int)(34.0 * yscale), TextTmp, (int)((ScreenWidth - Texw) / 2.0), (int)(630.0 * yscale), kColorWhite );
		}
		else
		{
			P = TextTmp; *P = 0; P = faststrcat( P, "Game Score: " ); P = appendInt( P, Scores[Game][GameMode] );
			CFont_WriteText( "Roboto-Regular", (int)(50.0 * yscale), TextTmp, (int)(150.0 * xscale), (int)(285.0 * yscale), kColorWhite );

			if (wasnewhighscoregame)
			{
				P = TextTmp; *P = 0; P = faststrcat( P, "New Game High Score: " ); P = appendInt( P, HighScores[Game][GameMode] );
				CFont_WriteText( "Roboto-Regular", (int)(50.0 * yscale), TextTmp, (int)(150.0 * xscale), (int)(330.0 * yscale), kColorWhite );
				SDL_Point mpos = { (int)(120.0 * xscale), (int)(330.0 * yscale) };
				CImage_DrawImageFuze( GFXMedal, 0, false, &mpos, 0, &MedalScale, 255, 255, 255, 255 );
			}
			else
			{
				P = TextTmp; *P = 0; P = faststrcat( P, "Game High Score: " ); P = appendInt( P, HighScores[Game][GameMode] );
				CFont_WriteText( "Roboto-Regular", (int)(50.0 * yscale), TextTmp, (int)(150.0 * xscale), (int)(330.0 * yscale), kColorWhite );
			}
			P = TextTmp; *P = 0; P = faststrcat( P, "Press (A) for titlescreen" );
			int Texw = CFont_TextWidth( "Roboto-Regular", (int)(34.0 * yscale), TextTmp );
			CFont_WriteText( "Roboto-Regular", (int)(34.0 * yscale), TextTmp, (int)((ScreenWidth - Texw) / 2.0), (int)(630.0 * yscale), kColorWhite );
		}
	}

	if ((!CInput_PrevButtons.ButA && CInput_Buttons.ButA) ||
		(!CInput_PrevButtons.ButBack && CInput_Buttons.ButBack) ||
		(!CInput_PrevButtons.ButStart && CInput_Buttons.ButStart))
	{
		CAudio_PlaySound( SfxSelect, 0 );

		GameState = GSTitleScreenInit;
		if (GameMode == GMRetroCarousel)
			if (Game < Games - 1)
			{
				Game += 1;
				GameState = GSGames[Game].state;
			}

		if (GameState == GSTitleScreenInit)
			CGame_SaveHighScores();

		result = true;
	}
	return result;
}
