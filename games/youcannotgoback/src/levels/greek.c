#include "greek.h"
#include "../sprite.h"

int g_ycgb_greek_state = 0;
int g_ycgb_greek_correct = 0;
int[3] g_ycgb_greek_choices;

#define BUF_SIZE 64

int[BUF_SIZE] g_ycgb_greek_strA;
int[BUF_SIZE] g_ycgb_greek_strB;
int[BUF_SIZE] g_ycgb_greek_strC;

#define TOTAL_LETTERS 6

// Real, unmodified upstream draws this level's puzzle text using actual
// Greek Unicode letters (UTF-8 multi-byte source literals, e.g.
// "ΑΒΓΔΕΖΗΘΙΚΜΝΞΟΡΣΤΥΧαβγεθικλμνξορςστυω") through a real custom font
// (fonts/Greek-8), decoded via kUTF8Encoding at draw time. This dialect's
// source charset is documented as Windows CP1252/Latin-1, not Unicode
// (VIRCON32_C_DIALECT.md section 12: "Keep source ASCII to be safe") - a
// real risk zone this port didn't want to gamble on for an untested
// class of literal. Since every string this level ever builds from these
// "letters" is entirely internal (constructed at runtime, shown only
// through this same registered font, never compared against or displayed
// as real UTF-8 text anywhere else), this port instead maps each of the
// 45 real Greek glyphs this level actually uses onto a private, purely
// internal ASCII placeholder codepoint (40..84, '('..'T' - deliberately
// avoiding backslash/double-quote, which are the only two characters that
// mean anything special inside a C string literal) - the ACTUAL baked
// font atlas texture still shows the real cropped Greek letter shapes
// (see tools/gen_greek_font.py and vircon_assets.c's own comment), only
// the CODEPOINT used to select a glyph changed, not what's drawn.
// s_letters/s_clues below are the exact same real upstream character
// SEQUENCE, just spelled in this port's own ASCII placeholder alphabet
// instead of literal UTF-8 Greek bytes - see this port's README for the
// full real-glyph <-> placeholder-codepoint mapping table.
int* g_ycgb_greek_letters = "()*+,-./0123456789:;<=>?@ABCDEFGHIJKL";
int* g_ycgb_greek_clues = "MNOPQRST";
int g_ycgb_greek_size = 37; // number of unique placeholder letters above

void updateProcGreek(PlaydateAPI* _pd) {
  renderFloor(_pd, 0);
  renderClutter(_pd);
  renderGreekFrames(_pd, g_ycgb_greek_strA, g_ycgb_greek_strB, g_ycgb_greek_strC);
  renderPlayer(_pd);
  renderWalls(_pd, true, true, true, true);
  renderWallClutter(_pd);
  renderArrows(_pd, 15, 5, 4);
}

void ycgb_greekAddChar(int* _target, int* _source, int _offset) {
  int[2] buf;
  buf[0] = _source[_offset];
  buf[1] = 0;
  strcat(_target, buf);
}

int ycgb_greekRandLetter(void) {
  return rand() % g_ycgb_greek_size;
}

void ycgb_greekPopulateScroll(PlaydateAPI* _pd,
  int* _target, // String buffer to write into
  int _lettersThisLevel, // How many characters to write in this level of the dungeon
  int _cluePoint, // Which character of the string must be the clue symbol (right or wrong)
  int _clue, // The symbol to use at this point (again, right or wrong)
  bool _correct) // Are we showing the correct clue symbol here?
{
  for (int _c = 0; _c < _lettersThisLevel; ++_c) {
    int _r = ycgb_greekRandLetter();
    // If we were going to add an 'A' (placeholder for the excluded real
    // letter upstream never uses, Α), or it is the place in the string we
    // are guaranteed to have the clue symbol
    if (_r == 0 || _cluePoint == _c) {
      ycgb_greekAddChar(_target, g_ycgb_greek_clues, _clue);
    } else {
      ycgb_greekAddChar(_target, g_ycgb_greek_letters, _r);
    }
  }
}

bool tickGreek(PlaydateAPI* _pd, bool _doInit) {
  if (_doInit == true) {
    g_ycgb_greek_correct = randomiseChoices(_pd, g_ycgb_greek_choices, 0);

    memset(g_ycgb_greek_strA, 0, BUF_SIZE);
    memset(g_ycgb_greek_strB, 0, BUF_SIZE);
    memset(g_ycgb_greek_strC, 0, BUF_SIZE);

    int _lettersThisLevel = TOTAL_LETTERS/3 * (m_dungeon.m_difficulty + 1);
    _lettersThisLevel = MIN(6, _lettersThisLevel);

    // Each clue symbol gets included at least once per string
    int[3] _cluePoint;
    for (int _i = 0; _i < 3; ++_i) {
      _cluePoint[_i] = rand() % _lettersThisLevel;
    }

    ycgb_greekPopulateScroll(_pd, g_ycgb_greek_strA, _lettersThisLevel, _cluePoint[0], g_ycgb_greek_choices[0], g_ycgb_greek_correct == 0);
    ycgb_greekPopulateScroll(_pd, g_ycgb_greek_strB, _lettersThisLevel, _cluePoint[1], g_ycgb_greek_choices[1], g_ycgb_greek_correct == 1);
    ycgb_greekPopulateScroll(_pd, g_ycgb_greek_strC, _lettersThisLevel, _cluePoint[2], g_ycgb_greek_choices[2], g_ycgb_greek_correct == 2);

    g_ycgb_greek_state = 0;
    m_player.m_position_x = 0;
    m_player.m_position_y = SIZE*9;
    addCluter(6, 0, 20); // Only left
    return false;
  }

 if (g_ycgb_greek_state == 0) {
   enterRoom(&g_ycgb_greek_state);
 } else if (g_ycgb_greek_state == 1) {
   setGameState(kAwaitInput);
   ++g_ycgb_greek_state;
 } else if (g_ycgb_greek_state == 2) {
   if (getPlayerChoice() != g_ycgb_greek_correct) {
     if (m_dungeon.m_lives > 0) --m_dungeon.m_lives;
     else m_dungeon.m_rooms[ m_dungeon.m_level ][ m_dungeon.m_room + 1 ] = kDeath;
   }
   moveToExit(&g_ycgb_greek_state);
 } else if (g_ycgb_greek_state == 3) {
   setGameState(kFadeOut);
 }

  return false;
}
