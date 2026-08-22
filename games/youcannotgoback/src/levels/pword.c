#include "pword.h"
#include "../sound.h"

int g_ycgb_pword_state = 0;
int[3] g_ycgb_pword_choices;
int g_ycgb_pword_correct = 0;

void updateProcPword(PlaydateAPI* _pd) {

  renderFloor(_pd, 0);
  renderClutter(_pd);
  renderPlayer(_pd);
  renderWalls(_pd, true, false, true, false);

  drawCBitmap(_pd, &m_guardian, 5, 6);

  if (g_ycgb_pword_state < 7) {
    drawCBitmap(_pd, &m_blockWall[0], 9, 0);
    for (int _i = 2; _i < 18; _i += 2) drawCBitmap(_pd, &m_blockWall[1], 9, _i);
    drawCBitmap(_pd, &m_blockWall[2], 9, 18);
  }
  renderWallClutter(_pd);

  if (g_ycgb_pword_state == 5) {
    for (int _i = 0; _i < 3; ++_i) {
      if (m_dungeon.m_roomNeedHint[ m_dungeon.m_level ][ m_dungeon.m_room] == kNumber ) {
        PDRect _r;
        _r.x = SIZE*10; _r.y = SIZE*(6 + 4*_i); _r.width = SIZE*6; _r.height = SIZE*2;
        renderHintNumber(_pd, &_r, g_ycgb_pword_choices[_i], true);
      } else {
        PDRect _r;
        _r.x = SIZE*10; _r.y = SIZE*(6 + 4*_i); _r.width = SIZE*6; _r.height = SIZE*2;
        renderBorderText(_pd, &_r, m_fontMain, m_spellNames[g_ycgb_pword_choices[_i]], 2, false);
      }
    }
    renderArrows(_pd, 12, 4, 4);
  }

}

bool tickPword(PlaydateAPI* _pd, bool _doInit) {
  if (_doInit == true) {
    g_ycgb_pword_state = 0;
    m_player.m_position_x = 0;
    m_player.m_position_y = SIZE*9;
    addCluter(4, 0, 20);
    g_ycgb_pword_correct = randomiseChoices(_pd, g_ycgb_pword_choices, 0);
    return false;
  }

  if (g_ycgb_pword_state == 0) { // start initial move
    enterRoom(&g_ycgb_pword_state);
  } else if (g_ycgb_pword_state == 1) { // initial move is done
    m_player.m_target_x = SIZE*3; // move down
    m_player.m_target_y = SIZE*12; // move down
    setGameState(kMovePlayer);
    ++g_ycgb_pword_state;
  } else if (g_ycgb_pword_state == 2) {
    m_player.m_target_x = SIZE*6; // move right
    m_player.m_target_y = SIZE*12; // move right
    setGameState(kMovePlayer);
    ++g_ycgb_pword_state;
  } else if (g_ycgb_pword_state == 3) { // display msg
    setDisplayMsg("PASSWORD?");
    setGameState(kDisplayMsg);
    passwordSound();
    ++g_ycgb_pword_state;
  } else if (g_ycgb_pword_state == 4) { // move down stairs
    setGameState(kAwaitInput);
    ++g_ycgb_pword_state;
  } else if (g_ycgb_pword_state == 5) {
    if (getPlayerChoice() == g_ycgb_pword_correct) {
      g_ycgb_pword_state = 7; // Yay
      reminderSound();
    } else {
      g_ycgb_pword_state = 6; // Oh noes!
      boomSound();
    }
  } else if (g_ycgb_pword_state == 6) { // DEATH MOVE
    m_player.m_position_y -= 1;
    if (m_player.m_position_y < 8*SIZE) {
      setGameState(kFadeOut);
      m_dungeon.m_gameOver = true;
    }
    return true;
  } else if (g_ycgb_pword_state == 7) { // WIN MOVE
    m_player.m_target_x = SIZE*9;
    m_player.m_target_y = SIZE*12;
    setGameState(kMovePlayer);
    ++g_ycgb_pword_state;
  } else if (g_ycgb_pword_state == 8) { // WIN MOVE
    m_player.m_target_x = SIZE*16;
    m_player.m_target_y = SIZE*9;
    setGameState(kMovePlayer);
    ++g_ycgb_pword_state;
  } else if (g_ycgb_pword_state == 9) {
    setGameState(kFadeOut);
  }

  return false;
}
