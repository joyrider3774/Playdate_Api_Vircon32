#include "empty.h"

int g_ycgb_empty_state = 0;

void updateProcEmpty(PlaydateAPI* _pd) {
  renderFloor(_pd, 0);
  renderClutter(_pd);
  renderPlayer(_pd);
  renderWalls(_pd, true, true, true, true);
  renderWallClutter(_pd);
  renderArrows(_pd, 15, 5, 4);
}

bool tickEmpty(bool _doInit) {
  if (_doInit == true) {
    g_ycgb_empty_state = 0;
    m_player.m_position_x = 0;
    m_player.m_position_y = SIZE*9;
    addCluter(20, 20, 0);
    return false;
  }

  if (g_ycgb_empty_state == 0) { // start initial move
    enterRoom(&g_ycgb_empty_state);
  } else if (g_ycgb_empty_state == 1) { // initial move is done
    setGameState(kAwaitInput);
    ++g_ycgb_empty_state;
  } else if (g_ycgb_empty_state == 2) {
    moveToExit(&g_ycgb_empty_state);
  } else if (g_ycgb_empty_state == 3) {
    setGameState(kFadeOut);
  }

  return false;
}
