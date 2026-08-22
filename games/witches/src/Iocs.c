// Iocs.c - 入出力制御システム
//

// 内部関数
//
void IocsInitializeFont(void);
void IocsInitializeScreen(void);
void IocsInitializeButton(void);
void IocsUpdateButton(void);
void IocsInitializeCrank(void);
void IocsUpdateCrank(void);
void IocsInitializeKeycode(void);
void IocsClearKeycode(void);
void IocsSetKeycode(int keycode);
void IocsInitializeAudio(void);
void IocsFadeAudioMusicCallback(SoundSource* c, void* userdata);
void IocsInitializeRandom(void);

// 内部変数
//
Iocs* iocs = NULL;
int*[kIocsFontSize] fontPaths = {
    "fonts/font-0",
    "fonts/misaki_gothic",
    "fonts/font-game",
};
int*[kIocsAudioSystemSampleSize] audioPaths = {
    "sounds/null",
    "sounds/pipo",
    "sounds/pi",
    "sounds/po",
};


// 入出力制御システムを初期化する
//
void IocsInitialize(PlaydateAPI* playdate)
{
    iocs = playdate->system->realloc(NULL, sizeof (Iocs));
    if (iocs == NULL) {
        playdate->system->error("iocs instance is not created.");
        return;
    }
    memset(iocs, 0, sizeof (Iocs));

    iocs->playdate = playdate;

    playdate->display->setRefreshRate(kIocsFrameRate);

    IocsInitializeFont();
    IocsInitializeScreen();
    IocsInitializeButton();
    IocsInitializeCrank();
    IocsInitializeKeycode();
    IocsInitializeAudio();
    IocsInitializeRandom();
}

// 入出力制御システムインスタンスを取得する
//
Iocs* IocsGetInstance(void)
{
    return iocs;
}

// Playdate インスタンスを取得する
//
PlaydateAPI* IocsGetPlaydate(void)
{
    if (iocs != NULL) {
        return iocs->playdate;
    }
    return NULL;
}

// イベントを処理する
//
void IocsEventHandler(PDSystemEvent event, int arg)
{
    if (event == kEventKeyPressed) {
        IocsSetKeycode(arg);
    }
}

// 入出力制御システムの更新を開始する
//
void IocsUpdateBegin(void)
{
    IocsUpdateButton();
    IocsUpdateCrank();
}

// 入出力制御システムの更新を終了する
//
void IocsUpdateEnd(void)
{
    IocsClearKeycode();
}

// フレームレートを取得する
//
int IocsGetFrameRate(void)
{
    return kIocsFrameRate;
}
int IocsGetFrameMillisecond(void)
{
    return kIocsFrameMillisecond;
}

// フォントを初期化する
//
void IocsInitializeFont(void)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    int* error;
    for (int i = 0; i < kIocsFontSize; i++) {
        iocs->fonts[i] = playdate->graphics->loadFont(fontPaths[i], &error);
        if (iocs->fonts[i] == NULL) {
            playdate->system->error("font is not loaded.");
            return;
        }
    }
}

// フォントを設定する
//
void IocsSetFont(int font)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    playdate->graphics->setFont(iocs->fonts[font]);
}

// フォントの高さを取得する
//
int IocsGetFontHeight(int font)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return 0;
    }

    return playdate->graphics->getFontHeight(iocs->fonts[font]);
}

// テキストの幅を取得する
//
int IocsGetTextWidth(int font, int* text)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return 0;
    }

    return playdate->graphics->getTextWidth(iocs->fonts[font], text, strlen(text), kUTF8Encoding, 0);
}

// 画面を初期化する
//
void IocsInitializeScreen(void)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    playdate->display->setInverted(false);
    playdate->display->setScale(1);
    playdate->display->setOffset(0, 0);
    playdate->graphics->setBackgroundColor(kColorBlack);

    iocs->screenColor = kColorBlack;
}

// 画面の色を設定する
//
void IocsSetScreenColor(LCDColor color)
{
    iocs->screenColor = color;
}

