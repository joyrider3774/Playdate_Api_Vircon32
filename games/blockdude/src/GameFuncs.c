/* *****************************************************************************
*  games/blockdude/src/GameFuncs.c                                            *
*  --------------------------------------------------------------------------- *
*  Port of the original gamefuncs.c, trimmed to match the slimmed-down         *
*  GameFuncs.h (see that header's own comment for the full reasoning).        *
*                                                                              *
*  `AskQuestion`/`DoShowDebugInfo` originally composed their box+text into an  *
*  offscreen `newBitmap()` via `pushContext`, then `drawScaledBitmap`'d it to  *
*  the screen (to support the game's runtime font-scale option) - this        *
*  shim's `pushContext` target does not support `drawText` at all (a          *
*  documented no-op, `shim/pd_impl_context.h`), so that would have silently    *
*  rendered every dialog box with NO text at all. Matches the established fix  *
*  already used by `games/sokoban`'s own `StageSelect.c`/`GameFuncs.c`: draw   *
*  the box (fillRect/drawRect) and the text directly to the screen, no         *
*  offscreen composition - the font-scale option itself is dropped (see       *
*  Defines.h's own header comment), so there's no scale factor to apply       *
*  anyway.                                                                    *
*                                                                              *
*  `pd->system->formatString(...)` doesn't exist on this platform at all (no   *
*  varargs) - replaced everywhere by manual `strcpy`/`strcat`/`appendInt()`    *
*  (Vircon32's real `itoa()` under the hood), same helper shape as            *
*  games/sokoban's own GameFuncs.c.                                          *
***************************************************************************** */

void appendInt(int* dest, int value)
{
	int[16] tmp;
	itoa(value, tmp, 10);
	strcat(dest, tmp);
}

void UnLoadGraphics(void)
{
	if (IMGIntro1) pd->graphics->freeBitmap(IMGIntro1);
	if (IMGIntro2) pd->graphics->freeBitmap(IMGIntro2);
	if (IMGIntro3) pd->graphics->freeBitmap(IMGIntro3);
	if (IMGIntro4) pd->graphics->freeBitmap(IMGIntro4);
	if (IMGTitleScreen) pd->graphics->freeBitmap(IMGTitleScreen);
}

void LoadGraphics(void)
{
	IMGIntro1 = loadImageAtPath("graphics/intro1");
	IMGIntro2 = loadImageAtPath("graphics/intro2");
	IMGIntro3 = loadImageAtPath("graphics/intro3");
	IMGIntro4 = loadImageAtPath("graphics/intro4");
	IMGTitleScreen = loadImageAtPath("graphics/titlescreen");

	IMGRoof1 = loadBitmapTableAtPath("graphics/roof1");
	IMGRoof2 = loadBitmapTableAtPath("graphics/roof2");
	IMGRoofCornerLeft = loadBitmapTableAtPath("graphics/roofcornerleft");
	IMGRoofCornerRight = loadBitmapTableAtPath("graphics/roofcornerright");
	IMGRoofDownRight = loadBitmapTableAtPath("graphics/roofdownright");
	IMGRoofDownLeft = loadBitmapTableAtPath("graphics/roofdownleft");
	IMGRoofCornerBoth = loadBitmapTableAtPath("graphics/roofcornerboth");

	IMGExit = loadBitmapTableAtPath("graphics/door");
	IMGFloor = loadBitmapTableAtPath("graphics/floor");
	IMGBox = loadBitmapTableAtPath("graphics/box");
	IMGPlayer = loadBitmapTableAtPath("graphics/player");
	IMGEmpty = loadBitmapTableAtPath("graphics/empty");
	IMGFloorLeft = loadBitmapTableAtPath("graphics/floorleft");
	IMGFloorRight = loadBitmapTableAtPath("graphics/floorright");
	IMGEarthGrassRight = loadBitmapTableAtPath("graphics/earthgrassright");
	IMGEarthGrassLeft = loadBitmapTableAtPath("graphics/earthgrassleft");
	IMGEarthLeft = loadBitmapTableAtPath("graphics/earthleft");
	IMGEarthRight = loadBitmapTableAtPath("graphics/earthright");
	IMGEarthMiddle = loadBitmapTableAtPath("graphics/earthmiddle");
	IMGFloatingFloor = loadBitmapTableAtPath("graphics/floatingfloor");
	IMGFloatingFloorLeft = loadBitmapTableAtPath("graphics/floatingfloorleft");
	IMGFloatingFloorRight = loadBitmapTableAtPath("graphics/floatingfloorright");
	IMGFloatingFloorMiddle = loadBitmapTableAtPath("graphics/floatingfloormiddle");
	IMGTower = loadBitmapTableAtPath("graphics/tower");
	IMGStartTower = loadBitmapTableAtPath("graphics/starttower");
	IMGTowerShaft = loadBitmapTableAtPath("graphics/towershaft");
}

