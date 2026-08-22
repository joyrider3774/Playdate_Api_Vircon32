#include "math.h"

#include "game.h"
#include "sprite.h"
#include "generate.h"
#include "render.h"
#include "sound.h"
#include "levels/start.h"
#include "levels/stairs.h"
#include "levels/pword.h"
#include "levels/bridge.h"
#include "levels/maze.h"
#include "levels/death.h"
#include "levels/end.h"
#include "levels/maths.h"
#include "levels/stones.h"
#include "levels/dark.h"
#include "levels/final.h"
#include "levels/chest.h"
#include "levels/empty.h"
#include "levels/saw.h"
#include "levels/bomb.h"
#include "levels/boxes.h"
#include "levels/spikes.h"
#include "levels/shapes.h"
#include "levels/greek.h"
#include "levels/spikeball.h"
#include "levels/pattern.h"
#include "levels/gamble.h"
#include "levels/shortcut.h"
#include "levels/arrows.h"

// forward declarations (this dialect requires an identifier be declared
// before its first use, single-pass, no hoisting - see this port's own
// README for the full list of forward-reference fixes this needed)
void ycgb_initSpellNames(void);

PlaydateAPI* pd = NULL;

int s_frameCount = 0;
Dungeon_t m_dungeon = {0};
Player_t m_player = {0};
int s_gameState = kIdle;
int s_playerChoice = 0;
int* s_displayMsg = NULL;
Clutter_t m_clutter = {0};

bool m_rotated = false;
bool m_autoRotation = true;
LCDBitmap* m_rotatedBitmap = NULL;

int getFrameCount() { return s_frameCount; }
int getGameState() { return s_gameState; }
void setDisplayMsg(int* _msg) { s_displayMsg = _msg; pd->system->resetElapsedTime(); }
void setGameState(int _state) { s_gameState = _state; }
int getPlayerChoice() { return s_playerChoice; }
void resetPlayerChoice() { s_playerChoice = -1; }

// misc.h's itoa() gives a plain base-10 conversion; this wraps it with the
// strcat this whole port relies on in place of every upstream
// snprintf("...%i...") call (no varargs on this dialect - see game.h)
int ycgb_min(int x, int y) {
  if (x < y) return x;
  return y;
}

void ycgb_appendInt(int* buf, int value) {
  int[16] _tmp;
  itoa(value, _tmp, 10);
  strcat(buf, _tmp);
}

bool getFlash(bool _constant) {
  bool _value = (s_gameState != kFadeIn && s_gameState != kFadeOut
    && s_frameCount % (ANIM_FPS/2) < ANIM_FPS/4
    && (m_dungeon.m_ticksInLevel < ANIM_FPS*3 || _constant));
  if (_value && !_constant && s_frameCount % ANIM_FPS/2 == 0) beepSound();
  return _value;
}

void setPDPtr(PlaydateAPI* p) { pd = p; }

void gameClickConfigHandler(int buttonPressed) {
  clickSound();
  if (getGameState() == kDisplayingMsg) setGameState(kLevelSpecific); // break out of message display
  if (getGameState() == kAwaitInput || getGameState() == kLevelSpecificWButtons) {
    if (kButtonUp == buttonPressed) s_playerChoice = 0;
    else if (kButtonRight == buttonPressed) s_playerChoice = 1;
    else if (kButtonDown == buttonPressed) s_playerChoice = 2;
    else return; // Note: Do NOT update game state if another button was pressed
    setGameState(kLevelSpecific);
  }
}

