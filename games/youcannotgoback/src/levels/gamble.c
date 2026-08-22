#include "gamble.h"
#include "../sound.h"

int g_ycgb_gamble_state = 0;
int g_ycgb_gamble_spin = 0;
float g_ycgb_gamble_angle = 0;
float g_ycgb_gamble_clack = 0;
int g_ycgb_gamble_doClack = 0;
float g_ycgb_gamble_v = 0;
float g_ycgb_gamble_slowdown = 0;

int[16] g_ycgb_gamble_remindB;

void updateProcGamble(PlaydateAPI* _pd) {
  renderFloor(_pd, 0);
  renderClutter(_pd);
  renderPlayer(_pd);

  drawBitmapAbsRot(_pd, m_spin[g_ycgb_gamble_spin], 79, 73, g_ycgb_gamble_angle);
  drawBitmapAbs(_pd, m_wheel, 38, 29);

  int _cID = 0;
  if (g_ycgb_gamble_doClack) {
    --g_ycgb_gamble_doClack;
    _cID = 1;
  }
  drawBitmapAbs(_pd, _pd->graphics->getTableBitmap(m_clack, _cID), 70, 29);

  if (g_ycgb_gamble_state < 10) renderPlayer(_pd); // In front

  renderWalls(_pd, true, true, false, true);
  renderWallClutter(_pd);
  renderArrows2(_pd, 15, 5, 4, 1, 0, 0, false);
  renderArrows2(_pd, 9, 15, 0, 0, 0, 1, false);

  if (m_dungeon.m_gameOver) {
    drawCBitmap(_pd, &m_fire[0], 5 + 3, 5 + 11);
    drawCBitmap(_pd, &m_fire[1], 6 + 3, 4 + 11);
  }
}

int ycgb_getGambleOutcome(void) {
  if (g_ycgb_gamble_angle < 30.0) {
    if (g_ycgb_gamble_spin == 0) return kInstantDeath;
    if (g_ycgb_gamble_spin == 1) return kDifficultyUp;
    if (g_ycgb_gamble_spin == 2) return kEvilWind;
  } else if (g_ycgb_gamble_angle < 150.0) {
    if (g_ycgb_gamble_spin == 0 || g_ycgb_gamble_spin == 1) return kClover;
    if (g_ycgb_gamble_spin == 2) return kGiveClue;
  } else if (g_ycgb_gamble_angle < 270.0) {
    return kUnlockShortcut;
  } else if (g_ycgb_gamble_angle < 330.0) {
    if (g_ycgb_gamble_spin == 0 || g_ycgb_gamble_spin == 1) return kDifficultyUp;
    if (g_ycgb_gamble_spin == 2) return kEvilWind;
  } else {
    if (g_ycgb_gamble_spin == 0) return kInstantDeath;
    if (g_ycgb_gamble_spin == 1) return kDifficultyUp;
    if (g_ycgb_gamble_spin == 2) return kEvilWind;
  }
  return kClover;
}

bool ycgb_checkShortcutRoom(int _l, int _r) {
  if (m_dungeon.m_roomGiveHint[_l][_r]) return false; // Don't skip clue rooms
  if (m_dungeon.m_roomNeedHint[_l][_r]) return false; // Don't skip clue rooms
  if (m_dungeon.m_rooms[_l][_r] == kStairs) return false; // Don't skip level transitions
  if (m_dungeon.m_rooms[_l][_r] == kShortcut) return false; // Don't skip other shortcuts
  if (m_dungeon.m_rooms[_l][_r] == kFinal) return false; // Don't skip the final chamber
  m_dungeon.m_rooms[_l][_r] = kShortcut;
  return true;
}

void ycgb_doShortcut(void) {
  int _level = m_dungeon.m_level;
  for (int _r = m_dungeon.m_room + 1; _r < m_dungeon.m_roomsPerLevel[_level]; ++_r) {
    if (ycgb_checkShortcutRoom(_level, _r)) return;
  }
  for (int _l = _level + 1; _level < MAX_LEVELS; ++_l) {
    for (int _r = 0; _r < m_dungeon.m_roomsPerLevel[_l]; ++_r) {
      if (ycgb_checkShortcutRoom(_l, _r)) return;
    }
  }
}

