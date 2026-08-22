#include "spikes.h"
#include "../sound.h"

int g_ycgb_spikes_state = 0;

float[3] g_ycgb_spikes_off;
float[3] g_ycgb_spikes_scale;

int[3] g_ycgb_spikes_countdown;
int g_ycgb_spikes_ctotal = 0;


void updateProcSpikes(PlaydateAPI* _pd) {
  renderFloor(_pd, 2 /*mode spikes*/);
  renderClutter(_pd);
  renderPlayer(_pd);
  if (g_ycgb_spikes_state < 9) {
    renderWalls(_pd, true, false, true, false);
    renderWallClutter(_pd);
  }

  renderSpikes(_pd, g_ycgb_spikes_off, true);
  renderPlayer(_pd);
  renderSpikes(_pd, g_ycgb_spikes_off, false);

  // Player should go under
  if (g_ycgb_spikes_state >= 9) {
    renderWalls(_pd, true, false, true, false);
    renderWallClutter(_pd);
  }

  if (getFrameCount() < ANIM_FPS/2) {
    if (g_ycgb_spikes_state == 2) drawCBitmap(_pd, &m_arrow_r,  7, 9);
    else if (g_ycgb_spikes_state == 4) drawCBitmap(_pd, &m_arrow_r, 11, 9);
    else if (g_ycgb_spikes_state == 6) drawCBitmap(_pd, &m_arrow_r, 15, 9);
  }
}

bool tickSpikes(bool _doInit) {
  if (_doInit == true) {
    g_ycgb_spikes_state = 0;
    m_player.m_position_x = 0;
    m_player.m_position_y = SIZE*9;
    addCluter(4, 0, 20); // Only left
    g_ycgb_spikes_off[0] = 0;
    g_ycgb_spikes_off[1] = 0;
    g_ycgb_spikes_off[2] = 0;
    g_ycgb_spikes_scale[0] = 0;
    g_ycgb_spikes_scale[1] = 0;
    g_ycgb_spikes_scale[2] = 0;
    if (m_dungeon.m_difficulty == 0) {
      g_ycgb_spikes_ctotal = 32; g_ycgb_spikes_countdown[0] = 22; g_ycgb_spikes_countdown[1] = 11; g_ycgb_spikes_countdown[2] = 1;
    } else if (m_dungeon.m_difficulty == 1) {
      g_ycgb_spikes_ctotal = 16; g_ycgb_spikes_countdown[0] = 1; g_ycgb_spikes_countdown[1] = 1; g_ycgb_spikes_countdown[2] = 1;
    } else {
      g_ycgb_spikes_ctotal = 1; g_ycgb_spikes_countdown[0] = rand()%16 + 1; g_ycgb_spikes_countdown[1] = rand()%16 + 1; g_ycgb_spikes_countdown[2] = rand()%16 + 1;
    }
    return false;
  }

  // Spears
  for (int _i = 0; _i < 3; ++_i) {
    if (g_ycgb_spikes_scale[_i] < 0.01 && (--g_ycgb_spikes_countdown[_i] == 0)) {
      g_ycgb_spikes_countdown[_i] = g_ycgb_spikes_ctotal;
      g_ycgb_spikes_off[_i] = 1.0;
      g_ycgb_spikes_scale[_i] = 1.2;
    }

    g_ycgb_spikes_off[_i] *= g_ycgb_spikes_scale[_i];

    if (g_ycgb_spikes_off[_i] > S_OFF) {
      g_ycgb_spikes_scale[_i] = 0.5;
      g_ycgb_spikes_off[_i] = 32.0;
      hitSound();
    } else if (g_ycgb_spikes_off[_i] < 1.0 && g_ycgb_spikes_scale[_i] < 1.0) {
      g_ycgb_spikes_scale[_i] = 0.0;
      g_ycgb_spikes_off[_i] = 0.0;
    }
  }

  if (g_ycgb_spikes_state == 0) { // start initial move
    enterRoom(&g_ycgb_spikes_state);
  } else if (g_ycgb_spikes_state == 1) { // initial move is done
    resetPlayerChoice();
    setGameState(kLevelSpecific);
    g_ycgb_spikes_state = 2;
  } else if (g_ycgb_spikes_state == 10) {
    setGameState(kFadeOut);
  } else {
    setGameState(kLevelSpecificWButtons);

    if (g_ycgb_spikes_state % 2 == 0 && getPlayerChoice() == 1) {
      ++g_ycgb_spikes_state;
      resetPlayerChoice();
    }

    // Check for death, up to 48 pixels in each spear
    #define DEATH_PIXELS 16
    for (int _i = 0; _i < 3; ++_i) {
      int _x = abs((SIZE*5) + (SIZE*4*_i) - m_player.m_position_x);
      if (_x < SIZE && g_ycgb_spikes_off[_i] > DEATH_PIXELS) {
        m_dungeon.m_gameOver = 1;
        setGameState(kFadeOut);
        boomSound();
      }
    }

    if (g_ycgb_spikes_state % 2 == 1) {
      if (getFrameCount() % 3 == 0 && ++m_player.m_playerFrame == MAX_FRAMES) m_player.m_playerFrame = 0;
      m_player.m_position_x += PLAYER_SPEED;
      if (g_ycgb_spikes_state == 3) { if (m_player.m_position_x > SIZE*7  - SIZE/2) ++g_ycgb_spikes_state; }
      else if (g_ycgb_spikes_state == 5) { if (m_player.m_position_x > SIZE*11 - SIZE/2) ++g_ycgb_spikes_state; }
      else if (g_ycgb_spikes_state == 7) { if (m_player.m_position_x > SIZE*14 - SIZE/2) g_ycgb_spikes_state += 2; } // Don't want to wait for user-input here
      else if (g_ycgb_spikes_state == 9) { if (m_player.m_position_x > SIZE*17) ++g_ycgb_spikes_state; }
    }

  }

  return true;
}
