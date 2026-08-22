// You.c - あなた
//

// 内部関数
//
void YouUnload(You* you);
void YouDraw(You* you);
void YouIdle(You* you);
void YouWalk(You* you);
void YouJump(You* you);
void YouMoveLr(You* you);
void YouCalcPosition(You* you);
void YouFire(You* you);
void YouCalcRect(You* you);


// あなたを初期化する
//
void YouInitialize(void)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (sizeof (You) > kActorBlockSize) {
        playdate->system->error("you actor size is over.");
    }
}

// あなたを読み込む
//
void YouLoad(void)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    You* you = (You*)ActorLoad((ActorFunction*)&YouIdle, kGamePriorityYou);
    if (you == NULL) {
        playdate->system->error("you actor is not loaded.");
    }

    ActorSetUnload(&you->actor, (ActorFunction*)&YouUnload);
    ActorSetTag(&you->actor, kGameTagYou);

    you->position.x = (float)((kYouRangeRight - kYouRangeLeft) / 4);
    you->position.y = (float)kYouRangeBottom;

    you->direction = 1.0;

    you->moveSpeed = 0.0;
    you->moveMaximum = 4.0;
    you->moveAccel = you->moveMaximum / 16.0;

    you->jumpSpeed = 0.0;
    you->jumpStart = 6.0;
    you->jumpGravity = you->jumpStart / 16.0;

    you->blink = 0;

    YouCalcPosition(you);
    YouCalcRect(you);
}

// あなたを解放する
//
void YouUnload(You* you)
{
}

// あなたを描画する
//
void YouDraw(You* you)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if ((you->blink & 0x02) == 0) {
        AsepriteDrawRotatedSpriteAnimation(&you->animations[kYouAnimationWitch], (int)you->position.x, (int)you->position.y, 0.0, 0.5, 1.0, you->direction, 1.0, kDrawModeCopy);
    }
    if (GameIsPlay() && you->blink == 0) {
        AsepriteDrawRotatedSpriteAnimation(&you->animations[kYouAnimationAim], (int)you->aim.x, (int)you->aim.y, you->aimDegree, 0.5, 0.5, 1.0, 1.0, kDrawModeXOR);
    }
}

// あなたが待機する
//
void YouIdle(You* you)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (you->actor.state == 0) {
        AsepriteStartSpriteAnimation(&you->animations[kYouAnimationWitch], "you", "Idle", true);
        AsepriteStartSpriteAnimation(&you->animations[kYouAnimationAim], "aim", "Null", true);
        ++you->actor.state;
    }

    YouCalcPosition(you);
    YouCalcRect(you);

    if (you->blink > 0) {
        --you->blink;
    }

    AsepriteUpdateSpriteAnimation(&you->animations[kYouAnimationWitch]);
    AsepriteUpdateSpriteAnimation(&you->animations[kYouAnimationAim]);

    ActorSetDraw(&you->actor, (ActorFunction*)&YouDraw, kGameOrderYou);

    if (GameIsPlay()) {
        ActorTransition(&you->actor, (ActorFunction*)&YouWalk);
    }
}

// あなたが歩く
//
void YouWalk(You* you)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (you->actor.state == 0) {
        AsepriteStartSpriteAnimation(&you->animations[kYouAnimationWitch], "you", "Idle", true);
        AsepriteStartSpriteAnimation(&you->animations[kYouAnimationAim], "aim", "Idle", true);
        ++you->actor.state;
    }

    YouMoveLr(you);

    if (you->position.y >= (float)kYouRangeBottom) {
        if (GameIsPlay()) {
            if (
                IocsIsButtonEdge(kButtonUp) ||
                IocsIsButtonEdge(kButtonDown) ||
                IocsIsButtonEdge(kButtonLeft) ||
                IocsIsButtonEdge(kButtonRight) ||
                IocsIsButtonEdge(kButtonA) ||
                IocsIsButtonEdge(kButtonB)
            ) {
                you->jumpSpeed = -you->jumpStart;
                you->position.y += you->jumpSpeed;
                ActorTransition(&you->actor, (ActorFunction*)&YouJump);
            }
        }
    }

    YouCalcPosition(you);
    YouCalcRect(you);
    YouFire(you);

    if (you->blink > 0) {
        --you->blink;
    }

    AsepriteUpdateSpriteAnimation(&you->animations[kYouAnimationWitch]);
    AsepriteUpdateSpriteAnimation(&you->animations[kYouAnimationAim]);

    ActorSetDraw(&you->actor, (ActorFunction*)&YouDraw, kGameOrderYou);
}

