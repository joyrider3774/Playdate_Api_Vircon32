/* *****************************************************************************
*  games/blockdude/src/TitleScreenState.c                                     *
*  --------------------------------------------------------------------------- *
*  Port of the original titlescreenstate.c, heavily trimmed - see Defines.h's  *
*  own header comment for the menu-state changes (mmLevelEditor -> mmDavyPack, *
*  tsSelectPack/tsLevelEditorMode/GetString dropped entirely) and README's     *
*  "Scope" section for the full reasoning.                                     *
*                                                                              *
*  Real rendering change vs. upstream: the menu box was originally drawn by     *
*  XOR-compositing a rect straight onto the title art (`kColorXOR` +           *
*  `kDrawModeNXOR`, so the text reads as inverse-video over the artwork with    *
*  no solid background needed) - this shim's XOR color/draw-mode fidelity      *
*  against a already-drawn ROM-texture background is unverified territory, so   *
*  rather than risk illegible or wrong-looking text, the menu box here is a     *
*  plain solid white box with a black border and black text (the same,         *
*  already-proven-correct box style `GameFuncs.c`'s `AskQuestion` uses) drawn   *
*  OVER the title screen art instead of cut into it. A real, deliberate         *
*  simplification, not a bug - the menu is fully legible either way.           *
***************************************************************************** */

void ToggleOption(int dir)
{
	if (titleSelection == opMusicSound)
	{
		playMenuSelectSound();
		if (isMusicOn() && isSoundOn())
		{
			setMusicOn(false);
			setMusicOnSaveState(false);
			setSoundOn(false);
			setSoundOnSaveState(false);
		}
		else
		{
			if (!isMusicOn() && !isSoundOn())
			{
				setMusicOn(true);
				setMusicOnSaveState(true);
				setSoundOn(true);
				setSoundOnSaveState(true);
			}
			else
			{
				if (isMusicOn() && !isSoundOn())
				{
					setMusicOn(dir > 0);
					setMusicOnSaveState(dir > 0);
					setSoundOn(dir <= 0);
					setSoundOnSaveState(dir <= 0);
				}
				else
				{
					setMusicOn(true);
					setMusicOnSaveState(true);
					setSoundOn(true);
					setSoundOnSaveState(true);
				}
			}
		}

		if (menuItem1)
		{
			if (isMusicOnSaveState())
				pd->system->setMenuItemValue(menuItem1, 0);
			else
				pd->system->setMenuItemValue(menuItem1, 1);
		}
		NeedRedraw = true;
	}
	else if (titleSelection == opInverted)
	{
		playMenuSelectSound();
		setInvertedSaveState(!isInvertedSaveState());
		pd->display->setInverted(isInvertedSaveState());
		if (menuItem2)
		{
			if (isInvertedSaveState())
				pd->system->setMenuItemValue(menuItem2, 1);
			else
				pd->system->setMenuItemValue(menuItem2, 0);
		}
		NeedRedraw = true;
	}
}

void TitleScreenInit(void)
{
	setCrankMoveThreshold(90);
	CreateOtherMenuItems();
	SelectMusic(musTitle);
	NeedRedraw = true;
}

