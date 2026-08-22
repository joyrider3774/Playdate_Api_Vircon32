// Game.h - ゲーム
//
#ifndef GAME_H
#define GAME_H

// ゲーム関数
//
typedef void(void*) GameFunction;

// タイム
//
#define kGameTimeStart 1999

// ゲーム
//
struct Game {
    GameFunction* function;
    int state;
    int time;
    bool play;
};

// スプライト
//
#define kGameSpriteNameBack 0
#define kGameSpriteNameYou 1
#define kGameSpriteNameAim 2
#define kGameSpriteNameMagic 3
#define kGameSpriteNameRival 4
#define kGameSpriteNameCat 5
#define kGameSpriteNameCrystal 6
#define kGameSpriteNameStatus 7
#define kGameSpriteNameNotice 8
#define kGameSpriteNameFade 9
#define kGameSpriteNameSize 10

// オーディオ
//
#define kGameAudioEffectJump 0
#define kGameAudioEffectHit 1
#define kGameAudioEffectCat 2
#define kGameAudioEffectSize 3

#define kGameAudioMusicBgm 0
#define kGameAudioMusicWin 1
#define kGameAudioMusicLose 2
#define kGameAudioMusicSize 3

// プライオリティ
//
#define kGamePriorityNull 0
#define kGamePriorityBack 1
#define kGamePriorityYou 2
#define kGamePriorityRival 3
#define kGamePriorityCat 4
#define kGamePriorityCrystal 5
#define kGamePriorityMagic 6
#define kGamePriorityStatus 7
#define kGamePriorityAnnounce 8
#define kGamePriorityNotice 9
#define kGamePriorityFade 10
#define kGamePriorityTemplete 11

// タグ
//
#define kGameTagNull 0
#define kGameTagBack 1
#define kGameTagYou 2
#define kGameTagMagic 3
#define kGameTagRival 4
#define kGameTagCat 5
#define kGameTagCrystal 6
#define kGameTagStatus 7
#define kGameTagAnnounce 8
#define kGameTagNotice 9
#define kGameTagFade 10
#define kGameTagTemplete 11

// 描画順
//
#define kGameOrderNull 0
#define kGameOrderBack 1
#define kGameOrderMagic 2
#define kGameOrderRival 3
#define kGameOrderYou 4
#define kGameOrderCrystal 5
#define kGameOrderCat 6
#define kGameOrderStatus 7
#define kGameOrderAnnounce 8
#define kGameOrderNotice 9
#define kGameOrderFade 10
#define kGameOrderTemplete 11

// 外部参照関数
//
void GameUpdate(Game* game);
bool GameIsPlay(void);
int GameGetRealTime(void);
int GameGetViewTime(void);

#endif
