/* *****************************************************************************
*  games/blockdude/src/Sound.c                                                *
*  --------------------------------------------------------------------------- *
*  Port of the original sound.c. `playErrorSound`/the "error" sound effect are  *
*  dropped - defined upstream but never actually called anywhere (grepped),   *
*  so not baked as a ROM asset. `loadSoundFile` drops its unused              *
*  `AudioSample* Sample` out-parameter - in the ORIGINAL C code this was       *
*  passed BY VALUE and reassigned only inside the function, so the caller's    *
*  own `AudioSample*` global was never actually written through it (a latent, *
*  harmless upstream no-op, not something this port introduced) - simplified  *
*  to just discard the loaded AudioSample* after handing it to the            *
*  SamplePlayer, which is all the original ever effectively did anyway.       *
***************************************************************************** */

int prev_music = -1, music_on = 0, sound_on = 0, force = 0;

FilePlayer* musicPlayer;

SamplePlayer* levelDoneSoundPlayer;
SamplePlayer* menuSoundPlayer;
SamplePlayer* menuSelectSoundPlayer;
SamplePlayer* menuBackSoundPlayer;
SamplePlayer* pickupSoundPlayer;
SamplePlayer* dropSoundPlayer;
SamplePlayer* jumpSoundPlayer;
SamplePlayer* walkSoundPlayer;
SamplePlayer* fallSoundPlayer;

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
	if (music_on)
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

SamplePlayer* loadSoundFile(int* path)
{
	SamplePlayer* soundPlayer = pd->sound->sampleplayer->newPlayer();
	if (soundPlayer)
	{
		AudioSample* Sample = pd->sound->sample->load(path);
		if (Sample)
		{
			pd->sound->sampleplayer->setSample(soundPlayer, Sample);
			pd->sound->sampleplayer->setVolume(soundPlayer, 0.7, 0.7);
			pd->sound->sampleplayer->setRate(soundPlayer, 1.0);
		}
	}
	return soundPlayer;
}

void FreeSoundPlayer(SamplePlayer* SoundPlayer)
{
	if (SoundPlayer)
	{
		pd->sound->sampleplayer->freePlayer(SoundPlayer);
	}
}

void initSound(void)
{
	levelDoneSoundPlayer = loadSoundFile("sound/stageend");
	menuSelectSoundPlayer = loadSoundFile("sound/select");
	menuSoundPlayer = loadSoundFile("sound/menu");
	menuBackSoundPlayer = loadSoundFile("sound/back");
	pickupSoundPlayer = loadSoundFile("sound/pickup");
	dropSoundPlayer = loadSoundFile("sound/drop");
	jumpSoundPlayer = loadSoundFile("sound/jump");
	walkSoundPlayer = loadSoundFile("sound/walk");
	fallSoundPlayer = loadSoundFile("sound/fall");
}

void deInitSound(void)
{
	FreeSoundPlayer(levelDoneSoundPlayer);
	FreeSoundPlayer(menuSelectSoundPlayer);
	FreeSoundPlayer(menuSoundPlayer);
	FreeSoundPlayer(pickupSoundPlayer);
	FreeSoundPlayer(dropSoundPlayer);
	FreeSoundPlayer(jumpSoundPlayer);
	FreeSoundPlayer(walkSoundPlayer);
	FreeSoundPlayer(fallSoundPlayer);
	FreeSoundPlayer(menuBackSoundPlayer);
}

void playMusicFile(int* path, int repeat)
{
	if (pd->sound->fileplayer->isPlaying(musicPlayer))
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
		}
	}
	else
	{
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

void playJumpSound(void)
{
	playSound(jumpSoundPlayer);
}

void playFallSound(void)
{
	playSound(fallSoundPlayer);
}

void playLevelDoneSound(void)
{
	playSound(levelDoneSoundPlayer);
}

void playWalkSound(void)
{
	playSound(walkSoundPlayer);
}

void playMenuSelectSound(void)
{
	playSound(menuSelectSoundPlayer);
}

void playMenuBackSound(void)
{
	playSound(menuBackSoundPlayer);
}

void playPickupSound(void)
{
	playSound(pickupSoundPlayer);
}

void playDropSound(void)
{
	if (!pd->sound->sampleplayer->isPlaying(dropSoundPlayer))
		playSound(dropSoundPlayer);
}

void playMenuSound(void)
{
	playSound(menuSoundPlayer);
}
