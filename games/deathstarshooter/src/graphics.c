/* *****************************************************************************
*  games/deathstarshooter/src/graphics.c                                      *
*  --------------------------------------------------------------------------- *
*  Port of the original graphics.c. Real, unmodified draw logic/layout -      *
*  every change here is pure dialect syntax or a fixed-arity replacement for   *
*  a variadic call this dialect doesn't have:                                  *
*   - `char timerBuffer[16]`/`scoreBuffer[16]` -> `int[32] timerBuffer`/       *
*     `scoreBuffer` (no `char` array-of-bytes string type; strings are        *
*     `int[]`, one word per character, VIRCON32_C_DIALECT.md #2 - sized up    *
*     from 16 to 32 words for headroom, matching this whole project's own     *
*     established buffer-sizing convention, see e.g. games/sokoban's          *
*     StageSelect buffer-overflow fix in CLAUDE.md).                          *
*   - `sprintf(buf, "Time : %02d", n)`/`"Score : %05d"`/`"Score : %07d"`/     *
*     `"%d"` -> `strcpy`+`dss_appendPaddedInt` (no `sprintf`/no varargs at    *
*     all on this platform - not even a fixed-arity formatString exists for   *
*     numeric formatting, see pd_api_sys.h's own header comment). Zero-pads   *
*     to the same field widths upstream's `%0Nd` specifiers requested;        *
*     timer/score are always >= 0 in this game's own logic (see physics.c's   *
*     updateBoard, which clamps timer to 0 and immediately ends the round the  *
*     instant it would go negative), so an unsigned-only padder is a faithful *
*     match, not a simplification.                                            *
*   - `pd->system->logToConsole("Error loading image at path '%s': %s", ...)` *
*     -> a single pre-built string via strcpy/strcat (logToConsole takes ONE  *
*     fixed string here, no formatting args at all - same permanent gap as    *
*     every other port in this project, pd_api_sys.h's own header comment).   *
*   - `const char*` -> `int*` throughout; `struct gameInfo*` -> `GameInfo*`   *
*     (see game.h's header comment for the rename reasoning).                 *
***************************************************************************** */

#include "graphics.h"

// Declare buffers for texts
int[32] timerBuffer;
int[32] scoreBuffer;

// declare all bitmap as global vars, as they are shared / needed everywhere
// (explicitly initialized to NULL, unlike upstream's bare declarations -
// this dialect doesn't reliably guarantee implicit zero-init for globals
// the way real C does, a real, previously-found bug class in this project,
// see CLAUDE.md's games/pdxlander/games/spaceshipment entries - cheap,
// harmless insurance here since every one of these four is unconditionally
// assigned by loadAllBitmaps() before any draw call can read them anyway)
LCDBitmap* welcomeBitmap = NULL;
LCDBitmap* crankBitmap = NULL;
LCDBitmap* deathStarBitmap = NULL;
LCDBitmapTable* shipsTiles = NULL;

// NOT part of the original source - a variadic-free replacement for
// sprintf's "%0Nd" zero-padded integer formatting (see this file's header
// comment). Appends `value` (assumed >= 0, matching every real call site in
// this game) to `dest`, left-padded with '0' up to `width` digits.
void dss_appendPaddedInt(int* dest, int value, int width) {
    int[16] tmp;
    itoa(value, tmp, 10);
    int len = strlen(tmp);
    for (int i = len; i < width; i++) {
        strcat(dest, "0");
    }
    strcat(dest, tmp);
}

// Bitmap loader
LCDBitmap* loadImageAtPath(int* path, PlaydateAPI* pd)
{
    int* outErr = NULL;
    LCDBitmap* img = pd->graphics->loadBitmap(path, &outErr);
    if (outErr != NULL) {
        int[128] msg;
        strcpy(msg, "Error loading image at path '");
        strcat(msg, path);
        strcat(msg, "': ");
        strcat(msg, outErr);
        pd->system->logToConsole(msg);
    }
    return img;
}


void loadAllBitmaps(PlaydateAPI* pd) {

    int* outErr = NULL;

    // Load bitmap graphics
    welcomeBitmap = loadImageAtPath("images/welcome.png", pd);
    crankBitmap = loadImageAtPath("images/useTheCrank.png", pd);
    deathStarBitmap = loadImageAtPath("images/deathStar.png", pd);
    shipsTiles = pd->graphics->loadBitmapTable("images/ships", &outErr);

    if (shipsTiles == NULL) {
        int[160] msg;
        strcpy(msg, "Couldn't load Ships Tiles image/ships-table-12-12.png: ");
        if (outErr != NULL) strcat(msg, outErr);
        pd->system->error(msg);
    }
}

// Draws Welcome screen
void drawWelcomeScreen(PlaydateAPI* pd) {

    pd->graphics->setDrawMode(kDrawModeCopy);
    pd->graphics->drawBitmap(welcomeBitmap, 0, 0, kBitmapUnflipped);
}

