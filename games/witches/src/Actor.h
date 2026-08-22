// Actor.h - アクタ
//
#ifndef ACTOR_H
#define ACTOR_H

// アクタ関数
//
typedef void(void*) ActorFunction;

// プライオリティ
//
#define kActorPriorityHigh 0
#define kActorPriorityLow 15
#define kActorPrioritySize (kActorPriorityLow + 1)

// 描画順
//
#define kActorOrderBack 0
#define kActorOrderSprite 1
#define kActorOrderFront 511
#define kActorOrderSize (kActorOrderFront + 1)

// タグ
//
#define kActorTagNull 0
#define kActorTagSize 16

// アクタ
//
#define kActorEntry 128
struct Actor {

    // プライオリティ
    Actor* priorityPrevious;
    Actor* priorityNext;
    int priority;

    // 描画順
    Actor* orderPrevious;
    Actor* orderNext;
    int order;

    // タグ
    Actor* tagPrevious;
    Actor* tagNext;
    int tag;

    // 更新処理
    ActorFunction* update;

    // 解放処理
    ActorFunction* unload;

    // 描画処理
    ActorFunction* draw;

    // 状態
    int state;

};

// アクタブロック (バイト数ではなくワード数 - このプラットフォームは
// ワード単位アドレッシングなので "1024 バイト" は自然に "1024 ワード" に
// なる。どのアクタ派生 struct も 1024 ワードに収まることは
// XxxInitialize() 側の sizeof チェックで確認する)
//
#define kActorBlockSize 1024

// アクタコントローラ
//
struct ActorController {

    // 解放されたアクタのリンク
    Actor* free;

    // プライオリティ別のアクタのリンク
    Actor*[kActorPrioritySize] prioritys;

    // 描画順別のアクタのリンク
    Actor*[kActorOrderSize] orders;

    // タグ別のアクタのリンク
    Actor*[kActorTagSize] tags;

    // アクタブロック
    int[kActorEntry][kActorBlockSize] blocks;

};


// 外部参照関数
//
void ActorInitialize(void);
void ActorUpdate(void);
void ActorDraw(void);
Actor* ActorLoad(ActorFunction* update, int priority);
void ActorUnload(Actor* actor);
void ActorUnloadAll(void);
void ActorUnloadWithTag(int tag);
void ActorTransition(Actor* actor, ActorFunction* update);
void ActorSetUnload(Actor* actor, ActorFunction* unload);
void ActorSetDraw(Actor* actor, ActorFunction* draw, int order);
void ActorUnsetDraw(Actor* actor);
void ActorSetTag(Actor* actor, int tag);
void ActorUnsetTag(Actor* actor);
Actor* ActorFindWithTag(int tag);
Actor* ActorNextWithTag(Actor* actor);

#endif
