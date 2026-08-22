/* *****************************************************************************
*  games/sokoban/src/Sound.c                                                  *
*  --------------------------------------------------------------------------- *
*  Port of the original Sound.c - dropped `#include <stdint.h>`, split every   *
*  POINTER multi-declarator (`SamplePlayer* a, *b;`/`AudioSample *a, *b;`)     *
*  into one `Type* name;` line each (confirmed since rubido this dialect       *
*  rejects a pointer multi-declarator outright), dropped every float-literal   *
*  `f` suffix (`0.7f` -> `0.7`), `const char*` -> `int*`.                     *
*                                                                              *
*  Known, documented (not fixed) upstream bug, ported faithfully - same class  *
*  as games/rubido's own `loadSoundFile`: it reassigns its `Sample`            *
*  PARAMETER, which (passed by value) never propagates back to the caller's    *
*  own `AudioSample*` globals - harmless (the returned `SamplePlayer` already  *
*  has the sample attached via `setSample()`), only means `deInitSound()`'s    *
*  `FreeSample()` calls always operate on an always-NULL pointer (a guarded    *
*  no-op) instead of the real sample.                                        *
***************************************************************************** */

int prev_music = -1, music_on = 0, sound_on = 0, force = 0;

FilePlayer* musicPlayer;

SamplePlayer* levelDoneSoundPlayer;
SamplePlayer* errorSoundPlayer;
SamplePlayer* menuSoundPlayer;
SamplePlayer* menuSelectSoundPlayer;
SamplePlayer* menuBackSoundPlayer;
SamplePlayer* gameMoveSoundPlayer;

AudioSample* levelDoneSound;
AudioSample* errorSound;
AudioSample* menuSound;
AudioSample* menuSelectSound;
AudioSample* menuBackSound;
AudioSample* gameMoveSound;


void stopMusic(void)
{
    if (pd->sound->fileplayer->isPlaying(musicPlayer))
    {
        pd->sound->fileplayer->stop(musicPlayer);
    }
}

void setMusicOn(int value)
{
    music_on = value;
    if(music_on)
    {
        if (prev_music != -1)
        {
            force = 1;
            SelectMusic(prev_music);
        }
        else if (GameState == GSTitleScreen)
        {
            force = 1;
            SelectMusic(musTitle);
        }
    }
    else
    {
        stopMusic();
    }
}

void setSoundOn(int value)
{
    sound_on = value;
}

int isMusicOn(void)
{
    return music_on;
}

int isSoundOn(void)
{
    return sound_on;
}

SamplePlayer* loadSoundFile(AudioSample* Sample, int* path)
{
    Sample = NULL;
    SamplePlayer* soundPlayer = pd->sound->sampleplayer->newPlayer();
    if (soundPlayer)
    {
        Sample = pd->sound->sample->load(path);
        if (Sample)
        {
            pd->sound->sampleplayer->setSample(soundPlayer, Sample);
            pd->sound->sampleplayer->setVolume(soundPlayer, 0.7, 0.7);
            pd->sound->sampleplayer->setRate(soundPlayer, 1.0);
        }
    }
    return soundPlayer;
}

void FreeSample(AudioSample* Sample)
{
    if (Sample)
    {
        pd->sound->sample->freeSample(Sample);
    }
    Sample = NULL;
}

void FreeSoundPlayer(SamplePlayer* SoundPlayer)
{
    if (SoundPlayer)
    {
        pd->sound->sampleplayer->freePlayer(SoundPlayer);
    }
    SoundPlayer = NULL;
}

void initSound(void)
{
    levelDoneSoundPlayer = loadSoundFile(levelDoneSound, "sound/stageend");
    errorSoundPlayer = loadSoundFile(errorSound, "sound/error");
    menuSelectSoundPlayer = loadSoundFile(menuSelectSound, "sound/select");
    menuSoundPlayer = loadSoundFile(menuSound, "sound/menu");
    menuBackSoundPlayer = loadSoundFile(menuBackSound, "sound/back");
    gameMoveSoundPlayer = loadSoundFile(gameMoveSound, "sound/move");
}

void deInitSound(void)
{
    FreeSample(levelDoneSound);
    FreeSample(errorSound);
    FreeSample(menuSelectSound);
    FreeSample(menuSound);
    FreeSample(menuBackSound);
    FreeSample(gameMoveSound);

    FreeSoundPlayer(levelDoneSoundPlayer);
    FreeSoundPlayer(errorSoundPlayer);
    FreeSoundPlayer(menuSelectSoundPlayer);
    FreeSoundPlayer(menuSoundPlayer);
    FreeSoundPlayer(gameMoveSoundPlayer);
    FreeSoundPlayer(menuBackSoundPlayer);
}

void playMusicFile(int* path, int repeat)
{
    if(pd->sound->fileplayer->isPlaying(musicPlayer))
    {
        pd->sound->fileplayer->stop(musicPlayer);
    }

    if (pd->sound->fileplayer->loadIntoPlayer(musicPlayer, path))
    {
        pd->sound->fileplayer->play(musicPlayer, repeat);
    }
}

void SelectMusic(int musicFile)
{
    if (((prev_music != musicFile) || force) && music_on)
    {
        force = 0;
        prev_music = musicFile;
        switch (musicFile)
        {
            case musTitle:
                playMusicFile("music/title", 0);
                break;
            case musGame1:
                playMusicFile("music/041415calmbgm", 0);
                break;
            case musGame2:
                playMusicFile("music/periwinkle", 0);
                break;
            case musGame3:
                playMusicFile("music/Puzzle_Game_3", 0);
                break;
        }
    }
    else
    {
        //still need to remember last music we tried to play in case music was off & we reenable
        if (!music_on)
        {
            prev_music = musicFile;
        }
    }
}


void initMusic(void)
{
    prev_music = -1;
    musicPlayer = pd->sound->fileplayer->newPlayer();
    pd->sound->fileplayer->setStopOnUnderrun(musicPlayer, 0);
    pd->sound->fileplayer->setVolume(musicPlayer, 0.55, 0.55);
    pd->sound->fileplayer->setRate(musicPlayer, 1.0);
}

void deInitMusic(void)
{
    if (pd->sound->fileplayer->isPlaying(musicPlayer))
    {
        pd->sound->fileplayer->stop(musicPlayer);
    }

    pd->sound->fileplayer->freePlayer(musicPlayer);
    musicPlayer = NULL;
}

void playSound(SamplePlayer* soundPlayer)
{
    if (!sound_on)
    {
        return;
    }

    if (pd->sound->sampleplayer->isPlaying(soundPlayer))
    {
        pd->sound->sampleplayer->stop(soundPlayer);
    }
    pd->sound->sampleplayer->play(soundPlayer, 1, 1.0);
}

void playGameMoveSound(void)
{
    playSound(gameMoveSoundPlayer);
}

void playLevelDoneSound(void)
{
    playSound(levelDoneSoundPlayer);
}

void playErrorSound(void)
{
    playSound(errorSoundPlayer);
}

void playMenuSelectSound(void)
{
    playSound(menuSelectSoundPlayer);
}

void playMenuBackSound(void)
{
    playSound(menuBackSoundPlayer);
}

void playMenuSound(void)
{
    playSound(menuSoundPlayer);
}
