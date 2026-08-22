// Announce.c - 告知
//

// 内部関数
//
void AnnounceUnload(Announce* announce);
void AnnounceDraw(Announce* announce);
void AnnounceLoop(Announce* announce);


// 告知を初期化する
//
void AnnounceInitialize(void)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (sizeof (Announce) > kActorBlockSize) {
        playdate->system->error("announce actor size is over.");
    }
}

// 告知を読み込む
//
void AnnounceLoad(int* text, int idle)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    Announce* announce = (Announce*)ActorLoad((ActorFunction*)&AnnounceLoop, kGamePriorityAnnounce);
    if (announce == NULL) {
        playdate->system->error("announce actor is not loaded.");
    }

    ActorSetUnload(&announce->actor, (ActorFunction*)&AnnounceUnload);
    ActorSetTag(&announce->actor, kGameTagAnnounce);

    announce->text = text;
    announce->idle = idle;
}

// 告知を解放する
//
void AnnounceUnload(Announce* announce)
{
}

// 告知を描画する
//
void AnnounceDraw(Announce* announce)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    {
        int width = kAnnounceRectWidth * (kAnnounceFadeMillisecond - announce->fade) / kAnnounceFadeMillisecond;
        playdate->graphics->setClipRect((kAnnounceRectWidth - width) / 2 + kAnnounceRectX, kAnnounceRectY, width, kAnnounceRectHeight);
    }

    playdate->graphics->setDrawMode(kDrawModeCopy);
    playdate->graphics->fillRect(kAnnounceRectX, kAnnounceRectY, kAnnounceRectWidth, kAnnounceRectHeight, kColorBlack);

    {
        IocsSetFont(kIocsFontGame);
        playdate->graphics->setDrawMode(kDrawModeFillWhite);
        playdate->graphics->drawText(announce->text, strlen(announce->text), kUTF8Encoding, (kAnnounceRectWidth - IocsGetTextWidth(kIocsFontGame, announce->text)) / 2 + kAnnounceRectX, (kAnnounceRectHeight - IocsGetFontHeight(kIocsFontGame)) / 2 + kAnnounceRectY);
    }

    playdate->graphics->clearClipRect();
}

// 告知が待機する
//
void AnnounceLoop(Announce* announce)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (announce->actor.state == 0) {
        announce->fade = kAnnounceFadeMillisecond;
        ++announce->actor.state;
    }

    {
        int frame = IocsGetFrameMillisecond();
        if (announce->idle > 0) {
            if (announce->fade > 0) {
                announce->fade -= frame;
                if (announce->fade < 0) {
                    announce->fade = 0;
                }
            } else {
                announce->idle -= frame;
                if (announce->idle < 0) {
                    announce->idle = 0;
                }
            }
        } else {
            if (announce->fade < kAnnounceFadeMillisecond) {
                announce->fade += frame;
                if (announce->fade >= kAnnounceFadeMillisecond) {
                    announce->fade = kAnnounceFadeMillisecond;
                    ActorUnload(&announce->actor);
                    return;
                }
            }
        }
    }

    ActorSetDraw(&announce->actor, (ActorFunction*)&AnnounceDraw, kGameOrderAnnounce);
}

// 告知が完了したかどうかを判定する
//
bool AnnounceIsDone(void)
{
    bool done = false;
    if (ActorFindWithTag(kGameTagAnnounce) == NULL) {
        done = true;
    }
    return done;
}
