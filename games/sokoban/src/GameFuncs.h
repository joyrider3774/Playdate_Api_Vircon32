/* *****************************************************************************
*  games/sokoban/src/GameFuncs.h                                              *
*  --------------------------------------------------------------------------- *
*  Port of the original GameFuncs.h, trimmed along with the level-editor cut   *
*  (see Common.h's own header comment for the full reasoning - the editor,     *
*  not level-pack browsing, is what's actually gone): dropped                 *
*  `LoadSettings`/`SaveSettings`/`SearchForLevelPacks*` (scanned a filesystem   *
*  directory for arbitrary user-installed packs - replaced by                  *
*  `SelectLevelPack()`, which switches among the 19 build-time-baked packs     *
*  instead, see below), `LoadNormalCreatorName` (read a per-pack `credits.dat`  *
*  file - the baked pack's author is already known directly from               *
*  `LevelPackFile->author`, no file needed), `GetString`/`getStringDraw`/       *
*  `getStringUpdate` (the level-editor's own virtual-keyboard text entry,       *
*  editor-only). `FindLevels` (originally probed the filesystem for numbered    *
*  level-override files past the pack's own built-in level count - an editor-   *
*  only concept) is now trivial - see GameFuncs.c.                            *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef GAMEFUNCS_H
    #define GAMEFUNCS_H

void FindLevels( void );
void LoadGraphics( void );
void UnLoadGraphics( void );
void printTitleInfo( void );
int chr( int ascii );
int ord( int ch );
bool AskQuestionUpdate( int* Id, bool* Answer, bool MustBeAButton );
void AskQuestion( int Id, int* Msg );
void SaveUnlockData( void );

// NOT part of upstream - see Common.h's own header comment for why level-
// pack persistence needed to change shape (19 baked-in packs, only 8 named-
// file slots on this shim's memory card, one shared save file instead of
// one per pack). `LoadUnlockDataFromDisk()` is called ONCE at startup
// (reads the whole `UnlockedLevelsPerPack[]` array plus the last-selected
// pack index); `SelectLevelPack()` switches the CURRENT pack (re-parses
// `LevelPackFile` from the newly selected baked text, refreshes
// `InstalledLevels`/`UnlockedLevels` for it) - called once at startup right
// after the disk load, and again every time the player cycles packs on the
// title screen.
void LoadUnlockDataFromDisk( void );
void SelectLevelPack( int index );

// NOT part of upstream - manual replacement for `pd->system->formatString`'s
// "%d" substitutions (doesn't exist on this platform at all - see
// GameFuncs.c's own header comment). Appends the decimal string form of
// `value` onto `dest` in place (dest must already be a valid, NUL-terminated
// int-array with enough room).
void appendInt( int* dest, int value );

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