bool newRoom() {
  if (m_dungeon.m_gameOver > 0) { // PLAYER HAS WON OR LOST
    m_dungeon.m_level = 0;
    m_dungeon.m_room = 0;
    m_dungeon.m_rooms[0][0] = kEnd;
  } else  if ( ++m_dungeon.m_room == m_dungeon.m_roomsPerLevel[ m_dungeon.m_level ] ) { // New level
    ++m_dungeon.m_level;
    ++m_dungeon.m_difficulty;
    bellSound();
    m_dungeon.m_room = 0;
    if (m_dungeon.m_level == MAX_LEVELS-1) {
      updateMusic(1); // Moving in to the final level
    }
  };
  ++m_dungeon.m_roomsVisited;
  m_dungeon.m_ticksTotal += m_dungeon.m_ticksInLevel;
  m_dungeon.m_ticksInLevel = 0;
  s_frameCount = 0;
  m_clutter.m_nClutter = 0;
  for (int _i = 0; _i < MAX_PLACE_CLUTTER; ++_i) {
    m_clutter.m_position_x[_i] = 0;
    m_clutter.m_position_y[_i] = 0;
  }
  ++m_dungeon.m_seed;
  setGameState(kDoInit);
  s_playerChoice = 1;
  return false;
}


int getHorizontalOffset() {
  int off = 0;
  if (m_dungeon.m_rooms[ m_dungeon.m_level ][ m_dungeon.m_room ] == kStart) off = (m_player.m_position_x * -1) + 24;
  else if (m_dungeon.m_rooms[ m_dungeon.m_level ][ m_dungeon.m_room ] == kEnd) off = -12;
  else off = m_player.m_position_x * -1;
  if (off > 0) off = 0;
  if (off < -24) return -24;
  return off;
}

void dungeonUpdateProc() {

  if (getGameState() == kIdle || getGameState() == kDoInit) {
    return;
  };
  srand(m_dungeon.m_seed);

  if (m_rotated) {
    pd->graphics->pushContext(m_rotatedBitmap);
    pd->graphics->setDrawOffset(0, 0);
  } else {
    pd->graphics->setDrawOffset(128, 36);
    // 128 left border, 144 pebble display (18 8-pix tiles), 128 right border = 400
    // 36 top border, 168, 36 = 240
  }

  pd->display->setScale(1);
  renderClear(pd, true);

  int _room = m_dungeon.m_rooms[ m_dungeon.m_level ][ m_dungeon.m_room ];
  if (_room == kStart) updateProcStart(pd);
  else if (_room == kStairs) updateProcStairs(pd);
  else if (_room == kChest) updateProcChest(pd);
  else if (_room == kGamble) updateProcGamble(pd);
  else if (_room == kShortcut) updateProcShortcut(pd);
  else if (_room == kEmpty) updateProcEmpty(pd);
  else if (_room == kPword) updateProcPword(pd);
  else if (_room == kBridge) updateProcBridge(pd);
  else if (_room == kMaths) updateProcMaths(pd);
  else if (_room == kStones) updateProcStones(pd);
  else if (_room == kDark) updateProcDark(pd);
  else if (_room == kPattern) updateProcPattern(pd);
  else if (_room == kMaze) updateProcMaze(pd);
  else if (_room == kArrows) updateProcArrows(pd);
  else if (_room == kGreek) updateProcGreek(pd);
  else if (_room == kSaw) updateProcSaw(pd);
  else if (_room == kBomb) updateProcBomb(pd);
  else if (_room == kBoxes) updateProcBoxes(pd);
  else if (_room == kSpikes) updateProcSpikes(pd);
  else if (_room == kSBall) updateProcSpikeball(pd);
  else if (_room == kShapes) updateProcShapes(pd);
  else if (_room == kDeath) updateProcDeath(pd);
  else if (_room == kFinal) updateProcFinal(pd);
  else if (_room == kEnd) updateProcEnd(pd, m_rotated);

  //Do msg
  if (getGameState() == kDisplayMsg) {
    renderMessage(pd, s_displayMsg, m_rotated);
    setGameState(kDisplayingMsg);
  }

  if (m_dungeon.m_gameOver == 0 && !m_rotated) renderProgressBar(pd, m_rotated);

  if (m_rotated) {
    pd->graphics->popContext();

    pd->graphics->clear(kColorBlack);
    pd->display->setScale(2);
    pd->graphics->setDrawOffset(0, 0);
    // Offset to align in the center of the rotates screen
    pd->graphics->drawRotatedBitmap(m_rotatedBitmap, -56, getHorizontalOffset(), 90.0, 0.0, 0.0, 1.0, 1.0);

  } else {
    pd->graphics->setDrawOffset(0, 0);
    renderGameFrame(pd);
  }

  if (m_dungeon.m_gameOver == 0 && m_rotated) renderProgressBar(pd, m_rotated);

  // Do fade
  if (s_gameState == kFadeIn) renderFade(pd, true, m_rotated);
  else if (s_gameState == kFadeOut) renderFade(pd, false, m_rotated);
}

