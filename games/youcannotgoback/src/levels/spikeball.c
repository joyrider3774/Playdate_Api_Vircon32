#include "math.h"
#include "spikeball.h"
#include "../sprite.h"
#include "../sound.h"

int g_ycgb_spikeball_state = 0;
int g_ycgb_spikeball_frame = 0;

int[3] g_ycgb_spikeball_x;
int[3] g_ycgb_spikeball_y;
float[3][3] g_ycgb_spikeball_r; // rotation
int[3][3] g_ycgb_spikeball_s; // state

// activation order
int[3][3] g_ycgb_spikeball_a0;
int[3][3] g_ycgb_spikeball_a1;
int[3][3] g_ycgb_spikeball_a2;
int[3][3] g_ycgb_spikeball_a3;

int g_ycgb_spikeball_location = 1; // 0=top, 1=middle, 2=bottom

void renderSpikeballLower(PlaydateAPI* _pd, int _x, int _y) {
  if (_x>0) renderStandingStone(_pd, g_ycgb_spikeball_x[_x], g_ycgb_spikeball_y[_y], kColorBlack, kCircle);

  int _status = g_ycgb_spikeball_s[_x][_y];
  if (_status > 35) {
    drawBitmapAbsRot(_pd, m_hole, g_ycgb_spikeball_x[_x] * SIZE, g_ycgb_spikeball_y[_y] * SIZE, g_ycgb_spikeball_r[_x][_y]);
  }
}

void renderSpikeballUpper(PlaydateAPI* _pd, int _x, int _y) {
  int _status = g_ycgb_spikeball_s[_x][_y];
  if (_status == 0) {
    // noop
  } else if (_status <= 2) {
    if (_status == 1) targetSound();
    drawBitmap(_pd, m_target, g_ycgb_spikeball_x[_x]-2, g_ycgb_spikeball_y[_y]-2);
  } else if (_status <= 4) {
    // noop
  } else if (_status <= 6) {
    if (_status == 5) targetSound();
    drawBitmap(_pd, m_target, g_ycgb_spikeball_x[_x]-2, g_ycgb_spikeball_y[_y]-2);
  } else if (_status <= 8) {
    // noop
  } else if (_status <= 10) {
    if (_status == 9) targetSound();
    drawBitmap(_pd, m_target, g_ycgb_spikeball_x[_x]-2, g_ycgb_spikeball_y[_y]-2);
  } else if (_status <= 12) {
    // noop
  } else if (_status <= 14) {
    drawBitmap(_pd, m_target, g_ycgb_spikeball_x[_x]-2, g_ycgb_spikeball_y[_y]-2);
  } else if (_status <= (14 + 16)) {
    if (_status == 15) fallSound();
    int _y_off = 32 - (_status + 10) * 2;
    drawBitmapAbs(_pd, m_ball, (g_ycgb_spikeball_x[_x]-2) * SIZE, (g_ycgb_spikeball_y[_y]-8) * SIZE - _y_off);
  } else if (_status <= 32) {
    if (_status == (14 + 16 + 1)) boomSound();
    drawBitmap(_pd, m_bomb[3], g_ycgb_spikeball_x[_x]-4, g_ycgb_spikeball_y[_y]-4);
  } else if (_status <= 34) {
    _pd->graphics->setDrawMode(kDrawModeInverted);
    drawBitmap(_pd, m_bomb[3], g_ycgb_spikeball_x[_x]-4, g_ycgb_spikeball_y[_y]-4);
    _pd->graphics->setDrawMode(kDrawModeCopy);
  }
}


