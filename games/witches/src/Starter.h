// Starter.h - スターター
//
#ifndef STARTER_H
#define STARTER_H

// ミリ秒
//
#define kStarterMillisecondDone 1500

// 点滅
//
#define kStarterBlinkCycle 500
#define kStarterBlinkInterval 250

// スターター
//
struct Starter {
    Actor actor;
    float crank;
    int millisecond;
    int blink;
    AsepriteSpriteAnimation animation;
};

// 外部参照関数
//
void StarterInitialize(void);
void StarterLoad(void);
bool StarterIsDone(void);

#endif
