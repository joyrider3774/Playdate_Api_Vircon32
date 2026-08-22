/* *****************************************************************************
*  games/retrotime/src/TitleScreen.c                                          *
*  --------------------------------------------------------------------------- *
*  Port of the original TitleScreen.c - `formatString` calls replaced with     *
*  `faststrcat`/`appendInt` (no varargs on this dialect), top-level `switch    *
*  (CurrentMainMenu)` rewritten to if/else-if (this whole function is reached   *
*  every frame through `setUpdateCallback` via CGame_MainLoop -> TitleScreen -  *
*  see CGame.c's own header comment for why a switch here is a confirmed CPU-   *
*  hang risk on this platform, not just a style choice).                       *
*                                                                              *
*  Real, deliberate visual adaptation: upstream highlights the selected menu   *
*  item by drawing it in white vs. a dimmed `kColorGrey` LCDPattern - this      *
*  shim can't recolor a registered custom font's already-baked ink at draw     *
*  time (the same limitation behind every other port's "black-on-black"        *
*  font-color bugs, see CLAUDE.md). Rather than silently drop the selection    *
*  indicator (menus would be unusable - no way to see what's selected), every   *
*  menu list here prefixes the currently-selected item with "> " instead -     *
*  a real, working substitute for the missing color cue, not a cosmetic       *
*  nicety.                                                                    *
***************************************************************************** */

int SelectedMenu = 0;
int CurrentMainMenu = -1;
int SelMenu = 0;
int SelOptions = 0;

int menutextsize = (int)(60.0 * yscale);
int menuspacing = (int)(90.0 * yscale);

void ResetGlobalsTitleScreen()
{
	SelectedMenu = 0;
	CurrentMainMenu = -1;
	SelMenu = 0;
	SelOptions = 0;
}

void InitTitleScreen()
{
	CAudio_PlayMusic( MusMenu, -1 );
	CGame_StartCrossFade( GameState, SGNone, 0, 0 );
}

void TitleScreen_DrawOptions()
{
	int selectedmenu = OMOptionMenus[SelOptions].menu;
	int[400] Text;
	int* P = Text;
	*P = 0;
	P = faststrcat( P, "Options" );
	CFont_WriteText( "Roboto-Regular", (int)(80.0 * yscale), Text, (int)(525.0 * xscale), (int)(50.0 * yscale), kColorWhite );

	for (int i = 0; i < OptionMenus; i++)
	{
		int menu = OMOptionMenus[i].menu;
		P = Text;
		*P = 0;
		if (menu == selectedmenu)
			P = faststrcat( P, "> " );
		if (menu == OMSoundVol)
		{
			P = faststrcat( P, OMOptionMenus[menu].name );
			P = appendInt( P, (int)(CAudio_GetVolumeSound() * 100 / 128) );
			P = faststrcat( P, "%" );
		}
		else if (menu == OMMusicVol)
		{
			P = faststrcat( P, OMOptionMenus[menu].name );
			P = appendInt( P, (int)(CAudio_GetVolumeMusic() * 100 / 128) );
			P = faststrcat( P, "%" );
		}
		else
			P = faststrcat( P, OMOptionMenus[menu].name );
		CFont_WriteText( "Roboto-Regular", menutextsize, Text, (int)(300.0 * xscale), (int)(185.0 * yscale + i * menuspacing), kColorWhite );
	}

	P = Text; *P = 0; P = faststrcat( P, "Use dpad to switch between options. (A) to select and (B) for back" );
	CFont_WriteText( "Roboto-Regular", (int)(34.0 * yscale), Text, (int)(90.0 * xscale), (int)(630.0 * yscale), kColorWhite );

	if ((!CInput_PrevButtons.ButDown && CInput_Buttons.ButDown) || (!CInput_PrevButtons.ButDpadDown && CInput_Buttons.ButDpadDown))
	{
		CAudio_PlaySound( SfxSelect, 0 );
		SelOptions += 1;
		if (SelOptions == OptionMenus)
			SelOptions = 0;
	}

	if ((!CInput_PrevButtons.ButUp && CInput_Buttons.ButUp) || (!CInput_PrevButtons.ButDpadUp && CInput_Buttons.ButDpadUp))
	{
		CAudio_PlaySound( SfxSelect, 0 );
		SelOptions -= 1;
		if (SelOptions == -1)
			SelOptions = OptionMenus - 1;
	}

	if ((!CInput_PrevButtons.ButLeft && CInput_Buttons.ButLeft) || (!CInput_PrevButtons.ButDpadLeft && CInput_Buttons.ButDpadLeft))
	{
		CAudio_PlaySound( SfxSelect, 0 );
		bool wasplaying;
		if (selectedmenu == OMSoundVol)
			CAudio_DecVolumeSound();
		else if (selectedmenu == OMMusicVol)
		{
			wasplaying = CAudio_IsMusicPlaying();
			CAudio_DecVolumeMusic();
			if (!wasplaying)
				CAudio_PlayMusic( MusMenu, -1 );
		}
	}

	if ((!CInput_PrevButtons.ButRight && CInput_Buttons.ButRight) || (!CInput_PrevButtons.ButDpadRight && CInput_Buttons.ButDpadRight))
	{
		CAudio_PlaySound( SfxSelect, 0 );
		bool wasplaying;
		if (selectedmenu == OMSoundVol)
			CAudio_IncVolumeSound();
		else if (selectedmenu == OMMusicVol)
		{
			wasplaying = CAudio_IsMusicPlaying();
			CAudio_IncVolumeMusic();
			if (!wasplaying)
				CAudio_PlayMusic( MusMenu, -1 );
		}
	}

	if ((!CInput_PrevButtons.ButBack && CInput_Buttons.ButBack) || (!CInput_PrevButtons.ButB && CInput_Buttons.ButB))
	{
		CAudio_PlaySound( SfxBack, 0 );
		CGame_StartFade();
		CurrentMainMenu = -1;
		CGame_SaveSettings();
	}

	if ((!CInput_PrevButtons.ButStart && CInput_Buttons.ButStart) || (!CInput_PrevButtons.ButA && CInput_Buttons.ButA))
	{
		CAudio_PlaySound( SfxSelect, 0 );
		bool wasplaying;
		if (selectedmenu == OMBack)
		{
			CurrentMainMenu = -1;
			CGame_StartFade();
			CGame_SaveSettings();
		}
		else if (selectedmenu == OMResetHighScores)
		{
			CGame_ResetHighScores();
			CGame_SaveHighScores();
		}
		else if (selectedmenu == OMSoundVol)
			CAudio_IncVolumeSound();
		else if (selectedmenu == OMMusicVol)
		{
			wasplaying = CAudio_IsMusicPlaying();
			CAudio_IncVolumeMusic();
			if (!wasplaying)
				CAudio_PlayMusic( MusMenu, -1 );
		}
	}
}

