// Rival.c - ライバル
//

// 内部関数
//
void RivalUnload(Rival* rival);
void RivalDraw(Rival* rival);
void RivalFly(Rival* rival);


// ライバルを初期化する
//
void RivalInitialize(void)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (sizeof (Rival) > kActorBlockSize) {
        playdate->system->error("rival actor size is over.");
    }
}

// ライバルを読み込む
//
void RivalLoad(void)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    Rival* rival = (Rival*)ActorLoad((ActorFunction*)&RivalFly, kGamePriorityRival);
    if (rival == NULL) {
        playdate->system->error("rival actor is not loaded.");
    }

    ActorSetUnload(&rival->actor, (ActorFunction*)&RivalUnload);
    ActorSetTag(&rival->actor, kGameTagRival);

    rival->position.x = (float)((kRivalRangeRight - kRivalRangeLeft) * 3 / 4);
    rival->position.y = (float)kRivalRangeMiddle;

    rival->direction = -1.0;

    rival->moveSpeed = 1.5;

    rival->curveMaximum = 2.0;
    rival->curveSpeed = rival->curveMaximum;
    rival->curveAccel = rival->curveMaximum / 16.0;

    rival->crystal = 6500;
}

// ライバルを解放する
//
void RivalUnload(Rival* rival)
{
}

// ライバルを描画する
//
void RivalDraw(Rival* rival)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    AsepriteDrawRotatedSpriteAnimation(&rival->animation, (int)rival->position.x, (int)rival->position.y, 0.0, 0.5, 0.5, rival->direction, 1.0, kDrawModeCopy);
}

// ライバルが飛ぶ
//
void RivalFly(Rival* rival)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (rival->actor.state == 0) {
        AsepriteStartSpriteAnimation(&rival->animation, "rival", "Idle", true);
        ++rival->actor.state;
    }

    if (rival->position.x <= (float)kRivalRangeLeft || rival->position.x >= (float)kRivalRangeRight) {
        rival->direction = -rival->direction;
    }
    rival->position.x += rival->moveSpeed * rival->direction;

    if (rival->curveSpeed <= -rival->curveMaximum || rival->curveSpeed >= rival->curveMaximum) {
        rival->curveAccel = -rival->curveAccel;
    }
    rival->curveSpeed += rival->curveAccel;
    rival->position.y += rival->curveSpeed;

    if (GameIsPlay()) {
        rival->crystal -= IocsGetFrameMillisecond();
        if (rival->crystal <= 0) {
            CrystalLoad(kGamePriorityCrystal, kGameTagCrystal, kGameOrderCrystal);
            rival->crystal = GameGetRealTime() + 750;
        }
    }

    AsepriteUpdateSpriteAnimation(&rival->animation);

    ActorSetDraw(&rival->actor, (ActorFunction*)&RivalDraw, kGameOrderRival);
}