// 画面をクリアする
//
void IocsClearScreen(void)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    playdate->graphics->setDrawMode(kDrawModeCopy);
    playdate->graphics->setDrawOffset(0, 0);
    playdate->graphics->clearClipRect();
    if (iocs->screenColor != kColorClear) {
        playdate->graphics->clear(iocs->screenColor);
    }
}

// ボタンを初期化する
//
void IocsInitializeButton(void)
{
    iocs->buttonPush = 0;
    iocs->buttonEdge = 0;
    iocs->buttonRepeat = 0;
    for (int i = 0; i < kIocsButtonSize; i++) {
        iocs->buttonRepeatCounts[i] = 0;
    }
    iocs->buttonRepeatCountDelay = 15;
    iocs->buttonRepeatCountInterval = 1;
}

// ボタンを更新する
//
void IocsUpdateButton(void)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    PDButtons current, pushed;
    playdate->system->getButtonState(&current, &pushed, NULL);
    iocs->buttonPush = current;
    iocs->buttonEdge = pushed;
    iocs->buttonRepeat = 0;

    for (int i = 0; i < kIocsButtonSize; i++) {
        if ((iocs->buttonPush & (1 << i)) != 0) {
            ++iocs->buttonRepeatCounts[i];
            if (iocs->buttonRepeatCounts[i] > iocs->buttonRepeatCountDelay + iocs->buttonRepeatCountInterval) {
                iocs->buttonRepeatCounts[i] = iocs->buttonRepeatCountDelay;
            }
            if (iocs->buttonRepeatCounts[i] == 1 || iocs->buttonRepeatCounts[i] == iocs->buttonRepeatCountDelay) {
                iocs->buttonRepeat |= (1 << i);
            }
        } else {
            iocs->buttonRepeatCounts[i] = 0;
        }
    }
}

// ボタンを取得する
//
bool IocsIsButtonPush(PDButtons button)
{
    if ((iocs->buttonPush & button) != 0) {
        return true;
    }
    return false;
}
bool IocsIsButtonEdge(PDButtons button)
{
    if ((iocs->buttonEdge & button) != 0) {
        return true;
    }
    return false;
}
bool IocsIsButtonRepeat(PDButtons button)
{
    if ((iocs->buttonRepeat & button) != 0) {
        return true;
    }
    return false;
}

// クランクを初期化する
//
void IocsInitializeCrank(void)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    iocs->crankAngle = playdate->system->getCrankAngle();
    iocs->crankChange = playdate->system->getCrankChange();
}

// クランクを更新する
//
void IocsUpdateCrank(void)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    iocs->crankAngle = playdate->system->getCrankAngle();
    iocs->crankChange = playdate->system->getCrankChange();
}

// クランクを取得する
//
float IocsGetCrankAngle(void)
{
    return iocs->crankAngle;
}
float IocsGetCrankChange(void)
{
    return iocs->crankChange;
}

// キーコードを初期化する
//
void IocsInitializeKeycode(void)
{
    IocsClearKeycode();
}

// キーコードをクリアする
//
void IocsClearKeycode(void)
{
    for (int i = 0; i < kIocsKeycodeSize; i++) {
        iocs->keycodePresseds[i] = false;
    }
}

// キーコードをリングバッファに設定する
//
void IocsSetKeycode(int keycode)
{
    if (keycode < kIocsKeycodeSize) {
        iocs->keycodePresseds[keycode] = true;
    }
}

// キーコードが押されているかどうかを判定する
//
bool IocsIsKeycodePressed(int keycode)
{
    if (keycode < kIocsKeycodeSize) {
        return iocs->keycodePresseds[keycode];
    }
    return false;
}