void TitleScreen_DrawHelp()
{
	int[900] Text;
	int* P = Text;
	*P = 0;
	P = faststrcat( P, "Help" );
	CFont_WriteText( "Roboto-Regular", (int)(80.0 * yscale), Text, (int)(560.0 * xscale), (int)(50.0 * yscale), kColorWhite );

	P = Text; *P = 0;
	P = faststrcat( P, "Retro time is a collection of retro games, each playable in different\n" );
	P = faststrcat( P, "game modes.\n\n" );
	P = faststrcat( P, "You can control players in games with the dpad. Extra actions are\n" );
	P = faststrcat( P, "available, using (A), depending on the game.\n\n" );
	P = faststrcat( P, "During gameplay you can access the pause menu, by pressing\n" );
	P = faststrcat( P, "(B) button. Pressing it again will resume gameplay.\n\n" );
	P = faststrcat( P, "There are 3 game modes: Retro Carousel, Time Attack and\n" );
	P = faststrcat( P, "Lives mode." );
	int tw = CFont_TextWidth( "Roboto-Regular", (int)(38.0 * yscale), Text );
	CFont_WriteText( "Roboto-Regular", (int)(38.0 * yscale), Text, (int)((ScreenWidth - tw) / 2.0), (int)(140.0 * yscale), kColorWhite );

	if ((!CInput_PrevButtons.ButA && CInput_Buttons.ButA) || (!CInput_PrevButtons.ButB && CInput_Buttons.ButB) ||
		(!CInput_PrevButtons.ButBack && CInput_Buttons.ButBack) || (!CInput_PrevButtons.ButStart && CInput_Buttons.ButStart))
	{
		CAudio_PlaySound( SfxBack, 0 );
		CGame_StartFade();
		CurrentMainMenu = -1;
	}
}

