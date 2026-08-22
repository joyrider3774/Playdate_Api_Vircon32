/* *****************************************************************************
*  Playdate_Api_Vircon32: "examples/demo2/game.c"                              *
*  --------------------------------------------------------------------------- *
*  A static "kitchen sink" scene exercising every playdate_graphics vector     *
*  primitive pd_impl.h implements for real (2026-08-20 batch: drawRect,        *
*  drawLine incl. thick, fillTriangle, fillPolygon, drawEllipse/fillEllipse,   *
*  drawRoundRect/fillRoundRect, setPixel). Draws once on init - no per-frame   *
*  animation needed, this is purely a visual regression check via one         *
*  screenshot.                                                                *
*                                                                              *
*  Session 11 addition: a second column on the right edge (x=300-395, clear   *
*  of every original shape above, which tops out at x=290) re-draws the       *
*  fillable primitives with a real LCDPattern color instead of solid black -  *
*  the original solid-color shapes are untouched, this is purely additive.   *
*  Uses a real 50/50 checkerboard (0xAA/0x55), not a sparse density - see     *
*  CLAUDE.md's spaceshipment-transition-wipe entry for why a sparse pattern   *
*  can majority-vote to invisible solid black on this shim's GPU-path        *
*  pattern renderer. Rows show as flat horizontal bands, not a fine checker  *
*  texture - that's the real, deliberate fidelity level of this shim's       *
*  pattern support (per-row majority vote, not per-pixel), not a bug.        *
***************************************************************************** */

int[16] demo2_checker =
{
    0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
};

int eventHandler( PlaydateAPI* playdate, PDSystemEvent event, int arg )
{
    if( event != kEventInit )
      return 0;

    playdate->graphics->clear( kColorWhite );

    // outlined rect, top-left
    playdate->graphics->drawRect( 10, 10, 60, 40, kColorBlack );

    // thin + thick line, below the rect
    playdate->graphics->drawLine( 10, 60, 70, 60, 1, kColorBlack );
    playdate->graphics->drawLine( 10, 70, 70, 90, 6, kColorBlack );

    // filled triangle
    playdate->graphics->fillTriangle( 100, 10, 70, 60, 130, 60, kColorBlack );

    // filled 5-point star via fillPolygon (10 alternating outer/inner points)
    int cx = 100, cy = 130, outerR = 30, innerR = 12;
    int[10] starx;
    int[10] stary;

    for( int i = 0; i < 5; i++ )
    {
        float outerAngle = (-90 + i * 72) * pi / 180.0;
        float innerAngle = (-90 + i * 72 + 36) * pi / 180.0;

        starx[i*2 + 0] = cx + (int)(outerR * cos(outerAngle));
        stary[i*2 + 0] = cy + (int)(outerR * sin(outerAngle));
        starx[i*2 + 1] = cx + (int)(innerR * cos(innerAngle));
        stary[i*2 + 1] = cy + (int)(innerR * sin(innerAngle));
    }

    int[20] starCoords;
    for( int i = 0; i < 10; i++ )
    {
        starCoords[i*2 + 0] = starx[i];
        starCoords[i*2 + 1] = stary[i];
    }
    playdate->graphics->fillPolygon( 10, starCoords, kColorBlack, kPolygonFillEvenOdd );

    // outlined ellipse (wide oval, full 0-360)
    playdate->graphics->drawEllipse( 150, 100, 80, 40, 1, 0.0, 360.0, kColorBlack );

    // filled ellipse (narrow oval)
    playdate->graphics->fillEllipse( 250, 100, 40, 80, 0.0, 360.0, kColorBlack );

    // outlined + filled round rects, side by side near the bottom
    playdate->graphics->drawRoundRect( 10, 180, 80, 50, 12, 1, kColorBlack );
    playdate->graphics->fillRoundRect( 110, 180, 80, 50, 12, kColorBlack );

    // a handful of lone pixels as a simple setPixel check
    for( int i = 0; i < 20; i++ )
      playdate->graphics->setPixel( 220 + i, 190 + (i % 3), kColorBlack );

    // --- pattern-color column (new, additive - see file header comment) ---

    // pattern-filled rect
    playdate->graphics->fillRect( 300, 5, 90, 30, (LCDColor)&demo2_checker[0] );
    playdate->graphics->drawRect( 300, 5, 90, 30, kColorBlack );

    // pattern-filled triangle
    playdate->graphics->fillTriangle( 345, 45, 305, 85, 385, 85, (LCDColor)&demo2_checker[0] );

    // pattern-filled 5-point star, same construction as the solid one above
    int pcx = 345, pcy = 110, pOuterR = 18, pInnerR = 7;
    int[10] pstarx;
    int[10] pstary;

    for( int i = 0; i < 5; i++ )
    {
        float outerAngle = (-90 + i * 72) * pi / 180.0;
        float innerAngle = (-90 + i * 72 + 36) * pi / 180.0;

        pstarx[i*2 + 0] = pcx + (int)(pOuterR * cos(outerAngle));
        pstary[i*2 + 0] = pcy + (int)(pOuterR * sin(outerAngle));
        pstarx[i*2 + 1] = pcx + (int)(pInnerR * cos(innerAngle));
        pstary[i*2 + 1] = pcy + (int)(pInnerR * sin(innerAngle));
    }

    int[20] pstarCoords;
    for( int i = 0; i < 10; i++ )
    {
        pstarCoords[i*2 + 0] = pstarx[i];
        pstarCoords[i*2 + 1] = pstary[i];
    }
    playdate->graphics->fillPolygon( 10, pstarCoords, (LCDColor)&demo2_checker[0], kPolygonFillEvenOdd );

    // pattern-filled ellipse
    playdate->graphics->fillEllipse( 300, 135, 90, 35, 0.0, 360.0, (LCDColor)&demo2_checker[0] );
    playdate->graphics->drawEllipse( 300, 135, 90, 35, 1, 0.0, 360.0, kColorBlack );

    // pattern-filled round rect
    playdate->graphics->fillRoundRect( 300, 180, 90, 50, 10, (LCDColor)&demo2_checker[0] );
    playdate->graphics->drawRoundRect( 300, 180, 90, 50, 10, 1, kColorBlack );

    return 0;
}
