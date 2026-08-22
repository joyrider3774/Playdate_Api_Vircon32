/* *****************************************************************************
*  Playdate_Api_Vircon32: "shim/pd_impl_sound.h"                               *
*  --------------------------------------------------------------------------- *
*  Real implementation of AudioSample/SamplePlayer/FilePlayer over Vircon32's  *
*  SPU (audio.h: select_sound/select_channel/play_sound/etc, 16 hardware       *
*  channels). Same asset-baking bridge pattern as pd_impl_bitmap.h - see that  *
*  file's header for the general reasoning, mirrored here for sound:           *
*  `pd_impl_snd_registerSound()` (NOT part of the real PlaydateAPI) maps a     *
*  path string to the sound ID a `wav2vircon`-converted asset was baked into   *
*  at build time (a `<sound>` XML entry, declaration order = sound ID,         *
*  exactly parallel to `<texture>` entries) - `AudioSample`'s `load()`/        *
*  `FilePlayer`'s `loadIntoPlayer()` then become table lookups.                *
*                                                                              *
*  FilePlayer is really "just another sample player" here: the real API's     *
*  FilePlayer is for STREAMING audio from disk without fully loading it, and  *
*  Vircon32 has no streaming audio decode at all - every sound must be fully  *
*  pre-loaded into a fixed SPU slot at build time, the same constraint as      *
*  bitmaps. There is no meaningful difference between "FilePlayer" and         *
*  "SamplePlayer" on this hardware, so both are thin wrappers around the       *
*  same channel-based playback, duplicated rather than shared because their   *
*  real API signatures diverge just enough (loadIntoPlayer takes a path        *
*  directly; SamplePlayer takes a separately-loaded AudioSample*).            *
*                                                                              *
*  Known simplifications:                                                     *
*   - Vircon32 channels have ONE volume register, not separate left/right -   *
*     setVolume(left,right) stores both but applies (left+right)/2 to the      *
*     actual hardware channel.                                                *
*   - `repeat` convention (not verified against real Panic docs, best-guess   *
*     interpretation): repeat<=0 loops forever, repeat>=1 plays once.         *
*   - setPlayRange sets the underlying SOUND resource's loop points (the only *
*     loop-point control Vircon32 exposes, via select_sound + set_sound_loop_*)*
*     which are SHARED by every player of that same AudioSample - a genuine   *
*     platform limitation, not a bug, if two players of one sample want       *
*     different play ranges simultaneously.                                   *
*   - getLength always returns 0.0 - Vircon32 exposes no sound-duration query.*
*   - No finish/loop callbacks (would need frame-poll infrastructure to       *
*     detect "channel just stopped", not wired into the main loop yet), no    *
*     fadeVolume, no MP3 streaming source, no generic playdate_sound_source   *
*     (games should call the fileplayer/sampleplayer-specific functions       *
*     directly rather than through a generic SoundSource* cast).              *
***************************************************************************** */

// *****************************************************************************
    #ifndef PD_IMPL_SOUND_H
    #define PD_IMPL_SOUND_H

    #include "../include/pd_api.h"
    #include "audio.h"
    #include "misc.h"
    #include "string.h"
// *****************************************************************************


#define PD_SPU_SAMPLE_RATE 44100

struct AudioSample
{
    int soundID; // -1 = no backing asset
};

struct SamplePlayer
{
    AudioSample* sample;
    int channelID; // -1 = not currently assigned to a hardware channel
    // real bug fix (session: waternet pause/resume music investigation) -
    // see FilePlayer's own copy of this field for the full writeup, same
    // fix applied here for the sample-player path too
    int lastChannelID; // -1 = never played yet
    float volumeL, volumeR;
    float rate;
    // stored, not invoked - see setFinishCallback/setLoopCallback below
    SndCallbackFunc* finishCallback;
    void* finishCallbackUserdata;
    SndCallbackFunc* loopCallback;
    void* loopCallbackUserdata;
};

struct FilePlayer
{
    int soundID; // -1 = none loaded
    int channelID;
    // real bug fix (session: waternet pause/resume music investigation,
    // found from a direct user report + hypothesis - "loadIntoPlayer
    // should reuse the same channel, not assign a new one"): `play()`
    // used to always call `play_sound()`, which SCANS all 16 channels
    // from 0 for one reporting `channel_stopped`. A real, reproducible
    // failure was found where, after several stop/play cycles across
    // MULTIPLE FilePlayers (games/waternet's music player plus its 6
    // sound-effect players, all competing for the same 16-channel pool
    // during rapid menu navigation), `play_sound()` returned a
    // seemingly-valid channel and every return value along the way
    // reported success, yet the channel never actually entered the
    // playing state afterward (confirmed via on-screen instrumentation:
    // loadIntoPlayer()=1, play()=1, but isPlaying()=0 and a direct scan
    // of all 16 channels' own hardware state showed NONE reporting
    // "playing" immediately after - i.e. play_sound()'s own scan-and-
    // assign silently didn't take effect, for a reason not fully
    // isolated at the BIOS/emulator level, but reliably avoided by not
    // depending on that scan at all for a channel this exact player
    // already used successfully). Remembering the LAST channel this
    // specific player actually used (even after stop(), which still
    // resets `channelID` to -1 the moment playback stops) and reusing it
    // directly via `play_sound_in_channel()` - bypassing the scan
    // entirely - sidesteps whatever the scan's own inconsistency was.
    int lastChannelID; // -1 = never played yet
    float volumeL, volumeR;
    float rate;
    // stored, not invoked - see setFinishCallback/setLoopCallback below
    SndCallbackFunc* finishCallback;
    void* finishCallbackUserdata;
    SndCallbackFunc* loopCallback;
    void* loopCallbackUserdata;
};


