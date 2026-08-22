/* *****************************************************************************
*  games/rubido/src/sound.c                                                   *
*  --------------------------------------------------------------------------- *
*  Port of the original sound.c. Dropped `#include <stdint.h>` (unused).      *
*  `const char*` -> `int*`. Dropped every float-literal `f` suffix (`0.7f` -> *
*  `0.7`, `1.0f` -> `1.0`, `0.55f` -> `0.55`) - no float-literal suffixes on   *
*  this platform.                                                             *
*                                                                              *
*  `loadSoundFile`'s `Sample` parameter is reassigned locally                 *
*  (`Sample = NULL;` / `Sample = pd->sound->sample->load(path);`) but never   *
*  actually propagates back to the caller - upstream passes its own global   *
*  `AudioSample*` variables (`SelectSound`/`GoodSound`/etc.) by VALUE here,   *
*  so those globals never actually get set to the loaded sample. This is a   *
*  real, pre-existing upstream bug (ported faithfully, not fixed - see       *
*  games/rubido/README.md for the reasoning): its only consequence is that   *
*  `deInitSound()`'s `FreeSample()` calls free the wrong (always-NULL, so a  *
*  guarded no-op) pointer instead of the real loaded sample on shutdown -     *
*  gameplay itself is entirely unaffected, since the SamplePlayer returned   *
*  by this function already has the correct sample attached internally via   *
*  `setSample()` before it's ever returned.                                  *
***************************************************************************** */

int prev_music = -1, music_on = 0, sound_on = 0, force = 0;

FilePlayer* musicPlayer;

SamplePlayer* SelectSoundPlayer;
SamplePlayer* GoodSoundPlayer;
SamplePlayer* WrongSoundPlayer;
SamplePlayer* StartSoundPlayer;
SamplePlayer* WinnerSoundPlayer;
SamplePlayer* LoserSoundPlayer;

AudioSample* SelectSound;
AudioSample* GoodSound;
AudioSample* WrongSound;
AudioSample* StartSound;
AudioSample* WinnerSound;
AudioSample* LoserSound;

void stopMusic( void )
{
    if (pd->sound->fileplayer->isPlaying(musicPlayer))
    {
        pd->sound->fileplayer->stop(musicPlayer);
    }
}

void setMusicOn( int value )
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

void setSoundOn( int value )
{
    sound_on = value;
}

int isMusicOn( void )
{
    return music_on;
}

int isSoundOn( void )
{
    return sound_on;
}

SamplePlayer* loadSoundFile( AudioSample* Sample, int* path )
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

void FreeSample( AudioSample* Sample )
{
    if (Sample)
    {
        pd->sound->sample->freeSample(Sample);
    }
    Sample = NULL;
}

void FreeSoundPlayer( SamplePlayer* SoundPlayer )
{
    if (SoundPlayer)
    {
        pd->sound->sampleplayer->freePlayer(SoundPlayer);
    }
    SoundPlayer = NULL;
}

void initSound( void )
{
    SelectSoundPlayer = loadSoundFile(SelectSound, "sounds/select");
    GoodSoundPlayer = loadSoundFile(GoodSound, "sounds/good");
    WrongSoundPlayer = loadSoundFile(WrongSound, "sounds/wrong");
    StartSoundPlayer = loadSoundFile(StartSound, "sounds/start");
    WinnerSoundPlayer = loadSoundFile(WinnerSound, "sounds/winner");
    LoserSoundPlayer = loadSoundFile(LoserSound, "sounds/loser");
}

void deInitSound( void )
{
    FreeSample(SelectSound);
    FreeSample(GoodSound);
    FreeSample(WrongSound);
    FreeSample(StartSound);
    FreeSample(WinnerSound);
    FreeSample(LoserSound);


    FreeSoundPlayer(SelectSoundPlayer);
    FreeSoundPlayer(GoodSoundPlayer);
    FreeSoundPlayer(WrongSoundPlayer);
    FreeSoundPlayer(StartSoundPlayer);
    FreeSoundPlayer(WinnerSoundPlayer);
    FreeSoundPlayer(LoserSoundPlayer);
}

void playMusicFile( int* path, int repeat )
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

void SelectMusic( int musicFile )
{
    if (((prev_music != musicFile) || force) && music_on)
    {
        force = 0;
        prev_music = musicFile;
        switch (musicFile)
        {
            case musTitle:
                playMusicFile("music/rubido", 0);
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


void initMusic( void )
{
    prev_music = -1;
    musicPlayer = pd->sound->fileplayer->newPlayer();
    pd->sound->fileplayer->setStopOnUnderrun(musicPlayer, 0);
    pd->sound->fileplayer->setVolume(musicPlayer, 0.55, 0.55);
    pd->sound->fileplayer->setRate(musicPlayer, 1.0);
}

void deInitMusic( void )
{
    if (pd->sound->fileplayer->isPlaying(musicPlayer))
    {
        pd->sound->fileplayer->stop(musicPlayer);
    }

    pd->sound->fileplayer->freePlayer(musicPlayer);
    musicPlayer = NULL;
}

void stopSound( SamplePlayer* soundPlayer )
{
    if (pd->sound->sampleplayer->isPlaying(soundPlayer))
    {
        pd->sound->sampleplayer->stop(soundPlayer);
    }
}

void playSound( SamplePlayer* soundPlayer, int repeats )
{
    if (!sound_on)
    {
        return;
    }

    if (pd->sound->sampleplayer->isPlaying(soundPlayer))
    {
        pd->sound->sampleplayer->stop(soundPlayer);
    }
    pd->sound->sampleplayer->play(soundPlayer, repeats, 1.0);
}


void playSelectSound( void )
{
    playSound(SelectSoundPlayer, 1);
}

void playGoodSound( void )
{
    playSound(GoodSoundPlayer, 1);
}

void playWrongSound( void )
{
    playSound(WrongSoundPlayer, 1);
}

void playStartSound( void )
{
    playSound(StartSoundPlayer, 1);
}

void playWinnerSound( void )
{
    playSound(WinnerSoundPlayer, 1);
}

void playLoserSound( void )
{
    playSound(LoserSoundPlayer, 1);
}
