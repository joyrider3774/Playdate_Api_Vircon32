/* *****************************************************************************
*  games/retrotime/src/Intro.c                                                *
*  --------------------------------------------------------------------------- *
*  Port of the original Intro.c - `formatString` calls replaced with plain     *
*  string literals/`faststrcat`+`appendInt` (no varargs on this dialect).      *
***************************************************************************** */

int Intro_maxticks = 75;
int Intro_scene = 0;
int Intro_sceneticks = 0;
int Intro_tsize = (int)(70.0 * yscale);

void IntroInit()
{
	Intro_scene = 0;
	Intro_sceneticks = 0;
	Intro_maxticks = 75;
	Intro_tsize = (int)(70.0 * yscale);
}

void Intro()
{
	if (GameState == GSIntroInit)
	{
		IntroInit();
		GameState -= initDiff;
	}

	int w;
	int[200] s;
	int* P;

	pd->graphics->clear( kColorBlack );
	if (Intro_scene == 0)
	{
		P = s; *P = 0; P = faststrcat( P, "Willems Davy aka Joyrider3774" );
		w = CFont_TextWidth( "Roboto-Regular", Intro_tsize, s );
		CFont_WriteText( "Roboto-Regular", Intro_tsize, s, (ScreenWidth - w) / 2, (ScreenHeight - Intro_tsize * 2) / 2, kColorWhite );

		P = s; *P = 0; P = faststrcat( P, "presents" );
		w = CFont_TextWidth( "Roboto-Regular", Intro_tsize, s );
		CFont_WriteText( "Roboto-Regular", Intro_tsize, s, (ScreenWidth - w) / 2, ScreenHeight / 2, kColorWhite );
	}

	if (Intro_scene == 1)
	{
		P = s; *P = 0; P = faststrcat( P, "Retro Time" );
		w = CFont_TextWidth( "Roboto-Regular", Intro_tsize, s );
		CFont_WriteText( "Roboto-Regular", Intro_tsize, s, (ScreenWidth - w) / 2, (int)(40.0 * yscale), kColorWhite );

		P = s; *P = 0; P = faststrcat( P, "A game containing" );
		w = CFont_TextWidth( "Roboto-Regular", Intro_tsize, s );
		CFont_WriteText( "Roboto-Regular", Intro_tsize, s, (ScreenWidth - w) / 2, (int)((ScreenHeight - 3.0 * (Intro_tsize + 10.0 * yscale)) / 2.0), kColorWhite );

		P = s; *P = 0; P = faststrcat( P, "" ); P = appendInt( P, Games ); P = faststrcat( P, " retro based games" );
		w = CFont_TextWidth( "Roboto-Regular", Intro_tsize, s );
		CFont_WriteText( "Roboto-Regular", Intro_tsize, s, (ScreenWidth - w) / 2, (int)((ScreenHeight - 1 * (Intro_tsize + 10.0 * yscale)) / 2.0), kColorWhite );

		P = s; *P = 0; P = faststrcat( P, "playable in " ); P = appendInt( P, Modes ); P = faststrcat( P, " game modes" );
		w = CFont_TextWidth( "Roboto-Regular", Intro_tsize, s );
		CFont_WriteText( "Roboto-Regular", Intro_tsize, s, (ScreenWidth - w) / 2, (int)((ScreenHeight + 1 * (Intro_tsize + 10.0 * yscale)) / 2.0), kColorWhite );
	}

	if (Intro_scene >= 2)
		GameState = GSTitleScreenInit;

	Intro_sceneticks += 1;
	if (Intro_sceneticks >= Intro_maxticks)
	{
		Intro_scene += 1;
		Intro_sceneticks = 0;
	}

	if (CInput_Buttons.ButA || CInput_Buttons.ButB || CInput_Buttons.ButBack || CInput_Buttons.ButStart || (Intro_scene - 2 >= Games))
		GameState = GSTitleScreenInit;
}
