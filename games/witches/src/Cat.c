// Cat.c - 猫
//

// 内部関数
//
void CatUnload(Cat* cat);
void CatDraw(Cat* cat);
void CatStay(Cat* cat);
void CatWalk(Cat* cat);
void CatCalcRect(Cat* cat);


// 猫を初期化する
//
void CatInitialize(void)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (sizeof (Cat) > kActorBlockSize) {
        playdate->system->error("cat actor size is over.");
    }
}

// 猫を読み込む
//
void CatLoad(void)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    Cat* cat = (Cat*)ActorLoad((ActorFunction*)&CatStay, kGamePriorityCat);
    if (cat == NULL) {
        playdate->system->error("cat actor is not loaded.");
    }

    ActorSetUnload(&cat->actor, (ActorFunction*)&CatUnload);
    ActorSetTag(&cat->actor, kGameTagCat);

    cat->position.x = (float)((kCatRangeRight - kCatRangeLeft) * 3 / 5);
    cat->position.y = (float)kCatRangeBottom;

    cat->direction = 1.0;
    cat->speed = 0.5;

    CatCalcRect(cat);
}

// 猫を解放する
//
void CatUnload(Cat* cat)
{
}

// 猫を描画する
//
void CatDraw(Cat* cat)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    AsepriteDrawRotatedSpriteAnimation(&cat->animation, (int)cat->position.x, (int)cat->position.y, 0.0, 0.5, 1.0, cat->direction, 1.0, kDrawModeCopy);
}

// 猫が待機する
//
void CatStay(Cat* cat)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (cat->actor.state == 0) {
        int maximum = 5000;
        if (BackGetScoreLight() < BackGetScoreDark()) {
            maximum = 10000;
        }
        cat->millisecond = IocsGetRandomRange(NULL, 3000, maximum);

        AsepriteStartSpriteAnimation(&cat->animation, "cat", "Idle", true);
        ++cat->actor.state;
    }

    if (GameIsPlay()) {
        cat->millisecond -= IocsGetFrameMillisecond();
        if (cat->millisecond <= 0) {
            ActorTransition(&cat->actor, (ActorFunction*)&CatWalk);
        }
    }

    CatCalcRect(cat);

    AsepriteUpdateSpriteAnimation(&cat->animation);

    ActorSetDraw(&cat->actor, (ActorFunction*)&CatDraw, kGameOrderCat);
}

// 猫が歩く
//
void CatWalk(Cat* cat)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (cat->actor.state == 0) {
        cat->direction = (float)((IocsGetRandomNumber(NULL) & 0x02) - 1);
        if (BackGetScoreLight() >= BackGetScoreDark()) {
            if (IocsGetRandomRange(NULL, 0, 3) != 0) {
                Vector* yp = YouGetPosition();
                if (yp != NULL) {
                    if (yp->x < cat->position.x) {
                        cat->direction = -1;
                    } else if (yp->x > cat->position.x) {
                        cat->direction = 1;
                    }
                }
            }
        }

        cat->millisecond = IocsGetRandomRange(NULL, 1500, 10000);

        AsepriteStartSpriteAnimation(&cat->animation, "cat", "Walk", true);
        ++cat->actor.state;
    }

    cat->position.x += cat->speed * cat->direction;
    if (cat->position.x <= (float)kCatRangeLeft) {
        cat->position.x = (float)kCatRangeLeft;
        cat->direction = -cat->direction;
    } else if (cat->position.x >= (float)kCatRangeRight) {
        cat->position.x = (float)kCatRangeRight;
        cat->direction = -cat->direction;
    }

    cat->millisecond -= IocsGetFrameMillisecond();
    if (cat->millisecond <= 0) {
        if (IocsGetRandomRange(NULL, 0, 3) != 0) {
            ActorTransition(&cat->actor, (ActorFunction*)&CatStay);
        } else {
            ActorTransition(&cat->actor, (ActorFunction*)&CatWalk);
        }
    }

    CatCalcRect(cat);

    AsepriteUpdateSpriteAnimation(&cat->animation);

    ActorSetDraw(&cat->actor, (ActorFunction*)&CatDraw, kGameOrderCat);
}

// 矩形を計算する
//
void CatCalcRect(Cat* cat)
{
    cat->rect.left = (int)cat->position.x + kCatRectLeft;
    cat->rect.top = (int)cat->position.y + kCatRectTop;
    cat->rect.right = (int)cat->position.x + kCatRectRight;
    cat->rect.bottom = (int)cat->position.y + kCatRectBottom;
}

// 猫とヒットしたかどうかを判定する
//
int CatIsHit(Rect* rect)
{
    int result = 0;
    Cat* cat = (Cat*)ActorFindWithTag(kGameTagCat);
    while (cat != NULL) {
        if (rect->left > cat->rect.right || rect->right < cat->rect.left || rect->top > cat->rect.bottom || rect->bottom < cat->rect.top) {
            cat = (Cat*)ActorNextWithTag(&cat->actor);
        } else {
            if ((rect->left + rect->right) / 2 < (int)cat->position.x) {
                result = -1;
            } else {
                result = 1;
            }
            cat = NULL;
        }
    }
    if (result != 0) {
        IocsPlayAudioEffect(kGameAudioEffectCat, 1);
    }
    return result;
}