// =============================================================================
//   ASSET REGISTRATION (bridges build-time sound IDs to runtime path
//   strings - NOT part of the real PlaydateAPI, see file header)
// =============================================================================


// Real bug found + fixed (games/retrotime music investigation): this used to
// be 32 - silently too small. `pd_impl_snd_registerSound()` drops any call
// past this cap with NO error/log/assert of any kind (the `return` below),
// so a game whose total registerSound() call count (sound effects + music
// combined, same array/counter for both) exceeds it doesn't fail to build or
// even fail loudly at runtime - it just has some LATER-registered paths
// (in call order) silently never make it into `g_pd_soundAssets[]`, so
// `pd_impl_snd_findSoundID()` returns -1 for them forever, `loadIntoPlayer`/
// `AudioSample::load` "fail" (return NULL/0) for exactly those paths, and
// the game's own code sees a normal, expected load failure - it has no way
// to distinguish "this asset genuinely doesn't exist" from "the shim's own
// registry silently ran out of room". games/retrotime (37 total
// registerSound() calls: 28 sound effects + 9 music tracks) tripped this
// directly - the old 32-slot cap meant the LAST 5 registrations in
// vircon_assets.c's call order (music/invaders, music/main, music/pang,
// music/ramit, music/snakey - all music, since sound effects are registered
// first and already fit) silently never got a slot, so 5 of the game's 9
// music tracks (including the title screen's own) never played, while every
// sound effect worked fine - confirmed via a real on-screen debug overlay
// (CAudio_MusicSlotsUsed()/CAudio_IsMusicPlaying()/CurrentGameMusicID)
// showing Sl:0/12 + not-playing for main/invaders/snakey's music and a real
// Sl:1/12 + playing for blockstacker's music (one of the 4 that fit under
// the old cap). No other game in this project's catalog registers anywhere
// close to 32 (puzzleland, the next-largest, registers 15) - that's why this
// went uncaught until a game this sound-asset-heavy was ported. Bumped to 64
// - real headroom above retrotime's own 37, not just a bump to 38, so the
// next sound-heavy game doesn't silently retrip the identical trap.
#define PD_MAX_SOUND_ASSETS 64
#define PD_SOUND_PATH_MAXLEN 64

struct SoundAssetEntry
{
    bool inUse;
    int[PD_SOUND_PATH_MAXLEN] path;
    int soundID;
};

SoundAssetEntry[PD_MAX_SOUND_ASSETS] g_pd_soundAssets;
int g_pd_soundAssetCount = 0;

// call once at startup per wav2vircon-converted asset; soundID is that
// sound's position (0-based) in the rom-definition XML's <sounds> list
void pd_impl_snd_registerSound( int* path, int soundID )
{
    if( g_pd_soundAssetCount >= PD_MAX_SOUND_ASSETS ) return;

    SoundAssetEntry* e = &g_pd_soundAssets[g_pd_soundAssetCount];
    e->inUse = true;
    strcpy( e->path, path );
    e->soundID = soundID;
    g_pd_soundAssetCount++;
}

int pd_impl_snd_findSoundID( int* path )
{
    for( int i = 0; i < g_pd_soundAssetCount; i++ )
      if( g_pd_soundAssets[i].inUse && strcmp( g_pd_soundAssets[i].path, path ) == 0 )
        return g_pd_soundAssets[i].soundID;

    return -1;
}


// =============================================================================
//   AudioSample
// =============================================================================


AudioSample* pd_impl_snd_sample_load( int* path )
{
    int soundID = pd_impl_snd_findSoundID( path );
    if( soundID < 0 ) return NULL;

    AudioSample* sample = (AudioSample*)malloc( sizeof(AudioSample) );
    sample->soundID = soundID;
    return sample;
}

void pd_impl_snd_sample_free( AudioSample* sample )
{
    if( sample != NULL )
      free( sample );
}

// real - identical bridge lookup as load(), just filling an existing
// AudioSample instead of allocating a new one
int pd_impl_snd_sample_loadIntoSample( AudioSample* sample, int* path )
{
    if( sample == NULL ) return 0;
    int soundID = pd_impl_snd_findSoundID( path );
    if( soundID < 0 ) return 0;
    sample->soundID = soundID;
    return 1;
}

// safe no-op stubs (session 7 audit pass, see CLAUDE.md's setDrawMode entry
// for why every declared field is wired to something now): these all need
// runtime access to raw PCM sample DATA (a buffer of actual audio bytes) -
// getData to hand it back, decompress to convert ADPCM->PCM in place,
// newSampleBuffer/newSampleFromData to build a sample directly from one.
// Every real AudioSample on this platform is a build-time-baked SPU sound
// ID (see this file's header) with no CPU-readable buffer behind it at
// all - the same "no readback from this GPU/SPU" limitation already
// documented for ROM-texture bitmaps, just for audio instead of pixels.
AudioSample* pd_impl_snd_sample_newSampleBuffer( int byteCount )
{
    return NULL;
}

AudioSample* pd_impl_snd_sample_newSampleFromData( int* data, SoundFormat format, int sampleRate, int byteCount, int shouldFreeData )
{
    return NULL;
}