void TitleScreen(void)
{
	if (GameState == GSTitleScreenInit)
	{
		TitleScreenInit();
		GameState -= GSDiff;
	}

	if (!AskingQuestion)
	{
		int crankResult = crankUpdate();

		if ((currButtons & kButtonLeft) && (!(prevButtons & kButtonLeft)))
		{
			if (titleStep == tsOptions)
				ToggleOption(-1);
		}

		if ((currButtons & kButtonRight) && (!(prevButtons & kButtonRight)))
		{
			if (titleStep == tsOptions)
				ToggleOption(1);
		}

		if (((currButtons & kButtonDown) && (!(prevButtons & kButtonDown))) || (crankResult == CRANKMOVERIGHT))
		{
			if (titleStep == tsMainMenu)
			{
				if (titleSelection < mmCount - 1)
				{
					titleSelection++;
					playMenuSound();
					NeedRedraw = true;
				}
			}
			else if (titleStep == tsOptions)
			{
				if (titleSelection < opCount - 1)
				{
					titleSelection++;
					playMenuSound();
					NeedRedraw = true;
				}
			}
		}

		if (((currButtons & kButtonUp) && (!(prevButtons & kButtonUp))) || (crankResult == CRANKMOVELEFT))
		{
			if ((titleStep == tsMainMenu) || (titleStep == tsOptions))
			{
				if (titleSelection > 0)
				{
					titleSelection--;
					playMenuSound();
					NeedRedraw = true;
				}
			}
		}

		if ((currButtons & kButtonB) && (!(prevButtons & kButtonB)))
		{
			if (titleStep == tsOptions)
			{
				titleStep = tsMainMenu;
				titleSelection = mmOptions;
				playMenuBackSound();
				NeedRedraw = true;
			}
		}

		if ((currButtons & kButtonA) && (!(prevButtons & kButtonA)))
		{
			if (titleStep == tsMainMenu)
			{
				if (titleSelection == mmStartGame)
				{
					CurrentLevelPackIndex = PackDefault;
					InstalledLevels = MaxLevels[PackDefault];
					SelectedLevel = lastUnlockedLevel();
					GameState = GSStageSelectInit;
					playMenuSelectSound();
				}
				else if (titleSelection == mmDavyPack)
				{
					CurrentLevelPackIndex = PackDavy;
					InstalledLevels = MaxLevels[PackDavy];
					SelectedLevel = lastUnlockedLevel();
					GameState = GSStageSelectInit;
					playMenuSelectSound();
				}
				else if (titleSelection == mmCredits)
				{
					playMenuSelectSound();
					pd->graphics->setFont(Mini);
					AskQuestion(qsCredits, "Blockdude was created by Willems\nDavy. Fonts by Donald Hays. Default\nskin by Fusion Power. Music by\nDonSkeeto. Levels from blockman by\nSoleau Software.");
					DestroyMenuItems();
				}
				else if (titleSelection == mmOptions)
				{
					titleStep = tsOptions;
					titleSelection = opMusicSound;
					playMenuSelectSound();
					NeedRedraw = true;
				}
			}
			else if (titleStep == tsOptions)
			{
				ToggleOption(1);
			}
		}
	}

	if (NeedRedraw)
	{
		NeedRedraw = false;
		pd->graphics->drawBitmap(IMGTitleScreen, 0, 0, kBitmapUnflipped);
		pd->graphics->fillRect(97, 67, 206, 101, kColorWhite);
		pd->graphics->drawRect(100, 70, 200, 95, kColorBlack);
		pd->graphics->setFont(Mini2X);

		if (titleStep == tsMainMenu)
		{
			pd->graphics->drawText("Start Game\nDavy Levels\nOptions\nCredits\n", strlen("Start Game\nDavy Levels\nOptions\nCredits\n"), kASCIIEncoding, 140, 80);
			if (titleSelection == mmStartGame)
				pd->graphics->drawText(">", 1, kASCIIEncoding, 125, 80);
			else if (titleSelection == mmDavyPack)
				pd->graphics->drawText(">", 1, kASCIIEncoding, 125, 100);
			else if (titleSelection == mmOptions)
				pd->graphics->drawText(">", 1, kASCIIEncoding, 125, 120);
			else if (titleSelection == mmCredits)
				pd->graphics->drawText(">", 1, kASCIIEncoding, 125, 140);
		}
		else if (titleStep == tsOptions)
		{
			int[64] Text;
			strcpy(Text, "Audio ");
			if (isMusicOn())
				strcat(Text, "M");
			else
				strcat(Text, " ");
			strcat(Text, " ");
			if (isSoundOn())
				strcat(Text, "S");
			else
				strcat(Text, " ");
			pd->graphics->drawText(Text, strlen(Text), kASCIIEncoding, 140, 80);

			if (isInvertedSaveState())
				pd->graphics->drawText("Inverted", strlen("Inverted"), kASCIIEncoding, 140, 100);
			else
				pd->graphics->drawText("Normal", strlen("Normal"), kASCIIEncoding, 140, 100);

			if (titleSelection == opMusicSound)
				pd->graphics->drawText(">", 1, kASCIIEncoding, 125, 80);
			else if (titleSelection == opInverted)
				pd->graphics->drawText(">", 1, kASCIIEncoding, 125, 100);
		}
	}

	int id = -1;
	bool answered = false;
	if (AskQuestionUpdate(&id, &answered, AskingQuestionID != qsCredits))
	{
		CreateOtherMenuItems();
		WorldParts->AllDirty = true;
	}
}
