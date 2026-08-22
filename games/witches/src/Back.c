// Back.c - 背景
//

// 内部関数
//
void BackUnload(Back* back);
void BackDraw(Back* back);
void BackLoop(Back* back);
bool BackSetLight(int x, int y, int color);

// 内部変数
//
int*[kBackColorSize] backAnimationNames = {
    "0", "1", "2", "3", "4", "5", "6", "7", "8",
};


// 背景を初期化する
//
void BackInitialize(void)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (sizeof (Back) > kActorBlockSize) {
        playdate->system->error("back actor size is over.");
    }
}

// 背景を読み込む
//
void BackLoad(void)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    Back* back = (Back*)ActorLoad((ActorFunction*)&BackLoop, kGamePriorityBack);
    if (back == NULL) {
        playdate->system->error("back actor is not loaded.");
    }

    ActorSetUnload(&back->actor, (ActorFunction*)&BackUnload);
    ActorSetTag(&back->actor, kGameTagBack);

    back->colors = playdate->system->realloc(NULL, kBackSizeX * kBackSizeY * sizeof (int));
    if (back->colors == NULL) {
        playdate->system->error("color array is not created.");
    }

    for (int y = 0; y < kBackSizeY; y++) {
        for (int x = 0; x < kBackSizeX; x++) {
            back->colors[y * kBackSizeX + x] = kBackColorDark;
        }
    }

    for (int x = 0; x < kBackSizeX; x++) {
        back->heads[x] = kBackSizeY;
    }
    for (int x = 0; x < kBackSizeX; x++) {
        back->speeds[x] = 0;
    }

    back->scoreLight = 0;
    back->scoreDark = kBackSizeX * kBackSizeY * kBackColorDark;

    back->animations = playdate->system->realloc(NULL, kBackSizeX * kBackSizeY * sizeof (AsepriteSpriteAnimation));
    if (back->animations == NULL) {
        playdate->system->error("sprite animation is not created.");
    }
}

// 背景を解放する
//
void BackUnload(Back* back)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (back->colors != NULL) {
        playdate->system->realloc(back->colors, 0);
    }
    if (back->animations != NULL) {
        playdate->system->realloc(back->animations, 0);
    }
}

// 背景を描画する
//
void BackDraw(Back* back)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    // 性能上の実対策: 元の実装は 50x25=1250 マスすべてを毎フレーム個別に
    // AsepriteDrawSpriteAnimation (= 1 GPU drawBitmap 呼び出し) していた
    // - 実測で CPU 42-100% に張り付き、announce の 2.5 秒表示が実時間で
    // 何倍もかかるほど深刻だった (詳細は CLAUDE.md / README 参照)。
    // "back" スプライトの 9 段階タイルのうち kBackColorLight(0) は完全な
    // 白無地、kBackColorDark(8) は完全な黒無地であることをピクセルで直接
    // 確認済み (中間の 1-7 段階だけが実際にディザ模様) - この 2 色に限り
    // 同色が横に連続するランを 1 回の fillRect にまとめても見た目は
    // 一切変わらない (ディザ段階は元のまま 1 マスずつ描画するので、その
    // 見た目も無変更)。盤面はゲーム開始直後ほぼ全面が真っ黒 (kBackColorDark)
    // なので、このケースで最大の効果がある。
    playdate->graphics->setDrawMode(kDrawModeCopy);
    for (int y = 0; y < kBackSizeY; y++) {
        int x = 0;
        while (x < kBackSizeX) {
            int color = back->colors[y * kBackSizeX + x];
            if (color == kBackColorLight || color == kBackColorDark) {
                int runEnd = x + 1;
                while (runEnd < kBackSizeX && back->colors[y * kBackSizeX + runEnd] == color) {
                    runEnd = runEnd + 1;
                }
                LCDColor fillColor = kColorWhite;
                if (color == kBackColorDark) {
                    fillColor = kColorBlack;
                }
                playdate->graphics->fillRect(x * kBackSizePixel, y * kBackSizePixel, (runEnd - x) * kBackSizePixel, kBackSizePixel, fillColor);
                x = runEnd;
            } else {
                AsepriteDrawSpriteAnimation(&back->animations[y * kBackSizeX + x], x * kBackSizePixel, y * kBackSizePixel, kDrawModeCopy, kBitmapUnflipped);
                x = x + 1;
            }
        }
    }
}

