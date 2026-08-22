/* *****************************************************************************
*  games/playpong/src/ngine/ngn_sound.c                                       *
*  --------------------------------------------------------------------------- *
*  Port of the original ngn_sound.c. Dialect changes:                         *
*   - `static` dropped from every global/helper (`bgm`, `bgm_volume`,         *
*     `bgm_panning`, `BgmApplyLevel`) - none collide with anything else in    *
*     this port.                                                             *
*   - `const char* path` -> `int* path`, `uint32_t loops` -> `int loops`.     *
*   - `playdate->system->logToConsole("...%s.", path)` (variadic, doesn't     *
*     exist here) -> manual `strcpy`/`strcat` concatenation.                 *
*   - `fabsf` -> `fabs` (no `f`-suffixed math functions on this platform).    *
***************************************************************************** */

// Ngine
#include "ngn_sound.h"

// Music stream
FilePlayer* bgm;
float bgm_volume;
float bgm_panning;
void BgmApplyLevel(void);

// Starts the sound subsystem
void NGN_Sound_Init(void)
{
    bgm = NULL;
    bgm_volume = 1.0;
    bgm_panning = 0.0;
}

// Opens a music stream in the player
bool NGN_Sound_BgmOpen(int* path)
{
    NGN_Sound_BgmClose();

    bgm = playdate->sound->fileplayer->newPlayer();
    if (!bgm) {
        playdate->system->logToConsole("[NGN_Sound] Error creating music player.");
        return false;
    }

    if (!playdate->sound->fileplayer->loadIntoPlayer(bgm, path)) {
        int[256] msg;
        strcpy(msg, "[NGN_Sound] Error opening music stream at path: ");
        strcat(msg, path);
        strcat(msg, ".");
        playdate->system->logToConsole(msg);
        playdate->sound->fileplayer->freePlayer(bgm);
        bgm = NULL;
        return false;
    }

    bgm_volume = 1.0;
    bgm_panning = 0.0;

    return true;
}

// Closes the music stream
void NGN_Sound_BgmClose(void)
{
    if (!bgm) return;

    playdate->sound->fileplayer->stop(bgm);
    playdate->sound->fileplayer->freePlayer(bgm);
    bgm = NULL;
}

// Starts playing the music stream
void NGN_Sound_BgmPlay(int loops)
{
    if (!bgm) return;

    playdate->sound->fileplayer->play(bgm, loops);
}

// Stops the music stream
void NGN_Sound_BgmStop(void)
{
    if (!bgm) return;

    playdate->sound->fileplayer->stop(bgm);
}

// Pauses the music stream
void NGN_Sound_BgmPause(void)
{
    if (!bgm) return;

    playdate->sound->fileplayer->pause(bgm);
}

// Sets the music volume
void NGN_Sound_BgmSetVolume(float v)
{
    bgm_volume = v;
    if (bgm_volume < 0.0) bgm_volume = 0.0;
    if (bgm_volume > 1.0) bgm_volume = 1.0;

    BgmApplyLevel();
}

// Returns the music volume
float NGN_Sound_BgmGetVolume(void)
{
    return bgm_volume;
}

// Sets the music panning
void NGN_Sound_BgmSetPanning(float p)
{
    bgm_panning = p;
    if (bgm_panning < -1.0) bgm_panning = -1.0;
    if (bgm_panning > 1.0) bgm_panning = 1.0;

    BgmApplyLevel();
}

// Returns the music panning
float NGN_Sound_BgmGetPanning(void)
{
    return bgm_panning;
}

// Applies the volume and panning to the music
void BgmApplyLevel(void)
{
    if (!bgm) return;

    float right = fabs(1.0 + bgm_panning);
    if (right > 1.0) right = 1.0;

    float left = fabs(1.0 - bgm_panning);
    if (left > 1.0) left = 1.0;

    float r_level = (bgm_volume * right);
    float l_level = (bgm_volume * left);

    playdate->sound->fileplayer->setVolume(bgm, l_level, r_level);
}

// Frees a sample player
void NGN_Sound_FreeSfx(SamplePlayer* sample_player)
{
    if (!sample_player) return;

    playdate->sound->sampleplayer->stop(sample_player);
    playdate->sound->sampleplayer->freePlayer(sample_player);
    sample_player = NULL;
}

// Frees a loaded sample
void NGN_Sound_FreeSample(AudioSample* sample)
{
    if (!sample) return;

    playdate->sound->sample->freeSample(sample);
    sample = NULL;
}
