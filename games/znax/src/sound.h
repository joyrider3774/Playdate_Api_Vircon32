/* *****************************************************************************
*  games/znax/src/sound.h                                                     *
*  --------------------------------------------------------------------------- *
*  Port of the original sound.h - dropped `#include <stdint.h>`, `uint8_t` -> *
*  `int` throughout (no fixed-width integer types on this platform).          *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef SOUND_H
    #define SOUND_H

    #define musNone 0
    #define musTitle 1

void playSelectSound( void );
void playErrorSound( void );
void playMenuSelectSound( void );
void playMenuBackSound( void );
void playMenuAcknowlege( void );
void playThreeSound( void );
void playTwoSound( void );
void playOneSound( void );
void playDeleteSound( void );
void playFiveMinuteSound( void );
void playOnMinuteSound( void );
void playReadyGoSound( void );
void playWelcomeSound( void );
void playTimeOverSound( void );

void initSound( void );
void deInitSound( void );
void SelectMusic( int musicFile, int loop );
void initMusic( void );
void deInitMusic( void );
void setMusicOn( int value );
void setSoundOn( int value );
int isMusicOn( void );
int isSoundOn( void );

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
