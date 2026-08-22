/* *****************************************************************************
*  Playdate_Api_Vircon32: "examples/demo1/game.c"                              *
*  --------------------------------------------------------------------------- *
*  A tiny "unaltered-style" Playdate game: only calls through the PlaydateAPI  *
*  struct, exactly like real Playdate C source would. Moves a filled square   *
*  with the d-pad. Proves the shim end-to-end, not just that its types        *
*  compile: this is a real caller, driving real (if minimal) implementations. *
***************************************************************************** */

int g_square_x = 40;
int g_square_y = 40;

int game_update( void* userdata )
{
    PlaydateAPI* playdate = (PlaydateAPI*)userdata;

    PDButtons pushed;
    playdate->system->getButtonState( NULL, &pushed, NULL );

    if( pushed & kButtonLeft )  g_square_x -= 20;
    if( pushed & kButtonRight ) g_square_x += 20;
    if( pushed & kButtonUp )    g_square_y -= 20;
    if( pushed & kButtonDown )  g_square_y += 20;

    playdate->graphics->clear( kColorWhite );
    playdate->graphics->fillRect( g_square_x, g_square_y, 40, 40, kColorBlack );

    return 1;
}

int eventHandler( PlaydateAPI* playdate, PDSystemEvent event, int arg )
{
    if( event == kEventInit )
      playdate->system->setUpdateCallback( &game_update, playdate );

    return 0;
}