void pd_impl_snd_sample_getData( AudioSample* sample, int** data, SoundFormat* format, int* sampleRate, int* byteCount )
{
    if( data != NULL ) *data = NULL;
    if( format != NULL ) *format = 0;
    if( sampleRate != NULL ) *sampleRate = 0;
    if( byteCount != NULL ) *byteCount = 0;
}

int pd_impl_snd_sample_decompress( AudioSample* sample )
{
    return 0;
}

float pd_impl_snd_sample_getLength( AudioSample* sample )
{
    return 0.0; // Vircon32 exposes no sound-duration query, see file header
}


// =============================================================================
//   SamplePlayer
// =============================================================================


SamplePlayer* pd_impl_snd_sampleplayer_new()
{
    SamplePlayer* p = (SamplePlayer*)malloc( sizeof(SamplePlayer) );
    p->sample = NULL;
    p->channelID = -1;
    p->lastChannelID = -1;
    p->volumeL = 1.0; p->volumeR = 1.0;
    p->rate = 1.0;
    p->finishCallback = NULL;
    p->finishCallbackUserdata = NULL;
    p->loopCallback = NULL;
    p->loopCallbackUserdata = NULL;
    return p;
}

void pd_impl_snd_sampleplayer_free( SamplePlayer* p )
{
    if( p == NULL ) return;
    if( p->channelID >= 0 ) stop_channel( p->channelID );
    free( p );
}

void pd_impl_snd_sampleplayer_setSample( SamplePlayer* p, AudioSample* sample )
{
    p->sample = sample;
}

int pd_impl_snd_sampleplayer_play( SamplePlayer* p, int repeat, float rate )
{
    if( p == NULL || p->sample == NULL || p->sample->soundID < 0 ) return 0;

    // real bug found via a real user report (playing-with-blocks port,
    // session 10: "the sounds for rotating, dropping blocks, making lines
    // etc don't play but music does play"). Real Playdate's documented
    // convention for sampleplayer->play()'s `rate` parameter is that 0
    // means "use the normal/default rate (1.0)", NOT "play at zero
    // speed" - confirmed against the reference implementation,
    // Playdate_Api_SDL2's src/srcstub/pd_api_sound.cpp
    // (pd_api_sound_playSamplePlayer): `if (rate == 0.0f) rate = 1.0f;`
    // right at the top, before the rate is ever used. This shim took
    // `rate` completely literally and fed it straight into
    // set_channel_speed() below - a genuine 0 played the channel at zero
    // speed, which is functionally silent (frozen at its start position).
    // games/playing-with-blocks/src/scenes/board/boardScene.c's
    // playSample() calls `SND->sampleplayer->play(samplePlayer, 1, 0)`
    // for EVERY sound effect (rotation/settle/line-clear), faithfully
    // ported from upstream's real Playdate source, which relies on this
    // exact "0 means default" hardware convention - explaining precisely
    // the reported symptom (every SFX call uses this path; music instead
    // goes through FilePlayer->play(), which has no rate parameter at all
    // in the real API, so it was never affected).
    if( rate == 0.0 ) rate = 1.0;

    // real bug, found via a real user report ("music stops after 1 loop")
    // and confirmed with a dedicated probe (probes/p20_musicloop) plotting
    // the SPU channel's raw sample position over time: the loop flag MUST
    // be set on the sound BEFORE play_sound() assigns it to a channel and
    // starts playback, not after - play_sound()'s own asm (audio.h) never
    // touches SPU_SelectedSound/SPU_SoundPlayWithLoop, so setting them
    // first survives the call, but setting them AFTER is too late: the
    // channel has already latched a one-shot (non-looping) playback by
    // then, and stops for good once it reaches the end - looks exactly
    // like "loops once, then stops". Confirmed against
    // C:\github\sokoban_vircon32\src\CAudio.h (a real, shipped, working
    // Vircon32 game) which sets select_sound()+set_sound_loop() BEFORE its
    // own assign_channel_sound()+play_channel() every time - this shim
    // previously had the two swapped.
    select_sound( p->sample->soundID );
    set_sound_loop( repeat <= 0 );

    // real bug fix - see this struct's own `lastChannelID` field comment
    // for the full writeup: reuse the channel THIS player last used
    // directly (play_sound_in_channel, no scan) instead of always
    // scanning for any free channel via play_sound() - a real,
    // reproduced failure mode of that scan after several stop/play
    // cycles across multiple players sharing the 16-channel pool.
    // only reuse it directly if it's genuinely free right now (nothing
    // else has claimed it since we last stopped it) - otherwise fall
    // back to the normal scan, so this can't steal a channel a DIFFERENT
    // player is legitimately using
    int channel;
    if( p->lastChannelID >= 0 && get_channel_state( p->lastChannelID ) == channel_stopped )
    {
        channel = p->lastChannelID;
        play_sound_in_channel( p->sample->soundID, channel );
    }
    else
    {
        channel = play_sound( p->sample->soundID ); // auto-find a free channel
        if( channel < 0 ) return 0;
    }

    p->channelID = channel;
    p->lastChannelID = channel;
    p->rate = rate;

    select_channel( channel );
    set_channel_volume( (p->volumeL + p->volumeR) / 2.0 );
    set_channel_speed( rate );

    return 1;
}

