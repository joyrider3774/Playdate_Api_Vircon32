// Logo.h - ロゴ
//
#ifndef LOGO_H
#define LOGO_H

// ロゴ
//
struct Logo {
    Actor actor;
    int crystal;
    AsepriteSpriteAnimation animation;
};

// 外部参照関数
//
void LogoInitialize(void);
void LogoLoad(void);

#endif