void TitleScreen_DrawCredits()
{
	int[900] Text;
	int* P = Text;
	*P = 0;
	P = faststrcat( P, "Credits" );
	CFont_WriteText( "Roboto-Regular", (int)(80.0 * yscale), Text, (int)(500.0 * xscale), (int)(50.0 * yscale), kColorWhite );

	P = Text; *P = 0;
	P = faststrcat( P, "Block Stacker code is heavily inspired on this video from one lone\n" );
	P = faststrcat( P, "coder (javidx9) with my own adaptations: https://youtu.be/8OK8_tHeCIA\n" );
	P = faststrcat( P, "Snakey code is based on an edureka article (by Wajiha Urooj) about making\n" );
	P = faststrcat( P, "python snake: https://www.edureka.co/blog/snake-game-with-pygame\n" );
	P = faststrcat( P, "Brick Breaker ball / block collision uses a detection seen in wireframe\n" );
	P = faststrcat( P, "magazine nr 11: https://wireframe.raspberrypi.org\n" );
	P = faststrcat( P, "Toady water and grass background tiles have been created by me,\n" );
	P = faststrcat( P, "Willems Davy aka joyrider3774 feel free to use them. Music is\n" );
	P = faststrcat( P, "created, payed and owned by me using Strofe: https://www.strofe.com\n" );
	P = faststrcat( P, "All other assets (including sound) come from either payed or free\n" );
	P = faststrcat( P, "asset packs. For a complete list check the github or itch.io page:\n" );
	P = faststrcat( P, "https://github.com/joyrider3774/RetroTime or\n" );
	P = faststrcat( P, "https://joyrider3774.itch.io/retrotime\n" );

	int tw = CFont_TextWidth( "Roboto-Regular", (int)(35.0 * yscale), Text );
	CFont_WriteText( "Roboto-Regular", (int)(35.0 * yscale), Text, (int)((ScreenWidth - tw) / 2.0), (int)(140.0 * yscale), kColorWhite );

	if ((!CInput_PrevButtons.ButA && CInput_Buttons.ButA) || (!CInput_PrevButtons.ButB && CInput_Buttons.ButB) ||
		(!CInput_PrevButtons.ButBack && CInput_Buttons.ButBack) || (!CInput_PrevButtons.ButStart && CInput_Buttons.ButStart))
	{
		CAudio_PlaySound( SfxBack, 0 );
		CGame_StartFade();
		CurrentMainMenu = -1;
	}
}

void TitleScreen_DrawHighScores()
{
	int[300] Text;
	int* P = Text;
	*P = 0;
	P = faststrcat( P, "High Scores" );
	CFont_WriteText( "Roboto-Regular", (int)(80.0 * yscale), Text, (int)(400.0 * xscale), (int)(50.0 * yscale), kColorWhite );

	P = Text; *P = 0; P = faststrcat( P, "Retro Carousel Total highscore: " ); P = appendInt( P, RetroCarouselHighScore );
	CFont_WriteText( "Roboto-Regular", (int)(50.0 * yscale), Text, (int)(150.0 * xscale), (int)(195.0 * yscale), kColorWhite );

	CFont_WriteText( "Roboto-Regular", (int)(50.0 * yscale), GSGames[Game].name, (int)(150.0 * xscale), (int)(290.0 * yscale), kColorWhite );

	for (int mode = 0; mode < Modes; mode++)
	{
		P = Text; *P = 0;
		P = faststrcat( P, GMModes[mode].name );
		P = faststrcat( P, ": " );
		P = appendInt( P, HighScores[Game][mode] );
		CFont_WriteText( "Roboto-Regular", (int)(50.0 * yscale), Text, (int)(150.0 * xscale), (int)((350 + mode * 46) * yscale), kColorWhite );
	}

	P = Text; *P = 0; P = faststrcat( P, "Use dpad or (A) to switch between games. (B) for back" );
	CFont_WriteText( "Roboto-Regular", (int)(34.0 * yscale), Text, (int)(200.0 * xscale), (int)(630.0 * yscale), kColorWhite );

	if ((!CInput_PrevButtons.ButBack && CInput_Buttons.ButBack) || (!CInput_PrevButtons.ButB && CInput_Buttons.ButB))
	{
		CAudio_PlaySound( SfxBack, 0 );
		CGame_StartFade();
		CurrentMainMenu = -1;
	}

	if ((!CInput_PrevButtons.ButStart && CInput_Buttons.ButStart) || (!CInput_PrevButtons.ButRight && CInput_Buttons.ButRight) ||
		(!CInput_PrevButtons.ButDpadRight && CInput_Buttons.ButDpadRight) || (!CInput_PrevButtons.ButA && CInput_Buttons.ButA))
	{
		CAudio_PlaySound( SfxSelect, 0 );
		Game += 1;
		if (Game == Games)
			Game = 0;
	}

	if ((!CInput_PrevButtons.ButLeft && CInput_Buttons.ButLeft) || (!CInput_PrevButtons.ButDpadLeft && CInput_Buttons.ButDpadLeft))
	{
		CAudio_PlaySound( SfxSelect, 0 );
		Game -= 1;
		if (Game == -1)
			Game = Games - 1;
	}
}

