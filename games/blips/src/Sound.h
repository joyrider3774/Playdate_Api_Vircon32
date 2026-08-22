/* *****************************************************************************
*  games/blips/src/Sound.h                                                    *
*  --------------------------------------------------------------------------- *
*  Port of the original Sound.h. `const char* path` -> `int* path` (strings    *
*  are plain int-arrays project-wide on this dialect, and `const` can't cross  *
*  into this shim's non-const function-pointer types).                       *
***************************************************************************** */

#ifndef SOUND_H
#define SOUND_H

#define musTitle 1

void initSound( void );
void SelectMusic( int musicFile );
void initMusic( void );
void playMenuSound( void );
void playMenuSelectSound( void );
void playErrorSound( void );
void playLevelDoneSound( void );
void playMenuBackSound( void );
void playGameMoveSound( void );
void playGameCollectSound( void );
void playGameExplodeSound( void );
void setMusicOn( int value );
void setSoundOn( int value );
int isMusicOn( void );
int isSoundOn( void );
void stopMusic( void );
void deInitMusic( void );
void deInitSound( void );
SamplePlayer* loadSoundFile( AudioSample* Sample, int* path );

#endif
