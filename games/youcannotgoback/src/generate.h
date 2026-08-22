#ifndef YCGB_GENERATE_H_INCLUDED
#define YCGB_GENERATE_H_INCLUDED
#include "game.h"

struct RoomDescriptor_t {
  bool[kNHintTypes] m_reqHint;
  bool m_reqItem;
  bool m_giveItem;
  bool m_giveHint;
  int m_minL;
};

#define HINT_CHANCE 50

void generate(PlaydateAPI* pd);
#endif