// Draws Game screen
void drawGameScreen(PlaydateAPI* pd, GameInfo* gameInfo, LCDFont* font, LCDFont* bigFont) {

    // Clear screen and init graphics
    pd->graphics->clear(kColorBlack);
    pd->graphics->setDrawMode(kDrawModeFillWhite);

    // Pre-launch timer
    if(gameInfo->timer > 60) {
        pd->graphics->setFont(bigFont);
        strcpy(timerBuffer, "");
        dss_appendPaddedInt(timerBuffer, gameInfo->timer - 60, 1);
        pd->graphics->drawText(timerBuffer, strlen(timerBuffer), kASCIIEncoding, SCREEN_CENTER_X, SCREEN_CENTER_Y);
        return; // return from this point to prevent drawing of other elements
    }

    // Draw timer - IN GAME
    pd->graphics->setFont(font);
    strcpy(timerBuffer, "Time : ");
    dss_appendPaddedInt(timerBuffer, gameInfo->timer, 2);
    pd->graphics->drawText(timerBuffer, strlen(timerBuffer), kASCIIEncoding, TIME_OFFSET, BOTTOM_LINE_TEXT_Y);

    // Draw current score - IN GAME
    strcpy(scoreBuffer, "Score : ");
    dss_appendPaddedInt(scoreBuffer, gameInfo->score, 5);
    pd->graphics->drawText(scoreBuffer, strlen(scoreBuffer), kASCIIEncoding, SCORE_OFFSET, BOTTOM_LINE_TEXT_Y);

    // Draw the death star at centre of the screen
    pd->graphics->setDrawMode(kDrawModeBlackTransparent);
    pd->graphics->drawRotatedBitmap(deathStarBitmap, DEATH_STAR_X, DEATH_STAR_Y,
                                    gameInfo->playerDir, DEATH_STAR_CENTER, DEATH_STAR_CENTER, DEATH_STAR_SCALE, DEATH_STAR_SCALE);

    // Draw shoots
    for(int i = 0; i < SHOOT_MAX; i++) {
        if(gameInfo->shoots[i].active) {
            int tempx = gameInfo->shoots[i].x + SHOOT_LENGTH * sin(gameInfo->shoots[i].dir * DEGREE_TO_RAD);
            int tempy = gameInfo->shoots[i].y + -SHOOT_LENGTH * cos(gameInfo->shoots[i].dir * DEGREE_TO_RAD);
            pd->graphics->drawLine(gameInfo->shoots[i].x, gameInfo->shoots[i].y, tempx, tempy, 4, kColorWhite);
        }
    }

    // Draw starships
    for(int i = 0; i < STARSHIP_MAX; i++) {
        if(gameInfo->starships[i].active) {
            // Draw starship
            pd->graphics->setDrawMode(kDrawModeFillBlack);
            pd->graphics->drawRotatedBitmap(pd->graphics->getTableBitmap(shipsTiles, (int) gameInfo->starships[i].type),
                                            gameInfo->starships[i].x, gameInfo->starships[i].y, gameInfo->starships[i].dir,
                                            STARSHIP_CENTER, STARSHIP_CENTER, STARSHIP_SCALE, STARSHIP_SCALE);
            pd->graphics->setDrawMode(kDrawModeBlackTransparent);
            pd->graphics->drawRotatedBitmap(pd->graphics->getTableBitmap(shipsTiles, (int) gameInfo->starships[i].type),
                                            gameInfo->starships[i].x, gameInfo->starships[i].y, gameInfo->starships[i].dir,
                                            STARSHIP_CENTER, STARSHIP_CENTER, STARSHIP_SCALE, STARSHIP_SCALE);
        }
    }
}


void drawGameOverScreen(PlaydateAPI* pd, GameInfo* gameInfo, LCDFont* font) {

    // DRAW Score and reset messages
    strcpy(scoreBuffer, "Score : ");
    dss_appendPaddedInt(scoreBuffer, gameInfo->score, 7);

    pd->graphics->clear(kColorBlack);
    pd->graphics->setDrawMode(kDrawModeFillWhite);
    pd->graphics->setFont(font);
    pd->graphics->drawText("Game Over !", strlen("Game Over !"), kASCIIEncoding, 180, 50);
    pd->graphics->drawText(scoreBuffer, strlen(scoreBuffer), kASCIIEncoding, 50, 100);
    pd->graphics->drawText("Press any key to restart", strlen("Press any key to restart"), kASCIIEncoding, 180, 150);


}


void drawCrankOutScreen(PlaydateAPI* pd) {

    pd->graphics->setDrawMode(kDrawModeCopy);
    pd->graphics->drawBitmap(crankBitmap, 0, 0, kBitmapUnflipped);

}
