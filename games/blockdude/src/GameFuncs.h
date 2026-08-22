/* *****************************************************************************
*  games/blockdude/src/GameFuncs.h                                            *
*  --------------------------------------------------------------------------- *
*  Port of the original gamefuncs.h, trimmed to drop everything that only      *
*  existed to support the level editor / dynamic level packs / GetString      *
*  (see README's "Scope" section): FindLevels/FindLevelPacks(+their callbacks), *
*  OptimizeLevelPack, GetString/getStringDraw/getStringUpdate,                 *
*  LevelErrorsFound/PlayLevelIfNoErrorsFound (hand-edited-level validation -   *
*  every baked level is already valid), SaveSelectedLevel/                    *
*  SaveSelectedLevelPositional (nothing in this port ever writes a level back). *
***************************************************************************** */

#ifndef GAMEFUNCS_H
#define GAMEFUNCS_H

void DoShowDebugInfo(void);
void LoadSelectedLevel(void);
void AskQuestion(int Id, int* Msg);
bool AskQuestionUpdate(int* Id, bool* Answer, bool MustBeAButton);
void LoadFonts(void);
void LoadGraphics(void);
void UnLoadGraphics(void);

#endif
