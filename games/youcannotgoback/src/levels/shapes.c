#include "shapes.h"
#include "common.h"
#include "../sound.h"

int g_ycgb_shapes_state = 0;
int g_ycgb_shapes_win = 0;
LCDBitmap*[3] g_ycgb_shapes_shapes;
// REAL BUG, found via a user-reported native-emulator crash ("INVALID
// MEMORY READ", IP inside BIOS ROM range) after this port's first
// completion pass: g_ycgb_shapes_shapes had no explicit initializer, and
// tickShapes below used to lazily allocate each element with
// `if (g_ycgb_shapes_shapes[i] == NULL) { ... = newBitmap(...); }` -
// upstream's own real-C optimization ("only build this once"). Two
// compounding problems make that check on THIS dialect never actually
// true: globals are not reliably zero-initialized here at all (the same
// bug class that crashed the Witches port - see CLAUDE.md), AND even a
// genuinely-zeroed value would still not equal NULL, since NULL is -1 in
// this dialect, not 0 (VIRCON32_C_DIALECT.md section 12). So
// newBitmap() was essentially NEVER called - g_ycgb_shapes_shapes[i]
// stayed raw garbage for the whole game, and that garbage LCDBitmap*
// got passed straight into pushContext()/drawBitmap() every time this
// room was drawn. When a garbage bitmap's garbage textureID eventually
// reached a real BIOS video call (select_texture/select_region), the
// fault surfaced INSIDE BIOS code (matching the reported IP being in
// 0x10000000+ range, not this cartridge's own 0x20000000+ range) even
// though the actual corruption originated here. Fixed with a real
// explicit-initializer flag instead of a NULL-check - `= false` on a
// global IS honored correctly by this compiler (this is a genuinely
// different code path than relying on implicit zero-init), so this
// check is reliably false exactly once, on first entry into this room.
bool g_ycgb_shapes_initialized = false;
LCDBitmap* g_ycgb_shapes_target = NULL;
int g_ycgb_shapes_targetFlip = 0;
int[3][4] g_ycgb_shapes_outer;
int[3][4] g_ycgb_shapes_inner;

// This level's visuals differ from the real, unmodified upstream source in
// one deliberate, documented way: upstream pre-bakes a 45-degree-rotated
// "diamond" look for all 4 on-screen squares via
// pushContext(offscreen)+drawRotatedBitmap(anotherOffscreenBitmap) - a
// two-stage off-screen composite this shim cannot do at all (drawBitmap/
// drawRotatedBitmap/drawScaledBitmap are all a documented safe no-op while
// a context is pushed, and drawRotatedBitmap additionally only works on a
// ROM-texture source in the first place - a pixel-buffer bitmap like these
// has no backing GPU texture to rotozoom, pushed or not - see this port's
// README). This level also turns out to have NO actual correctness check
// on the player's answer here (tickShapes below never compares
// getPlayerChoice() against g_ycgb_shapes_win at all, faithfully matching
// upstream) - it's a decorative memory-matching room, not a real pass/fail
// puzzle, which makes an exact diamond-tilt cosmetic difference low-stakes
// to simplify. The three candidate squares are drawn PLAIN (not rotated);
// only the actual "target" shape (the one the puzzle logic considers
// correct) is rotated - via pd->graphics->rotatedBitmap(), the real
// API call that returns a NEW rotated bitmap from a pixel-buffer source
// (works fine outside a pushed context, unlike drawRotatedBitmap) - and
// optionally flipped at DRAW time via drawBitmap's own flip parameter
// (also real for a pixel-buffer source, see pd_impl_bitmap.h).
void updateProcShapes(PlaydateAPI* _pd) {
  renderFloor(_pd, 0);

  drawBitmapAbs(_pd, g_ycgb_shapes_shapes[0], 65, 25);
  drawBitmapAbs(_pd, g_ycgb_shapes_shapes[1], 77, 57);
  drawBitmapAbs(_pd, g_ycgb_shapes_shapes[2], 65, 89);
  if (g_ycgb_shapes_target != NULL) {
    _pd->graphics->drawBitmap(g_ycgb_shapes_target, 25, 57, g_ycgb_shapes_targetFlip);
  }

  renderClutter(_pd);
  renderPlayer(_pd);
  renderWalls(_pd, true, true, true, true);
  renderWallClutter(_pd);

  if ((getGameState() == kAwaitInput || getGameState() == kLevelSpecificWButtons) && getFrameCount() < ANIM_FPS/2) {
    drawCBitmap(_pd, &m_arrow_u, 10, 5);
    drawCBitmap(_pd, &m_arrow_r, 12, 9);
    drawCBitmap(_pd, &m_arrow_d, 10, 13);
  }

}

