#ifndef SAVESTATE_H
#define SAVESTATE_H

void initSaveState(void);

int lastUnlockedLevel(void);
int levelUnlocked(int aLevel);
int isMusicOnSaveState(void);
int isSoundOnSaveState(void);
int isInvertedSaveState(void);
void unlockLevel(int aLevel);
void setMusicOnSaveState(int value);
void setSoundOnSaveState(int value);
void setInvertedSaveState(int value);

#endif
