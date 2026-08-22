/* *****************************************************************************
*  games/deathstarshooter/src/physics.c                                       *
*  --------------------------------------------------------------------------- *
*  Port of the original physics.c. Real, unmodified game logic (spawn rolls,   *
*  movement, AABB collision test) - every change here is pure dialect syntax: *
*   - `sinf`/`cosf` -> `sin`/`cos` (this platform's math.h has no `f`-suffixed *
*     float variants at all - `float` is the only float type, so `sin`/`cos`  *
*     already ARE the float versions, VIRCON32_C_DIALECT.md #10).             *
*   - `struct gameInfo*` -> `GameInfo*` (see game.h's header comment).        *
***************************************************************************** */

#include "physics.h"

void addShoot(GameInfo* gameInfo) {
    // Add a shoot from death star (if possible)
    for(int i = 0; i < SHOOT_MAX; i++) {
        if(gameInfo->shoots[i].active == 0) {
            // inactive shoot found, use it
            gameInfo->shoots[i].x = SCREEN_CENTER_X + SHOOT_START_DIST * sin(gameInfo->playerDir * DEGREE_TO_RAD);
            gameInfo->shoots[i].y = SCREEN_CENTER_Y + -SHOOT_START_DIST * cos(gameInfo->playerDir * DEGREE_TO_RAD);
            gameInfo->shoots[i].dir = gameInfo->playerDir;
            gameInfo->shoots[i].active = 1;

            // as we shoot, return
            return;
        }
    }
}



void addStarship(GameInfo* gameInfo) {

    // Roll for starship creation
    int roll = rand() % CREATION_CHANCES_MAX;
    if(roll < CREATION_CHANCES) {
        // No starship - return
        return;
    }

    // Add a starship on the board
    for(int i = 0; i < STARSHIP_MAX; i++) {
        if(gameInfo->starships[i].active == 0) {
            // inactive starship found, use it

            // Give a random position (border of screen)
            int borderType = rand() % 4;
            int angle = rand() % ANGLE_RADIUS;
            int x = SCREEN_BORDER;
            int y = SCREEN_BORDER;
            switch (borderType) {
                case 0:
                    // right border - NO BREAK here
                    x = SCREEN_WIDTH;
                    y = rand() % SCREEN_HEIGHT;
                    angle += MIN_ANGLE_RIGHT;
                    break;
                case 1:
                    // left border
                    angle += MIN_ANGLE_LEFT;
                    y = rand() % SCREEN_HEIGHT;
                    break;
                case 2:
                    // Bottom border
                    y = SCREEN_HEIGHT;
                    x = rand() % SCREEN_WIDTH;
                    angle += MIN_ANGLE_BOTTOM;
                    break;
                default: // Case 3
                    // Top border
                    x = rand() % SCREEN_WIDTH;
                    angle += MIN_ANGLE_TOP;
                    break;
            }

            gameInfo->starships[i].x = (float) x;
            gameInfo->starships[i].y = (float) y;
            gameInfo->starships[i].dir = (float) angle;
            gameInfo->starships[i].active = 1;
            gameInfo->starships[i].type = (float) (rand() % STARSHIP_TYPES);

            // as we created a starship, return
            return;
        }
    }
}

void updateBoard(PlaydateAPI* pd, GameInfo* gameInfo) {

    // Update timer value
    int currentTime = pd->system->getElapsedTime();
    // Update timer with current time
    gameInfo->timer = INIT_TIMER - currentTime;

    // End of game when timer is below zero
    if (gameInfo->timer < 0) {
        gameInfo->gamestate = STATUS_GAME_OVER_STARTING;
        gameInfo->timer = 0; // to prevent bad display
        return; // return directly to skip rest of physics
    }

    // Move shoots
    for(int i = 0; i < SHOOT_MAX; i++) {
        if(gameInfo->shoots[i].active) {
            gameInfo->shoots[i].x += SHOOT_SPEED * sin(gameInfo->shoots[i].dir * DEGREE_TO_RAD);
            gameInfo->shoots[i].y += -SHOOT_SPEED * cos(gameInfo->shoots[i].dir * DEGREE_TO_RAD);

            if(gameInfo->shoots[i].x < 0 || gameInfo->shoots[i].x > SCREEN_WIDTH
            || gameInfo->shoots[i].y < 0 || gameInfo->shoots[i].y > SCREEN_HEIGHT) {
                gameInfo->shoots[i].active = 0;
            }
        }
    }

    // Add starships
    addStarship(gameInfo);

    // Move starships
    for(int i = 0; i < STARSHIP_MAX; i++) {
        if(gameInfo->starships[i].active) {
            // Move the starship to next position
            gameInfo->starships[i].x += STARSHIP_SPEED * sin(gameInfo->starships[i].dir * DEGREE_TO_RAD);
            gameInfo->starships[i].y += -STARSHIP_SPEED * cos(gameInfo->starships[i].dir * DEGREE_TO_RAD);

            if (gameInfo->starships[i].x < 0 || gameInfo->starships[i].x > SCREEN_WIDTH
                || gameInfo->starships[i].y < 0 || gameInfo->starships[i].y > SCREEN_HEIGHT) {
                gameInfo->starships[i].active = 0;
            }

            // Check if starship collide with one of the shoots
            for (int shootIdx = 0; shootIdx < SHOOT_MAX; shootIdx++) {
                if (gameInfo->shoots[shootIdx].active && checkCollision(pd, gameInfo, i, shootIdx)) {
                    // Collision - Add score and destroy shoot and ship
                    gameInfo->score++;
                    gameInfo->shoots[shootIdx].active = 0;
                    gameInfo->starships[i].active = 0;
                }
            }
        }
    }
}


int checkCollision(PlaydateAPI* pd, GameInfo* gameInfo, int starshipIdx, int shootIdx) {

    // if shoot and starship rects don't collide, no collision
    float xLen = SHOOT_LENGTH * sin(gameInfo->shoots[shootIdx].dir * DEGREE_TO_RAD);
    float yLen = -SHOOT_LENGTH * cos(gameInfo->shoots[shootIdx].dir * DEGREE_TO_RAD);
    float minX = gameInfo->shoots[shootIdx].x;
    float maxX = minX + xLen;
    float minY = gameInfo->shoots[shootIdx].y;
    float maxY = minY + yLen;
    if (xLen < 0) {
        maxX = minX;
        minX = minX + xLen;
    }

    if(yLen < 0) {
        maxY = minY;
        minY = minY + yLen;
    }

    if (gameInfo->starships[starshipIdx].x - STARSHIP_OFFSET + STARSHIP_WIDTH >= minX &&     // r1 right edge past r2 left
        gameInfo->starships[starshipIdx].x - STARSHIP_OFFSET <= maxX &&       // r1 left edge past r2 right
        gameInfo->starships[starshipIdx].y - STARSHIP_OFFSET + STARSHIP_WIDTH >= minY &&       // r1 top edge past r2 bottom
        gameInfo->starships[starshipIdx].y - STARSHIP_OFFSET <= maxY) {       // r1 bottom edge past r2 top
        return 1;
    }
    return 0;


}
