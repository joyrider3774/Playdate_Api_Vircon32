// Status.h - ステータス
//
#ifndef STATUS_H
#define STATUS_H

// アニメーション
//
#define kStatusAnimationBack 0
#define kStatusAnimationYou 1
#define kStatusAnimationRival 2
#define kStatusAnimationSize 3

// ステータス
//
struct Status {
    Actor actor;
    AsepriteSpriteAnimation[kStatusAnimationSize] animations;
};

// 外部参照関数
//
void StatusInitialize(void);
void StatusLoad(void);

#endif
