/* *****************************************************************************
*  games/formula1/src/sound.c                                                 *
*  --------------------------------------------------------------------------- *
*  Port of the original sound.c. `#include <stdint.h>`/`<string.h>` dropped   *
*  (neither used here beyond what pd_api.h/commonvars.h already bring in;     *
*  angle-bracket includes don't exist on this platform). `const char* path`   *
*  -> `int* path` (see sound.h). Float literal `f` suffixes (`0.7f`, `1.0f`)  *
*  dropped - not a valid literal suffix here, plain `0.7`/`1.0` are already   *
*  `float` by context. Everything else - the FilePlayer load/play/stop       *
*  calls themselves - is unchanged: `pd->sound->fileplayer` is a real,       *
*  working subsystem on this shim (shim/pd_impl_sound.h).                    *
***************************************************************************** */
#include "pd_api.h"
#include "commonvars.h"
#include "sound.h"

int sound_on = 0;

FilePlayer* tickSound;
FilePlayer* crashSound;

void setSoundOn(int value)
{
    sound_on = value;
}


int isSoundOn(void)
{
    return sound_on;
}

FilePlayer* loadSoundFile(int* path)
{
    FilePlayer* soundPlayer = pd->sound->fileplayer->newPlayer();
    pd->sound->fileplayer->setStopOnUnderrun(soundPlayer, 1);
    pd->sound->fileplayer->setVolume(soundPlayer, 0.7, 0.7);
    pd->sound->fileplayer->setRate(soundPlayer, 1.0);
    pd->sound->fileplayer->loadIntoPlayer(soundPlayer, path);
    return soundPlayer;
}

void initSound(void)
{
    tickSound = loadSoundFile("sound/tick");
    crashSound = loadSoundFile("sound/crash");
}

void deinitSound(void)
{
	pd->sound->fileplayer->freePlayer(tickSound);
	pd->sound->fileplayer->freePlayer(crashSound);
}

void playSound(FilePlayer* soundPlayer)
{
    if (pd->sound->fileplayer->isPlaying(soundPlayer))
    {
        pd->sound->fileplayer->stop(soundPlayer);
    }
    pd->sound->fileplayer->play(soundPlayer, 1);
}

void playTickSound(void)
{
    if(!sound_on)
    {
        return;
    }
    playSound(tickSound);
}

void playCrashSound(void)
{
    if(!sound_on)
    {
        return;
    }
    playSound(crashSound);
}
