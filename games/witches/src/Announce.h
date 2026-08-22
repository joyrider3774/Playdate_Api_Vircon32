// Announce.h - 告知
//
#ifndef ANNOUNCE_H
#define ANNOUNCE_H

// 待機
//
#define kAnnounceIdleMillisecond 2500

// フェード
//
#define kAnnounceFadeMillisecond 750

// 矩形
//
#define kAnnounceRectX 0
#define kAnnounceRectY ((208 - 48) / 2)
#define kAnnounceRectWidth 400
#define kAnnounceRectHeight 48

// 告知
//
struct Announce {
    Actor actor;
    int* text;
    int idle;
    int fade;
};

// 外部参照関数
//
void AnnounceInitialize(void);
void AnnounceLoad(int* text, int idle);
bool AnnounceIsDone(void);

#endif