void pd_impl_snd_sampleplayer_stop( SamplePlayer* p )
{
    if( p == NULL || p->channelID < 0 ) return;
    stop_channel( p->channelID );
    p->channelID = -1;
    // lastChannelID intentionally left set - see the struct field's own
    // comment, this is what lets the NEXT play() reuse it directly
}

int pd_impl_snd_sampleplayer_isPlaying( SamplePlayer* p )
{
    if( p == NULL || p->channelID < 0 ) return 0;
    return (get_channel_state( p->channelID ) == channel_playing);
}

void pd_impl_snd_sampleplayer_setVolume( SamplePlayer* p, float left, float right )
{
    p->volumeL = left;
    p->volumeR = right;
    if( p->channelID >= 0 )
    {
        select_channel( p->channelID );
        set_channel_volume( (left + right) / 2.0 );
    }
}

void pd_impl_snd_sampleplayer_getVolume( SamplePlayer* p, float* left, float* right )
{
    if( left != NULL ) *left = p->volumeL;
    if( right != NULL ) *right = p->volumeR;
}

float pd_impl_snd_sampleplayer_getLength( SamplePlayer* p )
{
    return 0.0;
}

void pd_impl_snd_sampleplayer_setOffset( SamplePlayer* p, float offsetSeconds )
{
    if( p == NULL || p->channelID < 0 ) return;
    select_channel( p->channelID );
    set_channel_position( (int)(offsetSeconds * PD_SPU_SAMPLE_RATE) );
}

float pd_impl_snd_sampleplayer_getOffset( SamplePlayer* p )
{
    if( p == NULL || p->channelID < 0 ) return 0.0;
    select_channel( p->channelID );
    return (float)get_channel_position( p->channelID ) / (float)PD_SPU_SAMPLE_RATE;
}

void pd_impl_snd_sampleplayer_setRate( SamplePlayer* p, float rate )
{
    p->rate = rate;
    if( p->channelID >= 0 )
    {
        select_channel( p->channelID );
        set_channel_speed( rate );
    }
}

float pd_impl_snd_sampleplayer_getRate( SamplePlayer* p )
{
    return p->rate;
}

// see file header: sets the underlying SOUND's loop points, shared by every
// player of that sample - the closest match Vircon32 offers to a real
// per-player play range
void pd_impl_snd_sampleplayer_setPlayRange( SamplePlayer* p, int start, int end )
{
    if( p == NULL || p->sample == NULL || p->sample->soundID < 0 ) return;
    select_sound( p->sample->soundID );
    set_sound_loop_start( start );
    set_sound_loop_end( end );
}

void pd_impl_snd_sampleplayer_setPaused( SamplePlayer* p, int flag )
{
    if( p == NULL || p->channelID < 0 ) return;

    if( flag )
      pause_channel( p->channelID );
    else
      play_channel( p->channelID ); // resumes; real API may distinguish resume from restart, not tracked here
}

// stored, NOT invoked (session 7 audit pass - see CLAUDE.md's setDrawMode
// entry for why every declared field is wired to something now): firing
// these for real needs a per-frame poll detecting "this channel was
// playing last frame and isn't now" for every live player, which needs a
// player registry this shim doesn't keep (players are just individually
// malloc'd, not pooled/tracked - unlike LCDSprite's fixed pool). A future
// pass wanting real callbacks should add that registry and a
// pd_impl_snd_pollCallbacks() driven from pd_impl_runFrame_all(), the same
// pattern pd_impl_sys_extra.h's button callback already uses.
void pd_impl_snd_sampleplayer_setFinishCallback( SamplePlayer* p, SndCallbackFunc* callback, void* userdata )
{
    if( p == NULL ) return;
    p->finishCallback = callback;
    p->finishCallbackUserdata = userdata;
}

void pd_impl_snd_sampleplayer_setLoopCallback( SamplePlayer* p, SndCallbackFunc* callback, void* userdata )
{
    if( p == NULL ) return;
    p->loopCallback = callback;
    p->loopCallbackUserdata = userdata;
}


// =============================================================================
//   FilePlayer (see file header: not real streaming, just another player)
// =============================================================================


FilePlayer* pd_impl_snd_fileplayer_new()
{
    FilePlayer* p = (FilePlayer*)malloc( sizeof(FilePlayer) );
    p->soundID = -1;
    p->channelID = -1;
    p->lastChannelID = -1;
    p->volumeL = 1.0; p->volumeR = 1.0;
    p->rate = 1.0;
    p->finishCallback = NULL;
    p->finishCallbackUserdata = NULL;
    p->loopCallback = NULL;
    p->loopCallbackUserdata = NULL;
    return p;
}

void pd_impl_snd_fileplayer_free( FilePlayer* p )
{
    if( p == NULL ) return;
    if( p->channelID >= 0 ) stop_channel( p->channelID );
    free( p );
}

int pd_impl_snd_fileplayer_loadIntoPlayer( FilePlayer* p, int* path )
{
    int soundID = pd_impl_snd_findSoundID( path );
    if( soundID < 0 ) return 0;
    p->soundID = soundID;
    return 1;
}