// Temporary until the playdate eventHandler is functional for inputs
void clickHandlerReplacement() {
  PDButtons current, pushed, released;
  released = 0;
  pd->system->getButtonState(&current, &pushed, &released);
  if (m_rotated) {
    if (pushed & kButtonUp) noSound(); // Button not used
    if (pushed & kButtonRight) gameClickConfigHandler(kButtonUp);
    if (pushed & kButtonDown) gameClickConfigHandler(kButtonRight);
    if (pushed & kButtonLeft) gameClickConfigHandler(kButtonDown);
  } else {
    if (pushed & kButtonUp) gameClickConfigHandler(kButtonUp);
    if (pushed & kButtonRight) gameClickConfigHandler(kButtonRight);
    if (pushed & kButtonDown) gameClickConfigHandler(kButtonDown);
    if (pushed & kButtonLeft) noSound(); // Button not used
  }
  if (pushed & kButtonA) noSound(); // Button not used
  if (pushed & kButtonB) noSound(); // Button not used

  // m_autoRotation stays true and pd->system->getAccelerometer() always
  // reports (0,0,0) on this shim (no accelerometer hardware - see
  // shim/pd_impl_sys_extra.h) - fabs(0) > fabs(0) is always false, so
  // m_rotated can only ever become true via the "rotate" options-menu
  // override below, never via this auto-detect path. Documented in this
  // port's own README as the reason "portrait mode" is reachable but not
  // the default.
  float fx, fy, fz;
  if (m_autoRotation) {
    pd->system->getAccelerometer(&fx, &fy, &fz);
    m_rotated = fabs(fx) > fabs(fy);
  }
}

// We don't have timer callbacks, replaces endRenderMsg
void callbackReplacement() {
  if (getGameState() != kDisplayingMsg) { return; }
  if (pd->system->getElapsedTime() >= 1.5) {
    setGameState(kLevelSpecific);
  }
}

