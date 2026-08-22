// Aseprite.c - Aseprite library (REWRITTEN for this port)
//
// THE CENTRAL ARCHITECTURAL PROBLEM this file solves: real upstream
// Aseprite.c is a hand-rolled runtime JSON parser - AsepriteLoadSprite()
// calls playdate->file->open()+playdate->file->read() on an arbitrary
// "images/<name>.json" path, then drives playdate->json->decode() with a
// full set of decoder callbacks to build a frame table (each frame an
// arbitrary PACKED/TRIMMED rect within a shared atlas PNG - NOT a uniform
// grid, confirmed by inspecting the real .json files directly) plus named
// animation tags (from/to frame ranges). This shim has NO filesystem at all
// (CLAUDE.md point 3 - no pd->file->open() of an arbitrary game-chosen
// path) and nothing calls pd->json->decode() anywhere else in this project
// for exactly that reason.
//
// THE FIX: tools/gen_sprites.py parses every real, unmodified
// assets/images/*.json export ONCE, at BUILD time, into src/sprite_data.h -
// a plain C table of exactly the same numbers (spriteSourceSize/sourceSize/
// duration per frame, name/from/to per tag) plus a matching set of
// Aspr_RegisterAllFrames() calls that register each frame's exact packed
// rect as its own Vircon32 GPU region (pd_impl_gfx_registerBitmap() - the
// same asset-registration-bridge pattern every other port in this project
// already uses for bitmaps/fonts/sounds, see shim/pd_impl_bitmap.h's own
// header comment). AsepriteLoadSprite() below then does what every other
// port's own runtime bitmap loading already does: look up the static
// per-sprite definition table by name, and call the REAL
// playdate->graphics->loadBitmap() (a simple registry lookup on this shim,
// not a real disk read) once per frame to get its LCDBitmap*. No JSON
// parsing, no file I/O, anywhere in this file, at runtime.
//
// This is a genuine, faithful adaptation of a runtime capability into this
// platform's build-time asset model, not a simplification of the ANIMATION
// behavior itself - every frame's exact trimmed rect, draw offset
// (spriteSourceSize), pivot math (sourceSize), per-frame duration, and
// named tag range is preserved exactly as Aseprite exported it. Animation
// timing (AsepriteUpdateSpriteAnimation) is untouched from upstream - still
// driven by real wall-clock milliseconds via IocsGetFrameMillisecond().
//
// Dropped: the whole two-pass JSON decode dance (pass 1 counts array
// sizes, pass 2 fills them - needed only because a JSON stream can't be
// rewound cheaply); the "bug workaround" indexLast/pass bookkeeping;
// AsepriteLoadSpriteJson/UnloadSpriteJson (arbitrary-path variant - never
// called anywhere in this game's own source, confirmed by grep, and has no
// meaningful equivalent without a filesystem); the per-frame bitmap
// dedup-by-identical-rect optimization (a RAM-saving trick for real
// Playdate's heap-backed LCDBitmap - this shim's LCDBitmap is a tiny
// (textureID,region,width,height) struct either way, so deduping saves
// nothing here and was dropped for simplicity).

// 内部関数
//
AsepriteSprite* AsepriteFindSprite(int* name);
void AsepriteFreeSprite(AsepriteSprite* sprite);
AsepriteSpriteDef* AsepriteFindSpriteDef(int* name);
void AsepriteBuildFramePath(int* out, int* spriteName, int index);

// 内部変数
//
AsepriteController* asepriteController = NULL;


// Aseprite を初期化する
//
void AsepriteInitialize(int* spritePath)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    asepriteController = playdate->system->realloc(NULL, sizeof (AsepriteController));
    if (asepriteController == NULL) {
        playdate->system->error("aseprite controller instance is not created.");
        return;
    }
    memset(asepriteController, 0, sizeof (AsepriteController));

    // 全フレームの GPU リージョン登録は main.c から WitchesRegisterAssets()
    // 経由で一度だけ行われる (IocsInitialize() が同じ eventHandler の中で
    // フォント/サウンドの loadFont()/sample->load() を先に呼ぶため、この
    // AsepriteInitialize() より前に済ませておく必要がある - sprite_data.h/
    // vircon_assets.c を参照)
}