void TitleScreen_DrawSelectGame()
{
	int gamestate = GSGames[Game].state;
	int[300] Text;
	int* P = Text;
	*P = 0;
	P = faststrcat( P, "Select Game" );
	CFont_WriteText( "Roboto-Regular", (int)(80.0 * yscale), Text, (int)(465.0 * xscale), (int)(50.0 * yscale), kColorWhite );

	CFont_WriteText( "Roboto-Regular", (int)(50.0 * yscale), GSGames[Game].name, (int)(50.0 * xscale), (int)(120.0 * yscale), kColorWhite );

	P = Text; *P = 0; P = faststrcat( P, GMModes[GameMode].name ); P = faststrcat( P, " High Score: " ); P = appendInt( P, HighScores[Game][GameMode] );
	CFont_WriteText( "Roboto-Regular", (int)(40.0 * yscale), Text, (int)(50.0 * xscale), (int)(170.0 * yscale), kColorWhite );

	CFont_WriteText( "Roboto-Regular", (int)(38.0 * yscale), GSGames[Game].description, (int)(50.0 * xscale), (int)(230.0 * yscale), kColorWhite );

	P = Text; *P = 0; P = faststrcat( P, "Use dpad to switch between games. (A) to select and (B) for back" );
	CFont_WriteText( "Roboto-Regular", (int)(34.0 * yscale), Text, (int)(90.0 * xscale), (int)(630.0 * yscale), kColorWhite );

	if ((!CInput_PrevButtons.ButBack && CInput_Buttons.ButBack) || (!CInput_PrevButtons.ButB && CInput_Buttons.ButB))
	{
		CAudio_PlaySound( SfxBack, 0 );
		CurrentMainMenu = MMSelectGameMode;
		CGame_StartFade();
	}

	if ((!CInput_PrevButtons.ButStart && CInput_Buttons.ButStart) || (!CInput_PrevButtons.ButA && CInput_Buttons.ButA))
	{
		CAudio_PlaySound( SfxConfirm, 0 );
		CGame_StartFade();
		GameState = gamestate;
		CGame_ResetScores();
		CurrentMainMenu = -1;
		CInput_ResetButtons();
	}

	if ((!CInput_PrevButtons.ButLeft && CInput_Buttons.ButLeft) || (!CInput_PrevButtons.ButDpadLeft && CInput_Buttons.ButDpadLeft))
	{
		CAudio_PlaySound( SfxSelect, 0 );
		Game -= 1;
		if (Game == -1)
			Game = Games - 1;
	}
	if ((!CInput_PrevButtons.ButRight && CInput_Buttons.ButRight) || (!CInput_PrevButtons.ButDpadRight && CInput_Buttons.ButDpadRight))
	{
		CAudio_PlaySound( SfxSelect, 0 );
		Game += 1;
		if (Game == Games)
			Game = 0;
	}
}

void TitleScreen_DrawSelectGameMode()
{
	int[300] Text;
	int* P = Text;
	*P = 0;
	P = faststrcat( P, "Select Game Mode" );
	CFont_WriteText( "Roboto-Regular", (int)(80.0 * yscale), Text, (int)(285.0 * xscale), (int)(50.0 * yscale), kColorWhite );

	for (int i = 0; i < Modes; i++)
	{
		int ModeIterator = GMModes[i].mode;
		P = Text; *P = 0;
		if (ModeIterator == GameMode)
			P = faststrcat( P, "> " );
		P = faststrcat( P, GMModes[i].name );
		CFont_WriteText( "Roboto-Regular", menutextsize, Text, (int)(470.0 * xscale), (int)(135.0 * yscale + i * menuspacing), kColorWhite );
	}

	CFont_WriteText( "Roboto-Regular", (int)(40.0 * yscale), GMModes[GameMode].description, (int)(90.0 * xscale), (int)(400.0 * yscale), kColorWhite );

	P = Text; *P = 0; P = faststrcat( P, "Use dpad to switch between game modes. (A) to select and (B) for back" );
	CFont_WriteText( "Roboto-Regular", (int)(34.0 * yscale), Text, (int)(90.0 * xscale), (int)(630.0 * yscale), kColorWhite );

	if ((!CInput_PrevButtons.ButDown && CInput_Buttons.ButDown) || (!CInput_PrevButtons.ButDpadDown && CInput_Buttons.ButDpadDown))
	{
		CAudio_PlaySound( SfxSelect, 0 );
		GameMode += 1;
		if (GameMode == Modes)
			GameMode = 0;
	}

	if ((!CInput_PrevButtons.ButUp && CInput_Buttons.ButUp) || (!CInput_PrevButtons.ButDpadUp && CInput_Buttons.ButDpadUp))
	{
		CAudio_PlaySound( SfxSelect, 0 );
		GameMode -= 1;
		if (GameMode == -1)
			GameMode = Modes - 1;
	}

	if ((!CInput_PrevButtons.ButB && CInput_Buttons.ButB) || (!CInput_PrevButtons.ButBack && CInput_Buttons.ButBack))
	{
		CAudio_PlaySound( SfxBack, 0 );
		CurrentMainMenu = -1;
		CGame_StartFade();
	}

	if ((!CInput_PrevButtons.ButStart && CInput_Buttons.ButStart) || (!CInput_PrevButtons.ButA && CInput_Buttons.ButA))
	{
		CAudio_PlaySound( SfxConfirm, 0 );

		if (GameMode == GMRetroCarousel)
		{
			Game = 0;
			CGame_ResetScores();
			CurrentMainMenu = -1;
			GameState = GSGames[Game].state;
		}
		else
			CurrentMainMenu = MMSelectGame;
		CGame_StartFade();
	}
}

