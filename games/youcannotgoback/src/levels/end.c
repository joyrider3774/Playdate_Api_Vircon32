#include "end.h"
#include "../generate.h"
#include "../sound.h"

int g_ycgb_end_state = 0;
int[64] g_ycgb_end_timeDisplay;
int[64] g_ycgb_end_scoreDisplay;

#define SCORE_MAX 10000
#define LOSS_PER_TICK 1

void updateProcEnd(PlaydateAPI* _pd, bool _isRotated) {

  renderClear(_pd, false);
  int _x = 0;
  int _w = 144;
  if (_isRotated) { _x = SIZE*2; _w = 144-(SIZE*4); }
  if (m_dungeon.m_gameOver == 1) {
    PDRect _rect;
    _rect.x = _x; _rect.y = 0; _rect.width = _w; _rect.height = 43;
    int* _end1 = "OOOH, NASTY...";
    if (_isRotated) _end1 = "OOH, NASTY..";
    renderTextInFrame(_pd, _end1, &_rect);
    drawBitmapAbs(_pd, m_grave, 50, 50);
    PDRect _rect2;
    _rect2.x = 28; _rect2.y = 125; _rect2.width = 88; _rect2.height = 43;
    renderTextInFrame(_pd, "RESTART", &_rect2);
    if (getGameState() == kAwaitInput && getFrameCount() < ANIM_FPS/2) {
      drawCBitmap(_pd, &m_arrow_d, 3, 13);
      drawCBitmap(_pd, &m_arrow_d, 13, 13);
    }
  } else {
    PDRect _rect;
    _rect.x = _x; _rect.y = 0; _rect.width = _w; _rect.height = 60;
    renderTextInFrame(_pd, "NICELY DONE!\n DUNGEONEER", &_rect);
    drawBitmapAbs(_pd, m_treasureBanner, 19, _rect.height + 5);
    PDRect _rect2;
    _rect2.x = 0; _rect2.y = _rect.height + 84; _rect2.width = 144; _rect2.height = 20;
    renderBorderText(_pd, &_rect2, m_fontMain, g_ycgb_end_timeDisplay, 2, false);
    _rect2.y += 14;
    renderBorderText(_pd, &_rect2, m_fontMain, g_ycgb_end_scoreDisplay, 2, false);
    if (getGameState() == kAwaitInput && getFrameCount() < ANIM_FPS/2) {
      drawCBitmap(_pd, &m_arrow_d, 8, 12);
    }
  }
}

bool tickEnd(PlaydateAPI* _pd, bool _doInit) {
  if (_doInit == true) {
    g_ycgb_end_state = 0;
    if (m_dungeon.m_gameOver == 2) {
      int _totalSecs = m_dungeon.m_ticksTotal/ANIM_FPS;
      g_ycgb_end_timeDisplay[0] = 0;
      strcat(g_ycgb_end_timeDisplay, "TIME ");
      ycgb_appendInt(g_ycgb_end_timeDisplay, _totalSecs / 60);
      strcat(g_ycgb_end_timeDisplay, "m");
      ycgb_appendInt(g_ycgb_end_timeDisplay, _totalSecs % 60);
      strcat(g_ycgb_end_timeDisplay, "s");

      int _score = SCORE_MAX - (m_dungeon.m_ticksTotal * LOSS_PER_TICK);
      if (_score < 0) _score = 0;
      g_ycgb_end_scoreDisplay[0] = 0;
      strcat(g_ycgb_end_scoreDisplay, "SCORE ");
      ycgb_appendInt(g_ycgb_end_scoreDisplay, _score);
    }
    return false;
  }

  if (g_ycgb_end_state == 0) {
    setGameState(kAwaitInput);
    if (m_dungeon.m_gameOver == 1) {
      looseSound();
    } else {
      winSound();
    }
    ++g_ycgb_end_state;
  } else if (g_ycgb_end_state == 1) { // restart
    generate(_pd);
  }

  return false;
}
