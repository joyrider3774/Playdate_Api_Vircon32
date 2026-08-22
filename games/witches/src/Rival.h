// Rival.h - ライバル
//
#ifndef RIVAL_H
#define RIVAL_H

// 範囲
//
#define kRivalRangeLeft 12
#define kRivalRangeRight 388
#define kRivalRangeMiddle 48

// ライバル
//
struct Rival {
    Actor actor;
    Vector position;
    float direction;
    float moveSpeed;
    float curveSpeed;
    float curveMaximum;
    float curveAccel;
    int crystal;
    AsepriteSpriteAnimation animation;
};

// 外部参照関数
//
void RivalInitialize(void);
void RivalLoad(void);

#endif
