#include "arrows.h"
#include "common.h"
#include "../sound.h"

int g_ycgb_arrows_state = 0;
int g_ycgb_arrows_tickA = 0;
int g_ycgb_arrows_tickB = 0;

int g_ycgb_arrows_start = 0;
int g_ycgb_arrows_correct = 0;

int[3][3] g_ycgb_arrows_maze0;
int[5][7] g_ycgb_arrows_maze1;

int[5*7*2] g_ycgb_arrows_stack;
int g_ycgb_arrows_head = 0;

int[3][3] g_ycgb_arrows_mazeDisp0;
int[5][7] g_ycgb_arrows_mazeDisp1;

LCDBitmap* ycgb_arrowsBmp(PlaydateAPI* _pd, int _x) {
 return _pd->graphics->getTableBitmap(m_floorArrow, (_x + g_ycgb_arrows_tickB) % 8);
}

void updateProcArrows(PlaydateAPI* _pd) {
  renderFloor(_pd, 0);
  renderStandingStone(_pd, 5, 6 + g_ycgb_arrows_start*4, kColorBlack, kCircle);

  renderClutter(_pd);
  renderPlayer(_pd);

  // render floor arrows
  bool _r = m_player.m_position_x > SIZE*8 && getFlash(true);
  int MAX_X = 3;
  int MAX_Y = 3;
  if (m_dungeon.m_difficulty != 0) { MAX_X = 5; MAX_Y = 7; }
  for (int _x = 0; _x < MAX_X; ++_x) {
    for (int _y = 0; _y < MAX_Y; ++_y) {
      if (m_dungeon.m_difficulty == 0) {
        if (_r && g_ycgb_arrows_maze0[_x][_y] == 2) _pd->graphics->setDrawMode(kDrawModeInverted);
        else _pd->graphics->setDrawMode(kDrawModeCopy);
        drawBitmap(_pd, ycgb_arrowsBmp(_pd, g_ycgb_arrows_mazeDisp0[_x][_y]), 4 + (4*_x), 5 + (4*_y));
      } else {
        if (_r && g_ycgb_arrows_maze1[_x][_y] == 2) _pd->graphics->setDrawMode(kDrawModeInverted);
        else _pd->graphics->setDrawMode(kDrawModeCopy);
        drawBitmap(_pd, ycgb_arrowsBmp(_pd, g_ycgb_arrows_mazeDisp1[_x][_y]), 4 + (2*_x), 3 + (2*_y));
      }
    }
  }
  _pd->graphics->setDrawMode(kDrawModeCopy);

  // Draw on top
  if (m_player.m_position_x <= SIZE*4 && getFlash(true)) renderPlayer(_pd);

  renderWalls(_pd, true, true, true, true);
  renderWallClutter(_pd);
  renderArrows(_pd, 15, 5, 4);
}

void ycgb_arrowsPushStack(int _x, int _y) {
  g_ycgb_arrows_stack[(g_ycgb_arrows_head * 2) + 0] = _x;
  g_ycgb_arrows_stack[(g_ycgb_arrows_head * 2) + 1] = _y;
  if (m_dungeon.m_difficulty == 0) g_ycgb_arrows_maze0[_x][_y] = 1;
  else                             g_ycgb_arrows_maze1[_x][_y] = 1;
  ++g_ycgb_arrows_head;
}

void ycgb_arrowsPopStack(int* _xPtr, int* _yPtr) {
  --g_ycgb_arrows_head;
  *_xPtr = g_ycgb_arrows_stack[(g_ycgb_arrows_head * 2) + 0];
  *_yPtr = g_ycgb_arrows_stack[(g_ycgb_arrows_head * 2) + 1];
}

void ycgb_arrowsGetStack(int _loc, int* _xPtr, int* _yPtr) {
  *_xPtr = g_ycgb_arrows_stack[(_loc * 2) + 0];
  *_yPtr = g_ycgb_arrows_stack[(_loc * 2) + 1];
}

bool ycgb_arrowsGetOccupied(int _x, int _y) {
  int MAX_X = 3;
  int MAX_Y = 3;
  if (m_dungeon.m_difficulty != 0) { MAX_X = 5; MAX_Y = 7; }
  if (_x < 0 || _x >= MAX_X || _y < 0 || _y >= MAX_Y) return true;
  if (m_dungeon.m_difficulty == 0) return g_ycgb_arrows_maze0[_x][_y];
  else                             return g_ycgb_arrows_maze1[_x][_y];
}

