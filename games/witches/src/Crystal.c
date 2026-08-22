// Crystal.c - 結晶
//

// 内部関数
//
void CrystalUnload(Crystal* crystal);
void CrystalDraw(Crystal* crystal);
void CrystalFall(Crystal* crystal);
void CrystalBomb(Crystal* crystal);
void CrystalCalcRect(Crystal* crystal);


// 結晶を初期化する
//
void CrystalInitialize(void)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (sizeof (Crystal) > kActorBlockSize) {
        playdate->system->error("crystal actor size is over.");
    }
}

// 結晶を読み込む
//
void CrystalLoad(int priority, int tag, int order)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    Crystal* crystal = (Crystal*)ActorLoad((ActorFunction*)&CrystalFall, priority);
    if (crystal == NULL) {
        playdate->system->error("crystal actor is not loaded.");
    }

    ActorSetUnload(&crystal->actor, (ActorFunction*)&CrystalUnload);
    ActorSetTag(&crystal->actor, tag);

    crystal->position.x = (float)IocsGetRandomRange(NULL, kCrystalRangeLeft, kCrystalRangeRight);
    crystal->position.y = (float)kCrystalRangeTop;

    crystal->speed = (float)IocsGetRandomRange(NULL, 5, 9) / 10.0;

    crystal->order = order;

    CrystalCalcRect(crystal);
}

// 結晶を解放する
//
void CrystalUnload(Crystal* crystal)
{
}

// 結晶を描画する
//
void CrystalDraw(Crystal* crystal)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    AsepriteDrawRotatedSpriteAnimation(&crystal->animation, (int)crystal->position.x, (int)crystal->position.y, 0.0, 0.5, 0.5, 1.0, 1.0, kDrawModeXOR);
}

// 結晶が落下する
//
void CrystalFall(Crystal* crystal)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (crystal->actor.state == 0) {
        AsepriteStartSpriteAnimation(&crystal->animation, "crystal", "Idle", true);
        ++crystal->actor.state;
    }

    crystal->position.y += crystal->speed;
    if (crystal->position.y >= (float)kCrystalRangeBottom) {
        ActorUnload(&crystal->actor);
        return;
    }

    CrystalCalcRect(crystal);

    AsepriteUpdateSpriteAnimation(&crystal->animation);

    ActorSetDraw(&crystal->actor, (ActorFunction*)&CrystalDraw, crystal->order);
}

// 結晶が爆発する
//
void CrystalBomb(Crystal* crystal)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (crystal->actor.state == 0) {
        AsepriteStartSpriteAnimation(&crystal->animation, "crystal", "Bomb", false);
        ++crystal->actor.state;
    }

    CrystalCalcRect(crystal);

    AsepriteUpdateSpriteAnimation(&crystal->animation);

    ActorSetDraw(&crystal->actor, (ActorFunction*)&CrystalDraw, crystal->order);

    if (AsepriteIsSpriteAnimationDone(&crystal->animation)) {
        ActorUnload(&crystal->actor);
    }
}

// 矩形を計算する
//
void CrystalCalcRect(Crystal* crystal)
{
    crystal->rect.left = (int)crystal->position.x + kCrystalRectLeft;
    crystal->rect.top = (int)crystal->position.y + kCrystalRectTop;
    crystal->rect.right = (int)crystal->position.x + kCrystalRectRight;
    crystal->rect.bottom = (int)crystal->position.y + kCrystalRectBottom;
}

// 結晶とヒットしたかどうかを判定する
//
int CrystalIsHit(Rect* rect, int tag)
{
    int result = 0;
    Crystal* crystal = (Crystal*)ActorFindWithTag(tag);
    while (crystal != NULL) {
        if (crystal->speed <= 0.0 || rect->left > crystal->rect.right || rect->right < crystal->rect.left || rect->top > crystal->rect.bottom || rect->bottom < crystal->rect.top) {
            crystal = (Crystal*)ActorNextWithTag(&crystal->actor);
        } else {
            if ((rect->left + rect->right) / 2 < (int)crystal->position.x) {
                result = -1;
            } else {
                result = 1;
            }
            crystal = NULL;
        }
    }
    if (result != 0) {
        IocsPlayAudioEffect(kGameAudioEffectHit, 1);
    }
    return result;
}
int CrystalIsBomb(Rect* rect, int tag)
{
    int result = 0;
    Crystal* crystal = (Crystal*)ActorFindWithTag(tag);
    while (crystal != NULL) {
        if (crystal->speed <= 0.0 || rect->left > crystal->rect.right || rect->right < crystal->rect.left || rect->top > crystal->rect.bottom || rect->bottom < crystal->rect.top) {
            crystal = (Crystal*)ActorNextWithTag(&crystal->actor);
        } else {
            if ((rect->left + rect->right) / 2 < (int)crystal->position.x) {
                result = -1;
            } else {
                result = 1;
            }
            crystal->speed = 0.0;
            ActorTransition(&crystal->actor, (ActorFunction*)&CrystalBomb);
            crystal = NULL;
        }
    }
    return result;
}
