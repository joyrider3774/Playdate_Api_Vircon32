// Aseprite.h - Aseprite library (REWRITTEN for this port - see Aseprite.c's
// own header comment for the full design). External function signatures are
// kept as close to the real upstream ones as this dialect allows, so every
// OTHER game file (You.c/Cat.c/Back.c/etc.) needed near-zero editing at its
// own Aseprite call sites - only the internals changed.
//
// Dropped from the real API entirely: AsepriteLoadSpriteJson/
// AsepriteUnloadSpriteJson (the "load from an arbitrary runtime path"
// variant) - nothing in this game's own source calls them (confirmed by
// grep), and there is no runtime filesystem on this shim to give them a
// real implementation anyway (CLAUDE.md point 3). AsepriteGetSpriteFrame is
// also dropped for the same "never actually called by this game" reason.
//
#ifndef ASEPRITE_H
#define ASEPRITE_H

// スプライトタグ名の最大長
//
#define kAsepriteSpriteTagNameSize 16

// スプライト名の最大長
//
#define kAsepriteSpriteNameSize 32

// 矩形/サイズ (spriteSourceSize/sourceSize からの派生 - フレームの
// 描画オフセットとピボット計算に必要)
//
struct AsepriteSpriteRect {
    int x;
    int y;
    int w;
    int h;
};

// フレーム (ビルド時に焼き込まれた sprite_data.h の AsepriteFrameDef から
// 複写され、bitmap だけ実行時に loadBitmap() で埋められる)
//
struct AsepriteSpriteFrame {
    AsepriteSpriteRect spriteSourceSize;
    int sourceWidth;
    int sourceHeight;
    int duration;
    LCDBitmap* bitmap;
};

// タグ ("frameTags" - 生成された静的テーブルを直接指す。malloc/free しない)
//
struct AsepriteSpriteTag {
    int[kAsepriteSpriteTagNameSize] name;
    int from;
    int to;
};

// スプライト
//
#define kAsepriteSpriteEntry 32
struct AsepriteSprite {

    // 名前
    int[kAsepriteSpriteNameSize] name;

    // フレーム (Load 時に malloc、Unload 時に bitmap ごと解放)
    AsepriteSpriteFrame* frames;
    int frameSize;

    // タグ (生成テーブルへのポインタ。所有権なし)
    AsepriteSpriteTag* tags;
    int tagSize;

};

// スプライトアニメーション
//
struct AsepriteSpriteAnimation {
    AsepriteSprite* sprite;
    int play;
    int from;
    int to;
    int millisecond;
    bool loop;
};

// Aseprite コントローラ
//
struct AsepriteController {
    AsepriteSprite[kAsepriteSpriteEntry] sprites;
};

// 外部関数
//
void AsepriteInitialize(int* spritePath);
void AsepriteLoadSprite(int* spriteName);
void AsepriteLoadSpriteList(int** spriteNames, int entry);
void AsepriteUnloadSprite(int* spriteName);
void AsepriteUnloadAllSprites(void);
void AsepriteStartSpriteAnimation(AsepriteSpriteAnimation* animation, int* spriteName, int* animationName, bool loop);
void AsepriteUpdateSpriteAnimation(AsepriteSpriteAnimation* animation);
bool AsepriteIsSpriteAnimationDone(AsepriteSpriteAnimation* animation);
void AsepriteDrawSpriteAnimation(AsepriteSpriteAnimation* animation, int x, int y, LCDBitmapDrawMode mode, LCDBitmapFlip flip);
void AsepriteDrawRotatedSpriteAnimation(AsepriteSpriteAnimation* animation, int x, int y, float degrees, float centerx, float centery, float xscale, float yscale, LCDBitmapDrawMode mode);
int AsepriteGetSpriteAnimationPlayFrameIndex(AsepriteSpriteAnimation* animation);

#endif
