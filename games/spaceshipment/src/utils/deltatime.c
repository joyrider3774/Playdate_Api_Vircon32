// deltatime.c
#include "pd_pointer.h"
#include "deltatime.h"

float deltaTime;
void resetDeltaTime(void)
{
	deltaTime = sys->getElapsedTime() * 50.0;
	sys->resetElapsedTime();
}
