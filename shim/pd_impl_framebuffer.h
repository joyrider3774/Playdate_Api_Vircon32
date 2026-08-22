/* *****************************************************************************
*  Playdate_Api_Vircon32: "shim/pd_impl_framebuffer.h"                         *
*  --------------------------------------------------------------------------- *
*  Real implementation of getFrame/getDisplayFrame/markUpdatedRows/display:    *
*  a real in-RAM 1bpp buffer (LCD_ROWSIZE x LCD_ROWS words, one word per       *
*  conceptual byte - CLAUDE.md point 5) that a game can read and write        *
*  directly, matching real Playdate's raw-framebuffer contract, PRESENTED by  *
*  scanning it and replaying it onto the GPU as run-length-batched filled     *
*  rects (draw_primitives.h's technique) rather than one draw call per pixel  *
*  - CLAUDE.md's originally-flagged plan for this problem, now implemented.   *
*                                                                              *
*  BIT CONVENTION (my own choice, NOT verified against Panic's real hardware  *
*  docs - flag this if exact getFrame bit-compatibility with a specific real  *
*  Playdate game's existing pixel-manipulation code ever matters): bit 1 =    *
*  white, bit 0 = black, MSB-first within each word (bit 7 = leftmost of the  *
*  8 pixels that word represents), matching the LCD_ROWSIZE=52-bytes-per-row  *
*  layout pd_api_core.h already defines.                                      *
*                                                                              *
*  SINGLE-BUFFER SIMPLIFICATION: getFrame() and getDisplayFrame() return the  *
*  SAME buffer (real Playdate distinguishes an actively-drawn-into buffer     *
*  from an already-presented one for partial-update diffing) - functionally  *
*  correct for "write pixels, see them presented", loses that diff-based     *
*  optimization. markUpdatedRows() is accepted but not acted on (this shim    *
*  always re-scans every row - see performance note below).                  *
*                                                                              *
*  LAYERING WITH THE VECTOR PRIMITIVES (pd_impl.h/pd_impl_bitmap.h/           *
*  pd_impl_text.h): those draw directly and immediately to the GPU; this      *
*  buffer is only presented once, at end of frame (pd_impl_runFrame, and only *
*  if the game has ever touched the buffer - see g_pd_frameBufferInUse). A    *
*  game mixing both styles within one update callback gets raw-buffer content *
*  drawn LAST (on top of anything drawn earlier that frame via the vector      *
*  primitives), not truly interleaved by call order the way real hardware's   *
*  single unified render target naturally is - a genuine simplification,      *
*  worth knowing if a specific game's rendering depends on that interleaving. *
*                                                                              *
*  PERFORMANCE (see VIRCON32_C_DIALECT.md #16 for the underlying cost model): *
*  a full replay is LCD_ROWS=240 row scans minimum (one filled-rect draw call *
*  per row even for a blank/solid buffer) and grows with however many color   *
*  runs actually exist per row - a game that writes dense, per-pixel-varying  *
*  content (heavy dithering, noise) every frame will generate far more draw   *
*  calls and may not hit 60fps. This is the real, inherent cost of emulating  *
*  a random-access framebuffer on a GPU that has no such primitive - not a    *
*  bug to optimize away, a fundamental tradeoff of the technique.             *
*                                                                              *
*  copyFrameBufferBitmap/getDisplayBufferBitmap/getDebugBitmap (session 7)    *
*  ARE real now - session 5's pushContext work gave LCDBitmap a real          *
*  pixel-buffer variant (pd_impl_bitmap.h's newBitmap()), which is exactly    *
*  what these needed; a per-pixel copy loop between the two 1bpp buffers      *
*  (different row strides - LCD_ROWSIZE vs LCDBitmap's own rowWords, so a     *
*  blind memcpy would be wrong) is all it takes. getDisplayBufferBitmap and   *
*  getDebugBitmap both alias the same copy - this shim has no draw/display   *
*  distinction (see the single-buffer note above) and no separate debug      *
*  overlay to show, so both just mean "what's in the buffer right now".      *
***************************************************************************** */

// *****************************************************************************
    #ifndef PD_IMPL_FRAMEBUFFER_H
    #define PD_IMPL_FRAMEBUFFER_H

    #include "../include/pd_api.h"
    #include "video.h"
    #include "misc.h"
    #include "pd_impl_bitmap.h" // for the pixel-buffer LCDBitmap copyFrameBufferBitmap et al need
// *****************************************************************************


#ifndef PD_SCREEN_OFFSET_X
int g_pd_drawOffsetX = 0;
int g_pd_drawOffsetY = 0;

#define PD_SCREEN_OFFSET_X (((screen_width  - LCD_COLUMNS) / 2) + g_pd_drawOffsetX)
#define PD_SCREEN_OFFSET_Y (((screen_height - LCD_ROWS) / 2) + g_pd_drawOffsetY)
#endif

#define PD_FRAME_BUFFER_SIZE (LCD_ROWSIZE * LCD_ROWS)

