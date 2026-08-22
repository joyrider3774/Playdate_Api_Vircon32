/* *****************************************************************************
*  games/puzzleland/src/gamestates/game.h                                     *
*  --------------------------------------------------------------------------- *
*  Port of the original game.h - dropped `const` on scalar params (nothing    *
*  here needs it).                                                            *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef GAME_H
    #define GAME_H

void MoveBlockRight(void);
void MoveBlockLeft(void);
void MoveBlockUp(void);
void MoveBlockDown(void);
void MakeBlockActive(int X, int Y, int BlockNr);
bool MakeBlockUnActive(void);
void FlipBlock(bool Horizontal);
void RotateBlock(void);
void DrawPlayField(void);
void LoadLevel(void);
bool IsStageClear(void);
void DrawPanel(void);
void Game(void);
void GameDeInit(void);

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
