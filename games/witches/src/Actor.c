// Actor.c - アクタ
//

// 内部変数
//
ActorController* actorController = NULL;


// アクタを初期化する
//
void ActorInitialize(void)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    actorController = playdate->system->realloc(NULL, sizeof (ActorController));
    if (actorController == NULL) {
        playdate->system->error("actor controller instance is not created.");
        return;
    }
    memset(actorController, 0, sizeof (ActorController));

    // 重要: このプラットフォームの NULL は -1 であって 0 ではない
    // (VIRCON32_C_DIALECT.md #12 "NULL == -1, not 0" - "do not memset a
    // pointer region to 0 expecting nulls" と明記されている実際のトラップ)。
    // 上の memset は prioritys/orders/tags を全部 0 にするだけで、この
    // コードベース全体が空リストの目印として使っている NULL(=-1) には
    // ならない。空リスト判定 (`if (actorController->prioritys[i] !=
    // NULL)` 等、Actor.c/across this file) が全部 0!=-1 で常に真になり、
    // アドレス 0 を Actor* として辿って即座に CPU が落ちる実際のバグ
    // だったので、ここで明示的に NULL(-1) を書き込む。
    for (int i = 0; i < kActorPrioritySize; i++) {
        actorController->prioritys[i] = NULL;
    }
    for (int i = 0; i < kActorOrderSize; i++) {
        actorController->orders[i] = NULL;
    }
    for (int i = 0; i < kActorTagSize; i++) {
        actorController->tags[i] = NULL;
    }

    // アクタコントローラの初期化 (blocks[i] は int[kActorBlockSize] - 先頭
    // アドレスを Actor* にキャストしてリンクを張る。real C の
    // "uint8_t blocks[][kActorBlockSize]" のバイト配列を Actor* にキャス
    // トする発想と同じで、ワード単位アドレッシングに置き換わっただけ)
    {
        for (int i = 0; i < kActorEntry - 1; i++) {
            Actor* here = (Actor*)&actorController->blocks[i][0];
            Actor* next = (Actor*)&actorController->blocks[i + 1][0];
            here->priorityNext = next;
            next->priorityPrevious = here;
        }
        // 最後のブロックの priorityNext は上のループでは設定されない
        // (memset の 0 のままだと同じ NULL==-1 バグでフリーリストの
        // 終端検出が壊れる) ので、明示的に NULL 終端する。
        Actor* last = (Actor*)&actorController->blocks[kActorEntry - 1][0];
        last->priorityNext = NULL;
        Actor* first = (Actor*)&actorController->blocks[0][0];
        first->priorityPrevious = NULL;
        actorController->free = first;
    }
}

// アクタを更新する
//
void ActorUpdate(void)
{
    for (int i = 0; i < kActorOrderSize; i++) {
        actorController->orders[i] = NULL;
    }

    for (int i = 0; i < kActorPrioritySize; i++) {
        Actor* actor = actorController->prioritys[i];
        while (actor != NULL) {
            Actor* next = actor->priorityNext;
            if (actor->update != NULL) {
                (*actor->update)(actor);
            }
            actor = next;
        }
    }
}

// アクタを描画する
//
void ActorDraw(void)
{
    for (int i = 0; i < kActorOrderSize; i++) {
        Actor* actor = actorController->orders[i];
        while (actor != NULL) {
            Actor* next = actor->orderNext;
            if (actor->draw != NULL) {
                (*actor->draw)(actor);
            }
            actor = next;
        }
    }
}

// アクタを読み込む
//
Actor* ActorLoad(ActorFunction* update, int priority)
{
    Actor* actor = actorController->free;
    if (actor != NULL) {

        actorController->free = actor->priorityNext;
        if (actor->priorityNext != NULL) {
            actor->priorityNext->priorityPrevious = NULL;
        }

        if (priority < 0) {
            priority = 0;
        } else if (priority >= kActorPrioritySize) {
            priority = kActorPrioritySize - 1;
        }
        {
            Actor* head = actorController->prioritys[priority];
            actor->priorityPrevious = NULL;
            actor->priorityNext = head;
            if (head != NULL) {
                head->priorityPrevious = actor;
            }
            actor->priority = priority;
            actor->update = update;
            actorController->prioritys[priority] = actor;
        }

        actor->orderPrevious = NULL;
        actor->orderNext = NULL;
        actor->order = 0;
        actor->tagPrevious = NULL;
        actor->tagNext = NULL;
        actor->tag = 0;
        actor->unload = NULL;
        actor->draw = NULL;
        actor->state = 0;
    }

    return actor;
}

