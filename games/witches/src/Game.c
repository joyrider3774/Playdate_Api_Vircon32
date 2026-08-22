// Game.c - ゲーム
//

// 内部関数
//
void GameUnload(Game* game);
void GameTransition(Game* game, GameFunction* function);
void GameLoad(Game* game);
void GameStart(Game* game);
void GamePlay(Game* game);
void GameTimeUp(Game* game);
void GameResult(Game* game);
void GameDone(Game* game);
void GameHit(Game* game);

// 内部変数
//
int*[kGameSpriteNameSize] gameSpriteNames = {
    "back", "you", "aim", "magic", "rival", "cat", "crystal", "status", "notice", "fade",
};
int*[kGameAudioEffectSize] gameAudioEffectPaths = {
    "sounds/jump", "sounds/hit", "sounds/cat",
};
int*[kGameAudioMusicSize] gameAudioMusicPaths = {
    "sounds/bgm", "sounds/win", "sounds/lose",
};


// ゲームを更新する
//
void GameUpdate(Game* game)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (game == NULL) {
        game = playdate->system->realloc(NULL, sizeof (Game));
        if (game == NULL) {
            playdate->system->error("game instance is not created.");
            return;
        }
        memset(game, 0, sizeof (Game));

        SceneSetUserdata(game);
        SceneSetUnload((SceneFunction*)&GameUnload);

        game->time = kGameTimeStart;
        game->play = false;

        AsepriteLoadSpriteList(gameSpriteNames, kGameSpriteNameSize);
        IocsLoadAudioEffects(gameAudioEffectPaths, kGameAudioEffectSize);

        BackInitialize();
        YouInitialize();
        MagicInitialize();
        RivalInitialize();
        CatInitialize();
        CrystalInitialize();
        StatusInitialize();
        AnnounceInitialize();
        NoticeInitialize();
        FadeInitialize();

        GameTransition(game, (GameFunction*)&GameLoad);
    }

    if (game->function != NULL) {
        (*game->function)(game);
    }
}

// ゲームを解放する
//
void GameUnload(Game* game)
{
    ActorUnloadAll();
    AsepriteUnloadAllSprites();
    IocsUnloadAllAudioEffects();
}

// 処理を遷移する
//
void GameTransition(Game* game, GameFunction* function)
{
    game->function = function;
    game->state = 0;
}

// ゲームを読み込む
//
void GameLoad(Game* game)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (game->state == 0) {
        BackLoad();
        YouLoad();
        RivalLoad();
        CatLoad();
        StatusLoad();
        NoticeLoad();
        FadeLoad(kFadeTypeIn);

        IocsPlayAudioMusic(gameAudioMusicPaths[kGameAudioMusicBgm], 0);

        ++game->state;
    }

    if (FadeIsDone()) {
        FadeKill();
        GameTransition(game, (GameFunction*)&GameStart);
    }
}

// ゲームを開始する
//
void GameStart(Game* game)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (game->state == 0) {
        AnnounceLoad("LIGHT UP THE DARKNESS", kAnnounceIdleMillisecond);
        ++game->state;
    }

    if (AnnounceIsDone()) {
        GameTransition(game, (GameFunction*)&GamePlay);
    }
}

// ゲームをプレイする
//
void GamePlay(Game* game)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (game->state == 0) {
        game->play = true;
        ++game->state;
    }

    GameHit(game);

    if (game->time > 0) {
        --game->time;
    } else {
        GameTransition(game, (GameFunction*)&GameTimeUp);
    }
}

// ゲームが終了する
//
void GameTimeUp(Game* game)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (game->state == 0) {
        AnnounceLoad("TIME UP", kAnnounceIdleMillisecond);
        game->play = false;
        IocsStopAudioMusic(3.0);
        ++game->state;
    }

    if (AnnounceIsDone()) {
        GameTransition(game, (GameFunction*)&GameResult);
    }
}

// ゲームの結果を表示する
//
void GameResult(Game* game)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (game->state == 0) {
        int light = BackGetScoreLight();
        int dark = BackGetScoreDark();
        int result = 2;
        if (light > dark) {
            result = 0;
        } else if (light < dark) {
            result = 1;
        }

        if (result == 0) {
            AnnounceLoad("LIGHT WINS", 2 * kAnnounceIdleMillisecond);
            IocsPlayAudioMusic(gameAudioMusicPaths[kGameAudioMusicWin], 1);
        } else if (result == 1) {
            AnnounceLoad("DARKNESS WINS", 2 * kAnnounceIdleMillisecond);
            IocsPlayAudioMusic(gameAudioMusicPaths[kGameAudioMusicLose], 1);
        } else {
            AnnounceLoad("WORLD IS GRAY", 2 * kAnnounceIdleMillisecond);
        }

        game->play = false;
        ++game->state;
    }

    if (AnnounceIsDone()) {
        GameTransition(game, (GameFunction*)&GameDone);
    }
}

// ゲームを完了する
//
void GameDone(Game* game)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (game->state == 0) {
        FadeLoad(kFadeTypeOut);
        ++game->state;
    }

    if (FadeIsDone()) {
        ActorUnloadAll();
        ApplicationTransition(kApplicationSceneTitle);
    }
}

// ゲームがプレイ中かどうかを判定する
//
bool GameIsPlay(void)
{
    Game* game = (Game*)SceneGetUserdata();
    if (game != NULL) {
        return game->play;
    }
    return false;
}

// ゲームの時間を取得する
//
int GameGetRealTime(void)
{
    Game* game = (Game*)SceneGetUserdata();
    if (game != NULL) {
        return game->time;
    }
    return 0;
}
int GameGetViewTime(void)
{
    Game* game = (Game*)SceneGetUserdata();
    if (game != NULL) {
        return game->time / 2;
    }
    return 0;
}

// ヒット判定を行う
//
void GameHit(Game* game)
{
    {
        Magic* magic = (Magic*)ActorFindWithTag(kGameTagMagic);
        while (magic != NULL) {
            int result = CrystalIsBomb(&magic->rect, kGameTagCrystal);
            if (result != 0) {
                ActorUnload(&magic->actor);
            }
            magic = (Magic*)ActorNextWithTag(&magic->actor);
        }
    }

    {
        Rect* rect = YouGetRect();
        if (rect != NULL) {
            int result = CatIsHit(rect);
            if (result == 0) {
                result = CrystalIsHit(rect, kGameTagCrystal);
            }
            if (result != 0) {
                YouDamage(result);
            }
        }
    }
}
