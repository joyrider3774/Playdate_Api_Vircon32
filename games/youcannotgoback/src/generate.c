#include "game.h"
#include "generate.h"
#include "sound.h"

//Hints Format   kNoHint, kSpell, kSymbol, kShield, kNumber, kGreek, kNHintTypes
// kNoHint is currently unused, any other bit true will indicate that reqHint is true
// Set levels which are not to be chosen at random to minL = 9
RoomDescriptor_t[kNRoomTypes] m_roomDescriptor;

// The real, unmodified upstream source builds m_roomDescriptor via C99
// designated initializers (`[kStart].m_minL = 9, [kStart].m_giveHint = 1,
// [kStart].m_reqHint = {0,0,0,0,0,0}, ...`) - a pattern this project has
// never confirmed works on this dialect (VIRCON32_C_DIALECT.md only
// documents plain POSITIONAL nested literals, e.g. `Point[3] tri =
// {{0,0},{1,0},{1,1}};`), so rather than risk it, this is rebuilt as a
// real init function assigning each field individually - the same
// "safest, most mechanical" approach this port uses for maze.c's own
// designated-initializer level data.
void ycgb_initRoomDescriptors() {
  for (int _i = 0; _i < kNRoomTypes; ++_i) {
    m_roomDescriptor[_i].m_minL = 0;
    m_roomDescriptor[_i].m_giveHint = 0;
    for (int _h = 0; _h < kNHintTypes; ++_h) m_roomDescriptor[_i].m_reqHint[_h] = false;
  }

  m_roomDescriptor[kStart].m_minL = 9;    m_roomDescriptor[kStart].m_giveHint = 1;
  m_roomDescriptor[kStairs].m_minL = 9;   m_roomDescriptor[kStairs].m_giveHint = 1;
  m_roomDescriptor[kChest].m_minL = 0;    m_roomDescriptor[kChest].m_giveHint = 1;
  m_roomDescriptor[kEmpty].m_minL = 0;    m_roomDescriptor[kEmpty].m_giveHint = 1;
  m_roomDescriptor[kGamble].m_minL = 0;   m_roomDescriptor[kGamble].m_giveHint = 1;
  m_roomDescriptor[kShortcut].m_minL = 9; m_roomDescriptor[kShortcut].m_giveHint = 0;

  m_roomDescriptor[kPword].m_minL = 0;  m_roomDescriptor[kPword].m_giveHint = 1;
  m_roomDescriptor[kPword].m_reqHint[kSymbol] = true;
  m_roomDescriptor[kPword].m_reqHint[kGreekLetter] = true;

  m_roomDescriptor[kBridge].m_minL = 1; m_roomDescriptor[kBridge].m_giveHint = 1;
  m_roomDescriptor[kBridge].m_reqHint[kShield] = true;
  m_roomDescriptor[kBridge].m_reqHint[kNumber] = true;

  m_roomDescriptor[kGreek].m_minL = 0;  m_roomDescriptor[kGreek].m_giveHint = 1;
  m_roomDescriptor[kGreek].m_reqHint[kNumber] = true;

  m_roomDescriptor[kMaths].m_minL = 0;  m_roomDescriptor[kMaths].m_giveHint = 0;
  m_roomDescriptor[kStones].m_minL = 1; m_roomDescriptor[kStones].m_giveHint = 0;
  m_roomDescriptor[kStones].m_reqHint[kShield] = true;
  m_roomDescriptor[kDark].m_minL = 0;    m_roomDescriptor[kDark].m_giveHint = 0;
  m_roomDescriptor[kPattern].m_minL = 0; m_roomDescriptor[kPattern].m_giveHint = 0;
  m_roomDescriptor[kSaw].m_minL = 0;     m_roomDescriptor[kSaw].m_giveHint = 0;
  m_roomDescriptor[kSpikes].m_minL = 0;  m_roomDescriptor[kSpikes].m_giveHint = 1;
  m_roomDescriptor[kSBall].m_minL = 0;   m_roomDescriptor[kSBall].m_giveHint = 0;
  m_roomDescriptor[kShapes].m_minL = 0;  m_roomDescriptor[kShapes].m_giveHint = 1;
  m_roomDescriptor[kBomb].m_minL = 0;    m_roomDescriptor[kBomb].m_giveHint = 1;
  m_roomDescriptor[kBoxes].m_minL = 0;   m_roomDescriptor[kBoxes].m_giveHint = 0;
  m_roomDescriptor[kBoxes].m_reqHint[kShield] = true;
  m_roomDescriptor[kMaze].m_minL = 0;   m_roomDescriptor[kMaze].m_giveHint = 0;
  m_roomDescriptor[kArrows].m_minL = 0; m_roomDescriptor[kArrows].m_giveHint = 0;
  m_roomDescriptor[kDeath].m_minL = 9;  m_roomDescriptor[kDeath].m_giveHint = 0;
  m_roomDescriptor[kFinal].m_minL = 9;  m_roomDescriptor[kFinal].m_giveHint = 0;
  m_roomDescriptor[kEnd].m_minL = 9;    m_roomDescriptor[kEnd].m_giveHint = 0;
}

