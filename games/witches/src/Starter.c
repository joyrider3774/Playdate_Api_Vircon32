// Starter.c - スターター
//

// 内部関数
//
void StarterUnload(Starter* starter);
void StarterDraw(Starter* starter);
void StarterLoop(Starter* starter);


// スターターを初期化する
//
void StarterInitialize(void)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (sizeof (Starter) > kActorBlockSize) {
        playdate->system->error("starter actor size is over.");
    }
}

// スターターを読み込む
//
void StarterLoad(void)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    Starter* starter = (Starter*)ActorLoad((ActorFunction*)&StarterLoop, kTitlePriorityStarter);
    if (starter == NULL) {
        playdate->system->error("starter actor is not loaded.");
    }

    ActorSetUnload(&starter->actor, (ActorFunction*)&StarterUnload);
    ActorSetTag(&starter->actor, kTitleTagStarter);

    starter->crank = 0.0;
    starter->millisecond = 0;
    starter->blink = 0;
}

// スターターを解放する
//
void StarterUnload(Starter* starter)
{
}

// スターターを描画する
//
void StarterDraw(Starter* starter)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (starter->blink < kStarterBlinkCycle) {
        AsepriteDrawSpriteAnimation(&starter->animation, 0, 0, kDrawModeCopy, kBitmapUnflipped);
    }
}

// スターターが待機する
//
void StarterLoop(Starter* starter)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (starter->actor.state == 0) {
        AsepriteStartSpriteAnimation(&starter->animation, "notice", "Start", true);
        ++starter->actor.state;
    }

    if (starter->actor.state == 1) {
        starter->crank += IocsGetCrankChange();
        if (starter->crank <= -360.0 || starter->crank >= 360.0) {
            IocsPlayAudioSystem(kIocsAudioSystemSamplePipo, 1);
            ++starter->actor.state;
        }

        AsepriteUpdateSpriteAnimation(&starter->animation);
    } else {
        starter->blink += kStarterBlinkInterval;
        if (starter->blink >= 2 * kStarterBlinkCycle) {
            starter->blink -= 2 * kStarterBlinkCycle;
        }

        starter->millisecond += IocsGetFrameMillisecond();
        if (starter->millisecond > kStarterMillisecondDone) {
            ActorUnload(&starter->actor);
            return;
        }
    }

    ActorSetDraw(&starter->actor, (ActorFunction*)&StarterDraw, kTitleOrderStarter);
}

// スターターが完了したかどうかを判定する
//
bool StarterIsDone(void)
{
    bool done = false;
    if (ActorFindWithTag(kTitleTagStarter) == NULL) {
        done = true;
    }
    return done;
}
