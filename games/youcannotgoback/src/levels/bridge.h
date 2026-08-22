#ifndef YCGB_BRIDGE_H_INCLUDED
#define YCGB_BRIDGE_H_INCLUDED
#include "../render.h"
#include "../game.h"
#include "common.h"

void updateProcBridge(PlaydateAPI* _pd);
bool tickBridge(PlaydateAPI* _pd, bool _doInit);
#endif