int gameLoop(void* data) {

  clickHandlerReplacement();
  callbackReplacement();

  if (++s_frameCount == ANIM_FPS) s_frameCount = 0;
  bool requestRedraw = false;
  ++m_dungeon.m_ticksInLevel;

  bool _doInit = false;
  int _room = m_dungeon.m_rooms[ m_dungeon.m_level ][ m_dungeon.m_room ];

  if (s_gameState == kIdle) {
    // nothing
  } else if (s_gameState == kNewRoom) {
    requestRedraw = newRoom();
  } else if (s_gameState == kMovePlayer) {
    requestRedraw = movePlayer();
  } else if (s_gameState == kAwaitInput) {
    requestRedraw = (s_frameCount % (ANIM_FPS/4) == 0);
  } else if (s_gameState == kFadeIn || s_gameState == kFadeOut) {
    requestRedraw = true;
  } else if (s_gameState == kDisplayMsg) {
    requestRedraw = true;
  } else if (s_gameState == kDisplayingMsg) {
    requestRedraw = false; // Wait for timer to expire or button click
  } else if (s_gameState == kDoInit || s_gameState == kLevelSpecific || s_gameState == kLevelSpecificWButtons) {
    // For the init level case, we call the tick fn with a boolean flag, but we then need to wait until we fade in before we tick proper
    if (s_gameState == kDoInit) { _doInit = true; s_gameState = kFadeIn; }

    if (_room == kStart) requestRedraw = tickStart(_doInit);
    else if (_room == kStairs) requestRedraw = tickStairs(_doInit);
    else if (_room == kChest) requestRedraw = tickChest(_doInit);
    else if (_room == kGamble) requestRedraw = tickGamble(_doInit);
    else if (_room == kShortcut) requestRedraw = tickShortcut(_doInit);
    else if (_room == kEmpty) requestRedraw = tickEmpty(_doInit);
    else if (_room == kPword) requestRedraw = tickPword(pd, _doInit);
    else if (_room == kBridge) requestRedraw = tickBridge(pd, _doInit);
    else if (_room == kMaths) requestRedraw = tickMaths(pd, _doInit);
    else if (_room == kStones) requestRedraw = tickStones(pd, _doInit);
    else if (_room == kDark) requestRedraw = tickDark(_doInit);
    else if (_room == kPattern) requestRedraw = tickPattern(_doInit);
    else if (_room == kMaze) requestRedraw = tickMaze(pd, _doInit);
    else if (_room == kArrows) requestRedraw = tickArrows(pd, _doInit);
    else if (_room == kGreek) requestRedraw = tickGreek(pd, _doInit);
    else if (_room == kSaw) requestRedraw = tickSaw(_doInit);
    else if (_room == kBomb) requestRedraw = tickBomb(_doInit);
    else if (_room == kBoxes) requestRedraw = tickBoxes(pd, _doInit);
    else if (_room == kSpikes) requestRedraw = tickSpikes(_doInit);
    else if (_room == kShapes) requestRedraw = tickShapes(pd, _doInit);
    else if (_room == kSBall) requestRedraw = tickSpikeball(pd, _doInit);
    else if (_room == kDeath) requestRedraw = tickDeath(_doInit);
    else if (_room == kFinal) requestRedraw = tickFinal(_doInit);
    else if (_room == kEnd) requestRedraw = tickEnd(pd, _doInit);
  }

  // Special case (bomb needs to be able to explode at any time)
  if (_room == kBomb) {
    bombTimer();
    requestRedraw = true;
  }

  // Rotation prompt
  if (!m_rotated && _room == kStart) {
    requestRedraw = true;
  }

  if (requestRedraw) {
    dungeonUpdateProc();
  }

  // TODO: The docs say that returning 0 does not request a redraw,
  // but it is currently required
  requestRedraw = true;

  return (int)requestRedraw;
}

bool atDestination() {
  return (m_player.m_target_x == m_player.m_position_x && m_player.m_target_y == m_player.m_position_y);
}

bool movePlayer() {
  if (s_frameCount % 3 == 0) {
    if (++m_player.m_playerFrame == MAX_FRAMES) {
      m_player.m_playerFrame = 0;
    }
    if (m_player.m_playerFrame % 2 == 0) footSound();
  }

  if      (m_player.m_target_x > m_player.m_position_x) m_player.m_position_x += PLAYER_SPEED;
  if      (m_player.m_target_y > m_player.m_position_y) m_player.m_position_y += PLAYER_SPEED;
  else if (m_player.m_target_y < m_player.m_position_y) m_player.m_position_y -= PLAYER_SPEED;
  if (atDestination()) {
    m_player.m_playerFrame = 0;
    s_gameState = kLevelSpecific;
  }
  return true;
}

void menuOptionsCallback(void* userdata) {
  if (userdata == NULL) {
    // chose reset
    generate(pd);
    return;
  }

  int _value = pd->system->getMenuItemValue((PDMenuItem*)userdata);
  if (_value == 2) {
    m_rotated = true;
    m_autoRotation = false;
    pd->system->setPeripheralsEnabled(kNone);
  } else if (_value == 1) {
    m_rotated = false;
    m_autoRotation = false;
    pd->system->setPeripheralsEnabled(kNone);
  } else {
    m_autoRotation = true;
    pd->system->setPeripheralsEnabled(kAccelerometer);
  }
}

void menuOptionsCallbackAudio(void* userdata) {
  int _value = pd->system->getMenuItemValue((PDMenuItem*)userdata);
  if (_value == 0) {
    music(true);
    sfx(true);
  } else if (_value == 1) {
    music(true);
    sfx(false);
  } else if (_value == 2) {
    music(false);
    sfx(true);
  } else {
    music(false);
    sfx(false);
  }
}

PDMenuItem* g_ycgb_menuAudio;
PDMenuItem* g_ycgb_menuRotate;

