// Title.c - タイトル
//

// 内部関数
//
void TitleUnload(Title* title);
void TitleTransition(Title* title, TitleFunction* function);
void TitleLoad(Title* title);
void TitlePlay(Title* title);
void TitleDone(Title* title);

// 内部変数
//
int*[kTitleSpriteNameSize] titleSpriteNames = {
    "logo", "crystal", "notice", "fade",
};


// タイトルを更新する
//
void TitleUpdate(Title* title)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (title == NULL) {
        title = playdate->system->realloc(NULL, sizeof (Title));
        if (title == NULL) {
            playdate->system->error("title instance is not created.");
            return;
        }
        memset(title, 0, sizeof (Title));

        SceneSetUserdata(title);
        SceneSetUnload((SceneFunction*)&TitleUnload);

        AsepriteLoadSpriteList(titleSpriteNames, kTitleSpriteNameSize);

        LogoInitialize();
        CrystalInitialize();
        StarterInitialize();
        FadeInitialize();

        TitleTransition(title, (TitleFunction*)&TitleLoad);
    }

    if (title->function != NULL) {
        (*title->function)(title);
    }
}

// タイトルを解放する
//
void TitleUnload(Title* title)
{
    ActorUnloadAll();
    AsepriteUnloadAllSprites();
    IocsUnloadAllAudioEffects();
}

// 処理を遷移する
//
void TitleTransition(Title* title, TitleFunction* function)
{
    title->function = function;
    title->state = 0;
}

// タイトルを読み込む
//
void TitleLoad(Title* title)
{
    if (title->state == 0) {
        LogoLoad();
        FadeLoad(kFadeTypeIn);
        ++title->state;
    }

    if (FadeIsDone()) {
        FadeKill();
        TitleTransition(title, (TitleFunction*)&TitlePlay);
    }
}

// タイトルをプレイする
//
void TitlePlay(Title* title)
{
    if (title->state == 0) {
        StarterLoad();
        ++title->state;
    }

    if (StarterIsDone()) {
        TitleTransition(title, (TitleFunction*)&TitleDone);
    }
}

// タイトルを完了する
//
void TitleDone(Title* title)
{
    if (title->state == 0) {
        FadeLoad(kFadeTypeOut);
        ++title->state;
    }

    if (FadeIsDone()) {
        ActorUnloadAll();
        ApplicationTransition(kApplicationSceneGame);
    }
}