bool ycgb_arrowsTryMove(int* _xPtr, int* _yPtr, bool _backtrack) {
  // Get available options
  int[8] _options;
  int _nOpt = 0;
  if (!ycgb_arrowsGetOccupied(*_xPtr + 0, *_yPtr - 1)) { _options[_nOpt] = kN; _nOpt = _nOpt + 1; }
  if (!ycgb_arrowsGetOccupied(*_xPtr + 1, *_yPtr + 0)) { _options[_nOpt] = kE; _nOpt = _nOpt + 1; }
  if (!ycgb_arrowsGetOccupied(*_xPtr + 0, *_yPtr + 1)) { _options[_nOpt] = kS; _nOpt = _nOpt + 1; }
  if (!ycgb_arrowsGetOccupied(*_xPtr - 1, *_yPtr + 0)) { _options[_nOpt] = kW; _nOpt = _nOpt + 1; }
  if (m_dungeon.m_difficulty >= 2) {
    if (!ycgb_arrowsGetOccupied(*_xPtr + 1, *_yPtr - 1)) { _options[_nOpt] = kNE; _nOpt = _nOpt + 1; }
    if (!ycgb_arrowsGetOccupied(*_xPtr + 1, *_yPtr + 1)) { _options[_nOpt] = kSE; _nOpt = _nOpt + 1; }
    if (!ycgb_arrowsGetOccupied(*_xPtr - 1, *_yPtr + 1)) { _options[_nOpt] = kSW; _nOpt = _nOpt + 1; }
    if (!ycgb_arrowsGetOccupied(*_xPtr - 1, *_yPtr - 1)) { _options[_nOpt] = kNW; _nOpt = _nOpt + 1; }
  }
  if (_nOpt == 0) {
    // Cannot move
    return false;
  }
  // Were we backtracking? If so we have stopped and need to re-push this popped coord
  if (_backtrack) ycgb_arrowsPushStack(*_xPtr, *_yPtr);
  int _chosenOpt = _options[ rand() % _nOpt ];
  if (_chosenOpt == kN) { *_yPtr -= 1; }
  else if (_chosenOpt == kE) { *_xPtr += 1; }
  else if (_chosenOpt == kS) { *_yPtr += 1; }
  else if (_chosenOpt == kW) { *_xPtr -= 1; }
  else if (_chosenOpt == kNE) { *_xPtr += 1; *_yPtr -= 1; }
  else if (_chosenOpt == kSE) { *_xPtr += 1; *_yPtr += 1; }
  else if (_chosenOpt == kSW) { *_xPtr -= 1; *_yPtr += 1; }
  else if (_chosenOpt == kNW) { *_xPtr -= 1; *_yPtr -= 1; }
  // Do move
  ycgb_arrowsPushStack(*_xPtr, *_yPtr);
  return true;
}

void ycgb_arrowsGen(PlaydateAPI* _pd) {
  memset(g_ycgb_arrows_maze0, 0, 3*3);
  memset(g_ycgb_arrows_maze1, 0, 5*7);
  memset(g_ycgb_arrows_stack, 0, 5*7*2);
  int MAX_X = 3;
  if (m_dungeon.m_difficulty != 0) MAX_X = 5;
  int _begin, _end;
  // Modify entry and exit points for the larger maze
  if (m_dungeon.m_difficulty == 0) {
    _begin = g_ycgb_arrows_start;
    _end = g_ycgb_arrows_correct;
  }  else {
    _begin = (g_ycgb_arrows_start * 2) + 1;
    _end = (g_ycgb_arrows_correct * 2) + 1;
  }
  g_ycgb_arrows_head = 0;
  int _x = 0, _y = _begin;
  bool _backtrack = false;
  // Add start
  ycgb_arrowsPushStack(_x, _y);
  do {
    // Try and move to a new square
    bool didMove = ycgb_arrowsTryMove(&_x, &_y, _backtrack);
    // Else unwind one square
    if (!didMove) {
      ycgb_arrowsPopStack(&_x, &_y);
      _backtrack = true;
    } else {
      _backtrack = false;
    }
  } while (!(_x == MAX_X-1 && _y == _end));
}

int ycgb_arrowsGetDir(int _curX, int _curY, int _toX, int _toY) {
  if (_toX > _curX && _toY < _curY) return kNE;
  if (_toX > _curX && _toY > _curY) return kSE;
  if (_toX < _curX && _toY > _curY) return kSW;
  if (_toX < _curX && _toY < _curY) return kNW;
  //
  if (_toX > _curX) return kE;
  if (_toX < _curX) return kW;
  if (_toY > _curY) return kS;
  if (_toY < _curY) return kN;
  return kN;
}

