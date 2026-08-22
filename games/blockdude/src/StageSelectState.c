/* *****************************************************************************
*  games/blockdude/src/StageSelectState.c                                     *
*  --------------------------------------------------------------------------- *
*  Port of the original stageselectstate.c - `LevelEditorMode` branches        *
*  dropped (always false, see README's "Scope" section), `LevelBitmap`        *
*  cropping dropped (no longer exists), the status bar draws directly to the   *
*  screen instead of an offscreen-composited+scaled bitmap (same fix as       *
*  GameFuncs.c's AskQuestion/DoShowDebugInfo - `pushContext` doesn't support   *
*  `drawText`), `pd->system->formatString` -> manual string building.        *
***************************************************************************** */

void StageSelectInit(void)
{
	setCrankMoveThreshold(90);
	pd->graphics->setFont(Mini);
	LoadSelectedLevel();
	NeedRedraw = true;
	DestroyMenuItems();
	CreateOtherMenuItems();
}

void StageSelect(void)
{
	if (GameState == GSStageSelectInit)
	{
		StageSelectInit();
		GameState -= GSDiff;
	}

	if (!AskingQuestion && (currButtons & kButtonB) && (!(prevButtons & kButtonB)))
	{
		GameState = GSTitleScreenInit;
		CWorldParts_RemoveAll(WorldParts);
		playMenuBackSound();
	}
	else
	if (!AskingQuestion && (currButtons & kButtonA) && (!(prevButtons & kButtonA)))
	{
		playMenuSelectSound();
		if (SelectedLevel <= lastUnlockedLevel())
			GameState = GSGameInit;
		else
		{
			int[400] Text;
			strcpy(Text, "This Level Hasn't been unlocked yet!\nDo you want to play the last unlocked\nlevel ");
			appendInt(Text, lastUnlockedLevel());
			strcat(Text, "/");
			appendInt(Text, InstalledLevels);
			strcat(Text, "?\n\nPress (A) to Play (B) to cancel");
			AskQuestion(qsNotUnlocked, Text);
			DestroyMenuItems();
		}
	}

	int crankResult = crankUpdate();
	if (!AskingQuestion && (((currButtons & kButtonLeft) && (!(prevButtons & kButtonLeft))) || (crankResult == CRANKMOVELEFT)))
	{
		playMenuSound();
		NeedRedraw = true;
		SelectedLevel--;
		if (SelectedLevel < 1)
			SelectedLevel = 1;
		LoadSelectedLevel();
		WorldParts->AllDirty = true;
	}

	if (!AskingQuestion && (((currButtons & kButtonRight) && (!(prevButtons & kButtonRight))) || (crankResult == CRANKMOVERIGHT)))
	{
		playMenuSound();
		NeedRedraw = true;
		SelectedLevel++;
		if (SelectedLevel > InstalledLevels)
			SelectedLevel = InstalledLevels;
		LoadSelectedLevel();
		WorldParts->AllDirty = true;
	}

	if (NeedRedraw)
	{
		NeedRedraw = false;
		pd->graphics->clear(kColorWhite);
		CWorldParts_Draw(WorldParts, false);

		int[400] Text;
		pd->graphics->fillRect(0, 0, WINDOW_WIDTH, 16, kColorWhite);
		pd->graphics->fillRect(0, 15, WINDOW_WIDTH, 1, kColorBlack);
		strcpy(Text, "Level: ");
		appendInt(Text, SelectedLevel);
		strcat(Text, "/");
		appendInt(Text, InstalledLevels);
		if (SelectedLevel <= lastUnlockedLevel())
			strcat(Text, " A:Play Level B:Titlescreen");
		else
			strcat(Text, " is locked! B:Titlescreen");

		pd->graphics->drawText(Text, strlen(Text), kASCIIEncoding, 4, 4);
	}

	int id = -1;
	bool answer = false;
	if (AskQuestionUpdate(&id, &answer, false))
	{
		if (id == qsNotUnlocked)
		{
			if (answer)
			{
				SelectedLevel = lastUnlockedLevel();
				LoadSelectedLevel();
				GameState = GSGameInit;
			}
			else
			{
				CreateOtherMenuItems();
				WorldParts->AllDirty = true;
			}
		}
	}
}
