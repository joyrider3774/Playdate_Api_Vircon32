// Back.h - 背景
//
#ifndef BACK_H
#define BACK_H

// 大きさ
//
#define kBackSizeX 50
#define kBackSizeY 25
#define kBackSizePixel 8

// 色
//
#define kBackColorLight 0
#define kBackColorDark 8
#define kBackColorSize 9

// 速度
//
#define kBackSpeed 3

// 背景
//
struct Back {
    Actor actor;
    int* colors;
    int[kBackSizeX] heads;
    int[kBackSizeX] speeds;
    int scoreLight;
    int scoreDark;
    AsepriteSpriteAnimation* animations;
};

// 外部参照関数
//
void BackInitialize(void);
void BackLoad(void);
bool BackIsDarkThenLight(int x, int y);
int BackGetScoreLight(void);
int BackGetScoreDark(void);

#endif
