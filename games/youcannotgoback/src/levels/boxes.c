#include "boxes.h"

int g_ycgb_boxes_state = 0;
int g_ycgb_boxes_correct = 0;
int[3] g_ycgb_boxes_coloursA; // top row
int[3] g_ycgb_boxes_coloursB; // middle row
int[3] g_ycgb_boxes_coloursC; // bottom row
int[9] g_ycgb_boxes_offset;

void updateProcBoxes(PlaydateAPI* _pd) {
  renderFloor(_pd, 0);
  renderBoxGrid(_pd, g_ycgb_boxes_coloursA, g_ycgb_boxes_coloursB, g_ycgb_boxes_coloursC, g_ycgb_boxes_offset);
  renderPlayer(_pd);
  renderWalls(_pd, true, true, true, true);
  renderArrows(_pd, 15, 5, 4);
}

bool tickBoxes(PlaydateAPI* _pd, bool _doInit) {
  if (_doInit == true) {
    g_ycgb_boxes_state = 0;
    m_player.m_position_x = 0;
    m_player.m_position_y = SIZE*9;
    g_ycgb_boxes_correct = rand() % 3;

    int _answer = m_dungeon.m_roomNeedHintValue[ m_dungeon.m_level ][ m_dungeon.m_room ];
    int _wrong1 = _answer;
    int _wrong2 = _answer;
    while (_wrong1 == _answer) _wrong1 = rand() % kNShieldTypes;
    while (_wrong2 == _answer || _wrong2 == _wrong1) _wrong2 = rand() % kNShieldTypes;

    int _a = 0, _b = 0, _c = 0;
    if (g_ycgb_boxes_correct == 0) { _a = _answer; _b = _wrong1; _c = _wrong2; }
    else if (g_ycgb_boxes_correct == 1) { _a = _wrong1; _b = _answer; _c = _wrong2; }
    else if (g_ycgb_boxes_correct == 2) { _a = _wrong1; _b = _wrong2; _c = _answer; }

    g_ycgb_boxes_coloursA[0] = getShieldA(_a); g_ycgb_boxes_coloursA[1] = getShieldA(_b); g_ycgb_boxes_coloursA[2] = getShieldA(_c);
    g_ycgb_boxes_coloursB[0] = getShieldB(_a); g_ycgb_boxes_coloursB[1] = getShieldB(_b); g_ycgb_boxes_coloursB[2] = getShieldB(_c);
    g_ycgb_boxes_coloursC[0] = getShieldC(_a); g_ycgb_boxes_coloursC[1] = getShieldC(_b); g_ycgb_boxes_coloursC[2] = getShieldC(_c);

    for (int _i = 0; _i < 9; ++_i) g_ycgb_boxes_offset[_i] = -4 + (rand() % 9);

    return false;
  }

  if (g_ycgb_boxes_state == 0) { // start initial move
    enterRoom(&g_ycgb_boxes_state);
  } else if (g_ycgb_boxes_state == 1) { // initial move is done
    setGameState(kAwaitInput);
    ++g_ycgb_boxes_state;
  } else if (g_ycgb_boxes_state == 2) {
    if (getPlayerChoice() != g_ycgb_boxes_correct) { //Wrong solution!
      if (m_dungeon.m_lives > 0) --m_dungeon.m_lives;
      else m_dungeon.m_rooms[ m_dungeon.m_level ][ m_dungeon.m_room + 1 ] = kDeath;
    }
    moveToExit(&g_ycgb_boxes_state);
  } else if (g_ycgb_boxes_state == 3) {
    setGameState(kFadeOut);
  }


  return false;
}
