/* *****************************************************************************
*  Playdate_Api_Vircon32: "examples/demo1/main.c"                              *
*  --------------------------------------------------------------------------- *
*  The single compilation unit compile.exe actually sees (no linker on this    *
*  platform - CLAUDE.md point 4). Pulls in the shim, then the "game" source    *
*  (game.c, which only touches PlaydateAPI - see its own header comment),      *
*  then drives the Vircon32 entry point: wire up PlaydateAPI, call             *
*  eventHandler(kEventInit) once, then loop the registered update callback     *
*  every frame - this is the pattern a real amalgamated game build follows.    *
***************************************************************************** */

#include "../../shim/pd_impl.h"
#include "game.c"

playdate_sys g_sys;
playdate_graphics g_gfx;
PlaydateAPI g_playdate;

void main()
{
    g_playdate.system = &g_sys;
    g_playdate.graphics = &g_gfx;
    // every other PlaydateAPI subsystem pointer is left NULL: this demo (and
    // the shim so far) doesn't implement or touch them. A real game amalgam
    // would wire up every subsystem it actually calls into.

    pd_impl_init( &g_playdate );

    eventHandler( &g_playdate, kEventInit, 0 );

    while( true )
      pd_impl_runFrame();
}
