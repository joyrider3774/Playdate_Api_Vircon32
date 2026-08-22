#include "dark.h"
#include "../sound.h"

int g_ycgb_dark_state = 0;
int g_ycgb_dark_fire = -1;
int[3] g_ycgb_dark_correct;
int[3] g_ycgb_dark_colours;
int g_ycgb_dark_ringSize = 0;

void updateProcDark(PlaydateAPI* _pd) {

  if (g_ycgb_dark_state < 4) { // Render hint
    renderClear(_pd, false);
    _pd->graphics->drawEllipse(/*x*/ (7 + 4*g_ycgb_dark_state)*SIZE - g_ycgb_dark_ringSize,
      /*y*/ (6 + 4*g_ycgb_dark_correct[g_ycgb_dark_state])*SIZE - g_ycgb_dark_ringSize,
      /*width*/ g_ycgb_dark_ringSize*2,
      /*height*/ g_ycgb_dark_ringSize*2,
      /*lineWidth*/ 3,
      /*startAngle*/ 0,
      /*endAngle*/ 0,
      /*LCDColor*/ kColorWhite);
    return;
  }

  renderPit(_pd);
  renderStandingStoneFloor(_pd);
  renderStandingStoneGrid(_pd, g_ycgb_dark_colours, g_ycgb_dark_colours, g_ycgb_dark_colours, g_ycgb_dark_correct, g_ycgb_dark_state, false);
  renderPlayer(_pd);
  renderStonesCommonFire(_pd, g_ycgb_dark_correct, g_ycgb_dark_fire, g_ycgb_dark_state);
  renderWalls(_pd, true, true, true, true);
}

bool tickDark(bool _doInit) {
  if (_doInit == true) {
    g_ycgb_dark_state = 0;
    m_player.m_position_x = SIZE*3;
    m_player.m_position_y = SIZE*9;
    g_ycgb_dark_fire = -1;
    g_ycgb_dark_ringSize = 0;
    g_ycgb_dark_colours[0] = 32; g_ycgb_dark_colours[1] = 32; g_ycgb_dark_colours[2] = 32; // Defaults to gray
    for (int _i = 0; _i < 3; ++_i) {
      g_ycgb_dark_correct[_i] = rand() % 3;
    }
    darkSound(g_ycgb_dark_correct[g_ycgb_dark_state]);
    setGameState(kLevelSpecific); // Overwrite "fade in"
    return false;
  }

  if (g_ycgb_dark_state < 3) { // start initial move
    g_ycgb_dark_ringSize += 1 + MIN(4, m_dungeon.m_difficulty);
    if (g_ycgb_dark_ringSize > 20) {
      ++g_ycgb_dark_state;
      darkSound(g_ycgb_dark_correct[g_ycgb_dark_state]);
      g_ycgb_dark_ringSize = 0;
    }
    return true; // re-render
  } else if (g_ycgb_dark_state == 3) {
    setGameState(kFadeIn);
    ++g_ycgb_dark_state;
  } else if (g_ycgb_dark_state == 4) {
    setGameState(kAwaitInput);
    ++g_ycgb_dark_state;
  } else {
    stonesCommon(&g_ycgb_dark_state, &g_ycgb_dark_fire, g_ycgb_dark_correct, /*dark*/ true);
  }

  return false;
}
