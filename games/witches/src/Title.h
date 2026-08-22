// Title.h - タイトル
//
#ifndef TITLE_H
#define TITLE_H

// タイトル関数
//
typedef void(void*) TitleFunction;

// タイトル
//
struct Title {
    TitleFunction* function;
    int state;
};

// スプライト
//
#define kTitleSpriteNameLogo 0
#define kTitleSpriteNameCrystal 1
#define kTitleSpriteNameNotice 2
#define kTitleSpriteNameFade 3
#define kTitleSpriteNameSize 4

// プライオリティ
//
#define kTitlePriorityNull 0
#define kTitlePriorityLogo 1
#define kTitlePriorityCrystal 2
#define kTitlePriorityStarter 3

// タグ
//
#define kTitleTagNull 0
#define kTitleTagLogo 1
#define kTitleTagCrystal 2
#define kTitleTagStarter 3

// 描画順
//
#define kTitleOrderNull 0
#define kTitleOrderCrystal 1
#define kTitleOrderLogo 2
#define kTitleOrderStarter 3

// 外部参照関数
//
void TitleUpdate(Title* title);

#endif