// あなたがジャンプする
//
void YouJump(You* you)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (you->actor.state == 0) {
        AsepriteStartSpriteAnimation(&you->animations[kYouAnimationWitch], "you", "Jump", true);
        AsepriteStartSpriteAnimation(&you->animations[kYouAnimationAim], "aim", "Idle", true);
        IocsPlayAudioEffect(kGameAudioEffectJump, 1);
        ++you->actor.state;
    }

    YouMoveLr(you);

    you->jumpSpeed += you->jumpGravity;
    you->position.y += you->jumpSpeed;
    if (you->position.y >= (float)kYouRangeBottom) {
        you->position.y = (float)kYouRangeBottom;
        ActorTransition(&you->actor, (ActorFunction*)&YouWalk);
    }

    YouCalcPosition(you);
    YouCalcRect(you);
    YouFire(you);

    if (you->blink > 0) {
        --you->blink;
    }

    AsepriteUpdateSpriteAnimation(&you->animations[kYouAnimationWitch]);
    AsepriteUpdateSpriteAnimation(&you->animations[kYouAnimationAim]);

    ActorSetDraw(&you->actor, (ActorFunction*)&YouDraw, kGameOrderYou);
}

// あなたを左右に移動させる
//
void YouMoveLr(You* you)
{
    float crank = IocsGetCrankAngle();
    bool play = GameIsPlay();
    if (play && 180.0 < crank && crank < 360.0) {
        you->moveSpeed -= you->moveAccel;
        if (you->moveSpeed < -you->moveMaximum) {
            you->moveSpeed = -you->moveMaximum;
        }
        you->direction = -1.0;
    } else if (play && 0.0 < crank && crank < 180.0) {
        you->moveSpeed += you->moveAccel;
        if (you->moveSpeed > you->moveMaximum) {
            you->moveSpeed = you->moveMaximum;
        }
        you->direction = 1.0;
    } else if (you->moveSpeed < -you->moveAccel) {
        you->moveSpeed += you->moveAccel;
    } else if (you->moveSpeed > you->moveAccel) {
        you->moveSpeed -= you->moveAccel;
    } else {
        you->moveSpeed = 0.0;
    }
    you->position.x += you->moveSpeed;
    if (you->position.x < (float)kYouRangeLeft) {
        you->position.x = (float)kYouRangeLeft;
    } else if (you->position.x > (float)kYouRangeRight) {
        you->position.x = (float)kYouRangeRight;
    }
}

// 位置を計算する
//
void YouCalcPosition(You* you)
{
    you->center.x = you->position.x + (float)kYouCenterX;
    you->center.y = you->position.y + (float)kYouCenterY;

    you->aimDegree = IocsGetCrankAngle();
    if (you->aimDegree >= 360.0) {
        you->aimDegree -= 360.0;
    }
    you->aimRadian = you->aimDegree * (float)pi / 180.0;
    you->aim.x = you->center.x + (float)kYouAimR * sin(you->aimRadian);
    you->aim.y = you->center.y - (float)kYouAimR * cos(you->aimRadian);
}

// あなたが魔法を放つ
//
void YouFire(You* you)
{
    if (GameIsPlay() && you->blink == 0) {
        if (
            (you->direction < 0.0 && (you->aimDegree == 0.0 || you->aimDegree >= 180.0)) ||
            (you->direction > 0.0 && you->aimDegree <= 180.0)
        ) {
            MagicLoad(you->aim.x, you->aim.y, you->aimRadian);
        }
    }
}

// 矩形を計算する
//
void YouCalcRect(You* you)
{
    you->rect.left = (int)you->position.x + kYouRectLeft;
    you->rect.top = (int)you->position.y + kYouRectTop;
    you->rect.right = (int)you->position.x + kYouRectRight;
    you->rect.bottom = (int)you->position.y + kYouRectBottom;
}

// あなたの位置を取得する
//
Vector* YouGetPosition(void)
{
    You* you = (You*)ActorFindWithTag(kGameTagYou);
    if (you != NULL) {
        return &you->position;
    }
    return NULL;
}

// あなたの矩形を取得する
//
Rect* YouGetRect(void)
{
    You* you = (You*)ActorFindWithTag(kGameTagYou);
    if (you != NULL && you->blink == 0) {
        return &you->rect;
    }
    return NULL;
}

// あなたがダメージを受ける
//
void YouDamage(int direction)
{
    You* you = (You*)ActorFindWithTag(kGameTagYou);
    if (you != NULL) {
        you->moveSpeed = 6.0 * (float)direction;
        you->blink = kYouBlinkDamage;
    }
}