void updateProcSpikeball(PlaydateAPI* _pd) {
  renderFloor(_pd, 0);
  renderClutter(_pd);

  //Left two blocks, under other things
  drawCBitmap(_pd, &m_block, 13, 7);
  drawCBitmap(_pd, &m_block, 12, 7);
  drawCBitmap(_pd, &m_block, 13, 11);
  drawCBitmap(_pd, &m_block, 12, 11);

  for (int _x = 0; _x < 3; ++_x) {
    for (int _y = 0; _y < 3; ++_y) {
      renderSpikeballLower(_pd, _x, _y);
    }
  }

  renderPlayer(_pd);

  // Draw the walls on top of the player when exit/enter
  // but draw the spike balls on top when in the room
  bool doneWalls = false;
  if (!(g_ycgb_spikeball_state <= 1 || g_ycgb_spikeball_state >= 8)) {
    doneWalls = true;
    renderWalls(_pd, true, true, true, true);
    renderWallClutter(_pd);
  }

  for (int _x = 0; _x < 3; ++_x) {
    for (int _y = 0; _y < 3; ++_y) {
      renderSpikeballUpper(_pd, _x, _y);
    }
  }

  if (!doneWalls) {
    renderWalls(_pd, true, true, true, true);
    renderWallClutter(_pd);
  }

  // Rightmost block, on top of wall
  drawCBitmap(_pd, &m_block, 14, 7);
  drawCBitmap(_pd, &m_block, 14, 11);

  // Movement arrows - always shown
  if (g_ycgb_spikeball_state <= 3) {
    renderArrows2(_pd, 6, 4, 5, true, true, true, true);
  } else if (g_ycgb_spikeball_state <= 5) {
    renderArrows2(_pd, 11, 4, 5, g_ycgb_spikeball_location <= 1, 1, g_ycgb_spikeball_location >= 1, true);
  }
}

