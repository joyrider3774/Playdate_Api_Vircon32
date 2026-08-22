#include "math.h"
#include "dark.h"
#include "../sound.h"

int g_ycgb_pattern_state = 0;
int g_ycgb_pattern_fire = -1;
int[3] g_ycgb_pattern_correct;

int[3] g_ycgb_pattern_id0;
int[3] g_ycgb_pattern_id1;
int[3] g_ycgb_pattern_id2;

float[3] g_ycgb_pattern_angles;

#define L_1 4
#define L_2 1

void updateProcPattern(PlaydateAPI* _pd) {

  renderPit(_pd);
  renderStandingStoneFloor(_pd);

  if (g_ycgb_pattern_state < 12) renderWalls(_pd, true, true, true, true);

  // Under: Hints
  if (g_ycgb_pattern_state > 6) {
    renderPatternUnder(_pd, 11, 6,  g_ycgb_pattern_id0[g_ycgb_pattern_correct[0]], g_ycgb_pattern_id1[0]);
    renderPatternUnder(_pd, 11, 10, g_ycgb_pattern_id0[g_ycgb_pattern_correct[0]], g_ycgb_pattern_id1[1]);
    renderPatternUnder(_pd, 11, 14, g_ycgb_pattern_id0[g_ycgb_pattern_correct[0]], g_ycgb_pattern_id1[2]);
  }

  renderStandingStoneGrid(_pd, g_ycgb_pattern_id0, g_ycgb_pattern_id1, g_ycgb_pattern_id2, g_ycgb_pattern_correct, g_ycgb_pattern_state, true);

  // Line: Hints
  if (g_ycgb_pattern_state > 8) {
    renderPatternLine(_pd, 15, 6,  g_ycgb_pattern_angles[0], kColorWhite, kColorBlack, L_1, L_2);
    renderPatternLine(_pd, 15, 10, g_ycgb_pattern_angles[1], kColorWhite, kColorBlack, L_1, L_2);
    renderPatternLine(_pd, 15, 14, g_ycgb_pattern_angles[2], kColorWhite, kColorBlack, L_1, L_2);
  }

  renderPlayer(_pd);

  renderStonesCommonFire(_pd, g_ycgb_pattern_correct, g_ycgb_pattern_fire, g_ycgb_pattern_state);

  // Only put the wall on tope while we are exiting
  if (g_ycgb_pattern_state >= 12) renderWalls(_pd, true, true, true, true);

  // Answer box
  _pd->graphics->fillEllipse(3*SIZE + 0, 0, (SIZE*5) - 0, (SIZE*5) - 0, 0, 0, kColorBlack);
  _pd->graphics->fillEllipse(3*SIZE + 1, 1, (SIZE*5) - 2, (SIZE*5) - 2, 0, 0, kColorWhite);
  _pd->graphics->fillEllipse(3*SIZE + 2, 2, (SIZE*5) - 4, (SIZE*5) - 4, 0, 0, kColorBlack);

  // Answer
  renderPatternUnder(_pd, 5.5, 2.5, g_ycgb_pattern_id0[g_ycgb_pattern_correct[0]], g_ycgb_pattern_id1[g_ycgb_pattern_correct[1]]);
  renderStandingStone(_pd, 5.5, 2.5, kColorWhite, g_ycgb_pattern_id0[g_ycgb_pattern_correct[0]]);
  renderPatternLine(_pd, 5.5, 2.5, g_ycgb_pattern_angles[g_ycgb_pattern_correct[2]], kColorWhite, kColorBlack, L_1, L_2);

}

void ycgb_randAssign(int* _id) {
  _id[0] = rand() % 3;
  int _r = rand() % 3;
  while (_r == _id[0]) _r = rand() % 3;
  _id[1] = _r;
  while (_r == _id[0] || _r == _id[1]) _r = rand() % 3;
  _id[2] = _r;
}

bool tickPattern(bool _doInit) {
  if (_doInit == true) {
    g_ycgb_pattern_state = 0;
    m_player.m_position_x = SIZE*3;
    m_player.m_position_y = SIZE*9;
    g_ycgb_pattern_fire = -1;
    for (int _i = 0; _i < 3; ++_i) {
      g_ycgb_pattern_correct[_i] = rand() % 3;
    }
    ycgb_randAssign(g_ycgb_pattern_id0);
    ycgb_randAssign(g_ycgb_pattern_id1);
    ycgb_randAssign(g_ycgb_pattern_id2);

    // Choose angles
    {
      int _angleCorrect = g_ycgb_pattern_correct[2];
      g_ycgb_pattern_angles[_angleCorrect] = 20.0 * pi/180.0 * (rand()%9);
      float _aMod = 60.0 / (float)(m_dungeon.m_difficulty + 1);
      for (int _i = 0; _i < 3; ++_i) {
        if (_i == _angleCorrect) continue;
        int _diff = g_ycgb_pattern_id1[_i] - g_ycgb_pattern_id1[_angleCorrect];
        float _aDiff = (pi/180.0) * _aMod * _diff;
        g_ycgb_pattern_angles[_i] = g_ycgb_pattern_angles[_angleCorrect] + _aDiff;
      }
    }

    return false;
  }

  if (g_ycgb_pattern_state == 0) { // start initial move
    enterRoom(&g_ycgb_pattern_state);
  } else if (g_ycgb_pattern_state == 1) { // initial move is done
    setGameState(kAwaitInput);
    g_ycgb_pattern_state = 5; // for consistency w dark.c
  } else {
    stonesCommon(&g_ycgb_pattern_state, &g_ycgb_pattern_fire, g_ycgb_pattern_correct, /*dark*/ false);
  }

  return false;
}
