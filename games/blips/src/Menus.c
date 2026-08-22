/* *****************************************************************************
*  games/blips/src/Menus.c                                                    *
*  --------------------------------------------------------------------------- *
*  Matching implementation for the trimmed-down Menus.h - see that file's own  *
*  header comment for what was cut and why. `pd->system->addMenuItem(...)`     *
*  needs `&GameMenuItemCallback` (mandatory `&function` for callbacks on this   *
*  dialect). `userdata == &menuItem1` (comparing a `void*` against a typed      *
*  pointer global's address directly) needs an explicit `(void*)` cast, same    *
*  as games/sokoban's own Menus.c.                                            *
***************************************************************************** */

PDMenuItem* menuItem1 = NULL;

void DestroyMenuItems( void )
{
    if (menuItem1)
    {
        pd->system->removeMenuItem( menuItem1 );
        menuItem1 = NULL;
    }
}

void GameMenuItemCallback( void* userdata )
{
    if (userdata == (void*)&menuItem1)
        RestartLevel();
}

void CreateGameMenuItems( void )
{
    if (menuItem1 == NULL)
        menuItem1 = pd->system->addMenuItem( "Restart Level", &GameMenuItemCallback, &menuItem1 );
}