bool tickSpikeball(PlaydateAPI* _pd, bool _doInit) {
  if (_doInit == true) {
    g_ycgb_spikeball_x[0] = 4; g_ycgb_spikeball_x[1] = 7; g_ycgb_spikeball_x[2] = 12;
    g_ycgb_spikeball_y[0] = 5; g_ycgb_spikeball_y[1] = 10; g_ycgb_spikeball_y[2] = 15;
    for (int _x = 0; _x < 3; ++_x) {
      for (int _y = 0; _y < 3; ++_y) {
        g_ycgb_spikeball_s[_x][_y] = 0;
        g_ycgb_spikeball_r[_x][_y] = rand() % 360;
        g_ycgb_spikeball_a0[_x][_y] = 0;
        g_ycgb_spikeball_a1[_x][_y] = 0;
        g_ycgb_spikeball_a2[_x][_y] = 0;
        g_ycgb_spikeball_a3[_x][_y] = 0;
      }
    }
    g_ycgb_spikeball_state = 0;
    g_ycgb_spikeball_frame = 0;
    m_player.m_position_x = 0;
    m_player.m_position_y = SIZE*9;
    m_player.m_target_x = SIZE*3;
    m_player.m_target_y = SIZE*9;
    addCluter(4, 0, 20); // Only left

    // Choose spike drop order
    int r;
    int _diff = m_dungeon.m_difficulty;
    if (_diff == 0) {
      // Slow Left
      g_ycgb_spikeball_a0[1][rand() % 3] = 1;

      r = rand() % 3;
      while (g_ycgb_spikeball_a0[1][r]) r = rand() % 3;
      g_ycgb_spikeball_a1[1][r] = 1;

      r = rand() % 3;
      while (g_ycgb_spikeball_a0[1][r] || g_ycgb_spikeball_a1[1][r]) r = rand() % 3;
      g_ycgb_spikeball_a2[1][r] = 1;
    } else {
      // Fast Left
      g_ycgb_spikeball_a0[1][rand() % 3] = 1;
      r = rand() % 3;
      while (g_ycgb_spikeball_a0[1][r]) r = rand() % 3;
      g_ycgb_spikeball_a0[1][r] = 1;

      r = rand() % 3;
      while (g_ycgb_spikeball_a0[1][r]) r = rand() % 3;
      g_ycgb_spikeball_a1[1][r] = 1;
    }

    if (_diff < 2) {
      // Slow Right
      g_ycgb_spikeball_a1[2][rand() % 3] = 1;

      r = rand() % 3;
      while (g_ycgb_spikeball_a1[2][r]) r = rand() % 3;
      g_ycgb_spikeball_a2[2][r] = 1;

      r = rand() % 3;
      while (g_ycgb_spikeball_a1[2][r] || g_ycgb_spikeball_a2[2][r]) r = rand() % 3;
      g_ycgb_spikeball_a3[2][r] = 1;
    } else {
      // Fast Right
      // If we also are "Fast Left", and the middle is gone, then we must force the middle
      // to be kept here else we can reach an unwinable situatuon
      bool keepMiddleFree = g_ycgb_spikeball_a0[1][1];
      if (keepMiddleFree) {
        g_ycgb_spikeball_a1[2][0] = 1;
        g_ycgb_spikeball_a1[2][2] = 1;
      } else {
        g_ycgb_spikeball_a1[2][rand() % 3] = 1;
        r = rand() % 3;
        while (g_ycgb_spikeball_a1[2][r]) r = rand() % 3;
        g_ycgb_spikeball_a1[2][r] = 1;
      }

      r = rand() % 3;
      while (g_ycgb_spikeball_a1[2][r]) r = rand() % 3;
      g_ycgb_spikeball_a2[2][r] = 1;
    }

    return false;
  }

  // Spike animation control loop
  g_ycgb_spikeball_frame++;

  // Was F_START = 50 when there was a warning too
  // Make the timer a little less punishing on L1
  #define F_START 10
  int DELAY = 22;
  if (m_dungeon.m_difficulty == 0) DELAY = 32;

  int _activateWhich = 0; // 0=none, 1=a0, 2=a1, 3=a2, 4=a3
  if      (g_ycgb_spikeball_frame == F_START)           { g_ycgb_spikeball_state = 1; _activateWhich = 1; }
  else if (g_ycgb_spikeball_frame == F_START+(1*DELAY)) { _activateWhich = 2; }
  else if (g_ycgb_spikeball_frame == F_START+(3*DELAY)) { _activateWhich = 3; }
  else if (g_ycgb_spikeball_frame == F_START+(5*DELAY)) { _activateWhich = 4; }
  else if (g_ycgb_spikeball_frame == F_START+(7*DELAY)) { g_ycgb_spikeball_s[0][1] = 1; } // In case the player didn't move

  // Avoids a pointer-to-2D-array indirection (`uint8_t (*_activate)[3][3]`
  // in the real, unmodified upstream source) this dialect's declarator
  // syntax makes needlessly awkward - just dispatch to the same small loop
  // body 4 times directly instead.
  if (_activateWhich == 1) {
    for (int _x = 0; _x < 3; ++_x) for (int _y = 0; _y < 3; ++_y) if (g_ycgb_spikeball_a0[_x][_y]) g_ycgb_spikeball_s[_x][_y] = 1;
  } else if (_activateWhich == 2) {
    for (int _x = 0; _x < 3; ++_x) for (int _y = 0; _y < 3; ++_y) if (g_ycgb_spikeball_a1[_x][_y]) g_ycgb_spikeball_s[_x][_y] = 1;
  } else if (_activateWhich == 3) {
    for (int _x = 0; _x < 3; ++_x) for (int _y = 0; _y < 3; ++_y) if (g_ycgb_spikeball_a2[_x][_y]) g_ycgb_spikeball_s[_x][_y] = 1;
  } else if (_activateWhich == 4) {
    for (int _x = 0; _x < 3; ++_x) for (int _y = 0; _y < 3; ++_y) if (g_ycgb_spikeball_a3[_x][_y]) g_ycgb_spikeball_s[_x][_y] = 1;
  }

  // Progress
  for (int _x = 0; _x < 3; ++_x) {
    for (int _y = 0; _y < 3; ++_y) {
      if (g_ycgb_spikeball_s[_x][_y]) g_ycgb_spikeball_s[_x][_y]++;
    }
  }

  // Check death
  for (int _x = 0; _x < 3; ++_x) {
    for (int _y = 0; _y < 3; ++_y) {
      if (g_ycgb_spikeball_s[_x][_y] >= 32) {
        float _dx = m_player.m_position_x - (g_ycgb_spikeball_x[_x]-1)*SIZE;
        float _dy = m_player.m_position_y - (g_ycgb_spikeball_y[_y]-1)*SIZE;
        float _d = sqrt( _dx*_dx + _dy*_dy );
        if (_d < 6.0 && g_ycgb_spikeball_state != 99) {
          m_dungeon.m_gameOver = 1;
          setGameState(kFadeOut);
          g_ycgb_spikeball_state = 99;
          m_dungeon.m_spinningDeath = true;
          fallSound();
        }
      }
    }
  }

  // Player control
  if (g_ycgb_spikeball_state == 1) {
    // Manual move
    movePlayer();
    if (atDestination()) g_ycgb_spikeball_state = 2; // move complete

  } else if (g_ycgb_spikeball_state == 2) {
    resetPlayerChoice();
    setGameState(kLevelSpecificWButtons);
    g_ycgb_spikeball_state = 3;

  } else if (g_ycgb_spikeball_state == 3 && getPlayerChoice() != -1) {
    // Initial move
    m_player.m_target_x = (g_ycgb_spikeball_x[1]-1)*SIZE;
    if (getPlayerChoice() == 0) { m_player.m_target_y = (g_ycgb_spikeball_y[0]-1)*SIZE; g_ycgb_spikeball_location = 0; }
    else if (getPlayerChoice() == 1) { m_player.m_target_y = (g_ycgb_spikeball_y[1]-1)*SIZE; g_ycgb_spikeball_location = 1; }
    else if (getPlayerChoice() == 2) { m_player.m_target_y = (g_ycgb_spikeball_y[2]-1)*SIZE; g_ycgb_spikeball_location = 2; }
    resetPlayerChoice();
    g_ycgb_spikeball_state = 4;

  } else if (g_ycgb_spikeball_state == 4) {
    // Manual move two
    movePlayer();
    if (atDestination()) {
      setGameState(kLevelSpecificWButtons);
      g_ycgb_spikeball_state = 5; // move complete
    }

  } else if (g_ycgb_spikeball_state == 5 && getPlayerChoice() != -1) {
    // Second move

    // Forbid moving two spaces
    int _pc = getPlayerChoice();
    if ((_pc == 0 && g_ycgb_spikeball_location == 2) || (_pc == 2 && g_ycgb_spikeball_location == 0)) {
      _pc = 1; // Set to the middle instead
    }

    m_player.m_target_x = (g_ycgb_spikeball_x[2]-1)*SIZE;
    if (_pc == 0) { m_player.m_target_y = (g_ycgb_spikeball_y[0]-1)*SIZE; g_ycgb_spikeball_location = 0; }
    else if (_pc == 1) { m_player.m_target_y = (g_ycgb_spikeball_y[1]-1)*SIZE; g_ycgb_spikeball_location = 1; }
    else if (_pc == 2) { m_player.m_target_y = (g_ycgb_spikeball_y[2]-1)*SIZE; g_ycgb_spikeball_location = 2; }
    resetPlayerChoice();
    g_ycgb_spikeball_state = 6;

  } else if (g_ycgb_spikeball_state == 6) {
    // Manual move three
    movePlayer();
    if (atDestination()) g_ycgb_spikeball_state = 7; // move complete

  } else if (g_ycgb_spikeball_state == 7) {
    // Set end destination

    m_player.m_target_x = SIZE*17;
    if (g_ycgb_spikeball_location == 0) m_player.m_target_y = SIZE*5;
    else if (g_ycgb_spikeball_location == 1) m_player.m_target_y = SIZE*9;
    else if (g_ycgb_spikeball_location == 2) m_player.m_target_y = SIZE*13;
    g_ycgb_spikeball_state = 8;

  } else if (g_ycgb_spikeball_state == 8) {
    // Manual move four
    movePlayer();
    if (atDestination()) g_ycgb_spikeball_state = 9; // move complete

  } else if (g_ycgb_spikeball_state == 9) {
    setGameState(kFadeOut);
  }

  return true;
}
