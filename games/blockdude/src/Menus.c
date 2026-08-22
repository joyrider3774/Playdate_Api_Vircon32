/* *****************************************************************************
*  games/blockdude/src/Menus.c                                                *
*  --------------------------------------------------------------------------- *
*  Port of the original menus.c, trimmed to two system-menu items each        *
*  (level editor/skin-cycling menu entries dropped - see README's "Scope"     *
*  section: `menuItem3` no longer exists at all).                            *
***************************************************************************** */

void DestroyMenuItems(void)
{
	if (menuItem1)
	{
		pd->system->removeMenuItem(menuItem1);
		menuItem1 = NULL;
	}
	if (menuItem2)
	{
		pd->system->removeMenuItem(menuItem2);
		menuItem2 = NULL;
	}
}

void OtherMenuItemCallback(void* userdata)
{
	if (userdata == (void*)&menuItem1)
	{
		int tmp = pd->system->getMenuItemValue(menuItem1);
		if (tmp == 0)
		{
			setMusicOnSaveState(true);
			setMusicOn(isMusicOnSaveState());
		}
		else
		{
			setMusicOnSaveState(false);
			setMusicOn(isMusicOnSaveState());
		}
		WorldParts->AllDirty = true;
		NeedRedraw = true;
	}

	if (userdata == (void*)&menuItem2)
	{
		int tmp = pd->system->getMenuItemValue(menuItem2);
		if (tmp == 0)
		{
			setInvertedSaveState(false);
			pd->display->setInverted(isInvertedSaveState());
		}
		else
		{
			setInvertedSaveState(true);
			pd->display->setInverted(isInvertedSaveState());
		}
		WorldParts->AllDirty = true;
		NeedRedraw = true;
	}
}

void CreateOtherMenuItems(void)
{
	if (menuItem1 == NULL)
	{
		int*[2] onOff = { "On", "Off" };
		menuItem1 = pd->system->addOptionsMenuItem("Music", onOff, 2, &OtherMenuItemCallback, &menuItem1);
		if (isMusicOnSaveState())
			pd->system->setMenuItemValue(menuItem1, 0);
		else
			pd->system->setMenuItemValue(menuItem1, 1);
	}

	if (menuItem2 == NULL)
	{
		int*[2] normalInverted = { "Normal", "Inverted" };
		menuItem2 = pd->system->addOptionsMenuItem("Colors", normalInverted, 2, &OtherMenuItemCallback, &menuItem2);
		if (isInvertedSaveState())
			pd->system->setMenuItemValue(menuItem2, 1);
		else
			pd->system->setMenuItemValue(menuItem2, 0);
	}
}

void GameMenuItemCallback(void* userdata)
{
	if (userdata == (void*)&menuItem1)
	{
		LoadSelectedLevel();
		WorldParts->AllDirty = true;
		FreeView = false;
		NeedRedraw = true;
	}

	if (userdata == (void*)&menuItem2)
	{
		FreeView = true;
		NeedRedraw = true;
	}
}

void CreateGameMenuItems(void)
{
	if (menuItem1 == NULL)
	{
		menuItem1 = pd->system->addMenuItem("Restart Level", &GameMenuItemCallback, &menuItem1);
	}

	if (menuItem2 == NULL)
	{
		menuItem2 = pd->system->addMenuItem("Free View", &GameMenuItemCallback, &menuItem2);
	}
}
