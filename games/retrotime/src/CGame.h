/* *****************************************************************************
*  games/retrotime/src/CGame.h                                                *
*  --------------------------------------------------------------------------- *
*  Port of the original CGame.h/.c - the top-level state machine driving all   *
*  8 mini-games, title screen, intro, and results screen. See CGame.c's own    *
*  header comment for the two real architectural changes: no alpha cross-fade  *
*  (dropped, matching the real native `retrotime_vircon32` sibling's own       *
*  precedent) and `CGame_MainLoop`'s dispatch rewritten from a big `switch`    *
*  to if/else-if chains (a `switch` with 20+ cases reached through             *
*  `setUpdateCallback` is a confirmed CPU-hang trap on this platform - see     *
*  CLAUDE.md's waternet session 7 entry - and this exact function is exactly   *
*  that shape upstream, so this port never let it compile with a switch at    *
*  all rather than wait to hit the bug).                                      *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef CGAME_H
    #define CGAME_H

extern int TimerTicks;
extern int Score;
extern int NextSubState, NextSubStateTimeAdd;
extern float NextSubStateCounter;
extern int ActiveGameGameStateId;

extern CGameSnake* GameSnake;
extern CGameBlockStacker* GameBlockStacker;
extern CGameFastEddy* GameFastEddy;
extern CGameBreakOut* GameBreakOut;
extern CGameInvaders* GameInvaders;
extern CGameRamIt* GameRamIt;
extern CGamePang* GamePang;
extern CGameFrog* GameFrog;

extern int GFXFrameID, GFXMedal;
extern int RetroCarouselHighScore, RetroCarouselScore;
extern int[Games][Modes] HighScores;
extern int[Games][Modes] Scores;
extern int GameState, SubGameState, GameMode, Game;
extern float SubStateCounter;
extern int MusMenu;
extern int SfxConfirm, SfxBack, SfxSelect, SfxScore, SfxOne, SfxTwo, SfxThree, SfxTimeOver, SfxReadyGo, SfxOneMinute;
extern float Timer;
extern int SubStateTime;
extern int CurrentGameMusicID;

void CGame_UpdateTimer();
int CGame_MainLoop( void* ud );
void CGame_Init();
void CGame_DeInit();
void CGame_CreateActiveGame();
void CGame_DestroyActiveGame();

void CGame_LoadSound();
void CGame_UnLoadSound();
void CGame_LoadMusic();
void CGame_UnLoadMusic();
void CGame_UnLoadGraphics();
void CGame_LoadGraphics();
void CGame_LoadSettings();
void CGame_SaveSettings();
void CGame_LoadHighScores();
void CGame_SaveHighScores();
void CGame_ResetTimer();
void CGame_ResetScores();
void CGame_ResetHighScores();
void CGame_AddToScore( int Value );
void CGame_DrawTitleBackground();
// no dithered alpha cross-fade on this port (see this file's own header
// comment) - state transitions happen immediately. Kept the same two
// function names/signatures as upstream so every call site (all 8 games +
// TitleScreen/SubScoreScreen) needed zero edits.
void CGame_StartCrossFade( int SetGameState, int SetNextSubState, float SetNextSubStateCounter, int SetNextSubStateTimeAdd );
void CGame_StartFade();

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
