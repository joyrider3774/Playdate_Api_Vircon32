#include "stones.h"

int g_ycgb_stones_state = 0;
int g_ycgb_stones_fire = -1;
int[3] g_ycgb_stones_correct;
int[3] g_ycgb_stones_coloursA;
int[3] g_ycgb_stones_coloursB;
int[3] g_ycgb_stones_coloursC;

void updateProcStones(PlaydateAPI* _pd) {
  renderPit(_pd);
  renderStandingStoneFloor(_pd);
  renderStandingStoneGrid(_pd, g_ycgb_stones_coloursA, g_ycgb_stones_coloursB, g_ycgb_stones_coloursC, g_ycgb_stones_correct, g_ycgb_stones_state, false);
  renderPlayer(_pd);
  renderStonesCommonFire(_pd, g_ycgb_stones_correct, g_ycgb_stones_fire, g_ycgb_stones_state);
  renderWalls(_pd, true, true, true, true);
}

bool tickStones(PlaydateAPI* _pd, bool _doInit) {
  if (_doInit == true) {
    g_ycgb_stones_state = 0;
    m_player.m_position_x = 0;
    m_player.m_position_y = SIZE*9;
    g_ycgb_stones_fire = -1;
    g_ycgb_stones_correct[0] = randomiseChoices(_pd, g_ycgb_stones_coloursA, 0);
    g_ycgb_stones_correct[1] = randomiseChoices(_pd, g_ycgb_stones_coloursB, 1);
    g_ycgb_stones_correct[2] = randomiseChoices(_pd, g_ycgb_stones_coloursC, 2);
    return false;
  }

  if (g_ycgb_stones_state == 0) { // start initial move
    enterRoom(&g_ycgb_stones_state);
  } else if (g_ycgb_stones_state == 1) { // initial move is done
    setGameState(kAwaitInput);
    g_ycgb_stones_state = 5; // for consistency w dark.c
  } else {
    stonesCommon(&g_ycgb_stones_state, &g_ycgb_stones_fire, g_ycgb_stones_correct, /*dark*/ false);
  }

  return false;
}