// オーディオを初期化する
//
// 実機の getData/getLength 診断ログ (logToConsole の %-書式呼び出し) は
// gameplay に関与しない純粋なデバッグ出力で、このプラットフォームには
// variadic な logToConsole が無い (CLAUDE.md 既知の恒久的な制限) ため
// まるごと省略した。audioSystemFrames/audioEffectFrames (フレーム数)
// も、実際に使われる setPlayRange 呼び出し自体が upstream 側で既に
// コメントアウトされていたので不要 - フィールドごと落とした。
//
void IocsInitializeAudio(void)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    for (int i = 0; i < kIocsAudioSystemSampleSize; i++) {
        iocs->audioSystemSamples[i] = playdate->sound->sample->load(audioPaths[i]);
        if (iocs->audioSystemSamples[i] == NULL) {
            playdate->system->error("system audio sample is not loaded.");
            return;
        }
    }
    iocs->audioSystemPlayer = playdate->sound->sampleplayer->newPlayer();
    if (iocs->audioSystemPlayer == NULL) {
        playdate->system->error("system sample player is not created.");
        return;
    }

    for (int i = 0; i < kIocsAudioEffectSampleSize; i++) {
        iocs->audioEffectSamples[i] = NULL;
    }
    for (int i = 0; i < kIocsAudioEffectPlayerSize; i++) {
        iocs->audioEffectPlayers[i] = playdate->sound->sampleplayer->newPlayer();
        if (iocs->audioEffectPlayers[i] == NULL) {
            playdate->system->error("effect sample player is not created.");
            return;
        }
    }

    iocs->audioMusicPlayer = NULL;
}

// システムオーディオを再生する
//
void IocsPlayAudioSystem(int sample, int repeat)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (iocs->audioSystemPlayer != NULL) {
        playdate->sound->sampleplayer->setSample(iocs->audioSystemPlayer, iocs->audioSystemSamples[sample]);
        playdate->sound->sampleplayer->setVolume(iocs->audioSystemPlayer, 1.0, 1.0);
        playdate->sound->sampleplayer->play(iocs->audioSystemPlayer, repeat, 1.0);
    }
}

// システムオーディオを停止する
//
void IocsStopAudioSystem(void)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (iocs->audioSystemPlayer != NULL) {
        if (playdate->sound->sampleplayer->isPlaying(iocs->audioSystemPlayer) != 0) {
            playdate->sound->sampleplayer->stop(iocs->audioSystemPlayer);
        }
    }
}

// エフェクトオーディオを読み込む
//
void IocsLoadAudioEffects(int** paths, int size)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (size > kIocsAudioEffectSampleSize) {
        playdate->system->error("effect audio entry is over.");
        return;
    }
    for (int i = 0; i < size; i++) {
        iocs->audioEffectSamples[i] = playdate->sound->sample->load(paths[i]);
        if (iocs->audioEffectSamples[i] == NULL) {
            playdate->system->error("effect audio sample is not loaded.");
            return;
        }
    }
}

// エフェクトオーディオを解放する
//
void IocsUnloadAllAudioEffects(void)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    for (int i = 0; i < kIocsAudioEffectSampleSize; i++) {
        if (iocs->audioEffectSamples[i] != NULL) {
            playdate->sound->sample->freeSample(iocs->audioEffectSamples[i]);
            iocs->audioEffectSamples[i] = NULL;
        }
    }
}

// エフェクトオーディオを再生する
//
int IocsPlayAudioEffect(int sample, int repeat)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return -1;
    }

    int player = 0;
    while (player < kIocsAudioEffectPlayerSize) {
        if (playdate->sound->sampleplayer->isPlaying(iocs->audioEffectPlayers[player]) == 0) {
            playdate->sound->sampleplayer->setSample(iocs->audioEffectPlayers[player], iocs->audioEffectSamples[sample]);
            playdate->sound->sampleplayer->setVolume(iocs->audioEffectPlayers[player], 1.0, 1.0);
            playdate->sound->sampleplayer->play(iocs->audioEffectPlayers[player], repeat, 1.0);
            break;
        }
        ++player;
    }
    if (player < kIocsAudioEffectPlayerSize) {
        return player;
    }
    return -1;
}

