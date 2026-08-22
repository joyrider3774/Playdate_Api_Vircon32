// You.h - あなた
//
#ifndef YOU_H
#define YOU_H

// 中心
//
#define kYouCenterX 0
#define kYouCenterY (-10)

// 照準
//
#define kYouAimR 26

// 範囲
//
#define kYouRangeLeft 8
#define kYouRangeRight 392
#define kYouRangeBottom 200

// 矩形
//
#define kYouRectLeft (-8)
#define kYouRectTop (-12)
#define kYouRectRight 7
#define kYouRectBottom (-1)

// 点滅
//
#define kYouBlinkDamage 30

// アニメーション
//
#define kYouAnimationWitch 0
#define kYouAnimationAim 1
#define kYouAnimationSize 2

// あなた
//
struct You {
    Actor actor;
    Vector position;
    float direction;
    float moveSpeed;
    float moveMaximum;
    float moveAccel;
    float jumpSpeed;
    float jumpStart;
    float jumpGravity;
    Vector center;
    Vector aim;
    float aimDegree;
    float aimRadian;
    int fire;
    int blink;
    Rect rect;
    AsepriteSpriteAnimation[kYouAnimationSize] animations;
};

// 外部参照関数
//
void YouInitialize(void);
void YouLoad(void);
Vector* YouGetPosition(void);
Rect* YouGetRect(void);
void YouDamage(int direction);

#endif
