// Fade.c - フェード
//

// 内部関数
//
void FadeUnload(Fade* fade);
void FadeDraw(Fade* fade);
void FadeLoop(Fade* fade);


// フェードを初期化する
//
void FadeInitialize(void)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (sizeof (Fade) > kActorBlockSize) {
        playdate->system->error("fade actor size is over.");
    }
}

// フェードを読み込む
//
void FadeLoad(int type)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    Fade* fade = (Fade*)ActorLoad((ActorFunction*)&FadeLoop, kActorPrioritySize - 1);
    if (fade == NULL) {
        playdate->system->error("fade actor is not loaded.");
    }

    ActorSetUnload(&fade->actor, (ActorFunction*)&FadeUnload);
    ActorSetTag(&fade->actor, kActorTagSize - 1);

    fade->type = type;
    if (type == kFadeTypeIn) {
        fade->filter = kFilterBlack;
    } else {
        fade->filter = kFilterNone;
    }
}

// フェードを解放する
//
void FadeUnload(Fade* fade)
{
}

// フェードを描画する
//
void FadeDraw(Fade* fade)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    LCDColor color = FilterGetColor(fade->filter);
    playdate->graphics->setDrawMode(kDrawModeCopy);
    playdate->graphics->fillRect(0, 0, 400, 240, color);
}

// フェードを処理する
//
void FadeLoop(Fade* fade)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (fade->actor.state == 0) {
        ++fade->actor.state;
    }

    if (fade->type == kFadeTypeIn) {
        if (fade->filter < kFilterNone) {
            ++fade->filter;
        }
    } else {
        if (fade->filter > kFilterBlack) {
            --fade->filter;
        }
    }

    ActorSetDraw(&fade->actor, (ActorFunction*)&FadeDraw, kActorOrderFront);
}

// フェードを削除する
//
void FadeKill(void)
{
    Actor* actor = ActorFindWithTag(kActorTagSize - 1);
    if (actor != NULL) {
        ActorUnload(actor);
    }
}

// フェードが完了したかどうかを判定する
//
bool FadeIsDone(void)
{
    bool done = false;
    Fade* fade = (Fade*)ActorFindWithTag(kActorTagSize - 1);
    if (fade != NULL) {
        if (fade->type == kFadeTypeIn) {
            if (fade->filter == kFilterNone) {
                done = true;
            }
        } else {
            if (fade->filter == kFilterBlack) {
                done = true;
            }
        }
    }
    return done;
}