void ycgb_arrowsSet(PlaydateAPI* _pd) {
  // Walk the stack up to the last place (which must point right)
  for (int _s = 0; _s < g_ycgb_arrows_head - 1; ++_s) {
    int _curX = 0, _curY = 0, _toX = 0, _toY = 0;
    ycgb_arrowsGetStack(_s + 0, &_curX, &_curY);
    ycgb_arrowsGetStack(_s + 1, &_toX, &_toY);
    if (m_dungeon.m_difficulty == 0) {
      g_ycgb_arrows_mazeDisp0[_curX][_curY] = ycgb_arrowsGetDir(_curX, _curY, _toX, _toY);
      g_ycgb_arrows_maze0[_curX][_curY] = 2; // on the path
    } else {
      g_ycgb_arrows_mazeDisp1[_curX][_curY] = ycgb_arrowsGetDir(_curX, _curY, _toX, _toY);
      g_ycgb_arrows_maze1[_curX][_curY] = 2; // on the path
    }
  }
  // Final path piece (we already set this to kE)
  int _x = 0, _y = 0;
  ycgb_arrowsGetStack(g_ycgb_arrows_head - 1, &_x, &_y);
  if (m_dungeon.m_difficulty == 0) {
    g_ycgb_arrows_maze0[_x][_y] = 2;
  } else {
    g_ycgb_arrows_maze1[_x][_y] = 2;
  }
}

#define TICK 6

bool tickArrows(PlaydateAPI* _pd, bool _doInit) {
  if (_doInit == true) {
    int MAX_X = 3;
    int MAX_Y = 3;
    if (m_dungeon.m_difficulty != 0) { MAX_X = 5; MAX_Y = 7; }
    g_ycgb_arrows_state = 0;
    g_ycgb_arrows_tickA = TICK/3;
    g_ycgb_arrows_tickB = TICK;
    m_player.m_position_x = 0;
    m_player.m_position_y = SIZE*9;
    g_ycgb_arrows_start = rand() % 3; // entry point
    g_ycgb_arrows_correct = rand() % 3; // exit point

    // Randomize
    int maxR = 4;
    if (m_dungeon.m_difficulty >= 2) maxR = 8;
    for (int _x = 0; _x < MAX_X; ++_x) {
      for (int _y = 0; _y < MAX_Y; ++_y) {
        if (m_dungeon.m_difficulty == 0) g_ycgb_arrows_mazeDisp0[_x][_y] = rand() % maxR;
        else                             g_ycgb_arrows_mazeDisp1[_x][_y] = rand() % maxR;
      }
    }

    // But the three exits always point right
    if (m_dungeon.m_difficulty == 0) {
      g_ycgb_arrows_mazeDisp0[2][0] = kE;
      g_ycgb_arrows_mazeDisp0[2][1] = kE;
      g_ycgb_arrows_mazeDisp0[2][2] = kE;
    } else {
      g_ycgb_arrows_mazeDisp1[4][1] = kE;
      g_ycgb_arrows_mazeDisp1[4][3] = kE;
      g_ycgb_arrows_mazeDisp1[4][5] = kE;
      if (m_dungeon.m_difficulty >= 2) {
        g_ycgb_arrows_mazeDisp1[4][0] = kSE;
        int _r2 = kSE; if (rand() % 2 == 0) _r2 = kNE;
        g_ycgb_arrows_mazeDisp1[4][2] = _r2;
        int _r4 = kSE; if (rand() % 2 == 0) _r4 = kNE;
        g_ycgb_arrows_mazeDisp1[4][4] = _r4;
        g_ycgb_arrows_mazeDisp1[4][6] = kNW;
      }
    }

    // Make path
    ycgb_arrowsGen(_pd);
    // Set path
    ycgb_arrowsSet(_pd);
    return false;
  }

  if (g_ycgb_arrows_state == 0) { // start initial move
    enterRoom(&g_ycgb_arrows_state);
  } else if (g_ycgb_arrows_state == 1) { // initial move is done
    m_player.m_target_x = SIZE*4;
    if (g_ycgb_arrows_start == 0) m_player.m_target_y = SIZE*5;
    else if (g_ycgb_arrows_start == 1) m_player.m_target_y = SIZE*9;
    else if (g_ycgb_arrows_start == 2) m_player.m_target_y = SIZE*13;
    setGameState(kMovePlayer);
    ++g_ycgb_arrows_state;
  } else if (g_ycgb_arrows_state == 2) { // Anim
    setGameState(kLevelSpecific);
    if (--g_ycgb_arrows_tickA == 0) {
      g_ycgb_arrows_tickA = TICK/3;
      clackSound();
      if (--g_ycgb_arrows_tickB == 0) ++g_ycgb_arrows_state;
    }
  } else if (g_ycgb_arrows_state == 3) {
    setGameState(kAwaitInput);
    ++g_ycgb_arrows_state;
  } else if (g_ycgb_arrows_state == 4) {
   if (getPlayerChoice() != g_ycgb_arrows_correct) { //Wrong solution!
     if (m_dungeon.m_lives > 0) --m_dungeon.m_lives;
     else m_dungeon.m_rooms[ m_dungeon.m_level ][ m_dungeon.m_room + 1 ] = kDeath;
   }
   moveToExit(&g_ycgb_arrows_state);
  } else if (g_ycgb_arrows_state == 5) {
    setGameState(kFadeOut);
  }
  return true;

}
