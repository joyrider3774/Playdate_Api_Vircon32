// Cat.h - 猫
//
#ifndef CAT_H
#define CAT_H

// 範囲
//
#define kCatRangeLeft 8
#define kCatRangeRight 392
#define kCatRangeBottom 200

// 矩形
//
#define kCatRectLeft (-8)
#define kCatRectTop (-16)
#define kCatRectRight 7
#define kCatRectBottom (-1)

// 猫
//
struct Cat {
    Actor actor;
    Vector position;
    float direction;
    float speed;
    int millisecond;
    Rect rect;
    AsepriteSpriteAnimation animation;
};

// 外部参照関数
//
void CatInitialize(void);
void CatLoad(void);
int CatIsHit(Rect* rect);

#endif
