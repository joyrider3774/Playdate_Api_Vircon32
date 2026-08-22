/* *****************************************************************************
*  games/puzzleland/src/gamestates/gamecommon.h                               *
*  --------------------------------------------------------------------------- *
*  Port of the original gamecommon.h - `const char *Password` -> `int*        *
*  Password`.                                                                 *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef GAMECOMMON_H
    #define GAMECOMMON_H

void appendZeroPadded2(int* dest, int value);
void CreateGameMenuItems(void);
void DestroyMenuItems(void);
void CreateOtherMenuItems(void);
void DrawPlayField(void);
void DrawPanel(void);
int GetLevel(int* Password);
void SaveSettings(void);
void LoadSettings(void);
void UnloadImages(void);
void LoadImages(void);

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
