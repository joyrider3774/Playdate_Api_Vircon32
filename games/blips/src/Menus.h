/* *****************************************************************************
*  games/blips/src/Menus.h                                                    *
*  --------------------------------------------------------------------------- *
*  Port of the original Menus.h, trimmed along with the level-editor cut (see  *
*  Common.h's own header comment) - `CreateLevelEditorMenuItems`/              *
*  `LevelEditorMenuItemCallback` (the editor's own "Play"/"Clear"/"Center"     *
*  system-menu items) and `CreateStageSelectMenuItems`/                        *
*  `StageSelectMenuItemCallback` (the editor's "Create Level"/"Delete Level"   *
*  items) are gone entirely - only `CreateGameMenuItems`'s "Restart Level"     *
*  item (the one non-editor menu item upstream had) remains.                  *
***************************************************************************** */

#ifndef MENUS_H
#define MENUS_H

void DestroyMenuItems( void );
void CreateGameMenuItems( void );

#endif
