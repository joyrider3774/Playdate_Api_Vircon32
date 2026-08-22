#ifndef CRANK_H
#define CRANK_H

#define CRANKDOCKED 0
#define CRANKMOVENONE 1
#define CRANKMOVELEFT 2
#define CRANKMOVERIGHT 3

int crankUpdate(void);
void setCrankMoveThreshold(float degrees);

#endif
