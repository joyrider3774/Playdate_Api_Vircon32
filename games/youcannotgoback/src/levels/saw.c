#include "math.h"
#include "saw.h"
#include "../sound.h"

int g_ycgb_saw_state = 0; // game state
int g_ycgb_saw_offset = 0; // moving backdrop
float g_ycgb_saw_rotation = 0; // rotate status
int[10 + MAX_LEVELS] g_ycgb_saw_type; // which blades
int g_ycgb_saw_position = 0; //y axis
int g_ycgb_saw_count = 0; // how many blades dodged

#define PD_OFFSET (SIZE*4)
#define SAW_SOUND_DISTANCE 128.0

void updateProcSaw(PlaydateAPI* _pd) {

  renderSawFloor(_pd, g_ycgb_saw_offset);
  renderPlayer(_pd);
  if (g_ycgb_saw_count < 4 + m_dungeon.m_difficulty) {
    if (g_ycgb_saw_type[g_ycgb_saw_count] == 1) {
      drawBitmapAbsRot(_pd, m_sawA, g_ycgb_saw_position + PD_OFFSET, 5*SIZE, g_ycgb_saw_rotation);
    } else if (g_ycgb_saw_type[g_ycgb_saw_count] == 3) {
      drawBitmapAbsRot(_pd, m_sawB, g_ycgb_saw_position + PD_OFFSET, 13*SIZE, -g_ycgb_saw_rotation);
    } else if (g_ycgb_saw_type[g_ycgb_saw_count] == 2) {
      drawBitmapAbsRot(_pd, m_sawA, g_ycgb_saw_position + PD_OFFSET, 3*SIZE, g_ycgb_saw_rotation);
      drawBitmapAbsRot(_pd, m_sawB, g_ycgb_saw_position + PD_OFFSET, 15*SIZE, -g_ycgb_saw_rotation);
    }
  }
  renderSawWalls(_pd, g_ycgb_saw_offset);
  renderArrows(_pd, 6, 6, 2);
}

bool tickSaw(bool _doInit) {
  if (_doInit == true) {
    g_ycgb_saw_state = 0;
    m_player.m_position_x = -2*SIZE;
    m_player.m_position_y = SIZE*8;
    g_ycgb_saw_offset = 0; // moving backdrop
    g_ycgb_saw_rotation = 0; // rotate status
    for (int _i = 0; _i < (10 + MAX_LEVELS); ++_i) {
      g_ycgb_saw_type[_i] = (rand() % 3) + 1;
      // Non-guarenteed way of trying to vary blades
      if (_i && g_ycgb_saw_type[_i] == g_ycgb_saw_type[_i-1]) g_ycgb_saw_type[_i] = (rand() % 3) + 1;
    }
    g_ycgb_saw_position = 144;
    g_ycgb_saw_count = 0;
    return false;
  }

  if (g_ycgb_saw_state == 0) { // start initial move
     m_player.m_target_x = SIZE*4;
     m_player.m_target_y = SIZE*8;
     setGameState(kMovePlayer);
     sawSound(true);
     sawVolume(0.0);
     ++g_ycgb_saw_state;
  } else if (g_ycgb_saw_state == 1) {
    setGameState(kLevelSpecificWButtons);
    g_ycgb_saw_rotation += 5.0 + (m_dungeon.m_difficulty * 2.0);
    if (getFrameCount() % 3 == 0) {
      if (++m_player.m_playerFrame == MAX_FRAMES) {
        m_player.m_playerFrame = 0;
      }
      if (m_player.m_playerFrame % 2 == 0) footSound();
    }
    if (++g_ycgb_saw_offset == 16) g_ycgb_saw_offset = 0;

    m_player.m_target_x = 4*SIZE;
    m_player.m_target_y = (6 + (2*getPlayerChoice())) * SIZE;
    if      (m_player.m_target_y > m_player.m_position_y) m_player.m_position_y += PLAYER_SPEED;
    else if (m_player.m_target_y < m_player.m_position_y) m_player.m_position_y -= PLAYER_SPEED;

    if (g_ycgb_saw_count < 4 + m_dungeon.m_difficulty) {
      g_ycgb_saw_position -= 3 + m_dungeon.m_difficulty;
      if (g_ycgb_saw_position < -80) {
        g_ycgb_saw_position = 144;
        ++g_ycgb_saw_count;
      }

      if (abs( g_ycgb_saw_position+35 - m_player.m_position_x ) < 30) {
        if (g_ycgb_saw_type[g_ycgb_saw_count] == 1 && m_player.m_position_y < 9*SIZE) g_ycgb_saw_state = 2;
        else if (g_ycgb_saw_type[g_ycgb_saw_count] == 2 && (m_player.m_position_y < 7*SIZE || m_player.m_position_y > 9*SIZE)) g_ycgb_saw_state = 2;
        else if (g_ycgb_saw_type[g_ycgb_saw_count] == 3 && m_player.m_position_y > 7*SIZE ) g_ycgb_saw_state = 2;
      }
    } else {
      setGameState(kLevelSpecific);
      sawSound(false);
      m_player.m_position_x += (PLAYER_SPEED * 2);
      if (m_player.m_position_x > 20*SIZE) {
        setGameState(kFadeOut);
        sawSound(false);
      }
    }

    sawVolume( 1.0 - (abs(g_ycgb_saw_position - m_player.m_position_x) / SAW_SOUND_DISTANCE) );
  } else if (g_ycgb_saw_state == 2) {
    m_dungeon.m_gameOver = 1;
    boomSound();
    setGameState(kFadeOut);
    sawSound(false);
  }

  return true;
}