// アクタを解放する
//
void ActorUnload(Actor* actor)
{
    if (actor->unload != NULL) {
        (*actor->unload)(actor);
        actor->unload = NULL;
    }

    ActorUnsetTag(actor);
    ActorUnsetDraw(actor);
    actor->update = NULL;

    Actor* previous = actor->priorityPrevious;
    Actor* next = actor->priorityNext;
    if (previous != NULL) {
        previous->priorityNext = next;
    } else {
        actorController->prioritys[actor->priority] = next;
    }
    if (next != NULL) {
        next->priorityPrevious = previous;
    }

    actor->priorityPrevious = NULL;
    actor->priorityNext = actorController->free;
    actorController->free = actor;
}

// すべてのアクタを解放する
//
void ActorUnloadAll(void)
{
    for (int i = 0; i < kActorPrioritySize; i++) {
        Actor* actor = actorController->prioritys[i];
        while (actor != NULL) {
            Actor* next = actor->priorityNext;
            ActorUnload(actor);
            actor = next;
        }
    }
}

// 指定されたタグのアクタを解放する
//
void ActorUnloadWithTag(int tag)
{
    Actor* actor = ActorFindWithTag(tag);
    while (actor != NULL) {
        Actor* next = ActorNextWithTag(actor);
        ActorUnload(actor);
        actor = next;
    }
}

// アクタの更新処理を遷移する
//
void ActorTransition(Actor* actor, ActorFunction* update)
{
    actor->update = update;
    actor->state = 0;
}

// アクタの解放処理を設定する
//
void ActorSetUnload(Actor* actor, ActorFunction* unload)
{
    actor->unload = unload;
}

// アクタの描画処理を設定する
//
void ActorSetDraw(Actor* actor, ActorFunction* draw, int order)
{
    if (actor->update != NULL) {
        if (order < 0) {
            order = 0;
        } else if (order >= kActorOrderSize) {
            order = kActorOrderSize - 1;
        }
        {
            Actor* head = actorController->orders[order];
            actor->orderPrevious = NULL;
            actor->orderNext = head;
            if (head != NULL) {
                head->orderPrevious = actor;
            }
            actor->order = order;
            actor->draw = draw;
            actorController->orders[order] = actor;
        }
    }
}

// アクタの描画処理を解放する
//
void ActorUnsetDraw(Actor* actor)
{
    Actor* previous = actor->orderPrevious;
    Actor* next = actor->orderNext;
    if (previous != NULL) {
        previous->orderNext = next;
    } else {
        actorController->orders[actor->order] = next;
    }
    if (next != NULL) {
        next->orderPrevious = previous;
    }
}

// アクタのタグを設定する
//
void ActorSetTag(Actor* actor, int tag)
{
    if (tag < 0) {
        tag = 0;
    } else if (tag >= kActorTagSize) {
        tag = kActorOrderSize - 1;
    }
    {
        Actor* head = actorController->tags[tag];
        actor->tagPrevious = NULL;
        actor->tagNext = head;
        if (head != NULL) {
            head->tagPrevious = actor;
        }
        actor->tag = tag;
        actorController->tags[tag] = actor;
    }
}

// アクタのタグを解除する
//
void ActorUnsetTag(Actor* actor)
{
    Actor* previous = actor->tagPrevious;
    Actor* next = actor->tagNext;
    if (previous != NULL) {
        previous->tagNext = next;
    } else {
        actorController->tags[actor->tag] = next;
    }
    if (next != NULL) {
        next->tagPrevious = previous;
    }
}

// タグでアクタを検索する
//
Actor* ActorFindWithTag(int tag)
{
    return actorController->tags[tag];
}
Actor* ActorNextWithTag(Actor* actor)
{
    return actor->tagNext;
}