int pd_impl_snd_fileplayer_play( FilePlayer* p, int repeat )
{
    if( p == NULL || p->soundID < 0 ) return 0;

    // see pd_impl_snd_sampleplayer_play's comment just above for why this
    // order (loop flag set BEFORE play_sound(), not after) is required -
    // same real bug, same fix, both players.
    select_sound( p->soundID );
    set_sound_loop( repeat <= 0 );

    // real bug fix - see FilePlayer's own `lastChannelID` field comment
    // for the full writeup: reuse the channel THIS player last used
    // directly (play_sound_in_channel, no scan) instead of always
    // scanning for any free channel via play_sound() - only if that
    // channel is genuinely free right now, so this can't steal a channel
    // a different player is legitimately using.
    int channel;
    if( p->lastChannelID >= 0 && get_channel_state( p->lastChannelID ) == channel_stopped )
    {
        channel = p->lastChannelID;
        play_sound_in_channel( p->soundID, channel );
    }
    else
    {
        channel = play_sound( p->soundID ); // auto-find a free channel
        if( channel < 0 ) return 0;
    }

    p->channelID = channel;
    p->lastChannelID = channel;

    select_channel( channel );
    set_channel_volume( (p->volumeL + p->volumeR) / 2.0 );
    set_channel_speed( p->rate );

    return 1;
}

void pd_impl_snd_fileplayer_stop( FilePlayer* p )
{
    if( p == NULL || p->channelID < 0 ) return;
    stop_channel( p->channelID );
    p->channelID = -1;
    // lastChannelID intentionally left set - see the struct field's own
    // comment, this is what lets the NEXT play() reuse it directly
}

int pd_impl_snd_fileplayer_isPlaying( FilePlayer* p )
{
    if( p == NULL || p->channelID < 0 ) return 0;
    return (get_channel_state( p->channelID ) == channel_playing);
}

void pd_impl_snd_fileplayer_pause( FilePlayer* p )
{
    if( p == NULL || p->channelID < 0 ) return;
    pause_channel( p->channelID );
}

void pd_impl_snd_fileplayer_setVolume( FilePlayer* p, float left, float right )
{
    p->volumeL = left;
    p->volumeR = right;
    if( p->channelID >= 0 )
    {
        select_channel( p->channelID );
        set_channel_volume( (left + right) / 2.0 );
    }
}

void pd_impl_snd_fileplayer_getVolume( FilePlayer* p, float* left, float* right )
{
    if( left != NULL ) *left = p->volumeL;
    if( right != NULL ) *right = p->volumeR;
}

float pd_impl_snd_fileplayer_getLength( FilePlayer* p )
{
    return 0.0;
}

void pd_impl_snd_fileplayer_setOffset( FilePlayer* p, float offsetSeconds )
{
    if( p == NULL || p->channelID < 0 ) return;
    select_channel( p->channelID );
    set_channel_position( (int)(offsetSeconds * PD_SPU_SAMPLE_RATE) );
}

float pd_impl_snd_fileplayer_getOffset( FilePlayer* p )
{
    if( p == NULL || p->channelID < 0 ) return 0.0;
    select_channel( p->channelID );
    return (float)get_channel_position( p->channelID ) / (float)PD_SPU_SAMPLE_RATE;
}

void pd_impl_snd_fileplayer_setRate( FilePlayer* p, float rate )
{
    p->rate = rate;
    if( p->channelID >= 0 )
    {
        select_channel( p->channelID );
        set_channel_speed( rate );
    }
}

float pd_impl_snd_fileplayer_getRate( FilePlayer* p )
{
    return p->rate;
}

void pd_impl_snd_fileplayer_setLoopRange( FilePlayer* p, float startSeconds, float endSeconds )
{
    if( p == NULL || p->soundID < 0 ) return;
    select_sound( p->soundID );
    set_sound_loop_start( (int)(startSeconds * PD_SPU_SAMPLE_RATE) );
    set_sound_loop_end( (int)(endSeconds * PD_SPU_SAMPLE_RATE) );
}

// safe no-op (session: waternet port) - real FilePlayer's underrun
// detection is for STREAMING audio buffering hiccups; Vircon32 has no
// streaming audio decode at all (every sound is fully pre-loaded into a
// fixed SPU slot at build time, see this file's header), so there is no
// underrun condition to detect or stop on. Found and fixed as a genuine
// "declared struct field, never wired" gap - this field existed in
// pd_api_sound.h's full ABI shape since the breadth-first pass but had no
// implementation at all, making it a live NULL-pointer trap for any real
// game that calls it (waternet does, unconditionally, for every FilePlayer
// it creates) - same class of bug as playdate_display's setDrawOffset,
// found the same way (a real game crashing on it), not a hypothetical.
void pd_impl_snd_fileplayer_setStopOnUnderrun( FilePlayer* p, int flag ) { }

// safe no-op, always reports "no underrun" - see setStopOnUnderrun's
// comment just above for why: no streaming decode exists to underrun.
int pd_impl_snd_fileplayer_didUnderrun( FilePlayer* p )
{
    return 0;
}

// stored, NOT invoked - see SamplePlayer's setFinishCallback comment above
// for why (no per-frame player registry to poll against yet).
void pd_impl_snd_fileplayer_setFinishCallback( FilePlayer* p, SndCallbackFunc* callback, void* userdata )
{
    if( p == NULL ) return;
    p->finishCallback = callback;
    p->finishCallbackUserdata = userdata;
}

void pd_impl_snd_fileplayer_setLoopCallback( FilePlayer* p, SndCallbackFunc* callback, void* userdata )
{
    if( p == NULL ) return;
    p->loopCallback = callback;
    p->loopCallbackUserdata = userdata;
}

