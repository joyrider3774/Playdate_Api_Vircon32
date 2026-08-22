#ifndef SOUND_H
#define SOUND_H

#define musTitle 1

void initSound(void);
void SelectMusic(int musicFile);
void initMusic(void);
void playMenuSound(void);
void playMenuSelectSound(void);
void playLevelDoneSound(void);
void playMenuBackSound(void);
void playJumpSound(void);
void playWalkSound(void);
void playFallSound(void);
void playDropSound(void);
void playPickupSound(void);
void setMusicOn(int value);
void setSoundOn(int value);
int isMusicOn(void);
int isSoundOn(void);
void stopMusic(void);
void deInitMusic(void);
void deInitSound(void);
SamplePlayer* loadSoundFile(int* path);

#endif
