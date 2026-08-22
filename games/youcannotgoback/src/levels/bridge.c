#include "bridge.h"
#include "../sound.h"

int g_ycgb_bridge_state = 0;
int[3] g_ycgb_bridge_choices;
int g_ycgb_bridge_correct = 0;
int g_ycgb_bridge_breakPoint = 0;

void updateProcBridge(PlaydateAPI* _pd) {

  renderFloor(_pd, 1);

  for (int _i = 0; _i < 3; ++_i) {
    drawCBitmap(_pd, &m_bridge[0], 4,  5 + (_i * 4));
    drawCBitmap(_pd, &m_bridge[2], 13, 5 + (_i * 4));

    for (int _x = 5; _x < 13; ++_x) {
      if (g_ycgb_bridge_state == 6 && _i != g_ycgb_bridge_correct && _x > 6 && _x < g_ycgb_bridge_breakPoint) continue;
      drawCBitmap(_pd, &m_bridge[1], _x, 5 + (_i * 4));
    }
  }

  renderClutter(_pd);
  renderPlayer(_pd);
  renderWalls(_pd, true, true, true, true);
  renderWallClutter(_pd);

  for (int _s = 0; _s < 3; ++_s) {
    int _hint = m_dungeon.m_roomNeedHint[ m_dungeon.m_level ][ m_dungeon.m_room];
    if ( _hint == kNumber) {
      PDRect _b;
      _b.x = 16*SIZE - 2; _b.y = (5 + (_s*4))*SIZE - 2; _b.width = 2*SIZE + 4; _b.height = 2*SIZE + 4;
      renderFrame(_pd, &_b);
      PDRect _bHint;
      _bHint.x = 16*SIZE - 1; _bHint.y = (5 + (_s*4))*SIZE - 1; _bHint.width = 16; _bHint.height = 16;
      renderHintNumber(_pd, &_bHint, g_ycgb_bridge_choices[_s], true);
    } else if ( _hint == kSymbol ) {
      drawCBitmap(_pd, &m_symbol[ g_ycgb_bridge_choices[_s] ], 16, 5 + (_s*4));
    } else if ( _hint == kGreekLetter ) {
      PDRect _b;
      _b.x = 16*SIZE - 2; _b.y = (5 + (_s*4))*SIZE - 2; _b.width = 2*SIZE + 4; _b.height = 2*SIZE + 4;
      renderFrame(_pd, &_b);
      drawCBitmapAbs(_pd, &m_greek[ g_ycgb_bridge_choices[_s] ], 16*SIZE + 4, (5 + (_s*4))*SIZE + 4);
    }
  }

  renderArrows(_pd, 8, 5, 4);
}

bool tickBridge(PlaydateAPI* _pd, bool _doInit) {
  if (_doInit == true) {
    g_ycgb_bridge_state = 0;
    m_player.m_position_x = 0;
    m_player.m_position_y = SIZE*9;
    addCluter(4, 0, 20);
    g_ycgb_bridge_correct = randomiseChoices(_pd, g_ycgb_bridge_choices, 0);
    return false;
  }

  if (g_ycgb_bridge_state == 0) { // start initial move
    enterRoom(&g_ycgb_bridge_state);
  } else if (g_ycgb_bridge_state == 1) { // initial move is done
     setGameState(kAwaitInput);
     ++g_ycgb_bridge_state;
  } else if (g_ycgb_bridge_state == 2) { // Move to chosen bridge
    m_player.m_target_x = SIZE*3;
    if (getPlayerChoice() == 0) m_player.m_target_y = SIZE*5;
    else if (getPlayerChoice() == 1) m_player.m_target_y = SIZE*9;
    else if (getPlayerChoice() == 2) m_player.m_target_y = SIZE*13;
    setGameState(kMovePlayer);
    ++g_ycgb_bridge_state;
  } else if (g_ycgb_bridge_state == 3) { // move to center of bridge
    m_player.m_target_x = SIZE*8;
    g_ycgb_bridge_breakPoint = 11;
    if (getPlayerChoice() == g_ycgb_bridge_correct) g_ycgb_bridge_state = 5;
    else { // Wrong choice!
      if (m_dungeon.m_lives > 0) {
        --m_dungeon.m_lives;
        g_ycgb_bridge_state = 5;
        g_ycgb_bridge_breakPoint = 9; // Saved by early bridge break (but user sees they were wrong)
      } else {
        g_ycgb_bridge_state = 4; // doom
      }
    }
    setGameState(kMovePlayer);
  } else if (g_ycgb_bridge_state == 4) { // LOOSE
   m_dungeon.m_gameOver = 1;
   m_dungeon.m_fallingDeath = true;
   fallSound();
   g_ycgb_bridge_state = 6;
 } else if (g_ycgb_bridge_state == 5) {
   chestSound();
   moveToExit(&g_ycgb_bridge_state);
 } else if (g_ycgb_bridge_state == 6) {
   setGameState(kFadeOut);
 }

  return false;
}
