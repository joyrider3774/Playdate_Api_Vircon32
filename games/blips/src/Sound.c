/* *****************************************************************************
*  games/blips/src/Sound.c                                                    *
*  --------------------------------------------------------------------------- *
*  Port of the original Sound.c. `0.7f`/`0.55f`/`1.0f` -> `0.7`/`0.55`/`1.0`   *
*  (no `f`-suffixed float literals on this dialect - every float is already    *
*  single precision, the suffix is simply rejected). `const char* path` ->     *
*  `int* path` throughout, matching Sound.h.                                  *
***************************************************************************** */

int prev_music = -1, music_on = 0, sound_on = 0, force = 0;

FilePlayer* musicPlayer;

SamplePlayer* levelDoneSoundPlayer;
SamplePlayer* errorSoundPlayer;
SamplePlayer* menuSoundPlayer;
SamplePlayer* menuSelectSoundPlayer;
SamplePlayer* menuBackSoundPlayer;
SamplePlayer* gameMoveSoundPlayer;
SamplePlayer* gameCollectSoundPlayer;
SamplePlayer* gameExplodeSoundPlayer;

AudioSample* levelDoneSound;
AudioSample* errorSound;
AudioSample* menuSound;
AudioSample* menuSelectSound;
AudioSample* menuBackSound;
AudioSample* gameMoveSound;
AudioSample* gameCollectSound;
AudioSample* gameExplodeSound;


void stopMusic( void )
{
    if (pd->sound->fileplayer->isPlaying( musicPlayer ))
        pd->sound->fileplayer->stop( musicPlayer );
}

void setMusicOn( int value )
{
    music_on = value;
    if (music_on)
    {
        if (prev_music != -1)
        {
            force = 1;
            SelectMusic( prev_music );
        }
        else if (GameState == GSTitleScreen)
        {
            force = 1;
            SelectMusic( musTitle );
        }
    }
    else
        stopMusic();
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
        Sample = pd->sound->sample->load( path );
        if (Sample)
        {
            pd->sound->sampleplayer->setSample( soundPlayer, Sample );
            pd->sound->sampleplayer->setVolume( soundPlayer, 0.7, 0.7 );
            pd->sound->sampleplayer->setRate( soundPlayer, 1.0 );
        }
    }
    return soundPlayer;
}

void FreeSample( AudioSample* Sample )
{
    if (Sample)
        pd->sound->sample->freeSample( Sample );
    Sample = NULL;
}

void FreeSoundPlayer( SamplePlayer* SoundPlayer )
{
    if (SoundPlayer)
        pd->sound->sampleplayer->freePlayer( SoundPlayer );
    SoundPlayer = NULL;
}

void initSound( void )
{
    levelDoneSoundPlayer = loadSoundFile( levelDoneSound, "sound/stageend" );
    errorSoundPlayer = loadSoundFile( errorSound, "sound/error" );
    menuSelectSoundPlayer = loadSoundFile( menuSelectSound, "sound/select" );
    menuSoundPlayer = loadSoundFile( menuSound, "sound/menu" );
    menuBackSoundPlayer = loadSoundFile( menuBackSound, "sound/back" );
    gameMoveSoundPlayer = loadSoundFile( gameMoveSound, "sound/move" );
    gameExplodeSoundPlayer = loadSoundFile( gameExplodeSound, "sound/explode" );
    gameCollectSoundPlayer = loadSoundFile( gameCollectSound, "sound/collect" );
}

void deInitSound( void )
{
    FreeSample( levelDoneSound );
    FreeSample( errorSound );
    FreeSample( menuSelectSound );
    FreeSample( menuSound );
    FreeSample( menuBackSound );
    FreeSample( gameMoveSound );
    FreeSample( gameExplodeSound );
    FreeSample( gameCollectSound );

    FreeSoundPlayer( levelDoneSoundPlayer );
    FreeSoundPlayer( errorSoundPlayer );
    FreeSoundPlayer( menuSelectSoundPlayer );
    FreeSoundPlayer( menuSoundPlayer );
    FreeSoundPlayer( gameMoveSoundPlayer );
    FreeSoundPlayer( menuBackSoundPlayer );
    FreeSoundPlayer( gameExplodeSoundPlayer );
    FreeSoundPlayer( gameCollectSoundPlayer );
}

void playMusicFile( int* path, int repeat )
{
    if (pd->sound->fileplayer->isPlaying( musicPlayer ))
        pd->sound->fileplayer->stop( musicPlayer );

    if (pd->sound->fileplayer->loadIntoPlayer( musicPlayer, path ))
        pd->sound->fileplayer->play( musicPlayer, repeat );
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
                playMusicFile( "music/title", 0 );
                break;
        }
    }
    else
    {
        if (!music_on)
            prev_music = musicFile;
    }
}


void initMusic( void )
{
    prev_music = -1;
    musicPlayer = pd->sound->fileplayer->newPlayer();
    pd->sound->fileplayer->setStopOnUnderrun( musicPlayer, 0 );
    pd->sound->fileplayer->setVolume( musicPlayer, 0.55, 0.55 );
    pd->sound->fileplayer->setRate( musicPlayer, 1.0 );
}

void deInitMusic( void )
{
    if (pd->sound->fileplayer->isPlaying( musicPlayer ))
        pd->sound->fileplayer->stop( musicPlayer );

    pd->sound->fileplayer->freePlayer( musicPlayer );
    musicPlayer = NULL;
}

void playSound( SamplePlayer* soundPlayer )
{
    if (!sound_on)
        return;

    if (pd->sound->sampleplayer->isPlaying( soundPlayer ))
        pd->sound->sampleplayer->stop( soundPlayer );
    pd->sound->sampleplayer->play( soundPlayer, 1, 1.0 );
}

void playGameExplodeSound( void )
{
    playSound( gameExplodeSoundPlayer );
}

void playGameCollectSound( void )
{
    playSound( gameCollectSoundPlayer );
}

void playGameMoveSound( void )
{
    playSound( gameMoveSoundPlayer );
}

void playLevelDoneSound( void )
{
    playSound( levelDoneSoundPlayer );
}

void playErrorSound( void )
{
    playSound( errorSoundPlayer );
}

void playMenuSelectSound( void )
{
    playSound( menuSelectSoundPlayer );
}

void playMenuBackSound( void )
{
    playSound( menuBackSoundPlayer );
}

void playMenuSound( void )
{
    playSound( menuSoundPlayer );
}
