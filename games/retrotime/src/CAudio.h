/* *****************************************************************************
*  games/retrotime/src/CAudio.h                                               *
*  --------------------------------------------------------------------------- *
*  Port of the original CAudio.h/.c - unchanged in shape, already targeted     *
*  `pd_api`'s FilePlayer/SamplePlayer subsystems upstream. `char*` -> `int*`.  *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef CAUDIO_H
    #define CAUDIO_H

void CAudio_Init( bool ADebugInfo );
void CAudio_DeInit();
void CAudio_IncVolumeMusic();
void CAudio_DecVolumeMusic();
void CAudio_SetVolumeMusic( int VolumeIn );
int CAudio_GetVolumeMusic();

void CAudio_IncVolumeSound();
void CAudio_DecVolumeSound();
void CAudio_SetVolumeSound( int VolumeIn );
int CAudio_GetVolumeSound();

int CAudio_LoadMusic( int* FileName );
int CAudio_LoadSound( int* FileName );
int CAudio_MusicSlotsUsed();
int CAudio_MusicSlotsMax();
int CAudio_SoundSlotsUsed();
int CAudio_SoundSlotsMax();
void CAudio_UnLoadMusic( int MusicdID );
void CAudio_UnLoadSound( int SoundID );
void CAudio_UnloadSounds();
void CAudio_UnloadMusics();
void CAudio_PlayMusic( int MusicID, int loops );
void CAudio_PlaySound( int SoundID, int loops );
bool CAudio_IsMusicPlaying();
void CAudio_StopMusic();
void CAudio_StopSound();

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
