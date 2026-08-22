#include "start.h"

int g_ycgb_start_state = 0;

void updateProcStart(PlaydateAPI* _pd) {

  renderFloor(_pd, 0);
  drawBitmapAbs(_pd, m_ycgb, 36, 16);
  renderClutter(_pd);
  renderPlayer(_pd);
  renderWalls(_pd, true, true, true, true);
  renderWallClutter(_pd);

  drawCBitmap(_pd, &m_flagstone[ m_dungeon.m_finalPuzzle ], 0, 9);

  renderArrows(_pd, 13, 5, 4);
}

bool tickStart(bool _doInit) {
  if (_doInit == true) {
    g_ycgb_start_state = 0;
    m_player.m_rotation = 0.0;
    m_player.m_position_x = 0;
    m_player.m_position_y = SIZE*9;
    addCluter(4, 0, 20); // Only left
    return false;
  }

  if (g_ycgb_start_state == 0) { // start initial move
    enterRoom(&g_ycgb_start_state);
  } else if (g_ycgb_start_state == 1) { // initial move is done
    setGameState(kAwaitInput);
    g_ycgb_start_state = 4;
  } else if (g_ycgb_start_state == 3) {
    setGameState(kAwaitInput);
    ++g_ycgb_start_state;
  } else if (g_ycgb_start_state == 4) {
    moveToExit(&g_ycgb_start_state);
  } else if (g_ycgb_start_state == 5) {
    setGameState(kFadeOut);
  }

  return false;
}