int m_hintsInPlay = 0;
int[kNHintTypes] m_hintIsActive;
int[kNHintTypes] m_hintValue;

int getHint(int _level, int _roomType) {
  if (m_roomDescriptor[_roomType].m_giveHint == 0) return kNoHint; // Room does not allow hints
  if (m_hintsInPlay == HINT_TYPES) return kNoHint; // Have max hints in play
  if (rand() % 100 >= HINT_CHANCE) return kNoHint; // rnd

  // Else choose a hint
  int _hint = kNoHint;
  while (_hint == kNoHint) {
    int _random = rand() % kNHintTypes;
    if ( m_hintIsActive[_random] == false ) _hint = _random;
  }

  return _hint;
}

int getRoom(int _level, int _room, int* _consumeHint, bool* _consumeItem) {

  int _spin = 0;
  while (true) {
    int _newRoom;
    if (_level == 0 && _room == 0) { // First room

      _newRoom = kStart;

    } else if (_level == (MAX_LEVELS - 1) && _room == m_dungeon.m_roomsPerLevel[_level] - 1) { // End of game
      _newRoom = kFinal;
    } else if (_room == m_dungeon.m_roomsPerLevel[_level] - 1) { // End of floor
      _newRoom = kStairs;
    } else {
      _newRoom = rand() % kNRoomTypes;
      if (m_roomDescriptor[_newRoom].m_minL > _level) continue;  // Check level
    }

    bool _veto = false;
    for (int _c = 1; _c <= m_dungeon.m_roomsPerLevel[_level]; ++_c) {     // cycle rooms
      if (_room >= _c && m_dungeon.m_rooms[_level][_room - _c] == _newRoom) _veto = true;
    }
    if (_veto == true && ++_spin < 100) continue; // The "spin" var prevents us from having zero available rooms

    // Check if needs hint
    bool _needsHint = false;
    int _nCompatableHints = 0;
    int[kNHintTypes] _hints;
    for (int _h = 1; _h < kNHintTypes; ++_h) { // Avoid kNoHint
      if ( m_roomDescriptor[_newRoom].m_reqHint[ _h ] == 1 ) _needsHint = true; // I require a hint
      if ( m_roomDescriptor[_newRoom].m_reqHint[ _h ] == 1 && m_hintIsActive[ _h ] == 1) { // This hint is available
        _hints[ _nCompatableHints ] = _h;
        _nCompatableHints = _nCompatableHints + 1;
      }
    }
    if (_needsHint == true && _nCompatableHints == 0) continue; // Roll again
    else if (_needsHint == true) (*_consumeHint) = _hints[ rand() % _nCompatableHints ]; // Consume an available hint

    return _newRoom;
  }
}