// 背景が待機する
//
void BackLoop(Back* back)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (back->actor.state == 0) {
        for (int y = 0; y < kBackSizeY; y++) {
            for (int x = 0; x < kBackSizeX; x++) {
                AsepriteStartSpriteAnimation(&back->animations[y * kBackSizeX + x], "back", backAnimationNames[back->colors[y * kBackSizeX + x]], false);
            }
        }
        ++back->actor.state;
    }

    if (GameIsPlay()) {
        for (int x = 0; x < kBackSizeX; x++) {
            int y = back->heads[x];
            if (y < kBackSizeY) {
                ++back->speeds[x];
                if (back->speeds[x] >= kBackSpeed - (y & 0x01)) { // 難易度調整
                    if (back->colors[y * kBackSizeX + x] < kBackColorDark) {
                        ++back->colors[y * kBackSizeX + x];
                        ++back->scoreDark;
                        --back->scoreLight;
                        AsepriteStartSpriteAnimation(&back->animations[y * kBackSizeX + x], "back", backAnimationNames[back->colors[y * kBackSizeX + x]], false);
                    } else {
                        ++back->heads[x];
                    }
                    back->speeds[x] = 0;
                }
            }
        }
    }

    for (int y = 0; y < kBackSizeY; y++) {
        for (int x = 0; x < kBackSizeX; x++) {
            AsepriteUpdateSpriteAnimation(&back->animations[y * kBackSizeX + x]);
        }
    }

    ActorSetDraw(&back->actor, (ActorFunction*)&BackDraw, kGameOrderBack);
}

// 闇を明るくする
//
bool BackIsDarkThenLight(int x, int y)
{
    Back* back = (Back*)ActorFindWithTag(kGameTagBack);
    if (back == NULL) {
        return false;
    }

    x /= kBackSizePixel;
    y /= kBackSizePixel;

    bool result = false;
    if (BackSetLight(x + 0, y + 0, kBackColorDark)) {
        BackSetLight(x - 1, y + 0, kBackColorDark / 2);
        BackSetLight(x + 1, y + 0, kBackColorDark / 2);
        BackSetLight(x + 0, y - 1, kBackColorDark / 2);
        BackSetLight(x + 0, y + 1, kBackColorDark / 2);
        BackSetLight(x - 1, y - 1, kBackColorDark / 4);
        BackSetLight(x + 1, y - 1, kBackColorDark / 4);
        BackSetLight(x - 1, y + 1, kBackColorDark / 4);
        BackSetLight(x + 1, y + 1, kBackColorDark / 4);
        result = true;
    }
    if (0 <= x && x < kBackSizeX && 0 <= y && y < kBackSizeY) {
        if (back->colors[y * kBackSizeX + x] > kBackColorLight) {
            back->colors[y * kBackSizeX + x] = kBackColorLight;
            AsepriteStartSpriteAnimation(&back->animations[y * kBackSizeX + x], "back", backAnimationNames[back->colors[y * kBackSizeX + x]], false);
        }
    }

    return result;
}
bool BackSetLight(int x, int y, int color)
{
    Back* back = (Back*)ActorFindWithTag(kGameTagBack);
    if (back == NULL) {
        return false;
    }

    bool result = false;
    int score = 0;
    if (0 <= x && x < kBackSizeX && 0 <= y && y < kBackSizeY) {
        if (back->colors[y * kBackSizeX + x] > 0) {
            if (back->colors[y * kBackSizeX + x] >= color) {
                score += color;
                back->colors[y * kBackSizeX + x] -= color;
            } else {
                score += back->colors[y * kBackSizeX + x];
                back->colors[y * kBackSizeX + x] = 0;
            }
            if (back->heads[x] > y) {
                back->heads[x] = y;
                back->speeds[x] = 0;
            }
            back->scoreLight += score;
            back->scoreDark -= score;
            AsepriteStartSpriteAnimation(&back->animations[y * kBackSizeX + x], "back", backAnimationNames[back->colors[y * kBackSizeX + x]], false);
            result = true;
        }
    }

    return result;
}

// スコアを取得する
//
int BackGetScoreLight(void)
{
    Back* back = (Back*)ActorFindWithTag(kGameTagBack);
    if (back != NULL) {
        return back->scoreLight;
    }
    return 0;
}
int BackGetScoreDark(void)
{
    Back* back = (Back*)ActorFindWithTag(kGameTagBack);
    if (back != NULL) {
        return back->scoreDark;
    }
    return 0;
}
