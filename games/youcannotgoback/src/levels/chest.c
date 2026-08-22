#include "chest.h"
#include "../sound.h"

int g_ycgb_chest_state = 0;
int g_ycgb_chest_bad = 0;
int[16] g_ycgb_chest_goodD;

void updateProcChest(PlaydateAPI* _pd) {

  renderFloor(_pd, 0);

  // repeat on a 8s loop
  int _t = m_dungeon.m_ticksInLevel % (ANIM_FPS * 8);
  int _d = m_dungeon.m_difficulty;
  for (int _i = 0; _i < 3; ++_i) {
    bool _badChest = (_i == g_ycgb_chest_bad);
    if (_d >= 1) {
      if (_t < 2*ANIM_FPS) _badChest = false; // Show later
      if (_t > 4*ANIM_FPS && _d >= 2) _badChest = false; // Then hide
    }
    drawCBitmap(_pd, &m_table, 7, 5 + (_i * 4));
    int _chestIdx = 1;
    if (_badChest) _chestIdx = 0;
    drawCBitmap(_pd, &m_chest[ _chestIdx ], 8, 4 + (_i * 4));
  }

  renderClutter(_pd);
  renderPlayer(_pd);
  renderWalls(_pd, true, true, true, true);
  renderWallClutter(_pd);
  renderArrows(_pd, 8, 3, 4);
}

bool tickChest(bool _doInit) {
  if (_doInit == true) {
    g_ycgb_chest_state = 0;
    m_player.m_position_x = 0;
    m_player.m_position_y = SIZE*9;
    addCluter(4, 0, 20); // Only left
    g_ycgb_chest_bad = rand() % 3;
    return false;
  }

  int _hint = m_dungeon.m_roomNeedHint[m_dungeon.m_level][m_dungeon.m_room];

  if (g_ycgb_chest_state == 0) { // start initial move
    enterRoom(&g_ycgb_chest_state);
  } else if (g_ycgb_chest_state == 1) { // initial move is done
    setGameState(kAwaitInput);
    ++g_ycgb_chest_state;
  } else if (g_ycgb_chest_state == 2) {
    m_player.m_target_x = SIZE*8;
    if (getPlayerChoice() == 0) m_player.m_target_y = SIZE*6;
    else if (getPlayerChoice() == 1) m_player.m_target_y = SIZE*10;
    else if (getPlayerChoice() == 2) m_player.m_target_y = SIZE*14;
    setGameState(kMovePlayer);
    ++g_ycgb_chest_state;
  } else if (g_ycgb_chest_state == 3) {
    chestSound();
    if (getPlayerChoice() == g_ycgb_chest_bad) {
      setDisplayMsg("AN EVIL WIND!");
      if (m_dungeon.m_lives > 0) --m_dungeon.m_lives;
    } else if ( _hint == kSpell) {
      setDisplayMsg("A QUIET VOICE");
      g_ycgb_chest_goodD[0] = 0;
      strcat(g_ycgb_chest_goodD, "REMEMBER ");
      strcat(g_ycgb_chest_goodD, m_spellNames[ m_dungeon.m_roomNeedHintValue[m_dungeon.m_level][m_dungeon.m_room] ]);
    } else if (_hint == kNumber) {
      setDisplayMsg("A QUIET VOICE");
      g_ycgb_chest_goodD[0] = 0;
      strcat(g_ycgb_chest_goodD, "REMEMBER ");
      ycgb_appendInt(g_ycgb_chest_goodD, m_dungeon.m_roomNeedHintValue[m_dungeon.m_level][m_dungeon.m_room]);
    } else {
      setDisplayMsg("A GOOD FAERIE!");
      ++m_dungeon.m_lives;
    }
    setGameState(kDisplayMsg);
    ++g_ycgb_chest_state;
  } else if (g_ycgb_chest_state == 4) {
    if (getPlayerChoice() == g_ycgb_chest_bad) {
      setDisplayMsg("YOU FEEL BAD");
      debufSound();
    } else if (_hint == kSpell || _hint == kNumber) {
      setDisplayMsg(g_ycgb_chest_goodD);
      bufSound();
    } else {
      setDisplayMsg("FEELING LUCKY");
      reminderSound();
    }
    setGameState(kDisplayMsg);
    ++g_ycgb_chest_state;
  } else if (g_ycgb_chest_state == 5) {
    moveToExit(&g_ycgb_chest_state);
  } else if (g_ycgb_chest_state == 6) {
    setGameState(kFadeOut);
  }

  return false;
}