// スプライト定義 (sprite_data.h の静的テーブル) を名前で検索する
//
AsepriteSpriteDef* AsepriteFindSpriteDef(int* name)
{
    AsepriteSpriteDef* def = NULL;
    for (int i = 0; i < ASPR_SPRITE_DEF_COUNT; i++) {
        if (strcmp(g_aspriteSpriteDefs[i].name, name) == 0) {
            def = &g_aspriteSpriteDefs[i];
            break;
        }
    }
    return def;
}

// フレームのビットマップ検索パスを組み立てる ("images/<name>/<index>" -
// Aspr_RegisterAllFrames が登録したのと同じキー)
//
void AsepriteBuildFramePath(int* out, int* spriteName, int index)
{
    int[16] number;
    strcpy(out, "images/");
    strcat(out, spriteName);
    strcat(out, "/");
    itoa(index, number, 10);
    strcat(out, number);
}

// スプライトを読み込む
//
void AsepriteLoadSprite(int* spriteName)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    // スプライトの登録
    AsepriteSprite* sprite = NULL;
    for (int i = 0; i < kAsepriteSpriteEntry; i++) {
        if (asepriteController->sprites[i].name[0] == 0) {
            sprite = &asepriteController->sprites[i];
            break;
        }
    }
    if (sprite == NULL) {
        playdate->system->error("sprite is not entry.");
        return;
    }
    memset(sprite, 0, sizeof (AsepriteSprite));

    // 定義の検索
    AsepriteSpriteDef* def = AsepriteFindSpriteDef(spriteName);
    if (def == NULL) {
        playdate->system->error("sprite def is not found.");
        return;
    }

    // フレームの作成
    sprite->frameSize = def->frameCount;
    sprite->frames = playdate->system->realloc(NULL, sprite->frameSize * sizeof (AsepriteSpriteFrame));
    if (sprite->frames == NULL) {
        playdate->system->error("sprite frames not allocated.");
        return;
    }
    for (int i = 0; i < sprite->frameSize; i++) {
        AsepriteFrameDef* fd = &def->frames[i];
        sprite->frames[i].spriteSourceSize.x = fd->ssx;
        sprite->frames[i].spriteSourceSize.y = fd->ssy;
        sprite->frames[i].spriteSourceSize.w = fd->ssw;
        sprite->frames[i].spriteSourceSize.h = fd->ssh;
        sprite->frames[i].sourceWidth = fd->srcw;
        sprite->frames[i].sourceHeight = fd->srch;
        sprite->frames[i].duration = fd->duration;

        int[48] path;
        AsepriteBuildFramePath(path, spriteName, i);
        int* error;
        sprite->frames[i].bitmap = playdate->graphics->loadBitmap(path, &error);
        if (sprite->frames[i].bitmap == NULL) {
            playdate->system->error("sprite frame bitmap is not loaded.");
            return;
        }
    }

    // タグ (所有権なし - 生成テーブルを直接指す)
    sprite->tags = def->tags;
    sprite->tagSize = def->tagCount;

    // 名前の設定
    strcpy(sprite->name, spriteName);
}
void AsepriteLoadSpriteList(int** spriteNames, int entry)
{
    for (int i = 0; i < entry; i++) {
        AsepriteLoadSprite(spriteNames[i]);
    }
}

// スプライトを解放する
//
void AsepriteFreeSprite(AsepriteSprite* sprite)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (sprite != NULL && sprite->name[0] != 0) {

        // フレームのビットマップと配列の解放 (tags は解放しない - 所有権なし)
        if (sprite->frames != NULL) {
            for (int i = 0; i < sprite->frameSize; i++) {
                if (sprite->frames[i].bitmap != NULL) {
                    playdate->graphics->freeBitmap(sprite->frames[i].bitmap);
                }
            }
            playdate->system->realloc(sprite->frames, 0);
        }

        sprite->name[0] = 0;
    }
}
void AsepriteUnloadSprite(int* spriteName)
{
    AsepriteFreeSprite(AsepriteFindSprite(spriteName));
}
void AsepriteUnloadAllSprites(void)
{
    for (int i = 0; i < kAsepriteSpriteEntry; i++) {
        AsepriteFreeSprite(&asepriteController->sprites[i]);
    }
}