void TitleScreen_DrawMainMenu()
{
	SelMenu = MMMainMenus[SelectedMenu].menu;

	int[300] Text;
	int* P = Text;
	*P = 0;
	P = faststrcat( P, "Retro Time" );
	CFont_WriteText( "Roboto-Regular", (int)(80.0 * yscale), Text, (int)(465.0 * xscale), (int)(50.0 * yscale), kColorWhite );

	for (int i = 0; i < MainMenus; i++)
	{
		int MenuIterator = MMMainMenus[i].menu;
		P = Text; *P = 0;
		if (MenuIterator == SelMenu)
			P = faststrcat( P, "> " );
		P = faststrcat( P, MMMainMenus[i].name );
		CFont_WriteText( "Roboto-Regular", menutextsize, Text, (int)(500.0 * xscale), (int)(180.0 * yscale + i * menuspacing), kColorWhite );
	}

	if ((!CInput_PrevButtons.ButDown && CInput_Buttons.ButDown) || (!CInput_PrevButtons.ButDpadDown && CInput_Buttons.ButDpadDown))
	{
		CAudio_PlaySound( SfxSelect, 0 );
		SelectedMenu += 1;
		if (SelectedMenu == MainMenus)
			SelectedMenu = 0;
	}

	if ((!CInput_PrevButtons.ButUp && CInput_Buttons.ButUp) || (!CInput_PrevButtons.ButDpadUp && CInput_Buttons.ButDpadUp))
	{
		CAudio_PlaySound( SfxSelect, 0 );
		SelectedMenu -= 1;
		if (SelectedMenu == -1)
			SelectedMenu = MainMenus - 1;
	}

	if ((!CInput_PrevButtons.ButStart && CInput_Buttons.ButStart) || (!CInput_PrevButtons.ButA && CInput_Buttons.ButA))
	{
		CGame_StartFade();
		CurrentMainMenu = SelMenu;
		CAudio_PlaySound( SfxConfirm, 0 );

		if (SelMenu == MMStart)
			CurrentMainMenu = MMSelectGameMode;
	}
}

void TitleScreen()
{
	if (GameState == GSTitleScreenInit)
	{
		InitTitleScreen();
		GameState -= initDiff;
	}

	CGame_DrawTitleBackground();

	SDL_Point FramePos = { ScreenWidth / 2, ScreenHeight / 2 };
	Vec2F FrameScale = { 16.0 / 4 * xscale, 12.8 * yscale };
	CImage_DrawImageFuze( GFXFrameID, 0, true, &FramePos, 0, &FrameScale, 255, 255, 255, 255 );

	if (CurrentMainMenu == MMOptions)
		TitleScreen_DrawOptions();
	else if (CurrentMainMenu == MMHelp)
		TitleScreen_DrawHelp();
	else if (CurrentMainMenu == MMCredits)
		TitleScreen_DrawCredits();
	else if (CurrentMainMenu == MMHighScores)
		TitleScreen_DrawHighScores();
	else if (CurrentMainMenu == MMSelectGame)
		TitleScreen_DrawSelectGame();
	else if (CurrentMainMenu == MMSelectGameMode)
		TitleScreen_DrawSelectGameMode();
	else
		TitleScreen_DrawMainMenu();
}
