// Fade.h - フェード
//
#ifndef FADE_H
#define FADE_H

// 種類
//
#define kFadeTypeIn 0
#define kFadeTypeOut 1

// フェード
//
// 元コードの kFadeSizeX/Y/Pixel によるスプライトグリッド描画は upstream
// 側で丸ごとコメントアウトされていた (実際には Filter.c の 17 段階
// LCDPattern ディザ塗り潰しだけが使われる) - 死んでいるコードなので、
// このポートでは animations フィールドごと落とした。
//
struct Fade {
    Actor actor;
    int type;
    int filter;
};

// 外部参照関数
//
void FadeInitialize(void);
void FadeLoad(int type);
void FadeKill(void);
bool FadeIsDone(void);

#endif
