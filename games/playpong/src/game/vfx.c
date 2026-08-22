/* *****************************************************************************
*  games/playpong/src/game/vfx.c                                              *
*  --------------------------------------------------------------------------- *
*  Port of the original vfx.c (fade-in/fade-out via a growing/shrinking       *
*  black-square grid, and a plain "clear to black"). Dialect changes:         *
*   - `static` dropped from `FADE_BLOCK_SIZE`/`FADE_SPEED`/`fade_level` - all *
*     already unique project-wide (this is the only module using these       *
*     names), so no renaming was needed, unlike every other module's own     *
*     private functions/vars.                                               *
*   - `int32_t` -> `int` throughout.                                         *
*   - Dropped the commented-out dead `drawLine`-based fade sweep (upstream's  *
*     own abandoned first attempt, already commented out there too) - kept   *
*     as a comment purely for parity with upstream would add nothing; the    *
*     live `fillRect`-based implementation right below it is unchanged.      *
***************************************************************************** */

// SDK
#include "pd_api.h"
// Ngine
#include "../ngine/ngine.h"
// Project
#include "vfx.h"

// Configuration constants
int FADE_BLOCK_SIZE = 20;
int FADE_SPEED = 2;

// Control variables
int fade_level;

// Prepares the fade-in effect
void Vfx_FadeInSetup(void)
{
    fade_level = FADE_BLOCK_SIZE;
    Vfx_Cls();
}

// Runs the fade-in effect
bool Vfx_FadeInRun(void)
{
    bool active = true;

    fade_level -= FADE_SPEED;
    if (fade_level <= 0) {
        fade_level = 0;
        active = false;
    }

    float v = (1.0 - ((float)fade_level / (float)FADE_BLOCK_SIZE));
    NGN_Sound_BgmSetVolume(v);

    return active;
}

// Prepares the fade-out effect
void Vfx_FadeOutSetup(void)
{
    fade_level = 0;
}

// Runs the fade-out effect
bool Vfx_FadeOutRun(void)
{
    bool active = true;

    fade_level += FADE_SPEED;
    if (fade_level >= FADE_BLOCK_SIZE) {
        fade_level = FADE_BLOCK_SIZE;
        active = false;
    }

    float v = (1.0 - ((float)fade_level / (float)FADE_BLOCK_SIZE));
    NGN_Sound_BgmSetVolume(v);

    return active;
}

// Renders the fade effect
void Vfx_FadeRender(void)
{
    if (fade_level <= 0) return;

    int px = 0, py = 0;
    int offset = (FADE_BLOCK_SIZE / 2);
    for (int y = 0; y < SCR_HEIGHT; y += FADE_BLOCK_SIZE) {
        py = (y + offset - (fade_level / 2));
        for (int x = 0; x < SCR_WIDTH; x += FADE_BLOCK_SIZE) {
            px = (x + offset - (fade_level / 2));
            playdate->graphics->fillRect(px, py, fade_level, fade_level, kColorBlack);
        }
    }
}

// Clears the screen (paints it black)
void Vfx_Cls(void)
{
    playdate->graphics->fillRect(0, 0, SCR_WIDTH, SCR_HEIGHT, kColorBlack);
}