// real, but approximated: sets the volume immediately rather than actually
// fading over `duration` seconds - no per-frame fade-stepping
// infrastructure exists (same missing-registry reason as the callbacks
// above), but jumping straight to the target volume is a closer match to
// real behavior than a pure no-op (a game polling getVolume afterward sees
// the right end state) - the `callback`/`userdata` (fired when the fade
// completes on real hardware) are accepted but not invoked, consistent
// with every other callback in this file.
void pd_impl_snd_fileplayer_fadeVolume( FilePlayer* p, float left, float right, int steps, SndCallbackFunc* callback, void* userdata )
{
    pd_impl_snd_fileplayer_setVolume( p, left, right );
}

// safe no-op - Vircon32's SPU has no software ring-buffer to size; sounds
// are played directly off their build-time-baked SPU slot, not streamed
// through an app-managed buffer at all.
void pd_impl_snd_fileplayer_setBufferLength( FilePlayer* p, float bufferLen ) { }


// =============================================================================
//   SoundChannel / SoundSource / top-level playdate_sound (session 7 audit
//   pass) - genuinely out of scope for a REAL implementation (no mixing
//   graph, no generic source-wrapping, no mic/headphone hardware - matches
//   this project's original scope decision: "sound (FilePlayer/
//   SamplePlayer only)"), but every field is wired to something safe now
//   instead of being a live NULL-pointer trap - see CLAUDE.md's setDrawMode
//   entry for why that matters even for features a game may never call.
//   `playdate_sound_channel`/`playdate_sound_source` themselves follow the
//   SAME nested-pointer-allocation contract as sample/sampleplayer/
//   fileplayer (CLAUDE.md's original nested-pointer-trap lesson) - a NEW
//   caller wanting these must allocate `playdate_sound_channel g_channel;`/
//   `playdate_sound_source g_source;` and point `g_snd.channel`/
//   `g_snd.source` at them before calling pd_impl_sound_init(), same as
//   sample/sampleplayer/fileplayer already require - guarded with a soft
//   skip (not the hard exit() sample/sampleplayer/fileplayer use) since,
//   unlike those three, no currently-shipped probe or game touches these,
//   so treating "caller didn't allocate them" as a hard error would break
//   every existing caller for a subsystem nothing yet needs.
// =============================================================================


// SoundChannel has no real mixing-graph state to back on this hardware
// (see above) - `volume`/`pan` are stored so get* round-trips what was set,
// but neither is actually applied to any hardware register: Vircon32 has
// no channel-group mixing stage, only per-sound-instance volume, which
// FilePlayer/SamplePlayer already expose for real.
struct SoundChannel
{
    float volume;
    float pan;
};

struct SoundSource
{
    int placeholder; // no real generic-source wrapping exists, see above
};

SoundChannel g_pd_defaultChannel = { 1.0, 0.0 };

SoundChannel* pd_impl_snd_channel_new()
{
    SoundChannel* ch = (SoundChannel*)malloc( sizeof(SoundChannel) );
    ch->volume = 1.0;
    ch->pan = 0.0;
    return ch;
}

void pd_impl_snd_channel_free( SoundChannel* ch )
{
    if( ch != NULL && ch != &g_pd_defaultChannel )
      free( ch );
}

int pd_impl_snd_channel_addSource( SoundChannel* ch, SoundSource* source )
{
    return 0;
}

int pd_impl_snd_channel_removeSource( SoundChannel* ch, SoundSource* source )
{
    return 0;
}

SoundSource* pd_impl_snd_channel_addCallbackSource( SoundChannel* ch, AudioSourceFunc* callback, void* context, int stereo )
{
    return NULL;
}

int pd_impl_snd_channel_addEffect( SoundChannel* ch, SoundEffect* effect )
{
    return 0;
}

int pd_impl_snd_channel_removeEffect( SoundChannel* ch, SoundEffect* effect )
{
    return 0;
}

void pd_impl_snd_channel_setVolume( SoundChannel* ch, float volume )
{
    if( ch != NULL ) ch->volume = volume;
}

float pd_impl_snd_channel_getVolume( SoundChannel* ch )
{
    if( ch == NULL ) return 0.0;
    return ch->volume;
}

void pd_impl_snd_channel_setPan( SoundChannel* ch, float pan )
{
    if( ch != NULL ) ch->pan = pan;
}

// PDSynthSignalValue-modulated volume/pan and dry/wet level signals all
// need PDSynthSignal, a placeholder-only struct (out of scope by design
// since day one - see pd_api_sound.h) - safe stubs.
void pd_impl_snd_channel_setVolumeModulator( SoundChannel* ch, PDSynthSignalValue* mod ) { }
PDSynthSignalValue* pd_impl_snd_channel_getVolumeModulator( SoundChannel* ch ) { return NULL; }
void pd_impl_snd_channel_setPanModulator( SoundChannel* ch, PDSynthSignalValue* mod ) { }
PDSynthSignalValue* pd_impl_snd_channel_getPanModulator( SoundChannel* ch ) { return NULL; }
PDSynthSignalValue* pd_impl_snd_channel_getDryLevelSignal( SoundChannel* ch ) { return NULL; }
PDSynthSignalValue* pd_impl_snd_channel_getWetLevelSignal( SoundChannel* ch ) { return NULL; }

// generic SoundSource vtable - never actually reachable in this shim's
// architecture (nothing hands out a real SoundSource*, see addSource/
// addCallbackSource above), wired only so a game that somehow gets a
// SoundSource* and calls through it doesn't crash.
void pd_impl_snd_source_getVolume( SoundSource* source, float* left, float* right )
{
    if( left != NULL ) *left = 0.0;
    if( right != NULL ) *right = 0.0;
}

