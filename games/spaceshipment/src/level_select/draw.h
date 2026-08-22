//
//  draw.h
//
#ifndef level_select_draw_h
#define level_select_draw_h

#include "levels.h"

void drawLevels(int selected, int offsetX, int offsetY);
void drawLevelText(int selected, float percentageTextVisible, int offsetX, int offsetY);
void drawStartTitle(int offsetX, int offsetY, bool destroyTitle);

#endif /* level_select_draw_h */
