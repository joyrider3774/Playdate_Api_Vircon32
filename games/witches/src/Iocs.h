// Iocs.h - 入出力制御システム
//
#ifndef IOCS_H
#define IOCS_H

// フレームレート
//
#define kIocsFrameRate 30
#define kIocsFrameMillisecond (1000 / kIocsFrameRate)

// フォント
//
#define kIocsFontSystem 0
#define kIocsFontJapanese 1
#define kIocsFontGame 2
#define kIocsFontSize 3

// ボタン
//
#define kIocsButtonLeft 0
#define kIocsButtonRight 1
#define kIocsButtonUp 2
#define kIocsButtonDown 3
#define kIocsButtonB 4
#define kIocsButtonA 5
#define kIocsButtonSize 6

// キーコード
//
#define kIocsKeycodeSize 256

// オーディオ
//
#define kIocsAudioSystemSampleNull 0
#define kIocsAudioSystemSamplePipo 1
#define kIocsAudioSystemSamplePi 2
#define kIocsAudioSystemSamplePo 3
#define kIocsAudioSystemSampleSize 4

#define kIocsAudioEffectSampleSize 16
#define kIocsAudioEffectPlayerSize 8

#define kIocsAudioMusicSampleRate 44100

// 乱数
//
struct XorShift {
    int seed;
};

// 入出力制御システム
//
struct Iocs {

    // Playdate
    PlaydateAPI* playdate;

    // フォント
    LCDFont*[kIocsFontSize] fonts;

    // 画面
    LCDColor screenColor;

    // ボタン
    PDButtons buttonPush;
    PDButtons buttonEdge;
    PDButtons buttonRepeat;
    int[kIocsButtonSize] buttonRepeatCounts;
    int buttonRepeatCountDelay;
    int buttonRepeatCountInterval;

    // クランク
    float crankAngle;
    float crankChange;

    // キーコード
    bool[kIocsKeycodeSize] keycodePresseds;

    // オーディオ
    AudioSample*[kIocsAudioSystemSampleSize] audioSystemSamples;
    SamplePlayer* audioSystemPlayer;
    AudioSample*[kIocsAudioEffectSampleSize] audioEffectSamples;
    SamplePlayer*[kIocsAudioEffectPlayerSize] audioEffectPlayers;
    FilePlayer* audioMusicPlayer;

    // 乱数
    XorShift xorshift;

};


// 外部関数
//
void IocsInitialize(PlaydateAPI* playdate);
Iocs* IocsGetInstance(void);
PlaydateAPI* IocsGetPlaydate(void);
void IocsEventHandler(PDSystemEvent event, int arg);
void IocsUpdateBegin(void);
void IocsUpdateEnd(void);
int IocsGetFrameRate(void);
int IocsGetFrameMillisecond(void);
void IocsSetFont(int font);
int IocsGetFontHeight(int font);
int IocsGetTextWidth(int font, int* text);
void IocsSetScreenColor(LCDColor color);
void IocsClearScreen(void);
bool IocsIsButtonPush(PDButtons button);
bool IocsIsButtonEdge(PDButtons button);
bool IocsIsButtonRepeat(PDButtons button);
float IocsGetCrankAngle(void);
float IocsGetCrankChange(void);
bool IocsIsKeycodePressed(int keycode);
void IocsPlayAudioSystem(int sample, int repeat);
void IocsStopAudioSystem(void);
void IocsLoadAudioEffects(int** paths, int size);
void IocsUnloadAllAudioEffects(void);
int IocsPlayAudioEffect(int sample, int repeat);
void IocsStopAudioEffect(int player);
void IocsStopAllAudioEffects(void);
void IocsPlayAudioMusic(int* path, int repeat);
void IocsStopAudioMusic(float fade);
void IocsSetRandomSeed(XorShift* xorshift, int seed);
int IocsGetRandomNumber(XorShift* xorshift);
int IocsGetRandomRange(XorShift* xorshift, int minimum, int maximum);
bool IocsGetRandomBool(XorShift* xorshift);

#endif
