// Application.h - アプリケーション
//
#ifndef APPLICATION_H
#define APPLICATION_H

// シーン
//
#define kApplicationSceneNull 0
#define kApplicationSceneTitle 1
#define kApplicationSceneGame 2
#define kApplicationSceneSize 3

// スコア
//
#define kApplicationScoreDefault 5000

// アプリケーション
//
struct Application {
    int score;
};

// 外部参照関数
//
void ApplicationInitialize(void);
void ApplicationTransition(int scene);
int ApplicationGetScore(void);
bool ApplicationSetScore(int score);

#endif
