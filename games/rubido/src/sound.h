/* *****************************************************************************
*  games/rubido/src/sound.h                                                   *
*  --------------------------------------------------------------------------- *
*  Port of the original sound.h - dropped `#include <stdint.h>` (unused),     *
*  `const char*` -> `int*`.                                                   *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef SOUND_H
    #define SOUND_H

    #define musTitle 1

    #define SFX_SUSTAIN 100

void initSound( void );
void SelectMusic( int musicFile );
void initMusic( void );
void playLoserSound( void );
void playWinnerSound( void );
void playStartSound( void );
void playWrongSound( void );
void playGoodSound( void );
void playSelectSound( void );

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
