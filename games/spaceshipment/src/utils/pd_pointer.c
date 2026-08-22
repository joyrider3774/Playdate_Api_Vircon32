//
//  pd_pointer.c
//
#include "pd_pointer.h"

PlaydateAPI* pd;
playdate_sys* sys;
playdate_graphics* gfx;
playdate_sound* snd;

void setupPointer(PlaydateAPI* p)
{
	pd = p;
	sys = p->system;
	gfx = p->graphics;
	snd = p->sound;
}
