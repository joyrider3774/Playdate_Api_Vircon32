/* *****************************************************************************
*  games/blockdude/src/SaveState.c                                            *
*  --------------------------------------------------------------------------- *
*  Port of the original savestate.c - same encrypt/checksum-verify pattern as  *
*  games/waternet's own savestate.c (same author, same shape - used directly   *
*  as the dialect-proven template: `char[16] header;`, `const int[keySize]     *
*  key = {...}`, one pd->file->read/write+encrypt() call per field). Real      *
*  changes vs. upstream: `skin`/`fontScale`/`editorshowposition`/              *
*  `editorshowgrid` fields dropped (single baked skin, no level editor - see   *
*  README's "Scope" section); `levelLocks` becomes `int[NrOfLevelPacks]`       *
*  instead of a single int, since this port (unlike upstream, where only the   *
*  un-named default pack was ever reachable outside the level editor) makes    *
*  BOTH baked packs directly selectable from the main menu and each needs its  *
*  own unlock progress.                                                       *
***************************************************************************** */

char[16] header;
int check;
int[NrOfLevelPacks] levelLocks;
int musicOn;
int soundOn;
int inverted;
int saveTime;
int valid;

int encrypt(int filepos, int time, void* data, int size, bool returnOriginalPos)
{
	#define keySize 21
	const int[keySize] key = { 0x58, 0x030, 0x49, 0x53, 0x67, 0x68, 0x68, 0x41, 0x4E, 0x36, 0x78, 0x69, 0x75, 0x33, 0x70, 0x58, 0x42, 0x78, 0x76, 0x46, 0x5C };
	for (int i = 0; i < size; i++)
	{
		*((int*)(data)+i) ^= key[(filepos + i + time) % keySize];
	}

	if (returnOriginalPos)
		return filepos;
	else
		return filepos + size;
}

void loadSaveState(void)
{
	SDFile* saveStateFile = pd->file->open("savestate.srm", kFileReadData);
	if (saveStateFile == NULL)
		return;

	int ret = pd->file->read(saveStateFile, &saveTime, sizeof(saveTime));
	if (ret == -1) { valid = 0; return; }
	encrypt(0, 0, &saveTime, sizeof(saveTime), false);

	ret = pd->file->read(saveStateFile, header, sizeof(header));
	if (ret == -1) { valid = 0; return; }
	int pos = encrypt(0, saveTime, header, sizeof(header), false);

	ret = pd->file->read(saveStateFile, &check, sizeof(check));
	if (ret == -1) { valid = 0; return; }
	pos = encrypt(pos, saveTime, &check, sizeof(check), false);

	ret = pd->file->read(saveStateFile, levelLocks, sizeof(levelLocks));
	if (ret == -1) { valid = 0; return; }
	pos = encrypt(pos, saveTime, levelLocks, sizeof(levelLocks), false);

	ret = pd->file->read(saveStateFile, &musicOn, sizeof(musicOn));
	if (ret == -1) { valid = 0; return; }
	pos = encrypt(pos, saveTime, &musicOn, sizeof(musicOn), false);

	ret = pd->file->read(saveStateFile, &soundOn, sizeof(soundOn));
	if (ret == -1) { valid = 0; return; }
	pos = encrypt(pos, saveTime, &soundOn, sizeof(soundOn), false);

	ret = pd->file->read(saveStateFile, &inverted, sizeof(inverted));
	if (ret == -1) { valid = 0; return; }
	pos = encrypt(pos, saveTime, &inverted, sizeof(inverted), false);

	ret = pd->file->close(saveStateFile);
	if (ret == -1) { valid = 0; return; }

	int comparecheck = musicOn + soundOn + inverted;
	for (int i = 0; i < NrOfLevelPacks; i++)
		comparecheck += levelLocks[i];

	if (comparecheck != check)
		valid = 0;
}

