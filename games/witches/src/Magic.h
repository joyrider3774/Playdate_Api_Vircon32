// Magic.h - 魔法
//
#ifndef MAGIC_H
#define MAGIC_H

// 範囲
//
#define kMagicRangeLeft (-8)
#define kMagicRangeRight 409
#define kMagicRangeTop (-8)
#define kMagicRangeBottom 208

// 矩形
//
#define kMagicRectLeft (-2)
#define kMagicRectTop (-2)
#define kMagicRectRight 1
#define kMagicRectBottom 1

// 速度
//
#define kMagicSpeed 8
#define kMagicCycle 2

// 魔法
//
struct Magic {
    Actor actor;
    Vector position;
    Vector vector;
    float rotation;
    Rect rect;
    AsepriteSpriteAnimation animation;
};

// 外部参照関数
//
void MagicInitialize(void);
void MagicLoad(float x, float y, float angle);

#endif
