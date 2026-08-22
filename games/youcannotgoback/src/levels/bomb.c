#include "bomb.h"
#include "common.h"
#include "../sound.h"

int g_ycgb_bomb_state = 0;
int g_ycgb_bomb_bomb = -1;
int g_ycgb_bomb_bomb2 = -1;
int g_ycgb_bomb_tick = 0;
int[3] g_ycgb_bomb_ticks;

void updateProcBomb(PlaydateAPI* _pd) {
  renderFloor(_pd, 0);
  renderClutter(_pd);
  renderPlayer(_pd);
  renderWalls(_pd, true, true, true, true);
  renderWallClutter(_pd);
  int _difIdx = MIN(2, m_dungeon.m_difficulty);
  renderBomb(_pd, g_ycgb_bomb_tick/g_ycgb_bomb_ticks[ _difIdx ], g_ycgb_bomb_bomb);
  if (m_dungeon.m_difficulty >= 2) renderBomb(_pd, g_ycgb_bomb_tick/g_ycgb_bomb_ticks[ _difIdx ], g_ycgb_bomb_bomb2);
  renderArrows(_pd, 15, 5, 4);
}

void bombTimer() {
  if (g_ycgb_bomb_state >= 4) return;

  int _difIdx = MIN(2, m_dungeon.m_difficulty);

  // Time out
  if (++g_ycgb_bomb_tick > g_ycgb_bomb_ticks[ _difIdx ] * 3) {
    g_ycgb_bomb_state = 4;
    setGameState(kLevelSpecific);
  }

  // Ran into bomb
  if (getGameState() == kMovePlayer
      && m_player.m_position_x > SIZE*9
      && (getPlayerChoice() == g_ycgb_bomb_bomb
          || (m_dungeon.m_difficulty >= 2
              && getPlayerChoice() == g_ycgb_bomb_bomb2
              )
          )
      )
  {
    g_ycgb_bomb_state = 4;
    g_ycgb_bomb_tick = g_ycgb_bomb_ticks[ _difIdx ] * 3;
    setGameState(kLevelSpecific);
  }
}

bool tickBomb(bool _doInit) {
  if (_doInit == true) {
    g_ycgb_bomb_ticks[0] = 80; g_ycgb_bomb_ticks[1] = 60; g_ycgb_bomb_ticks[2] = 40;
    g_ycgb_bomb_state = 0;
    g_ycgb_bomb_tick = 0;
    g_ycgb_bomb_bomb = rand() % 3;
    if (m_dungeon.m_difficulty >= 2) {
      g_ycgb_bomb_bomb2 = g_ycgb_bomb_bomb;
      while (g_ycgb_bomb_bomb2 == g_ycgb_bomb_bomb) { g_ycgb_bomb_bomb2 = rand() % 3; }
    }
    m_player.m_position_x = 0;
    m_player.m_position_y = SIZE*9;
    addCluter(8, 0, 20); // Only left half
    fuseSound(true);
    return false;
  }

  int _difIdx = MIN(2, m_dungeon.m_difficulty);

  if (g_ycgb_bomb_state == 0) { // start initial move
    enterRoom(&g_ycgb_bomb_state);
  } else if (g_ycgb_bomb_state == 1) { // initial move is done
     setGameState(kAwaitInput);
     ++g_ycgb_bomb_state;
  } else if (g_ycgb_bomb_state == 2) {
     moveToExit(&g_ycgb_bomb_state);
  } else if (g_ycgb_bomb_state == 3) {
    setGameState(kFadeOut);
    fuseSound(false);
  } else if (g_ycgb_bomb_state == 4) {
    m_dungeon.m_gameOver = 1;
    setGameState(kFadeOut);
    fuseSound(false);
    boomSound();
  }

  return g_ycgb_bomb_tick % g_ycgb_bomb_ticks[ _difIdx ] == 0;
}
