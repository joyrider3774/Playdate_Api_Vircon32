//
//  draw_ui.h
//
#ifndef level_draw_ui_h
#define level_draw_ui_h

#include "../utils/pd_pointer.h"
#include "gravity.h"

// Player was passed by value upstream (4 words > 1-word limit) -> pointer
void drawAimIndicator(int type, Player* player);
void drawLaunchSequence(int type, Player* player);
void drawRestartHint(int frame);

void setShowHUD(PDMenuItem* menuItem);
void drawHUD(Player* player);
void drawPlayerDistance(float distance, int centreX, int centreY);

void drawSpaceshipmentTitle(bool restart);

#endif /* level_draw_ui_h */
