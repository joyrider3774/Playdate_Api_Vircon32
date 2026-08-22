// Notice.c - 通知
//

// 内部関数
//
void NoticeUnload(Notice* notice);
void NoticeDraw(Notice* notice);
void NoticeLoop(Notice* notice);


// 通知を初期化する
//
void NoticeInitialize(void)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (sizeof (Notice) > kActorBlockSize) {
        playdate->system->error("notice actor size is over.");
    }
}

// 通知を読み込む
//
void NoticeLoad(void)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    Notice* notice = (Notice*)ActorLoad((ActorFunction*)&NoticeLoop, kGamePriorityNotice);
    if (notice == NULL) {
        playdate->system->error("notice actor is not loaded.");
    }

    ActorSetUnload(&notice->actor, (ActorFunction*)&NoticeUnload);
    ActorSetTag(&notice->actor, kGameTagNotice);
}

// 通知を解放する
//
void NoticeUnload(Notice* notice)
{
}

// 通知を描画する
//
void NoticeDraw(Notice* notice)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    {
        int offset = (int)(96.0 * (1.0 - cos((float)pi * 0.5 * (float)notice->inout / (float)kNoticeInoutMillisecond)));
        AsepriteDrawSpriteAnimation(&notice->animations[kNoticeAnimationJump], -offset, 0, kDrawModeCopy, kBitmapUnflipped);
        AsepriteDrawSpriteAnimation(&notice->animations[kNoticeAnimationMove], offset, 0, kDrawModeCopy, kBitmapUnflipped);
    }
}

// 通知が待機する
//
void NoticeLoop(Notice* notice)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (notice->actor.state == 0) {
        notice->inout = kNoticeInoutMillisecond;
        AsepriteStartSpriteAnimation(&notice->animations[kNoticeAnimationJump], "notice", "Left", true);
        AsepriteStartSpriteAnimation(&notice->animations[kNoticeAnimationMove], "notice", "Right", true);
        ++notice->actor.state;
    }

    if (notice->actor.state == 1) {
        notice->inout -= IocsGetFrameMillisecond();
        if (notice->inout <= 0) {
            notice->inout = 0;
            AsepriteStartSpriteAnimation(&notice->animations[kNoticeAnimationJump], "notice", "Jump", false);
            AsepriteStartSpriteAnimation(&notice->animations[kNoticeAnimationMove], "notice", "Move", false);
            ++notice->actor.state;
        }
    } else if (notice->actor.state == 2) {
        if (AsepriteIsSpriteAnimationDone(&notice->animations[kNoticeAnimationJump])) {
            ++notice->actor.state;
        }
    } else {
        notice->inout += IocsGetFrameMillisecond();
        if (notice->inout >= kNoticeInoutMillisecond) {
            notice->inout = kNoticeInoutMillisecond;
            ActorUnload(&notice->actor);
            return;
        }
    }

    AsepriteUpdateSpriteAnimation(&notice->animations[kNoticeAnimationJump]);
    AsepriteUpdateSpriteAnimation(&notice->animations[kNoticeAnimationMove]);

    ActorSetDraw(&notice->actor, (ActorFunction*)&NoticeDraw, kGameOrderNotice);
}