bool tickShapes(PlaydateAPI* _pd, bool _doInit) {
  if (_doInit == true) {
    g_ycgb_shapes_state = 0;
    g_ycgb_shapes_win = rand() % 3;
    m_player.m_position_x = 0;
    m_player.m_position_y = SIZE*9;
    addCluter(4, 0, 20); // Only left

    if (!g_ycgb_shapes_initialized) {
      for (int i = 0; i < 3; ++i) {
        g_ycgb_shapes_shapes[i] = _pd->graphics->newBitmap(32, 32, kColorWhite);
      }
      g_ycgb_shapes_initialized = true;
    }

    for (int i = 0; i < 3; ++i) {
      _pd->graphics->pushContext(g_ycgb_shapes_shapes[i]);
      _pd->graphics->fillRect(1, 1, 30, 30, kColorBlack);
      for (int j = 0; j < 4; ++j) {
        g_ycgb_shapes_outer[i][j] = rand() % 3;
        g_ycgb_shapes_inner[i][j] = rand() % 3;
      }
      _pd->graphics->fillRect(2,  2,  14, 14, getShieldColor(g_ycgb_shapes_outer[i][0]));
      _pd->graphics->fillRect(16, 2,  14, 14, getShieldColor(g_ycgb_shapes_outer[i][1]));
      _pd->graphics->fillRect(2,  16, 14, 14, getShieldColor(g_ycgb_shapes_outer[i][2]));
      _pd->graphics->fillRect(16, 16, 14, 14, getShieldColor(g_ycgb_shapes_outer[i][3]));
      _pd->graphics->fillEllipse(5,    5,    8, 8, 0.0, 0.0, getShieldColor(g_ycgb_shapes_inner[i][0]));
      _pd->graphics->fillEllipse(14+5, 5,    8, 8, 0.0, 0.0, getShieldColor(g_ycgb_shapes_inner[i][1]));
      _pd->graphics->fillEllipse(5,    14+5, 8, 8, 0.0, 0.0, getShieldColor(g_ycgb_shapes_inner[i][2]));
      _pd->graphics->fillEllipse(14+5, 14+5, 8, 8, 0.0, 0.0, getShieldColor(g_ycgb_shapes_inner[i][3]));
      _pd->graphics->popContext();
    }

    int _rot = 0;
    if (m_dungeon.m_difficulty > 0) _rot = rand() % 4;
    int _f = 0;
    if (m_dungeon.m_difficulty > 1) _f = rand() % 3;
    g_ycgb_shapes_targetFlip = kBitmapUnflipped;
    if (_f == 1) g_ycgb_shapes_targetFlip = kBitmapFlippedX;
    else if (_f == 2) g_ycgb_shapes_targetFlip = kBitmapFlippedY;

    if (g_ycgb_shapes_target != NULL) _pd->graphics->freeBitmap(g_ycgb_shapes_target);
    int _allocSize = 0;
    g_ycgb_shapes_target = _pd->graphics->rotatedBitmap(g_ycgb_shapes_shapes[g_ycgb_shapes_win], (float)(90.0*_rot), 1.0, 1.0, &_allocSize);
  }


  if (g_ycgb_shapes_state == 0) { // start initial move
    m_player.m_target_x = SIZE*5;
    m_player.m_target_y = SIZE*9;
    setGameState(kMovePlayer);
    ++g_ycgb_shapes_state;
  } else if (g_ycgb_shapes_state == 1) { // initial move is done
    setGameState(kAwaitInput);
    ++g_ycgb_shapes_state;
  } else if (g_ycgb_shapes_state == 2) {
    moveToExit(&g_ycgb_shapes_state);
  } else if (g_ycgb_shapes_state == 3) {
    setGameState(kFadeOut);
  }


  return false;
}
