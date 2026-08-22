#ifndef crank_h
#define crank_h

#include "commonvars.h"
#include "pd_api.h"

#define CRANKDOCKED 0
#define CRANKMOVENONE 1
#define CRANKMOVELEFT 2
#define CRANKMOVERIGHT 3

int crankUpdate();
void setCrankMoveThreshold(float degrees);

#endif