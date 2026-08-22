/* *****************************************************************************
*  Playdate_Api_Vircon32: "pd_api_lua.h"                                       *
*  --------------------------------------------------------------------------- *
*  OUT OF SCOPE (matches the SDL2 reference shim: "Lua API - non-functional,   *
*  all calls return 0/error"). Vircon32 has no Lua VM and no realistic way to  *
*  host one (no dynamic loading, ~2-3MB heap, single-TU C dialect) - a real    *
*  implementation isn't "fill in later", it's a different, much larger        *
*  project. Placeholder only, so `playdate->lua` exists as a correctly-typed  *
*  always-NULL field.                                                        *
***************************************************************************** */

// *****************************************************************************
    #ifndef PD_API_LUA_H
    #define PD_API_LUA_H
// *****************************************************************************

struct playdate_lua { int placeholder; };

// *****************************************************************************
    #endif
// *****************************************************************************
