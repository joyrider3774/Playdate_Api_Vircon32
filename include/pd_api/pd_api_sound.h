/* *****************************************************************************
*  Playdate_Api_Vircon32: "pd_api_sound.h"                                     *
*  --------------------------------------------------------------------------- *
*  Stub of the real playdate_sound subsystem. BREADTH-FIRST STUB PASS: see     *
*  CLAUDE.md and pd_api_sys.h's header comment for the one-typedef-per-field   *
*  pattern.                                                                    *
*                                                                              *
*  Scope decision (matches the SDL2 reference shim's own "Not Implemented"     *
*  list, and CLAUDE.md): playdate_sound_source, playdate_sound_channel,        *
*  playdate_sound_fileplayer, playdate_sound_sample and                        *
*  playdate_sound_sampleplayer are given REAL signatures - Vircon32's SPU maps *
*  onto exactly this (16 fixed channels, pre-converted samples via            *
*  wav2vircon). Everything procedural/synth-based (PDSynth and all its         *
*  signal/LFO/envelope/instrument/sequence/track machinery, every audio        *
*  effect) is placeholder-only: opaque forward-declared handle types and       *
*  empty subsystem structs, no function pointers to call into. No RAM/SPU      *
*  register on this console can do real-time audio synthesis DSP the way      *
*  those subsystems assume, so "later" for these means "reconsider the        *
*  approach", not "fill in the same shape".                                   *
*                                                                              *
*  `int16_t*` sample buffers become `int*` (one word per sample, same         *
*  reasoning as pd_api_gfx.h's `uint8_t*` -> `int*`).                          *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef PD_API_SOUND_H
    #define PD_API_SOUND_H

    #include "pd_api_core.h"
// *****************************************************************************


typedef float MIDINote;

// -----------------------------------------------------------------------------
//   SOUND SOURCES (real)
// -----------------------------------------------------------------------------

struct SoundSource;
typedef void(SoundSource*, void*) SndCallbackFunc;                  // was: sndCallbackProc

typedef void(SoundSource*, float, float) Snd_SetVolumeFunc;
typedef void(SoundSource*, float*, float*) Snd_GetVolumeFunc;
typedef int(SoundSource*) Snd_IsPlayingFunc;
typedef void(SoundSource*, SndCallbackFunc*, void*) Snd_SetFinishCallbackFunc;

struct playdate_sound_source
{
    Snd_SetVolumeFunc* setVolume;
    Snd_GetVolumeFunc* getVolume;
    Snd_IsPlayingFunc* isPlaying;
    Snd_SetFinishCallbackFunc* setFinishCallback;
};

// -----------------------------------------------------------------------------
//   FILE PLAYER (real) - extends SoundSource
// -----------------------------------------------------------------------------

struct FilePlayer;

typedef int(int*, int, void*) Fp_MP3DataSourceFunc;                 // (data, bytes, userdata) -> bytes provided

typedef FilePlayer*(void) Fp_NewPlayerFunc;
typedef void(FilePlayer*) Fp_FreePlayerFunc;
typedef int(FilePlayer*, int*) Fp_LoadIntoPlayerFunc;                // (player, path)
typedef void(FilePlayer*, float) Fp_SetBufferLengthFunc;
typedef int(FilePlayer*, int) Fp_PlayFunc;
typedef int(FilePlayer*) Fp_IsPlayingFunc;
typedef void(FilePlayer*) Fp_PauseFunc;
typedef void(FilePlayer*) Fp_StopFunc;
typedef void(FilePlayer*, float, float) Fp_SetVolumeFunc;
typedef void(FilePlayer*, float*, float*) Fp_GetVolumeFunc;
typedef float(FilePlayer*) Fp_GetLengthFunc;
typedef void(FilePlayer*, float) Fp_SetOffsetFunc;
typedef void(FilePlayer*, float) Fp_SetRateFunc;
typedef void(FilePlayer*, float, float) Fp_SetLoopRangeFunc;
typedef int(FilePlayer*) Fp_DidUnderrunFunc;
typedef void(FilePlayer*, SndCallbackFunc*, void*) Fp_SetFinishCallbackFunc;
typedef void(FilePlayer*, SndCallbackFunc*, void*) Fp_SetLoopCallbackFunc;
typedef float(FilePlayer*) Fp_GetOffsetFunc;
typedef float(FilePlayer*) Fp_GetRateFunc;
typedef void(FilePlayer*, int) Fp_SetStopOnUnderrunFunc;
typedef void(FilePlayer*, float, float, int, SndCallbackFunc*, void*) Fp_FadeVolumeFunc;
typedef void(FilePlayer*, Fp_MP3DataSourceFunc*, void*, float) Fp_SetMP3StreamSourceFunc;

struct playdate_sound_fileplayer
{
    Fp_NewPlayerFunc* newPlayer;
    Fp_FreePlayerFunc* freePlayer;
    Fp_LoadIntoPlayerFunc* loadIntoPlayer;
    Fp_SetBufferLengthFunc* setBufferLength;
    Fp_PlayFunc* play;
    Fp_IsPlayingFunc* isPlaying;
    Fp_PauseFunc* pause;
    Fp_StopFunc* stop;
    Fp_SetVolumeFunc* setVolume;
    Fp_GetVolumeFunc* getVolume;
    Fp_GetLengthFunc* getLength;
    Fp_SetOffsetFunc* setOffset;
    Fp_SetRateFunc* setRate;
    Fp_SetLoopRangeFunc* setLoopRange;
    Fp_DidUnderrunFunc* didUnderrun;
    Fp_SetFinishCallbackFunc* setFinishCallback;
    Fp_SetLoopCallbackFunc* setLoopCallback;
    Fp_GetOffsetFunc* getOffset;
    Fp_GetRateFunc* getRate;
    Fp_SetStopOnUnderrunFunc* setStopOnUnderrun;
    Fp_FadeVolumeFunc* fadeVolume;
    Fp_SetMP3StreamSourceFunc* setMP3StreamSource;
};

// -----------------------------------------------------------------------------
//   AUDIO SAMPLE + SAMPLE PLAYER (real) - SamplePlayer extends SoundSource
// -----------------------------------------------------------------------------

typedef int SoundFormat;
#define kSound8bitMono   0
#define kSound8bitStereo 1
#define kSound16bitMono  2
#define kSound16bitStereo 3
#define kSoundADPCMMono   4
#define kSoundADPCMStereo 5

struct AudioSample;
struct SamplePlayer;

typedef AudioSample*(int) Smp_NewSampleBufferFunc;                   // (byteCount)
typedef int(AudioSample*, int*) Smp_LoadIntoSampleFunc;              // (sample, path)
typedef AudioSample*(int*) Smp_LoadFunc;                             // (path)
typedef AudioSample*(int*, SoundFormat, int, int, int) Smp_NewSampleFromDataFunc; // (data,format,sampleRate,byteCount,shouldFreeData)
typedef void(AudioSample*, int**, SoundFormat*, int*, int*) Smp_GetDataFunc;
typedef void(AudioSample*) Smp_FreeSampleFunc;
typedef float(AudioSample*) Smp_GetLengthFunc;
typedef int(AudioSample*) Smp_DecompressFunc;

struct playdate_sound_sample
{
    Smp_NewSampleBufferFunc* newSampleBuffer;
    Smp_LoadIntoSampleFunc* loadIntoSample;
    Smp_LoadFunc* load;
    Smp_NewSampleFromDataFunc* newSampleFromData;
    Smp_GetDataFunc* getData;
    Smp_FreeSampleFunc* freeSample;
    Smp_GetLengthFunc* getLength;
    Smp_DecompressFunc* decompress;
};

typedef SamplePlayer*(void) Sp_NewPlayerFunc;
typedef void(SamplePlayer*) Sp_FreePlayerFunc;
typedef void(SamplePlayer*, AudioSample*) Sp_SetSampleFunc;
typedef int(SamplePlayer*, int, float) Sp_PlayFunc;
typedef int(SamplePlayer*) Sp_IsPlayingFunc;
typedef void(SamplePlayer*) Sp_StopFunc;
typedef void(SamplePlayer*, float, float) Sp_SetVolumeFunc;
typedef void(SamplePlayer*, float*, float*) Sp_GetVolumeFunc;
typedef float(SamplePlayer*) Sp_GetLengthFunc;
typedef void(SamplePlayer*, float) Sp_SetOffsetFunc;
typedef void(SamplePlayer*, float) Sp_SetRateFunc;
typedef void(SamplePlayer*, int, int) Sp_SetPlayRangeFunc;
typedef void(SamplePlayer*, SndCallbackFunc*, void*) Sp_SetFinishCallbackFunc;
typedef void(SamplePlayer*, SndCallbackFunc*, void*) Sp_SetLoopCallbackFunc;
typedef float(SamplePlayer*) Sp_GetOffsetFunc;
typedef float(SamplePlayer*) Sp_GetRateFunc;
typedef void(SamplePlayer*, int) Sp_SetPausedFunc;

struct playdate_sound_sampleplayer
{
    Sp_NewPlayerFunc* newPlayer;
    Sp_FreePlayerFunc* freePlayer;
    Sp_SetSampleFunc* setSample;
    Sp_PlayFunc* play;
    Sp_IsPlayingFunc* isPlaying;
    Sp_StopFunc* stop;
    Sp_SetVolumeFunc* setVolume;
    Sp_GetVolumeFunc* getVolume;
    Sp_GetLengthFunc* getLength;
    Sp_SetOffsetFunc* setOffset;
    Sp_SetRateFunc* setRate;
    Sp_SetPlayRangeFunc* setPlayRange;
    Sp_SetFinishCallbackFunc* setFinishCallback;
    Sp_SetLoopCallbackFunc* setLoopCallback;
    Sp_GetOffsetFunc* getOffset;
    Sp_GetRateFunc* getRate;
    Sp_SetPausedFunc* setPaused;
};

// -----------------------------------------------------------------------------
//   SOUND CHANNEL (real)
// -----------------------------------------------------------------------------

struct SoundChannel;
struct SoundEffect;            // placeholder, see below
struct PDSynthSignalValue;     // placeholder, see below

typedef int(void*, int*, int*, int) AudioSourceFunc;                 // (context,left,right,len) -> produced output?

typedef SoundChannel*(void) Ch_NewChannelFunc;
typedef void(SoundChannel*) Ch_FreeChannelFunc;
typedef int(SoundChannel*, SoundSource*) Ch_AddSourceFunc;
typedef int(SoundChannel*, SoundSource*) Ch_RemoveSourceFunc;
typedef SoundSource*(SoundChannel*, AudioSourceFunc*, void*, int) Ch_AddCallbackSourceFunc;
typedef int(SoundChannel*, SoundEffect*) Ch_AddEffectFunc;
typedef int(SoundChannel*, SoundEffect*) Ch_RemoveEffectFunc;
typedef void(SoundChannel*, float) Ch_SetVolumeFunc;
typedef float(SoundChannel*) Ch_GetVolumeFunc;
typedef void(SoundChannel*, PDSynthSignalValue*) Ch_SetVolumeModulatorFunc;
typedef PDSynthSignalValue*(SoundChannel*) Ch_GetVolumeModulatorFunc;
typedef void(SoundChannel*, float) Ch_SetPanFunc;
typedef void(SoundChannel*, PDSynthSignalValue*) Ch_SetPanModulatorFunc;
typedef PDSynthSignalValue*(SoundChannel*) Ch_GetPanModulatorFunc;
typedef PDSynthSignalValue*(SoundChannel*) Ch_GetLevelSignalFunc;    // shared shape: dry/wet level signal

struct playdate_sound_channel
{
    Ch_NewChannelFunc* newChannel;
    Ch_FreeChannelFunc* freeChannel;
    Ch_AddSourceFunc* addSource;
    Ch_RemoveSourceFunc* removeSource;
    Ch_AddCallbackSourceFunc* addCallbackSource;
    Ch_AddEffectFunc* addEffect;
    Ch_RemoveEffectFunc* removeEffect;
    Ch_SetVolumeFunc* setVolume;
    Ch_GetVolumeFunc* getVolume;
    Ch_SetVolumeModulatorFunc* setVolumeModulator;
    Ch_GetVolumeModulatorFunc* getVolumeModulator;
    Ch_SetPanFunc* setPan;
    Ch_SetPanModulatorFunc* setPanModulator;
    Ch_GetPanModulatorFunc* getPanModulator;
    Ch_GetLevelSignalFunc* getDryLevelSignal;
    Ch_GetLevelSignalFunc* getWetLevelSignal;
};

// -----------------------------------------------------------------------------
//   OUT OF SCOPE: placeholders only, no function pointers (see file header)
// -----------------------------------------------------------------------------

struct PDSynth;
struct PDSynthSignal;
struct PDSynthLFO;
struct PDSynthEnvelope;
struct ControlSignal;
struct PDSynthInstrument;
struct SequenceTrack;
struct SoundSequence;
struct TwoPoleFilter;
struct OnePoleFilter;
struct BitCrusher;
struct RingModulator;
struct DelayLine;
struct DelayLineTap;
struct Overdrive;

struct playdate_sound_synth { int placeholder; };
struct playdate_sound_signal { int placeholder; };
struct playdate_sound_lfo { int placeholder; };
struct playdate_sound_envelope { int placeholder; };
struct playdate_control_signal { int placeholder; };
struct playdate_sound_instrument { int placeholder; };
struct playdate_sound_track { int placeholder; };
struct playdate_sound_sequence { int placeholder; };
struct playdate_sound_effect_twopolefilter { int placeholder; };
struct playdate_sound_effect_onepolefilter { int placeholder; };
struct playdate_sound_effect_bitcrusher { int placeholder; };
struct playdate_sound_effect_ringmodulator { int placeholder; };
struct playdate_sound_effect_delayline { int placeholder; };
struct playdate_sound_effect_overdrive { int placeholder; };
struct playdate_sound_effect { int placeholder; };

// -----------------------------------------------------------------------------
//   ROOT playdate_sound
// -----------------------------------------------------------------------------

typedef int MicSource;
#define kMicInputAutodetect 0
#define kMicInputInternal   1
#define kMicInputHeadset    2

typedef int(void*, int*, int) RecordCallbackFunc;                    // (context, buffer, length) - mono
typedef void(int, int) HeadphoneChangeFunc;

typedef int(void) Snd_GetCurrentTimeFunc;
typedef SoundSource*(AudioSourceFunc*, void*, int) Snd_AddSourceFunc;
typedef SoundChannel*(void) Snd_GetDefaultChannelFunc;
typedef int(SoundChannel*) Snd_AddChannelFunc;
typedef int(SoundChannel*) Snd_RemoveChannelFunc;
typedef int(RecordCallbackFunc*, void*, MicSource) Snd_SetMicCallbackFunc;
typedef void(int*, int*, HeadphoneChangeFunc*) Snd_GetHeadphoneStateFunc;
typedef void(int, int) Snd_SetOutputsActiveFunc;
typedef int(SoundSource*) Snd_RemoveSourceFunc;
typedef int*(void) Snd_GetErrorFunc;

struct playdate_sound
{
    playdate_sound_channel* channel;
    playdate_sound_fileplayer* fileplayer;
    playdate_sound_sample* sample;
    playdate_sound_sampleplayer* sampleplayer;
    playdate_sound_synth* synth;
    playdate_sound_sequence* sequence;
    playdate_sound_effect* effect;
    playdate_sound_lfo* lfo;
    playdate_sound_envelope* envelope;
    playdate_sound_source* source;
    playdate_control_signal* controlsignal;
    playdate_sound_track* track;
    playdate_sound_instrument* instrument;

    Snd_GetCurrentTimeFunc* getCurrentTime;
    Snd_AddSourceFunc* addSource;

    Snd_GetDefaultChannelFunc* getDefaultChannel;

    Snd_AddChannelFunc* addChannel;
    Snd_RemoveChannelFunc* removeChannel;

    Snd_SetMicCallbackFunc* setMicCallback;
    Snd_GetHeadphoneStateFunc* getHeadphoneState;
    Snd_SetOutputsActiveFunc* setOutputsActive;

    Snd_RemoveSourceFunc* removeSource;

    playdate_sound_signal* signal;

    Snd_GetErrorFunc* getError;
};


// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
