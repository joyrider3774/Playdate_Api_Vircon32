/* *****************************************************************************
*  Playdate_Api_Vircon32: "pd_api.h"                                           *
*  --------------------------------------------------------------------------- *
*  Root header, mirrors the real Panic pd_api.h: pulls in every subsystem and  *
*  ties them together as the PlaydateAPI struct games receive. See CLAUDE.md   *
*  for scope/status and each pd_api/*.h for its own notes.                    *
*                                                                              *
*  Ordering matters here more than in the real header: this dialect has no    *
*  linker, so every included file must have already introduced any type it    *
*  uses (or a forward declaration of it) by the time it's referenced -        *
*  pd_api_core.h first (shared enums/rects), then sys before gfx (gfx forward *
*  -declares LCDBitmap that sys.h's setMenuImage already needs), then         *
*  gfx before sprite (sprite embeds PDRect/LCDRect and references LCDBitmap). *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef PD_API_H
    #define PD_API_H

    #include "pd_api/pd_api_core.h"
    #include "pd_api/pd_api_sys.h"
    #include "pd_api/pd_api_gfx.h"
    #include "pd_api/pd_api_sprite.h"
    #include "pd_api/pd_api_sound.h"
    #include "pd_api/pd_api_file.h"
    #include "pd_api/pd_api_json.h"
    #include "pd_api/pd_api_display.h"
    #include "pd_api/pd_api_lua.h"
    #include "pd_api/pd_api_scoreboards.h"
// *****************************************************************************


struct PlaydateAPI
{
    playdate_sys* system;
    playdate_file* file;
    playdate_graphics* graphics;
    playdate_sprite* sprite;
    playdate_display* display;
    playdate_sound* sound;
    playdate_lua* lua;
    playdate_json* json;
    playdate_scoreboards* scoreboards;
};

typedef int PDSystemEvent;
#define kEventInit          0
#define kEventInitLua       1
#define kEventLock          2
#define kEventUnlock        3
#define kEventPause         4
#define kEventResume        5
#define kEventTerminate     6
#define kEventKeyPressed    7   // arg is keycode
#define kEventKeyReleased   8
#define kEventLowPower      9
#define kEventMirrorStarted 10
#define kEventMirrorEnded   11

// main entry point, defined in game code, called by the shim for the events
// above - real signature is "int eventHandler(PlaydateAPI*, PDSystemEvent,
// uint32_t arg)"; forward-declared here so the shim's main loop can call it
// before the game's own source (which defines it) is #included.
int eventHandler( PlaydateAPI* playdate, PDSystemEvent event, int arg );


// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
