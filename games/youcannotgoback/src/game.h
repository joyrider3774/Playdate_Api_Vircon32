#ifndef YCGB_GAME_H_INCLUDED
#define YCGB_GAME_H_INCLUDED

//#define DEBUG_MODE
//#define DEV
//#define SCOREBOARD

#include "pd_api.h"

#define BOARD_NAME "highscores"

#define ANIM_FPS 20
#define ANIM_DELAY (1000/ANIM_FPS)

// MIN was a `((X)<(Y))?(X):(Y)` macro upstream - a ternary operator INSIDE a
// macro BODY fails at the #define site itself on this dialect, even if the
// macro is never invoked (confirmed project-wide, see CLAUDE.md's znax
// finding: "the preprocessor tokenizes/rejects a macro body eagerly at
// definition time"). A real function works fine since the ternary moves
// into ordinary code (if/else), which IS allowed - just not inside a macro.
int ycgb_min(int x, int y);
#define MIN(X, Y) ycgb_min(X, Y)

// Rooms_t - was `typedef enum` upstream; this dialect has no enum keyword at
// all (VIRCON32_C_DIALECT.md / CLAUDE.md's "no enum, not even tagged"
// finding) - converted to plain int #defines, matching this shim's own
// headers' established convention.
#define kStart 0     // Special
#define kStairs 1    // Special
#define kChest 2     // Misc 0
#define kEmpty 3     // Misc 1
#define kGamble 4    // Misc 2
#define kPword 5     // Recall 0
#define kBridge 6    // Recall 1
#define kStones 7    // Recall 2
#define kBoxes 8     // Recall 3
#define kGreek 9     // Recall 4
#define kMaze 10     // Puzzle 0
#define kMaths 11    // Puzzle 1
#define kShapes 12   // Puzzle 2
#define kPattern 13  // Puzzle 3
#define kArrows 14   // Puzzle 4
#define kDark 15     // Skill 0
#define kSaw 16      // Skill 1
#define kBomb 17     // Skill 2
#define kSpikes 18   // Skill 3
#define kSBall 19    // Skill 4
#define kShortcut 20 // Special
#define kDeath 21    // Special
#define kFinal 22    // Special
#define kEnd 23      // Special
#define kNRoomTypes 24

#define HINT_TYPES 4
#define MAX_SPELLS 31
#define MAX_GREEK 8
#define MAX_SYMBOL 4
#define MAX_NUMBER 43
#define MAX_SHIELD_COLOUR 3

// Hints_t
#define kNoHint 0
#define kSpell 1
#define kSymbol 2
#define kShield 3
#define kNumber 4
#define kGreekLetter 5
#define kNHintTypes 6

// GameState_t
#define kIdle 0
#define kMovePlayer 1
#define kAwaitInput 2
#define kFadeOut 3
#define kNewRoom 4
#define kFadeIn 5
#define kLevelSpecific 6
#define kDisplayMsg 7
#define kDisplayingMsg 8
#define kDoInit 9
#define kLevelSpecificWButtons 10

// ShieldTypes_t
#define kBWC 0
#define kBCW 1
#define kWCB 2
#define kWBC 3
#define kCBW 4
#define kCWB 5
#define kNShieldTypes 6

// StoneTypes_t
#define kCircle 0
#define kSquare 1
#define kTriangle 2
#define kNStoneTypes 3

#define MAX_LEVELS 3
#define MIN_ROOMS 6
#define MAX_ROOMS 20
struct Dungeon_t {
  int m_level;
  int m_room;
  int m_lives;
  int m_difficulty;
  int m_totalRooms;
  int m_roomsVisited;
  int[MAX_LEVELS] m_roomsPerLevel;
  int[MAX_LEVELS][MAX_ROOMS] m_rooms;
  int[MAX_LEVELS][MAX_ROOMS] m_roomGiveHint;
  int[MAX_LEVELS][MAX_ROOMS] m_roomGiveHintValue;
  int[MAX_LEVELS][MAX_ROOMS] m_roomNeedHint;
  int[MAX_LEVELS][MAX_ROOMS] m_roomNeedHintValue;
  int m_finalPuzzle;
  int m_gameOver;
  int m_fallingDeath;
  int m_spinningDeath;
  int m_seed;
  int m_ticksInLevel;
  int m_ticksTotal;
};

#define MAX_FRAMES 6
#define PLAYER_SPEED 2
struct Player_t {
  int m_playerFrame;
  int m_position_x;
  int m_position_y;
  int m_target_x;
  int m_target_y;
  float m_rotation;
};

#define MAX_PLACE_CLUTTER 5
struct Clutter_t {
  int m_nClutter;
  int[MAX_PLACE_CLUTTER] m_position_x;
  int[MAX_PLACE_CLUTTER] m_position_y;
};

extern Dungeon_t m_dungeon;
extern Player_t m_player;
extern Clutter_t m_clutter;

void setPDPtr(PlaydateAPI* p);

int gameLoop(void* data);

int getFrameCount(void);
bool getFlash(bool _constant);
int getPlayerChoice(void);
void resetPlayerChoice(void);
int getGameState(void);
void setGameState(int _state);
void setDisplayMsg(int* _msg);

extern int*[MAX_SPELLS] m_spellNames;
int getHintValueMax(int hint);

int getShieldA(int _value);
int getShieldB(int _value);
int getShieldC(int _value);

void callbackReplacement(void);
void gameWindowLoad(void);
void gameWindowUnload(void);
void gameClickConfigHandler(int buttonPressed);
void clickHandlerReplacement(void);
bool atDestination(void);
bool movePlayer(void);
bool newRoom(void);
int getHorizontalOffset(void);
void dungeonUpdateProc(void);

// small helper, not part of the real API - this dialect has no
// varargs/printf-style formatting at all (VIRCON32_C_DIALECT.md section 4),
// so every upstream snprintf("...%i...") call becomes a manual
// strcpy/strcat/appendInt sequence built on misc.h's real itoa() - matches
// the same pattern established by games/deathstarshooter's own
// dss_appendPaddedInt and several other prior ports.
void ycgb_appendInt(int* buf, int value);
#endif