int[PD_FRAME_BUFFER_SIZE] g_pd_frameBuffer;
bool g_pd_frameBufferInUse = false; // set true the first time a game touches the buffer - see file header

int* pd_impl_gfx_getFrame()
{
    g_pd_frameBufferInUse = true;
    return g_pd_frameBuffer;
}

int* pd_impl_gfx_getDisplayFrame()
{
    g_pd_frameBufferInUse = true;
    return g_pd_frameBuffer; // same buffer, see file header
}

// shared by copyFrameBufferBitmap/getDisplayBufferBitmap/getDebugBitmap -
// see file header for why all three just mean "copy what's in the buffer
// right now" here. Per-pixel, not memcpy: g_pd_frameBuffer's row stride is
// LCD_ROWSIZE (Playdate's own byte-per-row convention), but the destination
// LCDBitmap's row stride is its own rowWords (pd_impl_bitmap.h's
// ceil(width/8)) - these aren't guaranteed equal, so a raw memcpy across
// them would silently skew every row after the first once they diverge.
LCDBitmap* pd_impl_fb_copyToBitmap()
{
    LCDBitmap* bmp = pd_impl_gfx_newBitmap( LCD_COLUMNS, LCD_ROWS, kColorWhite );
    if( bmp == NULL ) return NULL;

    for( int y = 0; y < LCD_ROWS; y++ )
    {
        int rowBase = y * LCD_ROWSIZE;
        for( int x = 0; x < LCD_COLUMNS; x++ )
        {
            int byteIndex = x / 8;
            int bitIndex = 7 - (x % 8);
            int bit = (g_pd_frameBuffer[rowBase + byteIndex] >> bitIndex) & 1;
            pd_impl_bitmap_setPixelBit( bmp, x, y, bit );
        }
    }

    return bmp;
}

LCDBitmap* pd_impl_gfx_copyFrameBufferBitmap()
{
    return pd_impl_fb_copyToBitmap();
}

LCDBitmap* pd_impl_gfx_getDisplayBufferBitmap()
{
    return pd_impl_fb_copyToBitmap();
}

LCDBitmap* pd_impl_gfx_getDebugBitmap()
{
    return pd_impl_fb_copyToBitmap();
}

void pd_impl_gfx_markUpdatedRows( int start, int end )
{
    // accepted, not acted on - this shim always re-scans every row, see file header
}

// scans one row for a run of same-colored pixels starting at (and
// including) startCol, returns the run's exclusive end column
int pd_impl_fb_findRunEnd( int rowBase, int startCol, int runColor )
{
    int col = startCol;

    while( col < LCD_COLUMNS )
    {
        int byteIndex = col / 8;
        int bitIndex = 7 - (col % 8);
        int word = g_pd_frameBuffer[rowBase + byteIndex];
        int bit = (word >> bitIndex) & 1;

        if( bit != runColor ) break;
        col = col + 1;
    }

    return col;
}

void pd_impl_gfx_display()
{
    for( int row = 0; row < LCD_ROWS; row++ )
    {
        int rowBase = row * LCD_ROWSIZE;
        int col = 0;

        while( col < LCD_COLUMNS )
        {
            int byteIndex = col / 8;
            int bitIndex = 7 - (col % 8);
            int word = g_pd_frameBuffer[rowBase + byteIndex];
            int runColor = (word >> bitIndex) & 1;

            int runEnd = pd_impl_fb_findRunEnd( rowBase, col, runColor );
            int runLen = runEnd - col;

            int vircColor = color_black;
            if( runColor == 1 ) vircColor = color_white;

            set_multiply_color( vircColor );

            int x1 = col + PD_SCREEN_OFFSET_X;
            int y1 = row + PD_SCREEN_OFFSET_Y;
            int x2 = x1 + runLen - 1;

            draw_filled_rectangle( x1, y1, x2, y1 );

            col = runEnd;
        }
    }
}


// =============================================================================
//   WIRING
// =============================================================================


void pd_impl_framebuffer_init( PlaydateAPI* api )
{
    api->graphics->getFrame = &pd_impl_gfx_getFrame;
    api->graphics->getDisplayFrame = &pd_impl_gfx_getDisplayFrame;
    api->graphics->markUpdatedRows = &pd_impl_gfx_markUpdatedRows;
    api->graphics->display = &pd_impl_gfx_display;
    api->graphics->copyFrameBufferBitmap = &pd_impl_gfx_copyFrameBufferBitmap;
    api->graphics->getDisplayBufferBitmap = &pd_impl_gfx_getDisplayBufferBitmap;
    api->graphics->getDebugBitmap = &pd_impl_gfx_getDebugBitmap;
}

// called once per frame by pd_impl_runFrame, AFTER the update callback -
// only actually presents anything if the game has ever called getFrame()/
// getDisplayFrame() (see g_pd_frameBufferInUse), so games that never touch
// the raw buffer pay nothing for this
void pd_impl_framebuffer_presentIfUsed()
{
    if( g_pd_frameBufferInUse )
      pd_impl_gfx_display();
}


// *****************************************************************************
    #endif
// *****************************************************************************
