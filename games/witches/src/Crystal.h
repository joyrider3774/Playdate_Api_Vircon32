// Crystal.h - 結晶
//
#ifndef CRYSTAL_H
#define CRYSTAL_H

// 範囲
//
#define kCrystalRangeLeft 8
#define kCrystalRangeRight 392
#define kCrystalRangeTop (-8)
#define kCrystalRangeBottom 248

// 矩形
//
#define kCrystalRectLeft (-5)
#define kCrystalRectTop (-5)
#define kCrystalRectRight 4
#define kCrystalRectBottom 4

// 結晶
//
struct Crystal {
    Actor actor;
    Vector position;
    float speed;
    int order;
    Rect rect;
    AsepriteSpriteAnimation animation;
};

// 外部参照関数
//
void CrystalInitialize(void);
void CrystalLoad(int priority, int tag, int order);
int CrystalIsHit(Rect* rect, int tag);
int CrystalIsBomb(Rect* rect, int tag);

#endif
