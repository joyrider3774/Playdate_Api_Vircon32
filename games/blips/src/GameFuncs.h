/* *****************************************************************************
*  games/blips/src/GameFuncs.h                                                *
*  --------------------------------------------------------------------------- *
*  Port of the original GameFuncs.h, trimmed along with the level-editor/      *
*  dynamic-pack cut (see Common.h's own header comment): dropped `FindLevels`  *
*  (folded into `SelectLevelPack()` below - no filesystem scan needed at all   *
*  any more, `InstalledLevels` is simply the baked pack's own                  *
*  `PackLevelCounts[]` entry), `GetString`/`getStringDraw`/`getStringUpdate`    *
*  (the level editor's own virtual-keyboard text entry), and                  *
*  `LoadNormalCreatorName`/`SearchForLevelPacks*` (both scanned a filesystem    *
*  directory for arbitrary user-installed packs - replaced entirely by the     *
*  fixed, build-time-known `Levels.h` pack tables).                           *
***************************************************************************** */

#ifndef GAMEFUNCS_H
#define GAMEFUNCS_H

void UnLoadGraphics( void );
void printTitleInfo( void );
void AskQuestion( int Id, int* Msg );
bool AskQuestionUpdate( int* Id, bool* Answer, bool MustBeAButton );
void SaveSettings( void );
void LoadSettings( void );
void LoadGraphics( void );
int chr( int ascii );
int ord( int character );

// NOT part of upstream - see Common.h's own header comment for why level-
// pack persistence needed to change shape (4 baked-in packs; unlock progress
// for all of them shares ONE save file, `UnlockedLevelsPerPack[]`, rather
// than upstream's one-file-per-pack-by-name). `LoadUnlockDataFromDisk()` is
// called ONCE at startup; `SaveUnlockData()` persists the whole array
// whenever a new level gets unlocked. `SelectLevelPack()` switches the
// CURRENT pack (refreshes `InstalledLevels`/`UnlockedLevels` for it
// directly from `Levels.h`'s baked tables, no parsing needed) - called once
// at startup right after the disk load, and again every time the player
// cycles packs on the title screen.
void LoadUnlockDataFromDisk( void );
void SaveUnlockData( void );
void SelectLevelPack( int index );

// NOT part of upstream - manual replacement for `pd->system->formatString`'s
// "%d" substitutions (doesn't exist on this platform at all - no varargs).
// Appends the decimal string form of `value` onto `dest` in place (`dest`
// must already be a valid, NUL-terminated int-array with enough room).
void appendInt( int* dest, int value );

#endif
