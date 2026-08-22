// Scene.c - シーン
//

// 内部変数
//
SceneController* sceneController = NULL;


// シーンを初期化する
//
void SceneInitialize(void)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    sceneController = playdate->system->realloc(NULL, sizeof (SceneController));
    if (sceneController == NULL) {
        playdate->system->error("scene controller instance is not created.");
        return;
    }
    memset(sceneController, 0, sizeof (SceneController));

    // NULL on this platform is -1, not 0 (VIRCON32_C_DIALECT.md #12) - the
    // memset above only zeroes these fields, it does NOT make them NULL,
    // and every check below (`!= NULL`/`== NULL`) is comparing against -1.
    // Left as memset-zero, `update`/`unload`/`transition`/`userdata` all
    // read as literal 0 - which is a VALID, callable-looking address on
    // this platform - so `if (sceneController->update != NULL)` on the
    // very first frame (0 != -1) incorrectly evaluated true and called
    // through address 0, hard-crashing the CPU immediately. Explicit NULL
    // assignment here is the real fix, confirmed via on-screen debug
    // markers narrowing the crash down to exactly this line.
    sceneController->update = NULL;
    sceneController->unload = NULL;
    sceneController->transition = NULL;
    sceneController->userdata = NULL;
}

// シーンの更新を開始する
//
void SceneUpdateBegin(void)
{
    if (sceneController->update != NULL) {
        (*sceneController->update)(sceneController->userdata);
    }
}

// シーンの更新を終了する
//
void SceneUpdateEnd(void)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (sceneController->transition != NULL) {
        if (sceneController->unload != NULL) {
            (*sceneController->unload)(sceneController->userdata);
            sceneController->unload = NULL;
        }
        if (sceneController->userdata != NULL) {
            playdate->system->realloc(sceneController->userdata, 0);
            sceneController->userdata = NULL;
        }
        sceneController->update = sceneController->transition;
        sceneController->transition = NULL;
    }
}

// 遷移を予約する
//
void SceneTransition(SceneFunction* transition)
{
    sceneController->transition = transition;
}

// シーンの解放処理を設定する
//
void SceneSetUnload(SceneFunction* unload)
{
    sceneController->unload = unload;
}

// ユーザデータを設定する
//
void SceneSetUserdata(void* userdata)
{
    sceneController->userdata = userdata;
}

// ユーザデータを取得する
//
void* SceneGetUserdata(void)
{
    return sceneController->userdata;
}
