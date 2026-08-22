/* *****************************************************************************
*  games/sokoban/src/Menus.c                                                  *
*  --------------------------------------------------------------------------- *
*  Port of the original Menus.c, trimmed to match Menus.h - dropped every      *
*  level-editor-only menu (see that file's own header comment), and the       *
*  Game-menu's own "Level Editor" item (`menuItem3`, always `LevelEditorMode`- *
*  guarded upstream, which is always false now). `userdata == &menuItem1`      *
*  (comparing a `void*` against a typed pointer global's address directly)     *
*  needs the same explicit `(void*)` cast this dialect has required since      *
*  the rubido port.                                                          *
***************************************************************************** */

PDMenuItem* menuItem1 = NULL;
PDMenuItem* menuItem2 = NULL;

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

void GameMenuItemCallback(void* userdata)
{
    //restart
    if (userdata == (void*)&menuItem1)
    {
        RestartLevel();
    }

    if (userdata == (void*)&menuItem2)
    {
        ShowGameInfo();
    }
}

void CreateGameMenuItems()
{
    //restart
    if (menuItem1 == NULL)
    {
        menuItem1 = pd->system->addMenuItem("Restart Level", &GameMenuItemCallback, &menuItem1);
    }

    //Info
    if (menuItem2 == NULL)
    {
        menuItem2 = pd->system->addMenuItem("Info", &GameMenuItemCallback, &menuItem2);
    }
}
