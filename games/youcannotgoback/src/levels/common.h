#ifndef YCGB_COMMON_H_INCLUDED
#define YCGB_COMMON_H_INCLUDED
#include "../game.h"
#include "../sprite.h"

void moveToExit(int* _state);
void addCluter(int _x, int _yUp, int _yDn);
void enterRoom(int* _state);
int randomiseChoices(PlaydateAPI* _pd, int* _choices, int _stage);
void stonesCommon(int* _state, int* _fire, int* _correct, bool _dark);
void shuffler(PlaydateAPI* _pd, int* _choices, int _offset, int _rand);
void renderStonesCommonFire(PlaydateAPI* _pd,
  int* _correct,
  int _fire,
  int _state);
#endif
