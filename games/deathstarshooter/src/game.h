/* *****************************************************************************
*  games/deathstarshooter/src/game.h                                          *
*  --------------------------------------------------------------------------- *
*  Port of the original game.h. Real, unmodified game logic/constants -       *
*  every change here is pure dialect syntax, not a design change:              *
*   - `#include <stdio.h>`/`<stdlib.h>` (angle-bracket includes are rejected   *
*     outright on this platform) dropped - neither is actually needed         *
*     (no printf-family calls survive the port, see graphics.c/main.c's own   *
*     header comments; rand()/itoa()/strcat() etc. come from misc.h/string.h,  *
*     already visible via pd_api.h's own includes).                            *
*   - `#define DEGREE_TO_RAD (M_PI / 180)` -> `(pi / 180.0)`: `M_PI` doesn't   *
*     exist on this platform at all; `math.h`'s own `pi` macro (3.1415926) is  *
*     the equivalent already used throughout this whole project.               *
***************************************************************************** */

#ifndef DEATHSTARSHOOTER_GAME_H
#define DEATHSTARSHOOTER_GAME_H

#include "pd_api.h"
#include "math.h"

// Define games statuses used in the game
#define STATUS_INIT_START_SCREEN 1
#define STATUS_START_SCREEN 2
#define STATUS_INIT_GAME 3
#define STATUS_PLAY_GAME 5
#define STATUS_GAME_OVER_STARTING 6
#define STATUS_GAME_OVER 7
#define STATUS_CRANK_DOCKED 8

// DeathStar values
// Screen size is 400 x 240 -> 50 * 2 = 100
#define SCREEN_WIDTH 400
#define SCREEN_HEIGHT 240
#define SCREEN_CENTER_X (SCREEN_WIDTH / 2)
#define SCREEN_CENTER_Y (SCREEN_HEIGHT / 2)
#define DEATH_STAR_WIDTH 50
#define DEATH_STAR_DIAM (DEATH_STAR_WIDTH * 2)
#define DEATH_STAR_X (SCREEN_WIDTH / 2)
#define DEATH_STAR_Y (SCREEN_HEIGHT / 2)
#define DEATH_STAR_SCALE 1.0
#define DEATH_STAR_CENTER 0.5
#define SCREEN_BORDER 0

// Maths for degree / rad conversion
#define DEGREE_TO_RAD (pi / 180.0)

#define BOTTOM_LINE_TEXT_Y 220
#define TIME_OFFSET 5
#define SCORE_OFFSET 290

// Timer values
#define INIT_TIMER 63
#define GAME_TIMER 60

// Shoot values
#define SHOOT_MAX 10
#define SHOOT_LENGTH 10
#define SHOOT_SPEED 3
#define SHOOT_START_DIST 25

// Starship values
#define STARSHIP_MAX 100
#define STARSHIP_TYPES 10
#define STARSHIP_WIDTH 12
#define STARSHIP_OFFSET (STARSHIP_WIDTH / 2)
#define CREATION_CHANCES 160
#define CREATION_CHANCES_MAX 255
#define ANGLE_RADIUS 90
#define STARSHIP_SPEED 2
#define STARSHIP_SCALE 1.0
#define STARSHIP_CENTER 0.5

#define MIN_ANGLE_LEFT 45
#define MIN_ANGLE_RIGHT 225
#define MIN_ANGLE_TOP 135
#define MIN_ANGLE_BOTTOM 315

// Shoot struct
struct shoot {
    float x;
    float y;
    float dir;
    int active;
};

// Starships
struct starship {
    float x;
    float y;
    float dir;
    float type;
    int active;
};

// Game struct
// NOTE: struct tag renamed gameInfo -> GameInfo (upstream reused "gameInfo"
// as BOTH the struct tag and the parameter/variable name pervasively
// throughout every other file - real C allows this via separate tag/
// ordinary namespaces, but this dialect's "a struct's tag name IS its type
// name, usable bare with no `struct` keyword" rule (VIRCON32_C_DIALECT.md
// #2) makes that collision risky here, so the TYPE gets a distinct
// capitalized name; every actual variable/parameter is still called
// gameInfo exactly like upstream, so this is a type-name-only rename, not
// a logic change).
struct GameInfo {
    int gamestate;
    int score;
    int timer;
    float playerDir;
    LCDFont* font;
    shoot[SHOOT_MAX] shoots;
    starship[STARSHIP_MAX] starships;
};

#endif //DEATHSTARSHOOTER_GAME_H
