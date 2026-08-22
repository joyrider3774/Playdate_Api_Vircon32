/* *****************************************************************************
*  Playdate_Api_Vircon32: "examples/demo3/game.c"                              *
*  --------------------------------------------------------------------------- *
*  A static "how do bitmaps work on this platform" scene: loadBitmap +          *
*  drawBitmap (incl. flips), drawScaledBitmap, drawRotatedBitmap,             *
*  loadBitmapTable + getTableBitmap, and tileBitmap - every real (non-stub)    *
*  bitmap-drawing entry point pd_impl_bitmap.h implements. Draws once on       *
*  init, same "one screenshot is the whole regression check" style as         *
*  examples/demo2.                                                            *
*                                                                              *
*  The one thing this file does NOT (and can't) show: real Playdate source     *
*  calling `loadBitmap("images/icon.png")` at runtime with an arbitrary path   *
*  works completely unmodified here too - registerDemo3Assets() (see          *
*  vircon_assets.c) is the ONLY non-standard addition, called once before any  *
*  loadBitmap()/loadBitmapTable() call. Everything below this point is        *
*  ordinary PlaydateAPI usage, no different from a real Playdate game.        *
***************************************************************************** */

LCDBitmap* g_icon = NULL;
LCDBitmapTable* g_frames = NULL;

void drawLabel( PlaydateAPI* playdate, int x, int y, int* text )
{
    playdate->graphics->drawText( text, strlen( text ), kASCIIEncoding, x, y );
}

int eventHandler( PlaydateAPI* playdate, PDSystemEvent event, int arg )
{
    if( event != kEventInit )
      return 0;

    // the ONE non-standard call in this whole file - see this file's own
    // header comment and vircon_assets.c for why it has to exist on this
    // platform at all
    registerDemo3Assets();

    playdate->graphics->clear( kColorWhite );

    int* err = NULL;
    g_icon = playdate->graphics->loadBitmap( "icon", &err );
    g_frames = playdate->graphics->loadBitmapTable( "frames", &err );

    // a real registered custom font, much smaller/narrower than the BIOS
    // fallback font every label defaulted to before this - see
    // vircon_assets.c/font_data.h for the registration itself
    LCDFont* miniFont = playdate->graphics->loadFont( "minisans", &err );
    playdate->graphics->setFont( miniFont );

    // ===================== LEFT COLUMN (x=10..230) =====================

    // --- loadBitmap + drawBitmap, including every LCDBitmapFlip value ---
    drawLabel( playdate, 10, 5, "drawBitmap" );
    playdate->graphics->drawBitmap( g_icon, 10, 20, kBitmapUnflipped );
    playdate->graphics->drawBitmap( g_icon, 50, 20, kBitmapFlippedX );
    playdate->graphics->drawBitmap( g_icon, 90, 20, kBitmapFlippedY );
    playdate->graphics->drawBitmap( g_icon, 130, 20, kBitmapFlippedXY );

    // --- drawScaledBitmap - real GPU scaling, no pre-scaled asset needed ---
    // (a negative scale flips the bitmap AWAY from its own hotspot and the
    // shim compensates the draw position automatically, same idiom
    // drawBitmap's own flip uses under the hood - see
    // pd_impl_gfx_drawScaledBitmap's own header comment)
    drawLabel( playdate, 10, 65, "drawScaledBitmap: 0.5x / 1x / 2x / -1x" );
    playdate->graphics->drawScaledBitmap( g_icon, 10, 80, 0.5, 0.5 );
    playdate->graphics->drawScaledBitmap( g_icon, 35, 80, 1.0, 1.0 );
    playdate->graphics->drawScaledBitmap( g_icon, 75, 80, 2.0, 2.0 );
    playdate->graphics->drawScaledBitmap( g_icon, 150, 80, -1.0, 1.0 );

    // --- drawRotatedBitmap - rotates/scales around a chosen fraction of ---
    // --- the bitmap (0.5, 0.5 = its own true center) ---
    drawLabel( playdate, 10, 155, "drawRotatedBitmap" );
    playdate->graphics->drawRotatedBitmap( g_icon, 30, 190, 0.0, 0.5, 0.5, 1.0, 1.0 );
    playdate->graphics->drawRotatedBitmap( g_icon, 75, 190, 45.0, 0.5, 0.5, 1.0, 1.0 );
    playdate->graphics->drawRotatedBitmap( g_icon, 120, 190, 90.0, 0.5, 0.5, 1.0, 1.0 );
    playdate->graphics->drawRotatedBitmap( g_icon, 165, 190, 180.0, 0.5, 0.5, 1.0, 1.0 );

    // ===================== RIGHT COLUMN (x=250..390) ====================

    // --- loadBitmapTable + getTableBitmap - each frame addressed by a ---
    // --- plain integer index, no runtime cropping involved at all ---
    drawLabel( playdate, 250, 5, "getTableBitmap" );
    int i = 0;
    while( i < 4 )
    {
        LCDBitmap* frame = playdate->graphics->getTableBitmap( g_frames, i );
        playdate->graphics->drawBitmap( frame, 250 + i * 32, 20, kBitmapUnflipped );
        i = i + 1;
    }

    // --- tileBitmap - repeats one bitmap across an arbitrary-sized area ---
    drawLabel( playdate, 250, 65, "tileBitmap" );
    LCDBitmap* tileFrame = playdate->graphics->getTableBitmap( g_frames, 1 );
    playdate->graphics->tileBitmap( tileFrame, 250, 80, 140, 110, kBitmapUnflipped );

    return 0;
}
