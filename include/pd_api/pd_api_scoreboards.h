/* *****************************************************************************
*  Playdate_Api_Vircon32: "pd_api_scoreboards.h"                               *
*  --------------------------------------------------------------------------- *
*  OUT OF SCOPE (matches the SDL2 reference shim: "Scoreboards - all return    *
*  -1"). Requires network access, which Vircon32 has no hardware or emulator   *
*  support for at all. Placeholder only, so `playdate->scoreboards` exists as  *
*  a correctly-typed always-NULL field.                                       *
***************************************************************************** */

// *****************************************************************************
    #ifndef PD_API_SCOREBOARDS_H
    #define PD_API_SCOREBOARDS_H
// *****************************************************************************

struct playdate_scoreboards { int placeholder; };

// *****************************************************************************
    #endif
// *****************************************************************************