void pd_impl_snd_source_setVolume( SoundSource* source, float left, float right )
{
}

int pd_impl_snd_source_isPlaying( SoundSource* source )
{
    return 0;
}

void pd_impl_snd_source_setFinishCallback( SoundSource* source, SndCallbackFunc* callback, void* userdata )
{
}

// top-level playdate_sound - no real audio-DSP clock, mic, or headphone-
// jack detection hardware exists to back these for real (see section
// header above).
int pd_impl_snd_getCurrentTime()
{
    return 0;
}

SoundSource* pd_impl_snd_addSource( AudioSourceFunc* callback, void* context, int stereo )
{
    return NULL; // see pd_impl_snd_channel_addCallbackSource
}

SoundChannel* pd_impl_snd_getDefaultChannel()
{
    return &g_pd_defaultChannel;
}

int pd_impl_snd_addChannel( SoundChannel* channel )
{
    return 1; // "succeeds" - there is no real mixing graph to add it to, but nothing about it fails either
}

int pd_impl_snd_removeChannel( SoundChannel* channel )
{
    return 1;
}

int pd_impl_snd_setMicCallback( RecordCallbackFunc* callback, void* context, MicSource source )
{
    return 0; // no mic input hardware/API exists on this platform at all
}

void pd_impl_snd_getHeadphoneState( int* headphone, int* mic, HeadphoneChangeFunc* callback )
{
    // no headphone-jack-detection hardware exists - always report "not connected"
    if( headphone != NULL ) *headphone = 0;
    if( mic != NULL ) *mic = 0;
}

void pd_impl_snd_setOutputsActive( int headphone, int speaker )
{
    // no separate output-routing control exists to apply this to
}

int[16] g_pd_snd_noError = "no error";

int* pd_impl_snd_getError()
{
    return g_pd_snd_noError; // no error tracking exists at the playdate_sound level - see pd_impl_file.h's geterr for the same pattern
}

int pd_impl_snd_removeSource( SoundSource* source )
{
    return 0;
}


// =============================================================================
//   WIRING
// =============================================================================