// スプライトを取得する
//
AsepriteSprite* AsepriteFindSprite(int* name)
{
    AsepriteSprite* sprite = NULL;
    for (int i = 0; i < kAsepriteSpriteEntry; i++) {
        if (strcmp(asepriteController->sprites[i].name, name) == 0) {
            sprite = &asepriteController->sprites[i];
            break;
        }
    }
    return sprite;
}

// スプライトアニメーションを開始する
//
void AsepriteStartSpriteAnimation(AsepriteSpriteAnimation* animation, int* spriteName, int* animationName, bool loop)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    AsepriteSprite* sprite = AsepriteFindSprite(spriteName);
    if (sprite == NULL) {
        playdate->system->error("sprite is not entry.");
        return;
    }

    AsepriteSpriteTag* tag = NULL;
    for (int i = 0; i < sprite->tagSize; i++) {
        if (strcmp(animationName, sprite->tags[i].name) == 0) {
            tag = &sprite->tags[i];
            break;
        }
    }
    if (tag == NULL) {
        playdate->system->error("animation is not entry.");
        return;
    }

    animation->sprite = sprite;
    animation->play = tag->from;
    animation->from = tag->from;
    animation->to = tag->to;
    animation->millisecond = -IocsGetFrameMillisecond();
    animation->loop = loop;
}

// スプライトアニメーションを更新する
//
void AsepriteUpdateSpriteAnimation(AsepriteSpriteAnimation* animation)
{
    animation->millisecond += IocsGetFrameMillisecond();
    while (animation->millisecond >= animation->sprite->frames[animation->play].duration) {
        animation->millisecond -= animation->sprite->frames[animation->play].duration;
        ++animation->play;
        if (animation->play > animation->to) {
            if (animation->loop) {
                animation->play = animation->from;
            } else {
                animation->play = animation->to;
                animation->millisecond = animation->sprite->frames[animation->play].duration;
                break;
            }
        }
    }
}

// スプライトアニメーションが完了したかどうかを判定する
//
bool AsepriteIsSpriteAnimationDone(AsepriteSpriteAnimation* animation)
{
    bool done = false;
    if (
        !animation->loop &&
        animation->play == animation->to &&
        animation->millisecond == animation->sprite->frames[animation->play].duration
    ) {
        done = true;
    }
    return done;
}

// スプライトアニメーションを描画する
//
void AsepriteDrawSpriteAnimation(AsepriteSpriteAnimation* animation, int x, int y, LCDBitmapDrawMode mode, LCDBitmapFlip flip)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    AsepriteSpriteFrame* frame = &animation->sprite->frames[animation->play];
    playdate->graphics->setDrawMode(mode);
    playdate->graphics->drawBitmap(frame->bitmap, x + frame->spriteSourceSize.x, y + frame->spriteSourceSize.y, flip);
}
void AsepriteDrawRotatedSpriteAnimation(AsepriteSpriteAnimation* animation, int x, int y, float degrees, float centerx, float centery, float xscale, float yscale, LCDBitmapDrawMode mode)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    AsepriteSpriteFrame* frame = &animation->sprite->frames[animation->play];
    playdate->graphics->setDrawMode(mode);

    float fx = (((float)-frame->sourceWidth * centerx) + (float)frame->spriteSourceSize.x + (float)frame->spriteSourceSize.w * 0.5) * xscale;
    float fy = (((float)-frame->sourceHeight * centery) + (float)frame->spriteSourceSize.y + (float)frame->spriteSourceSize.h * 0.5) * yscale;
    float radian = (float)pi * degrees / 180.0;
    float sf = sin(radian);
    float cf = cos(radian);
    playdate->graphics->drawRotatedBitmap(frame->bitmap, x + (int)(fx * cf - fy * sf), y + (int)(fx * sf + fy * cf), degrees, 0.5, 0.5, xscale, yscale);
}

// スプライトアニメーションの現在のフレームインデックスを取得する
//
int AsepriteGetSpriteAnimationPlayFrameIndex(AsepriteSpriteAnimation* animation)
{
    return animation->play;
}