// エフェクトオーディオを停止する
//
void IocsStopAudioEffect(int player)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (0 <= player && player < kIocsAudioEffectPlayerSize) {
        if (playdate->sound->sampleplayer->isPlaying(iocs->audioEffectPlayers[player]) != 0) {
            playdate->sound->sampleplayer->stop(iocs->audioEffectPlayers[player]);
        }
    }
}
void IocsStopAllAudioEffects(void)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    for (int i = 0; i < kIocsAudioEffectPlayerSize; i++) {
        if (playdate->sound->sampleplayer->isPlaying(iocs->audioEffectPlayers[i]) != 0) {
            playdate->sound->sampleplayer->stop(iocs->audioEffectPlayers[i]);
        }
    }
}

// ミュージックオーディオを再生する
//
void IocsPlayAudioMusic(int* path, int repeat)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (iocs->audioMusicPlayer != NULL) {
        playdate->sound->fileplayer->stop(iocs->audioMusicPlayer);
        playdate->sound->fileplayer->freePlayer(iocs->audioMusicPlayer);
        iocs->audioMusicPlayer = NULL;
    }
    iocs->audioMusicPlayer = playdate->sound->fileplayer->newPlayer();
    if (iocs->audioMusicPlayer == NULL) {
        playdate->system->error("music file player is not created.");
        return;
    }
    playdate->sound->fileplayer->loadIntoPlayer(iocs->audioMusicPlayer, path);
    playdate->sound->fileplayer->setVolume(iocs->audioMusicPlayer, 1.0, 1.0);
    playdate->sound->fileplayer->play(iocs->audioMusicPlayer, repeat);
}

// ミュージックオーディオを停止する
//
void IocsStopAudioMusic(float fade)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (fade == 0) {
        playdate->sound->fileplayer->stop(iocs->audioMusicPlayer);
        playdate->sound->fileplayer->freePlayer(iocs->audioMusicPlayer);
        iocs->audioMusicPlayer = NULL;
    } else {
        int len = (int)(fade * (float)kIocsAudioMusicSampleRate);
        playdate->sound->fileplayer->fadeVolume(iocs->audioMusicPlayer, 0.0, 0.0, len, &IocsFadeAudioMusicCallback, NULL);
    }
}
void IocsFadeAudioMusicCallback(SoundSource* c, void* userdata)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    playdate->sound->fileplayer->stop(iocs->audioMusicPlayer);
}

// 乱数を初期化する
//
void IocsInitializeRandom(void)
{
    // upstream uses the uint32_t literal 2463534242 (a classic xorshift32
    // seed constant) - this dialect has no unsigned/64-bit type, only a
    // 32-bit signed int, so the literal is written as its equivalent
    // two's-complement negative value (2463534242 - 2^32) instead. The
    // xorshift algorithm below only does bitwise XOR/shift on the raw bit
    // pattern, never a magnitude comparison, so this is bit-for-bit
    // identical behavior, not an approximation.
    iocs->xorshift.seed = -1831433054;
}

// 乱数の種を初期化する
//
void IocsSetRandomSeed(XorShift* xorshift, int seed)
{
    if (xorshift == NULL) {
        xorshift = &iocs->xorshift;
    }
    xorshift->seed = seed;
}

// 乱数を取得する
//
int IocsGetRandomNumber(XorShift* xorshift)
{
    if (xorshift == NULL) {
        xorshift = &iocs->xorshift;
    }
    int value = xorshift->seed;
    value = value ^ (value << 13);
    value = value ^ (value >> 17);
    value = value ^ (value << 5);
    xorshift->seed = value;
    return value & 0x7fffffff;
}
int IocsGetRandomRange(XorShift* xorshift, int minimum, int maximum)
{
    return (IocsGetRandomNumber(xorshift) % (maximum - minimum + 1)) + minimum;
}
bool IocsGetRandomBool(XorShift* xorshift)
{
    if ((IocsGetRandomNumber(xorshift) & 0x10) != 0) {
        return true;
    }
    return false;
}