void pd_impl_sound_init( PlaydateAPI* api )
{
    // guard against the exact trap found in probes/p12_all: playdate_sound
    // has its OWN nested subsystem pointers (sample/sampleplayer/fileplayer,
    // pd_api_sound.h) that the CALLER must separately allocate and assign
    // before calling this - unlike this dialect's NULL sentinel (-1,
    // VIRCON32_C_DIALECT.md #12), an uninitialized (zero-BSS) global pointer
    // reads as 0, so the usual "if(ptr)" NULL idiom can't catch it; check
    // for exactly 0 instead. Halting here beats silently writing function
    // pointers through a garbage address, which corrupts memory and only
    // crashes much later, somewhere unrelated and far harder to diagnose -
    // which is exactly what happened the first time this was hit.
    if( (int)api->sound->sample == 0 || (int)api->sound->sampleplayer == 0 || (int)api->sound->fileplayer == 0 )
      exit(); // halts the CPU (misc.h) - no stdio/assert exists on this platform to report why

    api->sound->sample->load = &pd_impl_snd_sample_load;
    api->sound->sample->freeSample = &pd_impl_snd_sample_free;
    api->sound->sample->getLength = &pd_impl_snd_sample_getLength;
    api->sound->sample->loadIntoSample = &pd_impl_snd_sample_loadIntoSample;
    api->sound->sample->newSampleBuffer = &pd_impl_snd_sample_newSampleBuffer;
    api->sound->sample->newSampleFromData = &pd_impl_snd_sample_newSampleFromData;
    api->sound->sample->getData = &pd_impl_snd_sample_getData;
    api->sound->sample->decompress = &pd_impl_snd_sample_decompress;

    api->sound->sampleplayer->newPlayer = &pd_impl_snd_sampleplayer_new;
    api->sound->sampleplayer->freePlayer = &pd_impl_snd_sampleplayer_free;
    api->sound->sampleplayer->setSample = &pd_impl_snd_sampleplayer_setSample;
    api->sound->sampleplayer->play = &pd_impl_snd_sampleplayer_play;
    api->sound->sampleplayer->isPlaying = &pd_impl_snd_sampleplayer_isPlaying;
    api->sound->sampleplayer->stop = &pd_impl_snd_sampleplayer_stop;
    api->sound->sampleplayer->setVolume = &pd_impl_snd_sampleplayer_setVolume;
    api->sound->sampleplayer->getVolume = &pd_impl_snd_sampleplayer_getVolume;
    api->sound->sampleplayer->getLength = &pd_impl_snd_sampleplayer_getLength;
    api->sound->sampleplayer->setOffset = &pd_impl_snd_sampleplayer_setOffset;
    api->sound->sampleplayer->getOffset = &pd_impl_snd_sampleplayer_getOffset;
    api->sound->sampleplayer->setRate = &pd_impl_snd_sampleplayer_setRate;
    api->sound->sampleplayer->getRate = &pd_impl_snd_sampleplayer_getRate;
    api->sound->sampleplayer->setPlayRange = &pd_impl_snd_sampleplayer_setPlayRange;
    api->sound->sampleplayer->setPaused = &pd_impl_snd_sampleplayer_setPaused;
    api->sound->sampleplayer->setFinishCallback = &pd_impl_snd_sampleplayer_setFinishCallback;
    api->sound->sampleplayer->setLoopCallback = &pd_impl_snd_sampleplayer_setLoopCallback;

    api->sound->fileplayer->newPlayer = &pd_impl_snd_fileplayer_new;
    api->sound->fileplayer->freePlayer = &pd_impl_snd_fileplayer_free;
    api->sound->fileplayer->loadIntoPlayer = &pd_impl_snd_fileplayer_loadIntoPlayer;
    api->sound->fileplayer->play = &pd_impl_snd_fileplayer_play;
    api->sound->fileplayer->isPlaying = &pd_impl_snd_fileplayer_isPlaying;
    api->sound->fileplayer->pause = &pd_impl_snd_fileplayer_pause;
    api->sound->fileplayer->stop = &pd_impl_snd_fileplayer_stop;
    api->sound->fileplayer->setVolume = &pd_impl_snd_fileplayer_setVolume;
    api->sound->fileplayer->getVolume = &pd_impl_snd_fileplayer_getVolume;
    api->sound->fileplayer->getLength = &pd_impl_snd_fileplayer_getLength;
    api->sound->fileplayer->setOffset = &pd_impl_snd_fileplayer_setOffset;
    api->sound->fileplayer->getOffset = &pd_impl_snd_fileplayer_getOffset;
    api->sound->fileplayer->setRate = &pd_impl_snd_fileplayer_setRate;
    api->sound->fileplayer->getRate = &pd_impl_snd_fileplayer_getRate;
    api->sound->fileplayer->setLoopRange = &pd_impl_snd_fileplayer_setLoopRange;
    api->sound->fileplayer->setStopOnUnderrun = &pd_impl_snd_fileplayer_setStopOnUnderrun;
    api->sound->fileplayer->didUnderrun = &pd_impl_snd_fileplayer_didUnderrun;
    api->sound->fileplayer->setFinishCallback = &pd_impl_snd_fileplayer_setFinishCallback;
    api->sound->fileplayer->setLoopCallback = &pd_impl_snd_fileplayer_setLoopCallback;
    api->sound->fileplayer->fadeVolume = &pd_impl_snd_fileplayer_fadeVolume;
    api->sound->fileplayer->setBufferLength = &pd_impl_snd_fileplayer_setBufferLength;

    // top-level playdate_sound fields live directly on api->sound, which is
    // always allocated by any caller of pd_impl_sound_init - no nested-
    // pointer guard needed for these, unlike channel/source below.
    api->sound->getCurrentTime = &pd_impl_snd_getCurrentTime;
    api->sound->addSource = &pd_impl_snd_addSource;
    api->sound->getDefaultChannel = &pd_impl_snd_getDefaultChannel;
    api->sound->addChannel = &pd_impl_snd_addChannel;
    api->sound->removeChannel = &pd_impl_snd_removeChannel;
    api->sound->setMicCallback = &pd_impl_snd_setMicCallback;
    api->sound->getHeadphoneState = &pd_impl_snd_getHeadphoneState;
    api->sound->setOutputsActive = &pd_impl_snd_setOutputsActive;
    api->sound->getError = &pd_impl_snd_getError;
    api->sound->removeSource = &pd_impl_snd_removeSource;

    // playdate_sound_channel/playdate_sound_source are nested subsystem
    // pointers, same contract as sample/sampleplayer/fileplayer (see this
    // function's own top comment) - but soft-guarded (skip, don't exit())
    // since no existing caller allocates them yet, unlike those three.
    if( (int)api->sound->channel != 0 )
    {
        api->sound->channel->newChannel = &pd_impl_snd_channel_new;
        api->sound->channel->freeChannel = &pd_impl_snd_channel_free;
        api->sound->channel->addSource = &pd_impl_snd_channel_addSource;
        api->sound->channel->removeSource = &pd_impl_snd_channel_removeSource;
        api->sound->channel->addCallbackSource = &pd_impl_snd_channel_addCallbackSource;
        api->sound->channel->addEffect = &pd_impl_snd_channel_addEffect;
        api->sound->channel->removeEffect = &pd_impl_snd_channel_removeEffect;
        api->sound->channel->setVolume = &pd_impl_snd_channel_setVolume;
        api->sound->channel->getVolume = &pd_impl_snd_channel_getVolume;
        api->sound->channel->setVolumeModulator = &pd_impl_snd_channel_setVolumeModulator;
        api->sound->channel->getVolumeModulator = &pd_impl_snd_channel_getVolumeModulator;
        api->sound->channel->setPan = &pd_impl_snd_channel_setPan;
        api->sound->channel->setPanModulator = &pd_impl_snd_channel_setPanModulator;
        api->sound->channel->getPanModulator = &pd_impl_snd_channel_getPanModulator;
        api->sound->channel->getDryLevelSignal = &pd_impl_snd_channel_getDryLevelSignal;
        api->sound->channel->getWetLevelSignal = &pd_impl_snd_channel_getWetLevelSignal;
    }

    if( (int)api->sound->source != 0 )
    {
        api->sound->source->getVolume = &pd_impl_snd_source_getVolume;
        api->sound->source->setVolume = &pd_impl_snd_source_setVolume;
        api->sound->source->isPlaying = &pd_impl_snd_source_isPlaying;
        api->sound->source->setFinishCallback = &pd_impl_snd_source_setFinishCallback;
    }
}


// *****************************************************************************
    #endif
// *****************************************************************************
