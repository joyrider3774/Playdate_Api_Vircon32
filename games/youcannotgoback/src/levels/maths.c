#include "maths.h"

int g_ycgb_maths_state = 0;
int g_ycgb_maths_puzzle;
int[4] g_ycgb_maths_sequence;
int[3] g_ycgb_maths_choices;
int g_ycgb_maths_correct = 0;

void updateProcMaths(PlaydateAPI* _pd) {

  renderFloor(_pd, 0);

  _pd->graphics->fillRect(SIZE*7, SIZE*8, 47, 31, kColorBlack);

  drawCBitmap(_pd, &m_block, 6, 11);
  drawCBitmap(_pd, &m_block, 6, 7);
  drawCBitmap(_pd, &m_block, 8, 11);
  drawCBitmap(_pd, &m_block, 8, 7);
  drawCBitmap(_pd, &m_block, 10, 11);
  drawCBitmap(_pd, &m_block, 10, 7);
  drawCBitmap(_pd, &m_block, 12, 11);
  drawCBitmap(_pd, &m_block, 12, 7);

  for (int _s = 0; _s < 3; ++_s) {
    PDRect _b;
    _b.x = (7 + _s*2)*SIZE; _b.y = 9*SIZE + 4; _b.width = 16; _b.height = 16;
    renderHintNumber(_pd, &_b, g_ycgb_maths_sequence[_s], false);   // sequence
  }

  renderClutter(_pd);
  renderPlayer(_pd);
  renderWalls(_pd, true, true, true, true);
  renderWallClutter(_pd);

  for (int _s = 0; _s < 3; ++_s) {
    PDRect _b;
    _b.x = 16*SIZE - 3; _b.y = (5 + (_s*4))*SIZE - 2; _b.width = 2*SIZE + 5; _b.height = 2*SIZE + 4;   // Choices
    renderFrame(_pd, &_b);
    PDRect _b2;
    _b2.x = 16*SIZE - 2; _b2.y = (6 + (_s*4))*SIZE - 4; _b2.width = 19; _b2.height = 16;
    renderHintNumber(_pd, &_b2, g_ycgb_maths_choices[_s], false);
  }
  renderArrows(_pd, 14, 5, 4);

}

bool tickMaths(PlaydateAPI* _pd, bool _doInit) {
  if (_doInit == true) {
    g_ycgb_maths_state = 0;
    m_player.m_position_x = 0;
    m_player.m_position_y = SIZE*9;
    addCluter(5, 20, 1);

    g_ycgb_maths_puzzle = rand() % kNMathsPuzzles; // Choose seq
    int _difficulty = MIN(4, m_dungeon.m_difficulty);
    g_ycgb_maths_sequence[0] = (10 * _difficulty) + rand()%25; // Choose starting
    int _mod = 1 + rand() % (5 + _difficulty * 2); // Chose modifier
    for (int _i = 1; _i < 4; ++_i) {
      if (g_ycgb_maths_puzzle == kAdd) g_ycgb_maths_sequence[_i] = g_ycgb_maths_sequence[_i - 1] + _mod; // Do seq
    }

    g_ycgb_maths_choices[ 0 ] = -1;
    g_ycgb_maths_choices[ 1 ] = -1;
    g_ycgb_maths_choices[ 2 ] = -1;

    g_ycgb_maths_correct = rand() % 3;
    g_ycgb_maths_choices[ g_ycgb_maths_correct ] = g_ycgb_maths_sequence[3];

    shuffler(_pd, g_ycgb_maths_choices, g_ycgb_maths_sequence[3] - 10, 20);

    for (int _i = 0; _i < 3; ++_i) {
      if (g_ycgb_maths_choices[_i] < 0) g_ycgb_maths_choices[_i] *= -1;
    }

    return false;
  }

  if (g_ycgb_maths_state == 0) {
    enterRoom(&g_ycgb_maths_state);
  } else if (g_ycgb_maths_state == 1) {
    setGameState(kAwaitInput);
    ++g_ycgb_maths_state;
  } else if (g_ycgb_maths_state == 2) { // check answer and move to chosen door
    if (getPlayerChoice() != g_ycgb_maths_correct) {
      if (m_dungeon.m_lives > 0) --m_dungeon.m_lives;
      else m_dungeon.m_rooms[ m_dungeon.m_level ][ m_dungeon.m_room + 1 ] = kDeath;
    }
    if (getPlayerChoice() == 0) { m_player.m_target_x = SIZE*17; m_player.m_target_y = SIZE*5; }
    else if (getPlayerChoice() == 1) { m_player.m_target_x = SIZE*13; m_player.m_target_y = SIZE*11; }
    else if (getPlayerChoice() == 2) { m_player.m_target_x = SIZE*17; m_player.m_target_y = SIZE*13; }
    setGameState(kMovePlayer);
    ++g_ycgb_maths_state;
  } else if (g_ycgb_maths_state == 3) {
    if (getPlayerChoice() == 1) {
      m_player.m_target_x = SIZE*17;
      m_player.m_target_y = SIZE*9;
      setGameState(kMovePlayer);
    }
    ++g_ycgb_maths_state;
  } else if (g_ycgb_maths_state == 4) {
    setGameState(kFadeOut);
  }

  return false;
}
