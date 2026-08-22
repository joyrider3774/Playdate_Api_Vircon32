// Application.c - アプリケーション
//

// 内部変数
//
SceneFunction*[kApplicationSceneSize] applicationFunctions = {
    NULL,
    (SceneFunction*)&TitleUpdate,
    (SceneFunction*)&GameUpdate,
};
Application* application = NULL;


// アプリケーションを初期化する
//
void ApplicationInitialize(void)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    application = playdate->system->realloc(NULL, sizeof (Application));
    if (application == NULL) {
        playdate->system->error("application instance is not created.");
        return;
    }
    memset(application, 0, sizeof (Application));

    application->score = kApplicationScoreDefault;

    ApplicationTransition(kApplicationSceneTitle);
}

// アプリケーションのシーンを遷移する
//
void ApplicationTransition(int scene)
{
    SceneTransition(applicationFunctions[scene]);
}

// スコアを取得する
//
int ApplicationGetScore(void)
{
    if (application != NULL) {
        return application->score;
    }
    return 0;
}

// スコアを設定する
//
bool ApplicationSetScore(int score)
{
    bool result = false;
    if (application != NULL && application->score < score) {
        application->score = score;
        result = true;
    }
    return result;
}
