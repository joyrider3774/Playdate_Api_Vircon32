// Notice.h - 通知
//
#ifndef NOTICE_H
#define NOTICE_H

// インアウト
//
#define kNoticeInoutMillisecond 660

// アニメーション
//
#define kNoticeAnimationJump 0
#define kNoticeAnimationMove 1
#define kNoticeAnimationSize 2

// 通知
//
struct Notice {
    Actor actor;
    int inout;
    AsepriteSpriteAnimation[kNoticeAnimationSize] animations;
};

// 外部参照関数
//
void NoticeInitialize(void);
void NoticeLoad(void);

#endif
