/* *****************************************************************************
*  games/blockdude/src/MainGameLoop.c                                         *
*  --------------------------------------------------------------------------- *
*  Port of the original maingameloop.c. `CSelector`/`LevelEditor` state case   *
*  dropped (see README's "Scope" section); `setupLevels()` (leveldata.h) is    *
*  called once at startup, NOT part of the original game at all - it wires the *
*  two baked level packs' `embedded` arrays into the `Levels[][]` lookup table. *
*  `showFps`'s HUD composed via `pushContext`+`drawText` -> direct screen draw *
*  (same fix as everywhere else in this port needing on-screen text).         *
*  `BatteryMonitoring`/`logPower` telemetry dropped entirely (compile-time      *
*  `false` upstream too - dead code even in the real game).                   *
***************************************************************************** */

void resetGlobals(void)
{
	GameState = GSIntroInit;
	SelectedLevel = 0;
	NeedRedraw = 1;
	AskingQuestionID = -1;
	titleStep = tsMainMenu;
	titleSelection = 0;
	Option = opMusicSound;
	InstalledLevels = 0;
	CurrentLevelPackIndex = 0;
	AskingQuestion = false;
	FreeView = false;
	IntroScreenNr = 1;
	framecounter = 0;
}

void setupGame(void)
{
	resetGlobals();
	registerBlockdudeAssets();
	setupLevels();
	GameState = GSIntroInit;
	initSaveState();
	initSound();
	initMusic();
	setMusicOn(isMusicOnSaveState());
	setSoundOn(isSoundOnSaveState());
	pd->display->setInverted(isInvertedSaveState());
	LoadGraphics();
	LoadFonts();
	WorldParts = CWorldParts_Create();
}

void terminateGame(void)
{
	deInitSound();
	deInitMusic();
	UnLoadGraphics();
	CWorldParts_deinit(WorldParts);
	DestroyMenuItems();
}

int mainLoop(void* ud)
{
	int result = 1;
	prevButtons = currButtons;
	pd->system->getButtonState(&currButtons, NULL, NULL);

	switch (GameState)
	{
		case GSIntro:
		case GSIntroInit:
			Intro();
			break;
		case GSTitleScreen:
		case GSTitleScreenInit:
			TitleScreen();
			break;
		case GSStageSelect:
		case GSStageSelectInit:
			StageSelect();
			break;
		case GSGame:
		case GSGameInit:
			Game();
			break;
		default:
			break;
	}

	DoShowDebugInfo();

	if (showFps)
	{
		Frames++;
		if (pd->system->getCurrentTimeMilliseconds() - FrameTime >= 1000)
		{
			CurrentMs = (1000.0 / Frames);
			Frames = 0;
			FrameTime += 1000;
		}
		int[32] Text;
		strcpy(Text, "");
		appendInt(Text, (int)CurrentMs);
		strcat(Text, "ms");
		pd->graphics->setFont(Mini2X);
		pd->graphics->fillRect(0, 0, pd->graphics->getTextWidth(Mini2X, Text, strlen(Text), kASCIIEncoding, 0), 16, kColorWhite);
		pd->graphics->drawText(Text, strlen(Text), kASCIIEncoding, 0, 0);
	}
	return result;
}
