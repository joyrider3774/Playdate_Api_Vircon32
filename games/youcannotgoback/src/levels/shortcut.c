#include "math.h"
#include "shortcut.h"
#include "../sound.h"

int g_ycgb_shortcut_state = 0; // game state

void updateProcShortcut(PlaydateAPI* _pd) {

  renderShortcutFloor(_pd);
  renderPlayer(_pd);
  renderShortcutWalls(_pd);

  PDRect _b;
  _b.x = 0; _b.y = SIZE*12; _b.width = SIZE*20; _b.height = 16;
  renderText(_pd, "Shortcut!", &_b, kDrawModeFillWhite);
}

bool tickShortcut(bool _doInit) {
  if (_doInit == true) {
    g_ycgb_shortcut_state = 0;
    m_player.m_position_x = -2*SIZE;
    m_player.m_position_y = SIZE*8;
    return false;
  }

  if (g_ycgb_shortcut_state == 0) { // start initial move
     m_player.m_target_x = SIZE*8;
     m_player.m_target_y = SIZE*8;
     setGameState(kMovePlayer);
     ++g_ycgb_shortcut_state;
  } else if (g_ycgb_shortcut_state == 1) {
    reminderSound();
    setGameState(kFadeOut);
  }

  return true;
}
