//
//  rensutils.h
//
#ifndef rensutils_h
#define rensutils_h

#include "pd_api.h"

#define PI 3.14159265358979323846	 /* pi */
#define PI_2 1.57079632679489661923 /* pi/2 */
#define PI_4 0.78539816339744830962 /* pi/4 */

// Ported-for-this-dialect notes (see games/spaceshipment/README.md for the
// full writeup):
//  - no `<stdbool.h>`/`<stddef.h>` - bool is a native builtin type here and
//    every upstream `size_t` became plain `int` (no unsigned types at all).
//  - the "Ⓐ"/"£" button-icon glyphs upstream draws via kUTF8Encoding can't
//    be written as literal characters in this dialect's CP1252 source
//    charset - both fonts were baked with that icon glyph at the 96th cell
//    (ASCII codepoint 127, otherwise unused - see tools/fnt_to_widths.py),
//    so any call site that used to draw "Ⓐ"/"£" now draws one of these
//    fixed int[] "strings" instead, with kASCIIEncoding (not kUTF8Encoding -
//    there is nothing multi-byte to decode any more).
extern int[2] ICON_A_STR;
extern int[2] ICON_POUND_STR;

float rad2deg(float radians);
float deg2rad(float degrees);

void clamp(int* value, int min, int max);
void clampf(float* value, float min, float max);

int remEuclid(int a, int b);

bool linesIntersect(int ax, int ay, int bx, int by, int cx, int cy, int dx, int dy);
bool lineIntersectsRect(int x1, int y1, int x2, int y2, int rx1, int ry1, int rx2, int ry2);

LCDBitmap* loadImageAtPath(int* path);
LCDBitmapTable* loadSpritesheetAtPath(int* path);
// caller must have declared `LCDBitmap* VAR = NULL;` as a real (file-scope)
// global first - see this header's own comment above and
// games/spaceshipment/README.md for why upstream's own
// `static LCDBitmap* VAR = NULL;`-inside-the-macro form doesn't work here
// (this dialect has no `static` keyword at all, function-local or
// file-scope - VIRCON32_C_DIALECT.md's cheatsheet)
#define lazyLoadImageAtPath(VAR, FILE) if (VAR == NULL) { VAR = loadImageAtPath(FILE); }

// title.png is loaded independently from 3 different files upstream
// (end_credits.c, level/draw_ui.c, level_select/draw.c), each via its OWN
// `static LCDBitmap* titleImage`. A first attempt at porting this unified
// all three into one shared global (same asset path, so it looked like
// harmless deduplication) - reverted after noticing
// level_select/draw.c's drawStartTitle() calls freeBitmap() on its own
// copy once the title has flown off screen; sharing one global would have
// left the OTHER two call sites (draw_ui.c/end_credits.c, both reached
// much later - the last level's win screen, the credits screen) holding a
// dangling pointer into a freed bitmap. Each of the 3 call sites keeps its
// own independently-named global instead (titleImageLevelSelect/
// titleImageUI/titleImageCredits) - real per-file `static` isolation on
// real Playdate, reproduced here with unique names since this dialect has
// no `static` at all (VIRCON32_C_DIALECT.md's cheatsheet) and a shared
// name across files would be an illegal duplicate global declaration
// anyway. The small extra cost (each independently loads its own
// LCDBitmap wrapper struct around the SAME ROM texture region - not a
// pixel copy) is the same shape every other non-shared lazyLoadImageAtPath
// call site in this port already pays.

bool isPosOnScreen(int x, int y);

int numPlaces(int n);
float lerp(int start, int end, float ratio);

void setupRensUtils(void);

#endif /* rensutils_h */