void saveSaveState(void)
{
	check = musicOn + soundOn + inverted;
	for (int i = 0; i < NrOfLevelPacks; i++)
		check += levelLocks[i];

	valid = 1;

	SDFile* saveStateFile = pd->file->open("savestate.srm", kFileWrite);
	if (saveStateFile == NULL)
		return;

	saveTime = pd->system->getCurrentTimeMilliseconds();

	encrypt(0, 0, &saveTime, sizeof(saveTime), true);
	int ret = pd->file->write(saveStateFile, &saveTime, sizeof(saveTime));
	encrypt(0, 0, &saveTime, sizeof(saveTime), true);
	if (ret == -1) { pd->file->close(saveStateFile); return; }

	int pos = encrypt(0, saveTime, header, sizeof(header), true);
	ret = pd->file->write(saveStateFile, header, sizeof(header));
	pos = encrypt(0, saveTime, header, sizeof(header), false);
	if (ret == -1) { pd->file->close(saveStateFile); return; }

	pos = encrypt(pos, saveTime, &check, sizeof(check), true);
	ret = pd->file->write(saveStateFile, &check, sizeof(check));
	pos = encrypt(pos, saveTime, &check, sizeof(check), false);
	if (ret == -1) { pd->file->close(saveStateFile); return; }

	pos = encrypt(pos, saveTime, levelLocks, sizeof(levelLocks), true);
	ret = pd->file->write(saveStateFile, levelLocks, sizeof(levelLocks));
	pos = encrypt(pos, saveTime, levelLocks, sizeof(levelLocks), false);
	if (ret == -1) { pd->file->close(saveStateFile); return; }

	pos = encrypt(pos, saveTime, &musicOn, sizeof(musicOn), true);
	ret = pd->file->write(saveStateFile, &musicOn, sizeof(musicOn));
	pos = encrypt(pos, saveTime, &musicOn, sizeof(musicOn), false);
	if (ret == -1) { pd->file->close(saveStateFile); return; }

	pos = encrypt(pos, saveTime, &soundOn, sizeof(soundOn), true);
	ret = pd->file->write(saveStateFile, &soundOn, sizeof(soundOn));
	pos = encrypt(pos, saveTime, &soundOn, sizeof(soundOn), false);
	if (ret == -1) { pd->file->close(saveStateFile); return; }

	pos = encrypt(pos, saveTime, &inverted, sizeof(inverted), true);
	ret = pd->file->write(saveStateFile, &inverted, sizeof(inverted));
	pos = encrypt(pos, saveTime, &inverted, sizeof(inverted), false);
	if (ret == -1) { pd->file->close(saveStateFile); return; }

	pd->file->flush(saveStateFile);
	pd->file->close(saveStateFile);
}

void validateSaveState(void)
{
	if ((strcmp(header, "Blockdude_001") != 0) || !valid)
	{
		valid = 0;
		strcpy(header, "Blockdude_001");
	}

	if ((soundOn > 1) || (soundOn < 0) || !valid)
	{
		valid = 0;
		soundOn = 1;
	}

	if ((musicOn > 1) || (musicOn < 0) || !valid)
	{
		valid = 0;
		musicOn = 1;
	}

	if ((inverted > 1) || (inverted < 0) || !valid)
	{
		valid = 0;
		inverted = 0;
	}

	for (int i = 0; i < NrOfLevelPacks; i++)
	{
		if ((levelLocks[i] < 1) || (levelLocks[i] > MaxLevels[i]) || !valid)
		{
			levelLocks[i] = 1;
			if (valid)
				valid = 0;
		}
	}

	if (!valid)
	{
		saveSaveState();
	}
}

void initSaveState(void)
{
	valid = 1;
	loadSaveState();
	validateSaveState();
}

void setInvertedSaveState(int value)
{
	inverted = value;
	saveSaveState();
}

int isInvertedSaveState(void)
{
	return inverted;
}

void setMusicOnSaveState(int value)
{
	musicOn = value;
	saveSaveState();
}

int isMusicOnSaveState(void)
{
	return musicOn;
}

void setSoundOnSaveState(int value)
{
	soundOn = value;
	saveSaveState();
}

int isSoundOnSaveState(void)
{
	return soundOn;
}

void unlockLevel(int aLevel)
{
	if ((aLevel > levelLocks[CurrentLevelPackIndex]) && (aLevel <= MaxLevels[CurrentLevelPackIndex]))
	{
		levelLocks[CurrentLevelPackIndex] = aLevel;
		saveSaveState();
	}
}

int levelUnlocked(int aLevel)
{
	return (levelLocks[CurrentLevelPackIndex] >= aLevel);
}

int lastUnlockedLevel(void)
{
	return levelLocks[CurrentLevelPackIndex];
}
