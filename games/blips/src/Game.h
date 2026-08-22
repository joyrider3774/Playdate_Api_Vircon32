/* *****************************************************************************
*  games/blips/src/Game.h                                                     *
*  --------------------------------------------------------------------------- *
*  Port of the original Game.h. Dropped `ReturnToLevelEditor` (the level-       *
*  editor's own "return to editor" menu-item handler, unreachable with no       *
*  editor - see Common.h's own header comment).                                *
***************************************************************************** */

#ifndef GAME_H
#define GAME_H

void Game( void );
void RestartLevel( void );

#endif
