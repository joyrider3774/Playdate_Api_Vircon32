// Scene.h - シーン
//
#ifndef SCENE_H
#define SCENE_H

// シーン関数
//
typedef void(void*) SceneFunction;

// シーンコントローラ
//
struct SceneController {
    SceneFunction* update;
    SceneFunction* unload;
    SceneFunction* transition;
    void* userdata;
};

// 外部参照関数
//
void SceneInitialize(void);
void SceneUpdateBegin(void);
void SceneUpdateEnd(void);
void SceneTransition(SceneFunction* transition);
void SceneSetUnload(SceneFunction* unload);
void SceneSetUserdata(void* userdata);
void* SceneGetUserdata(void);

#endif