void LoadFonts(void)
{
	Nano = loadFontAtPath("fonts/Nano");
	Mini = loadFontAtPath("fonts/Mini");
	Mini2X = loadFontAtPath("fonts/Mini2X");
}

bool AskQuestionUpdate(int* Id, bool* Answer, bool MustBeAButton)
{
	*Answer = false;
	*Id = AskingQuestionID;

	if (AskingQuestionID > -1)
	{
		int crankResult = crankUpdate();
		if (((currButtons & kButtonA) && (!(prevButtons & kButtonA))) || (crankResult == CRANKMOVERIGHT))
		{
			*Answer = true;
			AskingQuestion = false;
			NeedRedraw = true;
			AskingQuestionID = -1;
			prevButtons = currButtons;
			playMenuSelectSound();
			return true;
		}

		if (!MustBeAButton && (((currButtons & kButtonB) && (!(prevButtons & kButtonB))) || (crankResult == CRANKMOVELEFT)))
		{
			*Answer = false;
			AskingQuestion = false;
			NeedRedraw = true;
			AskingQuestionID = -1;
			prevButtons = currButtons;
			playMenuBackSound();
			return true;
		}
	}
	return false;
}

void AskQuestion(int Id, int* Msg)
{
	// real bug found and fixed: real upstream builds this dialog into an
	// offscreen bitmap and draws it via drawScaledBitmap centered at
	// (200 - 120*scale, 120 - 40*scale) - for the default scale (1.0, the
	// only value left now that the font-scale option was cut along with
	// the level editor, see this file's own header comment) that's exactly
	// (80, 80) on a 400x240 screen (centers the 240x80 box). This port's
	// simplified direct-draw version had Y hardcoded to 40 instead of 80 -
	// a real transcription bug, not a deliberate simplification - drawing
	// the whole dialog 40px too high. Fixed to match the real centered
	// position.
	pd->graphics->fillRect(80, 80, 240, 80, kColorWhite);
	pd->graphics->drawRect(80, 80, 240, 80, kColorBlack);
	pd->graphics->drawRect(82, 82, 236, 76, kColorBlack);
	pd->graphics->setFont(Mini);
	pd->graphics->drawText(Msg, strlen(Msg), kASCIIEncoding, 85, 85);
	prevButtons = currButtons;
	AskingQuestionID = Id;
	AskingQuestion = true;
}

void LoadSelectedLevel(void)
{
	if ((SelectedLevel > 0) && (SelectedLevel <= InstalledLevels))
	{
		CWorldParts_LoadFromArray(WorldParts, Levels[CurrentLevelPackIndex][SelectedLevel - 1]);
	}
}

void DoShowDebugInfo(void)
{
	if (showDebugInfo)
	{
		int[200] Text;
		strcpy(Text, "vmin:");
		appendInt(Text, WorldParts->ViewPort->VPMinX);
		strcat(Text, ",");
		appendInt(Text, WorldParts->ViewPort->VPMinY);
		strcat(Text, " C:");
		appendInt(Text, WorldParts->ItemCount);
		strcat(Text, " D:");
		appendInt(Text, WorldParts->DrawCount);
		strcat(Text, " M:");
		appendInt(Text, WorldParts->NumPartsMoving);

		pd->graphics->fillRect(0, 0, WINDOW_WIDTH, 16, kColorWhite);
		pd->graphics->fillRect(0, 15, WINDOW_WIDTH, 1, kColorBlack);
		pd->graphics->setFont(Mini);
		pd->graphics->drawText(Text, strlen(Text), kASCIIEncoding, 4, 4);
	}
}
