/* *****************************************************************************
*  games/sokoban/src/Sound.h                                                  *
*  --------------------------------------------------------------------------- *
*  Port of the original Sound.h - dropped `#include <stdint.h>` and the        *
*  `const char*` -> `int*` param on `loadSoundFile`.                          *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef SOUND_H
    #define SOUND_H

    #define musTitle 1
    #define musGame1 2
    #define musGame2 3
    #define musGame3 4

    #define SFX_SUSTAIN 100

void initSound( void );
void SelectMusic( int musicFile );
void initMusic( void );
void playMenuSound( void );
void playMenuSelectSound( void );
void playErrorSound( void );
void playLevelDoneSound( void );
void playMenuBackSound( void );
void playGameMoveSound( void );
void setMusicOn( int value );
void setSoundOn( int value );
int isMusicOn( void );
int isSoundOn( void );
void stopMusic( void );
void deInitMusic( void );
void deInitSound( void );
SamplePlayer* loadSoundFile( AudioSample* Sample, int* path );

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
