//
//  draw_planets.h
//
#ifndef level_draw_planets_h
#define level_draw_planets_h

#include "gravity.h"

void setupPlanetTables(void);
void clearAntiPlanetParticles(void);

void drawPlanets(Planet* planets, int len);

#endif /* level_draw_planets_h */
