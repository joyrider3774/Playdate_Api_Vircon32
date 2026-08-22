/* *****************************************************************************
*  games/playing-with-blocks/src/game.c                                       *
*  --------------------------------------------------------------------------- *
*  Port of the original src/game.c. Dialect changes from upstream:            *
*   - `typedef enum { Running, SceneTransition } RunStatus;` (anonymous enum) *
*     is rejected outright by this compiler - confirmed empirically, even a   *
*     TAGGED `typedef enum Name {...} Name;` fails ("expected a type") since  *
*     this dialect has no `enum` keyword support at all (this project's own   *
*     shim headers already avoided real `enum` for their own reasons - this   *
*     port is the first to confirm the keyword doesn't exist here at all).    *
*     Replaced with plain #define int constants, matching the shim's own      *
*     established convention (pd_api_core.h's header comment).                *
*   - `typedef struct { ... } GameState;` (anonymous struct) is rejected the  *
*     same way as the anonymous enum - given a bare tag (`struct GameState`), *
*     no typedef needed (the bare tag is directly usable as a type once the   *
*     struct is defined - VIRCON32_C_DIALECT.md's "struct is a               *
*     definition-only keyword" finding from the pdxlander port).              *
*   - `static` (globals and file-scope helper functions) is dropped entirely  *
*     - unsupported on this platform (no linker, single TU, every game.c-     *
*     style file in the whole amalgamation shares one flat namespace).        *
*   - SYS->logToConsole()'s two "%s" debug messages are rebuilt into a single *
*     string manually (strcpy/strcat) since this shim's logToConsole takes    *
*     one already-formatted string, not a printf-style format + varargs.      *
***************************************************************************** */

#define kRunning 0
#define kSceneTransition 1

struct GameState
{
    int status;
    Scene* currentScene;
    Scene* nextScene;
};

PlaydateAPI* pd = NULL;

GameState* gameState = NULL;

int gameUpdate( void* userdata );

void gameInit( PlaydateAPI* playdate )
{
    pd = playdate;

    // Bake-time asset bridge (NOT part of upstream) - must run before any
    // scene's init() calls loadBitmap/loadFont/sample->load, see
    // src/vircon_assets.c's own header comment
    registerPlayingWithBlocksAssets();

    pd->display->setRefreshRate( FPS );

    SYS->setUpdateCallback( &gameUpdate, NULL );

    gameState = SYS->realloc( NULL, sizeof( GameState ) );
    gameState->status = kSceneTransition;
    gameState->currentScene = NULL;
    gameState->nextScene = titleSceneCreate();
}

int gameUpdate( void* userdata )
{
    int[256] msg;

    switch( gameState->status )
    {
        case kRunning:
            gameState->currentScene->update( gameState->currentScene );
            break;

        case kSceneTransition:
            if( gameState->currentScene != NULL )
            {
                strcpy( msg, "Destroying scene '" );
                strcat( msg, gameState->currentScene->name );
                strcat( msg, "'" );
                SYS->logToConsole( msg );

                gameState->currentScene->destroy( gameState->currentScene );
            }

            if( gameState->nextScene != NULL )
            {
                strcpy( msg, "Switching to scene '" );
                strcat( msg, gameState->nextScene->name );
                strcat( msg, "'" );
                SYS->logToConsole( msg );

                gameState->currentScene = gameState->nextScene;
                gameState->nextScene = NULL;
                gameState->currentScene->init( gameState->currentScene );
            }

            gameState->status = kRunning;
            break;
    }

    return 1;
}

void gameChangeScene( Scene* scene )
{
    if( gameState->status != kSceneTransition )
    {
        gameState->nextScene = scene;
        gameState->status = kSceneTransition;
    }
}
