// Status.c - ステータス
//

// 内部関数
//
void StatusUnload(Status* status);
void StatusDraw(Status* status);
void StatusLoop(Status* status);


// ステータスを初期化する
//
void StatusInitialize(void)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (sizeof (Status) > kActorBlockSize) {
        playdate->system->error("status actor size is over.");
    }
}

// ステータスを読み込む
//
void StatusLoad(void)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    Status* status = (Status*)ActorLoad((ActorFunction*)&StatusLoop, kGamePriorityStatus);
    if (status == NULL) {
        playdate->system->error("status actor is not loaded.");
    }

    ActorSetUnload(&status->actor, (ActorFunction*)&StatusUnload);
    ActorSetTag(&status->actor, kGameTagStatus);
}

// ステータスを解放する
//
void StatusUnload(Status* status)
{
}

// ステータスを描画する
//
void StatusDraw(Status* status)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    AsepriteDrawSpriteAnimation(&status->animations[kStatusAnimationBack], 0, 200, kDrawModeCopy, kBitmapUnflipped);
    AsepriteDrawRotatedSpriteAnimation(&status->animations[kStatusAnimationYou], 20, 238, 0.0, 0.5, 1.0, 1.0, 1.0, kDrawModeCopy);
    AsepriteDrawRotatedSpriteAnimation(&status->animations[kStatusAnimationRival], 380, 238, 0.0, 0.5, 1.0, -1.0, 1.0, kDrawModeCopy);

    // タイムの表示 (real formatString("%d",...) は variadic - この
    // プラットフォームには無いので itoa に置き換え)
    {
        int[12] text;
        itoa(GameGetViewTime(), text, 10);
        IocsSetFont(kIocsFontGame);
        playdate->graphics->setDrawMode(kDrawModeFillWhite);
        playdate->graphics->drawText(text, strlen(text), kUTF8Encoding, 232 - IocsGetTextWidth(kIocsFontGame, text), 224);
    }

    int light = BackGetScoreLight();
    int dark = BackGetScoreDark();
    {
        int[12] text;
        itoa(light, text, 10);
        IocsSetFont(kIocsFontGame);
        playdate->graphics->setDrawMode(kDrawModeFillWhite);
        playdate->graphics->drawText(text, strlen(text), kUTF8Encoding, 40, 224);
    }
    {
        int[12] text;
        itoa(dark, text, 10);
        IocsSetFont(kIocsFontGame);
        playdate->graphics->setDrawMode(kDrawModeFillWhite);
        playdate->graphics->drawText(text, strlen(text), kUTF8Encoding, 400 - 40 - IocsGetTextWidth(kIocsFontGame, text), 224);
    }
    {
        int width = 304 * light / (light + dark);
        if (width == 0 && light > 0) {
            width = 1;
        }
        playdate->graphics->setDrawMode(kDrawModeCopy);
        playdate->graphics->fillRect(48, 210, width, 6, kColorWhite);
    }
}

// ステータスが待機する
//
void StatusLoop(Status* status)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (status->actor.state == 0) {
        AsepriteStartSpriteAnimation(&status->animations[kStatusAnimationBack], "status", "Idle", false);
        AsepriteStartSpriteAnimation(&status->animations[kStatusAnimationYou], "you", "Idle", true);
        AsepriteStartSpriteAnimation(&status->animations[kStatusAnimationRival], "rival", "Idle", true);
        ++status->actor.state;
    }

    AsepriteUpdateSpriteAnimation(&status->animations[kStatusAnimationBack]);
    AsepriteUpdateSpriteAnimation(&status->animations[kStatusAnimationYou]);
    AsepriteUpdateSpriteAnimation(&status->animations[kStatusAnimationRival]);

    ActorSetDraw(&status->actor, (ActorFunction*)&StatusDraw, kGameOrderStatus);
}
