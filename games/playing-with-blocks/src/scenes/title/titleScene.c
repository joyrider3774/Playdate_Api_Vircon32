/* *****************************************************************************
*  games/playing-with-blocks/src/scenes/title/titleScene.c                    *
*  --------------------------------------------------------------------------- *
*  Port of the original src/scenes/title/titleScene.c. `static` dropped from  *
*  every file-scope helper/global (this dialect has no `static` at all - see  *
*  src/game.c's header comment). `initScene`/`updateScene`/`destroyScene`     *
*  are renamed with a `titleScene_` prefix - upstream's original short names  *
*  are reused VERBATIM by both scenes/options/optionsScene.c and              *
*  scenes/board/boardScene.c, and since `static` (which gave each one real    *
*  per-file scope in real C) doesn't exist here, this whole game is one flat, *
*  single-translation-unit namespace (VIRCON32_C_DIALECT.md SS11) - a bare    *
*  `initScene` defined in all three files would be a hard duplicate-symbol    *
*  redefinition, not silently-shadowed per-file scoping. `&functionName`      *
*  (not a bare function name) is used for every function-pointer struct-      *
*  field assignment, matching this project's established convention for      *
*  registering a callback through a typedef'd function-pointer field.         *
***************************************************************************** */

// Title screen image
LCDBitmap* titleBitmap = NULL;

void titleScene_init( Scene* scene )
{
    // Load title screen image
    titleBitmap = assetLoadBitmap( "images/title" );

    if( titleBitmap != NULL )
    {
        GFX->drawBitmap( titleBitmap, 0, 0, kBitmapUnflipped );
    }
}

bool titleScene_update( Scene* scene )
{
    PDButtons released;

    SYS->getButtonState( NULL, NULL, &released );

    // Press A button to start the game
    if( ( released & kButtonA ) == kButtonA )
    {
        gameChangeScene( optionsSceneCreate( true, true ) );

        return true;
    }

    return false;
}

void titleScene_destroy( Scene* scene )
{
    // Dispose of bitmap
    if( titleBitmap != NULL )
    {
        GFX->freeBitmap( titleBitmap );
    }

    // Dispose of scene
    SYS->realloc( scene, 0 );
}

// Create scene for title screen
Scene* titleSceneCreate( void )
{
    Scene* scene = SYS->realloc( NULL, sizeof( Scene ) );
    scene->name = "Title Screen";
    scene->init = &titleScene_init;
    scene->update = &titleScene_update;
    scene->destroy = &titleScene_destroy;

    return scene;
}