bool tickGamble(bool _doInit) {
  int _hint = m_dungeon.m_roomNeedHint[m_dungeon.m_level][m_dungeon.m_room];
  if (_doInit == true) {
    g_ycgb_gamble_state = 0;
    m_player.m_position_x = 0;
    m_player.m_position_y = SIZE*9;
    addCluter(4, 0, 20); // Only left
    g_ycgb_gamble_v = 50.0;
    // 0.5 - 1.5 is a little over one full revolution,
    // hence all possible end points are accessible
    g_ycgb_gamble_slowdown = 0.5 + (0.01 * (rand()%100));
    // On top of this, start at a random angle too
    g_ycgb_gamble_angle = rand() % 365;
    g_ycgb_gamble_clack = (int)(g_ycgb_gamble_angle + 30) % 60;
    // Unusually, prefer the easier wheel (w/o instant death) at higher levels
    g_ycgb_gamble_spin = rand() % 2;
    if (m_dungeon.m_difficulty == 1) g_ycgb_gamble_spin = rand() % 3;
    else if (m_dungeon.m_difficulty >= 2) g_ycgb_gamble_spin = 1 + (rand() % 2);
    // Don't allow the third wheel if there is no clue
    if (_hint == kNoHint && g_ycgb_gamble_spin == 2) --g_ycgb_gamble_spin;
    return false;
  }

  if (g_ycgb_gamble_state == 0) { // start initial move
   enterRoom(&g_ycgb_gamble_state);
  } else if (g_ycgb_gamble_state == 1) {
   setGameState(kAwaitInput);
   ++g_ycgb_gamble_state;
  } else if (g_ycgb_gamble_state == 2) {
    if (getPlayerChoice() == 0) {
      g_ycgb_gamble_state = 10; // leave
    } else {
      m_player.m_target_x = SIZE*3;
      m_player.m_target_y = SIZE*15;
      setGameState(kMovePlayer);
      g_ycgb_gamble_state = 3;
    }
  } else if (g_ycgb_gamble_state == 3) {
    m_player.m_target_x = SIZE*9;
    m_player.m_target_y = SIZE*15;
    setGameState(kMovePlayer);
    g_ycgb_gamble_state = 4;
  } else if (g_ycgb_gamble_state == 4) {
    g_ycgb_gamble_angle += g_ycgb_gamble_v;
    g_ycgb_gamble_clack -= g_ycgb_gamble_v;
    if (g_ycgb_gamble_clack <= 0.0) {
      g_ycgb_gamble_clack = 60.0;
      g_ycgb_gamble_doClack = 1;
      clackSound();
    }
    if (g_ycgb_gamble_angle > 365.0) g_ycgb_gamble_angle -= 365.0;
    g_ycgb_gamble_v *= 0.97;
    g_ycgb_gamble_v -= g_ycgb_gamble_slowdown;
    if (g_ycgb_gamble_v <= 0) g_ycgb_gamble_state = 5;
  } else if (g_ycgb_gamble_state == 5) {
    int _go = ycgb_getGambleOutcome();
    if (_go == kEvilWind) {
      setDisplayMsg("AN EVIL WIND!");
      hitSound();
    } else if (_go == kDifficultyUp) {
      setDisplayMsg("AN EVIL BELL!");
      bellSound();
    } else if (_go == kClover) {
      setDisplayMsg("A GOOD OMEN!");
      hitSound();
    } else if (_go == kUnlockShortcut) {
      setDisplayMsg("AN AGED SIGN");
      hitSound();
    } else if (_go == kGiveClue) {
      setDisplayMsg("A QUIET VOICE");
      hitSound();
      g_ycgb_gamble_remindB[0] = 0;
      if ( _hint == kSpell) {
        strcat(g_ycgb_gamble_remindB, "REMEMBER ");
        strcat(g_ycgb_gamble_remindB, m_spellNames[ m_dungeon.m_roomNeedHintValue[m_dungeon.m_level][m_dungeon.m_room] ]);
      } else if (_hint == kNumber) {
        strcat(g_ycgb_gamble_remindB, "REMEMBER ");
        ycgb_appendInt(g_ycgb_gamble_remindB, m_dungeon.m_roomNeedHintValue[m_dungeon.m_level][m_dungeon.m_room]);
      }
    } else if (_go == kInstantDeath) {
      m_dungeon.m_gameOver = 1;
      setGameState(kFadeOut);
      fireSound();
      return true;
    }
    setGameState(kDisplayMsg);
    ++g_ycgb_gamble_state;
  } else if (g_ycgb_gamble_state == 6) {
    int _go = ycgb_getGambleOutcome();
    if (_go == kEvilWind) {
      setDisplayMsg("YOU FEEL BAD");
      debufSound();
      if (m_dungeon.m_lives > 0) --m_dungeon.m_lives;
    } else if (_go == kDifficultyUp) {
      setDisplayMsg("YOU FEEL HEAVY");
      ++m_dungeon.m_difficulty;
    } else if (_go == kClover) {
      setDisplayMsg("FEELING LUCKY");
      bufSound();
      ++m_dungeon.m_lives;
    } else if (_go == kGiveClue) {
      setDisplayMsg(g_ycgb_gamble_remindB);
      reminderSound();
    } else if (_go == kUnlockShortcut) {
      bufSound();
      setDisplayMsg("SHORTCUT FOUND");
      ycgb_doShortcut();
    }
    setGameState(kDisplayMsg);
    ++g_ycgb_gamble_state;
  } else if (g_ycgb_gamble_state == 7) {
    m_player.m_target_x = SIZE*12;
    m_player.m_target_y = SIZE*15;
    setGameState(kMovePlayer);
    g_ycgb_gamble_state = 8;
  } else if (g_ycgb_gamble_state == 8) {
    m_player.m_target_x = SIZE*17;
    m_player.m_target_y = SIZE*13;
    setGameState(kMovePlayer);
    g_ycgb_gamble_state = 11;

  } else if (g_ycgb_gamble_state == 10) {
    moveToExit(&g_ycgb_gamble_state);
  } else if (g_ycgb_gamble_state == 11) {
   setGameState(kFadeOut);
  }

  return true;
}
