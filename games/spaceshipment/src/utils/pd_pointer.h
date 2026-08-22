//
//  pd_pointer.h
//
#ifndef pd_pointer_h
#define pd_pointer_h

#include "pd_api.h"

/// A pointer to the Playdate API
extern PlaydateAPI* pd;
extern playdate_sys* sys;
extern playdate_graphics* gfx;
extern playdate_sound* snd;

void setupPointer(PlaydateAPI* p);

#endif /* pd_pointer_h */
