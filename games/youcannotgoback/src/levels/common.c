#include "common.h"
#include "../render.h"
#include "../sound.h"

void moveToExit(int* _state) {
  m_player.m_target_x = SIZE*17;
  if (getPlayerChoice() == 0) m_player.m_target_y = SIZE*5;
  else if (getPlayerChoice() == 1) m_player.m_target_y = SIZE*9;
  else if (getPlayerChoice() == 2) m_player.m_target_y = SIZE*13;
  setGameState(kMovePlayer);
  ++(*_state);
}

#define N_X 5
#define N_Y 4

void addCluter(int _xMax, int _yUp, int _yDn) {
  // Min clutter, if we are leaving a hint then we need at least 1
  int _minClutter = 0;
  int _hint = m_dungeon.m_roomGiveHint[m_dungeon.m_level][m_dungeon.m_room];
  if (_hint == kGreekLetter || _hint == kNumber) {
    _minClutter = 1;
  }

  int _nClutter = _minClutter + ( rand() % ( MAX_PLACE_CLUTTER - _minClutter + 1 )  ); // 0-5 or 1-5

  int[N_X] _xCoords;
  _xCoords[0] = 3; _xCoords[1] = 5; _xCoords[2] = 8; _xCoords[3] = 10; _xCoords[4] = 13;
  int[N_Y] _yCoords;
  _yCoords[0] = 2; _yCoords[1] = 6; _yCoords[2] = 12; _yCoords[3] = 16;

  for (int _c = 0; _c < _nClutter; ++_c) {
    int _abort = 0;
    while (++_abort < 50) {
      int _x = _xCoords[ rand() % N_X ];
      int _y = _yCoords[ rand() % N_Y ];
      if (_x > _xMax && _y > _yUp && _y < _yDn) continue; // Check location
      bool _cont = false;
      for (int _check = 0; _check < m_clutter.m_nClutter; ++_check) { // Check does not exist
        if (m_clutter.m_position_x[_check] == _x && m_clutter.m_position_y[_check] == _y) _cont = true;
      }
      if (_cont == true) continue;
      m_clutter.m_position_x[ m_clutter.m_nClutter ] = _x;
      m_clutter.m_position_y[ m_clutter.m_nClutter ] = _y;
      ++m_clutter.m_nClutter;
      break;
    }
  }
}

void enterRoom(int* _state) {
  m_player.m_target_x = SIZE*3;
  m_player.m_target_y = SIZE*9;
  setGameState(kMovePlayer);
  ++(*_state);
}

void shuffler(PlaydateAPI* _pd, int* _choices, int _offset, int _rand) {
  for (int _c = 0; _c < 3; ++_c) {
    int _c1 = _c + 1, _c2 = _c + 2;
    if (_c1 >= 3) _c1 -= 3;
    if (_c2 >= 3) _c2 -= 3;
    while (_choices[_c] == -1 || _choices[_c] == _choices[_c1] || _choices[_c] == _choices[_c2]) {
      _choices[_c] = _offset + (rand() % _rand);
    }
  }
}

int randomiseChoices(PlaydateAPI* _pd, int* _choices, int _stage) {
  // Have an array size 3, first choose correct location

  for (int _i = 0; _i < 3; ++_i) _choices[ _i ] = -1;
  int _c = rand() % 3;

  int _type = m_dungeon.m_roomNeedHint[ m_dungeon.m_level ][ m_dungeon.m_room ];
  int _value = m_dungeon.m_roomNeedHintValue[ m_dungeon.m_level ][ m_dungeon.m_room ];

  if ( _type == kShield ) {
      if      (_stage == 0) _choices[_c] = getShieldA( _value );
      else if (_stage == 1) _choices[_c] = getShieldB( _value );
      else                  _choices[_c] = getShieldC( _value );
  } else {
    _choices[_c] = _value;
  }

  shuffler(_pd, _choices, 0, getHintValueMax( _type ));
  return _c;

}

int g_ycgb_stonesCommon_playerChoice = 0;

void stonesCommon(int* _state, int* _fire, int* _correct, bool _dark) {
  int _targetX, _step;

  if (*_state == 5 || *_state == 6) { _targetX = 6; _step = 0; }
  else if (*_state == 7 || *_state == 8) { _targetX = 10; _step = 1; }
  else if (*_state == 9 || *_state == 10) { _targetX = 14; _step = 2; }
  else { _targetX = 17; _step = 2; }

  if ((*_state) == 13) {
    setGameState(kFadeOut);
  } else if ((*_state) % 2 == 1) { // ODD state
    m_player.m_target_x = SIZE*_targetX;
    g_ycgb_stonesCommon_playerChoice = getPlayerChoice();
    if (g_ycgb_stonesCommon_playerChoice == 0) m_player.m_target_y = SIZE*5;
    else if (g_ycgb_stonesCommon_playerChoice == 1) m_player.m_target_y = SIZE*9;
    else if (g_ycgb_stonesCommon_playerChoice == 2) m_player.m_target_y = SIZE*13;
    setGameState(kMovePlayer);
    ++(*_state);

  } else { // EVEN

    if (getPlayerChoice() != _correct[_step]) {
      m_dungeon.m_gameOver = 1;
      setGameState(kFadeOut);
    } else if ((*_state) < 10) {
      setGameState(kAwaitInput);
    }
    if (*_state <= 10) {
      if (_dark) {
        darkSound(g_ycgb_stonesCommon_playerChoice);
        if (m_dungeon.m_gameOver) fireSound();
      } else {
        fireSound();
      }
    }
    ++(*_state); // On 6, draw first fires
    ++(*_fire);

  }
}

void renderStonesCommonFire(PlaydateAPI* _pd,
  int* _correct,
  int _fire,
  int _state)
{
  for (int _f = 0; _f < 3; ++_f) {  // Draw fires
    if (_fire < _f) break;
    for (int _i = 0; _i < 3; ++_i) {
      if (_correct[_f] == _i) continue;
      drawCBitmap(_pd, &m_fire[0], 5 + (4 * _f) , 5 + (4 * _i));
      drawCBitmap(_pd, &m_fire[1], 6 + (4 * _f) , 4 + (4 * _i));
    }
  }

  int _off = 0;
  if (_state == 7) _off = 4;
  else if (_state == 9) _off = 8;
  renderArrows(_pd, 6 + _off, 5, 4);
}