void gameWindowLoad() {
  ycgb_initSpellNames();
  setGameState(kIdle);

  m_rotatedBitmap = pd->graphics->newBitmap(400, 240, kColorWhite);

  int*[4] options2;
  options2[0] = "Music+SFX";
  options2[1] = "Music";
  options2[2] = "SFX";
  options2[3] = "None";
  g_ycgb_menuAudio = pd->system->addOptionsMenuItem("audio", options2, 4, &menuOptionsCallbackAudio, NULL);
  pd->system->setMenuItemUserdata(g_ycgb_menuAudio, (void*) g_ycgb_menuAudio); // User data is a pointer to the menu itself

  pd->system->addMenuItem("restart", &menuOptionsCallback, NULL);

  int*[3] options;
  options[0] = "Auto";
  options[1] = "Landscape";
  options[2] = "Portrait";
  g_ycgb_menuRotate = pd->system->addOptionsMenuItem("rotate", options, 3, &menuOptionsCallback, NULL);
  pd->system->setMenuItemUserdata(g_ycgb_menuRotate, (void*) g_ycgb_menuRotate); // User data is a pointer to the menu itself

  pd->system->setPeripheralsEnabled(kAccelerometer);

  pd->graphics->clear(kColorBlack);
  renderGameFrame(pd);

  generate(pd);
}

void gameWindowUnload() {
  pd->graphics->freeBitmap(m_rotatedBitmap);
  m_rotatedBitmap = NULL;
}

int getHintValueMax(int _hint) {
  if (_hint == kShield) return MAX_SHIELD_COLOUR;
  if (_hint == kSymbol) return MAX_SYMBOL;
  if (_hint == kSpell) return MAX_SPELLS;
  if (_hint == kNumber) return MAX_NUMBER;
  if (_hint == kGreekLetter) return MAX_GREEK;
  return 0;
}

// Mappings below are
//case 0: return kColorBlack;
//case 1: return kColorWhite;
//case 2: return kColorChekerboard;

int getShieldA(int _value) {
  if (_value == kBWC) return 0;
  if (_value == kBCW) return 0;
  if (_value == kWCB) return 1;
  if (_value == kWBC) return 1;
  if (_value == kCBW) return 2;
  if (_value == kCWB) return 2;
  return 0;
}

int getShieldB(int _value) {
  if (_value == kBWC) return 1;
  if (_value == kBCW) return 2;
  if (_value == kWCB) return 2;
  if (_value == kWBC) return 0;
  if (_value == kCBW) return 0;
  if (_value == kCWB) return 1;
  return 0;
}

int getShieldC(int _value) {
  if (_value == kBWC) return 2;
  if (_value == kBCW) return 1;
  if (_value == kWCB) return 0;
  if (_value == kWBC) return 2;
  if (_value == kCBW) return 1;
  if (_value == kCWB) return 0;
  return 0;
}

int*[MAX_SPELLS] m_spellNames;

void ycgb_initSpellNames() {
  m_spellNames[0] = "heian";
  m_spellNames[1] = "loper";
  m_spellNames[2] = "rivet";
  m_spellNames[3] = "drain";
  m_spellNames[4] = "nasby";
  m_spellNames[5] = "gouge";
  m_spellNames[6] = "smoke";
  m_spellNames[7] = "shrub";
  m_spellNames[8] = "geoid";
  m_spellNames[9] = "conic";
  m_spellNames[10] = "varna";
  m_spellNames[11] = "nymph";
  m_spellNames[12] = "herma";
  m_spellNames[13] = "forte";
  m_spellNames[14] = "abase";
  m_spellNames[15] = "notch";
  m_spellNames[16] = "hades";
  m_spellNames[17] = "xylyl";
  m_spellNames[18] = "endue";
  m_spellNames[19] = "razor";
  m_spellNames[20] = "gloom";
  m_spellNames[21] = "hazer";
  m_spellNames[22] = "gotra";
  m_spellNames[23] = "henge";
  m_spellNames[24] = "rigor";
  m_spellNames[25] = "mercy";
  m_spellNames[26] = "hinge";
  m_spellNames[27] = "warty";
  m_spellNames[28] = "verse";
  m_spellNames[29] = "groat";
  m_spellNames[30] = "buxom";
}
