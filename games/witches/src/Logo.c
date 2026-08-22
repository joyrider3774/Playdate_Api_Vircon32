// Logo.c - ロゴ
//

// 内部関数
//
void LogoUnload(Logo* logo);
void LogoDraw(Logo* logo);
void LogoLoop(Logo* logo);


// ロゴを初期化する
//
void LogoInitialize(void)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (sizeof (Logo) > kActorBlockSize) {
        playdate->system->error("logo actor size is over.");
    }
}

// ロゴを読み込む
//
void LogoLoad(void)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    Logo* logo = (Logo*)ActorLoad((ActorFunction*)&LogoLoop, kTitlePriorityLogo);
    if (logo == NULL) {
        playdate->system->error("logo actor is not loaded.");
    }

    ActorSetUnload(&logo->actor, (ActorFunction*)&LogoUnload);
    ActorSetTag(&logo->actor, kTitleTagLogo);

    logo->crystal = 0;
}

// ロゴを解放する
//
void LogoUnload(Logo* logo)
{
}

// ロゴを描画する
//
void LogoDraw(Logo* logo)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    AsepriteDrawSpriteAnimation(&logo->animation, 0, 0, kDrawModeCopy, kBitmapUnflipped);
}

// ロゴが待機する
//
void LogoLoop(Logo* logo)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (logo->actor.state == 0) {
        AsepriteStartSpriteAnimation(&logo->animation, "logo", "Idle", true);
        ++logo->actor.state;
    }

    logo->crystal -= IocsGetFrameMillisecond();
    if (logo->crystal <= 0) {
        CrystalLoad(kTitlePriorityCrystal, kTitleTagCrystal, kTitleOrderCrystal);
        logo->crystal = IocsGetRandomRange(NULL, 1500, 3000);
    }

    AsepriteUpdateSpriteAnimation(&logo->animation);

    ActorSetDraw(&logo->actor, (ActorFunction*)&LogoDraw, kTitleOrderLogo);
}
