/* *****************************************************************************
*  Playdate_Api_Vircon32: "pd_api_core.h"                                      *
*  --------------------------------------------------------------------------- *
*  Shared enums/structs/typedefs used across the Playdate API shim. Mirrors    *
*  the real Panic pd_api.h types, adapted to the Vircon32 C dialect:           *
*   - "typedef <type> <name>" ordering (see VIRCON32_C_DIALECT.md #2)          *
*   - struct tag name IS the type name, no separate typedef needed             *
*   - NO struct/union may cross a function boundary by value if > 1 word       *
*     (VIRCON32_C_DIALECT.md #4/#15.1) - PDRect (4 floats) and LCDRect (4      *
*     ints) are BOTH > 1 word, so every real pd_api.h signature that passed    *
*     or returned them by value has been rewritten to the out-pointer idiom    *
*     (#15.2) here and in every subsystem header. This is a REQUIRED ABI       *
*     change, not a style choice - call sites using the by-value form in       *
*     original Playdate game source will need editing (see CLAUDE.md).        *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef PD_API_CORE_H
    #define PD_API_CORE_H
// *****************************************************************************


// =============================================================================
//   RECTANGLES (both are > 1 word: always passed/returned via pointer)
// =============================================================================


// pixel-space rect, integer bounds (right/bottom are exclusive, matches real API)
struct LCDRect
{
    int left;
    int right;
    int top;
    int bottom;
};

// helper: fills *out - never returns LCDRect by value (4 words > 1 word limit)
void LCDRect_make( int x, int y, int width, int height, LCDRect* out )
{
    out->left = x;
    out->right = x + width;
    out->top = y;
    out->bottom = y + height;
}

// -----------------------------------------------------------------------------

// float-space rect used by the sprite API
struct PDRect
{
    float x;
    float y;
    float width;
    float height;
};

void PDRect_make( float x, float y, float width, float height, PDRect* out )
{
    out->x = x;
    out->y = y;
    out->width = width;
    out->height = height;
}


// =============================================================================
//   PLAYDATE SCREEN GEOMETRY (real hardware constants - NOT Vircon32's own,
//   which are screen_width/screen_height = 640x360 from video.h)
// =============================================================================


#define LCD_COLUMNS 400
#define LCD_ROWS    240
#define LCD_ROWSIZE 52   // bytes per row of the 1bpp framebuffer (400 px / 8, rounded up)


// =============================================================================
//   DRAWING ENUMS
// =============================================================================


typedef int LCDBitmapDrawMode;
#define kDrawModeCopy            0
#define kDrawModeWhiteTransparent 1
#define kDrawModeBlackTransparent 2
#define kDrawModeFillWhite        3
#define kDrawModeFillBlack        4
#define kDrawModeXOR              5
#define kDrawModeNXOR             6
#define kDrawModeInverted         7

typedef int LCDBitmapFlip;
#define kBitmapUnflipped   0
#define kBitmapFlippedX    1
#define kBitmapFlippedY    2
#define kBitmapFlippedXY   3

typedef int LCDSolidColor;
#define kColorBlack 0
#define kColorWhite 1
#define kColorClear 2
#define kColorXOR   3

// real API: LCDColor is either an LCDSolidColor value or a pointer to an
// 8x8 LCDPattern, distinguished by magnitude (matches uintptr_t trick upstream).
// Vircon32 has no uintptr_t, but a pointer value fits in one int word, so the
// same trick works via explicit (int) casts at the call site.
typedef int LCDColor;

typedef int LCDLineCapStyle;
#define kLineCapStyleButt   0
#define kLineCapStyleSquare 1
#define kLineCapStyleRound  2

typedef int LCDPolygonFillRule;
#define kPolygonFillNonZero 0
#define kPolygonFillEvenOdd 1

typedef int PDTextWrappingMode;
#define kWrapClip      0
#define kWrapCharacter 1
#define kWrapWord      2

typedef int PDTextAlignment;
#define kAlignTextLeft   0
#define kAlignTextCenter 1
#define kAlignTextRight  2

typedef int PDStringEncoding;
#define kASCIIEncoding  0
#define kUTF8Encoding   1
#define k16BitLEEncoding 2

// 8x8 pattern: 8 words image data, 8 words mask (one word per byte-equivalent,
// same semantics as the real 16-byte LCDPattern, just word-sized entries).
// Array typedef syntax is reversed from standard C: "typedef <type>[N] <name>".
typedef int[16] LCDPattern;


// =============================================================================
//   INPUT / SYSTEM ENUMS
// =============================================================================


typedef int PDButtons;
#define kButtonLeft  1
#define kButtonRight 2
#define kButtonUp    4
#define kButtonDown  8
#define kButtonB     16
#define kButtonA     32

typedef int PDLanguage;
#define kPDLanguageEnglish  0
#define kPDLanguageJapanese 1
#define kPDLanguageUnknown  2

typedef int PDPeripherals;
#define kNone           0
#define kAccelerometer  1
#define kAllPeripherals 0xffff

struct PDDateTime
{
    int year;
    int month;   // 1-12
    int day;     // 1-31
    int weekday; // 1=monday..7=sunday
    int hour;    // 0-23
    int minute;
    int second;
};

struct PDInfo
{
    int osversion;
    PDLanguage language;
};


// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