void generate(PlaydateAPI* _pd) {

  ycgb_initRoomDescriptors();

  memset(&m_dungeon, 0, sizeof(Dungeon_t));
  memset(&m_player, 0, sizeof(Player_t));
  m_dungeon.m_seed = _pd->system->getSecondsSinceEpoch(NULL);
  srand(m_dungeon.m_seed);
  m_dungeon.m_finalPuzzle = rand() % 3;
  m_hintsInPlay = 0;
  for (int _i = 0; _i < kNHintTypes; ++_i) {
    m_hintIsActive[_i] = 0;
  }
  m_dungeon.m_room = -1; // Will be incremented on kNewLevel
  m_dungeon.m_lives = 0; // New for 2.0 - don't start with a life, now an extra way to get one
  updateMusic(0); // Reset
  stopSounds(); // Reset

  // Now we have high-scores, keep the total number of rooms consistent
  #define TOT_ROOMS 35
  #define ROOM_MIN 11
  #define ROOM_VAR 3
  // Level 0, 1: 10-12 rooms
  // Level 2: 11-15 (deliberate skew)

  m_dungeon.m_totalRooms = TOT_ROOMS;

  m_dungeon.m_roomsPerLevel[0] = ROOM_MIN - ((ROOM_VAR - 1)/2) + (rand() % ROOM_VAR);
  m_dungeon.m_roomsPerLevel[1] = ROOM_MIN - ((ROOM_VAR - 1)/2) + (rand() % ROOM_VAR);
  m_dungeon.m_roomsPerLevel[2] = TOT_ROOMS - m_dungeon.m_roomsPerLevel[1] - m_dungeon.m_roomsPerLevel[0];

  for (int _level = 0; _level < MAX_LEVELS; ++_level) {
    if (m_dungeon.m_roomsPerLevel[_level] >= MAX_ROOMS) {
      _pd->system->error("Rooms greater than max");
      return;
    }

    for (int _room = 0; _room < m_dungeon.m_roomsPerLevel[_level]; ++_room) {

      int _consumeHint = kNoHint;
      bool _consumeItem = false;
      int _roomType = getRoom(_level, _room, &_consumeHint, &_consumeItem);
      m_dungeon.m_rooms[_level][_room] = _roomType;

      // Can we add a hint to this room?
      int _addHint = getHint(_level, _roomType);

      if (_addHint != kNoHint) {
        ++m_hintsInPlay;
        m_hintIsActive[_addHint] = 1;
        m_hintValue[_addHint] = rand() % getHintValueMax(_addHint);

        m_dungeon.m_roomGiveHint[_level][_room] = _addHint;
        m_dungeon.m_roomGiveHintValue[_level][_room] = m_hintValue[_addHint];
      }

      // Are we consuming a hint?
      if (_consumeHint != kNoHint) {
        m_dungeon.m_roomNeedHint[_level][_room] = _consumeHint;
        m_dungeon.m_roomNeedHintValue[_level][_room] = m_hintValue[_consumeHint];

        --m_hintsInPlay;
        m_hintIsActive[_consumeHint] = 0;
        m_hintValue[_consumeHint] = 0;
      }

      // Special for CHEST/GAMBLE room, REMINDER
      // By increasing the number on the right, we make it less likely that the player
      // will get an extra life once they have been given a hint (chest only)
      bool canGiveHint = m_hintIsActive[kSpell] || m_hintIsActive[kNumber];
      canGiveHint = canGiveHint && ((_roomType == kChest && rand() % 6) || _roomType == kGamble);
      if (canGiveHint) {
        if (m_hintIsActive[kSpell] == true) {
          m_dungeon.m_roomNeedHint[_level][_room] = kSpell;
          m_dungeon.m_roomNeedHintValue[_level][_room] = m_hintValue[kSpell];
        } else {
          m_dungeon.m_roomNeedHint[_level][_room] = kNumber;
          m_dungeon.m_roomNeedHintValue[_level][_room] = m_hintValue[kNumber];
        }
      }
    }
  }
  setGameState(kNewRoom);
}
