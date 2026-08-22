/******************************************************************************
** XLander - A three-dimensional view-oriented lunar landing simulation for X
**
** Authors:
** Paul Riddle (paulr@umbc3.umbc.edu)
** Mike Friedman (mikef@umbc3.umbc.edu)
**
** University of Maryland, Baltimore Campus
**
** This program may be freely distributed in any form, providing the authors'
** names stay with it.  If you use any portion of this code, please give us
** credit.  Let us know if you like it!
******************************************************************************/

/* ported to Playdate by gwem <cofinalsubnets@gmail.com> */

/* ported to Vircon32 - see games/pdxlander/README.md for the full write-up.
 * Dialect changes from the real-Playdate source, beyond what's already
 * established project-wide (no ternary, no comma operator including a
 * for-loop's increment clause, no `static`, no unnamed prototype params,
 * no `f`/`u` literal suffixes, `Type[N] name` array order, no
 * `<angle-bracket>` includes, mandatory `&function` for callbacks,
 * `const char*` -> `int*`, `sinf`/`cosf`/`atan2f` -> `sin`/`cos`/`atan2`
 * (single float type)):
 *  - `LINE`/`LineSegment`/`DATABASE`/`LANDER` were `typedef struct { ... }
 *    Name;` (typedef'd anonymous structs, a confirmed rejected pattern) -
 *    now plain `struct Name { ... };`, referenced as `struct Name`
 *    everywhere. `LANDER`'s dead `char controls[7];` field (declared,
 *    never read or written anywhere in the original source) was dropped
 *    outright rather than guessing at char-array semantics for code that
 *    does nothing.
 *  - `LineSegment`'s fields were `short` - changed to `int` (this
 *    dialect's universal word-sized int, matching every other struct in
 *    this project; `short` was never verified to exist here and saves
 *    nothing under a word-addressed memory model anyway).
 *  - `CTM`/`PTM` 4x4 perspective matrices were `float[4][4]` FUNCTION
 *    PARAMETERS - converted to flat `float*` (16 elements, row-major,
 *    `CTM[r][c]` -> `CTM[r*4+c]`) throughout `LoadPerspectiveMatrix`/
 *    `MultPerspective`/`WorldToDisplay`, sidestepping any ambiguity around
 *    multi-dimensional array parameter decay in this dialect (real C
 *    decays `float CTM[4][4]` as a parameter to `float(*)[4]`, a shape
 *    this project has never needed or proven elsewhere).
 *  - `register` dropped (`WorldToDisplay`'s two temporaries) - storage-
 *    class keyword this dialect's parser rejects outright, not just
 *    ignores (VIRCON32_C_DIALECT.md's keyword table).
 *  - The two function-LOCAL `static` variables that must actually PERSIST
 *    across calls (`UpdateInstruments`'s `fuel_level`, read before being
 *    reassigned each call to animate the fuel gauge draining) were hoisted
 *    to file scope, same convention this project has used since
 *    kaesugaesu. `WorldToDisplay`'s `static float PTM[4][4]` and
 *    `UpdateInstruments`'s `heading_x`/`heading_y` did NOT need hoisting -
 *    each is fully overwritten before any read on every call, so a plain
 *    non-static local (re-initialized identically every call) is exactly
 *    behaviorally equivalent to what the static version did.
 *  - `formatString`/`error` are real variadic (printf-style) calls on real
 *    Playdate; this shim's ABI dropped `formatString` from
 *    `playdate_sys` entirely and reduced `error` to a single pre-formatted
 *    string (see pd_api_sys.h's own header comment - a KNOWN, PERMANENT
 *    gap, not an oversight). Every call site that built a dynamic message
 *    (`CrunchLander`/`RateLanding`/`UpdateDisplay`'s score/gravity/
 *    velocity readouts, `Error`) now builds its string manually via
 *    `itoa`/`strcat` and a new `format_float()` helper (below) instead -
 *    real `%d` substitution has an exact `itoa` equivalent; real `%.2f`/
 *    `%06.2f` do NOT (string.h's own `ftoa` is a fixed-5-decimal
 *    formatter with no width/precision control, `ftoa`'s own header
 *    comment marks it "not supported yet" for anything more), so
 *    `format_float(value, minIntDigits, buf)` reimplements 2-decimal
 *    rounding and zero-padding directly (round-to-nearest-hundredth via
 *    fixed-point scaling, then `itoa`+manual zero-padding) - written once,
 *    used for both the plain "%.2f" gravity readout (minIntDigits=1, i.e.
 *    no forced padding beyond a natural digit) and the zero-padded
 *    "%06.2f" velocity readout (minIntDigits=3, giving the same 6-
 *    character total width: 3 digits + '.' + 2 decimals).
 *  - `panel_bg`'s `0b10101010`-style binary literals aren't supported
 *    (`bad floating point literal` - a real, confirmed compile error,
 *    found while building probes/p24_pattern) - converted to hex
 *    (0xAA/0x55/0xFF). `(LCDColor) panel_bg` (real Playdate's own
 *    "cast an LCDPattern to LCDColor" idiom, an implicit array-decay-
 *    then-pointer-to-int cast) doesn't compile as one step in this
 *    dialect either ("cannot convert expression type from int[16] to
 *    int") - spelled `(LCDColor) &panel_bg[0]` instead, an explicit
 *    address-of that sidesteps the same implicit chain. Real per-pixel
 *    LCDPattern support was ADDED to this shim for this game
 *    (shim/pd_impl_context.h) - previously a totally unimplemented
 *    feature, see that file's own comment on `pd_impl_ctx_colorIsPattern`.
 *  - `Malloc`'s `size_t` parameter -> `int` (this dialect's universal
 *    size type - `sizeof` itself already returns a plain `int`, in WORDS
 *    not bytes, VIRCON32_C_DIALECT.md #7 - `size_t` was never proven to
 *    exist here and every other allocation wrapper in this project just
 *    uses `int`).
 *  - `memmove` (StoreLine's original growable-segment-array append) does
 *    not exist on this platform (misc.h has `memcpy`/`memset`/`memcmp`
 *    only, matching every earlier port's own "no memmove" finding) -
 *    `memcpy` is safe here regardless, since the destination slot and the
 *    source `LineSegment*` argument never overlap.
 *  - Every multi-declarator with a REPEATED POINTER STAR
 *    (`dbentry *entry, *temp;`) was split into separate
 *    declarations - the one specific multi-declarator shape this
 *    dialect's own doc says is rejected; plain non-pointer multi-
 *    declarators (`int x, y, r;`) are explicitly fine per the same doc
 *    and were left alone.
 *  - The original's single big `static void f1(...), f2(...), ...;`
 *    forward-declaration block (mixing void- and void*-returning
 *    functions under one shared base type, each with UNNAMED parameters)
 *    is gone - every function gets its own individual, fully-named
 *    prototype below instead (both the "no unnamed prototype parameters"
 *    and general multi-declarator caution this project has followed since
 *    kaesugaesu).
 *  - `clear_buffer(void)` was declared in that same block but never
 *    defined or called anywhere in the original source (dead/vestigial -
 *    would only have been a real link error if anything had actually
 *    called it) - dropped entirely, nothing else references it.
 *  - Every comma-operator statement chain (this source's dominant K&R
 *    idiom - `LoadWorld`'s nested-loop body being the largest single
 *    example, three back-to-back `DBInsert` calls each preceded by their
 *    own six field assignments, all originally ONE comma-chained
 *    statement) was split into ordinary semicolon-terminated statements;
 *    every ternary (`SetupSinCosTable`'s loop step, `LoadPerspectiveMatrix`/
 *    `Clip`'s conditional value picks, `nav_buttons`'s five thruster
 *    assignments, `LoadWorld`'s height roll, `UpdateDisplay`'s heading
 *    computation) became if/else - see VIRCON32_C_DIALECT.md's own #6 for
 *    why neither construct has any fixed-arity/rewrite trick, they're
 *    parser-level rejections.
 *  - Known, accepted VISUAL differences from real hardware, not bugs:
 *    `display->setInverted(1)` (this game's whole intended black-on-white
 *    <-> white-on-black inversion) is a documented shim no-op (real
 *    Playdate inverts the entire framebuffer post-render; this shim's
 *    vector-primitive drawing has no such post-process stage) - this port
 *    renders in NORMAL (non-inverted) polarity throughout, fully playable,
 *    just not inverted. `kColorXOR` (the heading needle, fuel gauge fill,
 *    and radar blips) draws as solid black rather than a true toggle-in-
 *    place blend - an existing, separately-documented shim simplification
 *    (pd_impl.h: "no XOR blending yet, closest available"), not anything
 *    new to this port. `setDrawMode(kDrawModeFillWhite)` is accepted but
 *    has no visible effect here (session 7's audit: draw-mode tinting only
 *    ever applied to ROM-texture bitmap draws, and this game draws no
 *    bitmaps at all - only vector primitives and registered-glyph text,
 *    neither of which this mode was ever wired to affect).
 */

#include "math.h"
#include "string.h"
#include "misc.h"


#define PHI 1.618 // golden ratio -- used to scale difficulty
#define viewWidth 400            /* Width and height of view window */
#define viewHeight 180
#define panelHeight 60          /* Height of control panel */
#define WORLD_LENGTH 20000       /* Length of world in pixels */
#define WORLD_WIDTH 20000        /* Width of world in pixels */
#define HALF_WORLD_LENGTH (WORLD_LENGTH >> 1)
#define HALF_WORLD_WIDTH (WORLD_WIDTH >> 1)
#define PIXELS_PER_FOOT 6        /* Number of pixels per foot */
#define TICKS_PER_SECOND 4       /* Number of frames per second */
#define ACCELERATION -5.310      /* Acceleration of gravity (ft/sec^2) */
#define RETRO 35.0               /* Acceleration due to retroactive thruster */
#define LATERAL_THRUST 5.0       /* Acceleration due to lateral thruster */
#ifndef PI
#define PI 3.1415926535897932384
#endif
#define HALFPI 1.5707963         /* pi/2 */
#define TWOPI100 628
#define TWOPI 6.2831853
#define VERT_SPEED 30.0          /* Maximum vertical speed without crashing */
#define LAT_SPEED 30.0           /* Maximum lateral speed without crashing */
#define RETRO_BURN 1.6           /* Retroactive thruster fuel consumption */
#define LATERAL_BURN 0.4         /* Lateral thruster fuel consumption */
#define FULL_TANK 320            /* Full tank of fuel */
#define MAX_VELOC 640.0          /* Maximum velocity */

#define LANDER_WIDTH 600
#define LANDER_HEIGHT 600
#define PAD_WIDTH 750
#define PAD_HEIGHT 750

/*
 * Lines in 3-space
 */
struct Line3D
{
    float x1, y1, z1;
    float x2, y2, z2;
};

/*
 * Data structure for the "world".  The world consists of a linked list
 * of lines in 3-space, an array of segments used to plot the world in the
 * window, and the view orientation.
 */
// GENUINE, PREVIOUSLY-UNDOCUMENTED DIALECT RULE found while porting this
// file (not specific to self-reference or by-value nesting, both red
// herrings chased first): the `struct` KEYWORD IS ONLY VALID AT THE
// DEFINITION SITE. This dialect auto-registers a struct's tag as a plain
// usable type name the moment it's defined - every USE site (locals,
// parameters, pointer members, sizeof, casts) must be the bare tag alone
// (`Line3D`, not `struct Line3D`); writing `struct Line3D` at a use site
// is a hard parse error ("expected a type" / "expected '{'" depending on
// context - confirmed via several minimal isolated repros, including
// `struct Node { int val; struct Node* next; };` failing at its OWN
// self-referential member, and `struct Node n;` as a plain local failing
// too, both fixed the same way: drop `struct` and it compiles). This is
// consistent with `pd_api_core.h`'s own `LCDRect_make(..., LCDRect* out)`
// - bare `LCDRect*`, no `struct` keyword, no typedef anywhere either -
// which was the clue that finally cracked this (every earlier probe/game
// in this project happened to only ever use pd_api's OWN pre-defined
// struct types this way, never define+immediately-reuse its own struct
// with the `struct` keyword at both ends the way this file's original
// K&R-era source pervasively does). `dbentry` still holds its six line
// coordinates FLATTENED (not a nested `Line3D` member) - that particular
// restructuring was already done before this was root-caused and works
// fine either way, so it was left as-is rather than reverted back to a
// nested `Line3D line;` member purely to prove the point twice.
struct dbentry
{
    float x1, y1, z1;
    float x2, y2, z2;
    dbentry* next;
};

// line in 2d display space
struct LineSegment
{
    int x1, y1, x2, y2;
};

struct database
{
    dbentry* lines;
    int linecount, segcount;
    LineSegment* segments;
    int min_x, min_y, max_x, max_y;
    int off_x, off_y, off_z;
};

struct LANDER
{
    int px, py, pz;
    int pitch, roll, yaw;
    int front_thruster, rear_thruster;
    int left_thruster, right_thruster;
    int retro_thruster;
    float vert_speed, heading, lat_veloc;
    float fuel, alt;
};


// =============================================================================
//   forward declarations (see this file's own port-notes comment above)
// =============================================================================

int update(void* userdata);
void draw_label(int x, int y, int pad, int* text);
void nav_buttons(void);
void seed_rng(void);
void UpdateInstruments(float heading, float roc, float fuel, int x, int y);
void Error(int* s);
void* Malloc(int n);
void Free(void* x);
void DBInsert(database* database, Line3D* line);
void DBPlot(database* db);
void UpdateDisplay(void);
void SetupSinCosTable(void);
void InitializeLander(void);
void DisplayWorld(void);
void Pause(int* msg);
void DBFinish(database* database);
void LoadWorld(void);
void DBInitFromData(database* db, Line3D* lines, int nlines);
void CrunchLander(void);
void RateLanding(void);
void LoadPerspectiveMatrix(float* CTM, float z);
void MultPerspective(float* CM, float* CTM, float* RM);
int Clip(float* CM1, float* CM2, float* RM1, float* RM2);
int WorldToDisplay(Line3D* line, LineSegment* segment);
void StoreLine(database* database, LineSegment* segment);
void DBFree(database* database);
int text_width(int* s);
int text_height(int* s);
void format_float(float value, int minIntDigits, int* out);


// =============================================================================
//   globals
// =============================================================================

int* fontpath = "/System/Fonts/Roobert-10-Bold";
LCDFont* font = NULL;
PlaydateAPI* Pd;

database world;
database craft;
database thrust;
database shadow;
LANDER lander;

bool paused;
float retro_thrust = RETRO;
float acceleration = ACCELERATION;
float[TWOPI100] SIN;
float[TWOPI100] COS;
int score = 0;

// hoisted from UpdateInstruments' original `static int fuel_level = 53;` -
// see this file's own port-notes comment for why this one (unlike the
// other two locals that used to be static in this function) genuinely
// needs to persist across calls
int fuel_level = 53;

Line3D[16] lander_data =
{
    /* BODY */
    /* Top half */
    { 0, 800, 0, 300, 500, 0 },
    { 0, 800, 0, -300, 500, 0 },
    { 0, 800, 0, 0, 500, 300 },
    { 0, 800, 0, 0, 500, -300 },
    /* Sides */
    { 0, 500, 300, 300, 500, 0 },
    { 300, 500, 0, 0, 500, -300 },
    { 0, 500, -300, -300, 500, 0 },
    { -300, 500, 0, 0, 500, 300 },
    /* Bottom half */
    { 0, 200, 0, 300, 500, 0 },
    { 0, 200, 0, -300, 500, 0 },
    { 0, 200, 0, 0, 500, 300 },
    { 0, 200, 0, 0, 500, -300 },
    /* LEGS */
    { 300, 500, 0, 300, 0, 0 },
    { -300, 500, 0, -300, 0, 0 },
    { 0, 500, 300, 0, 0, 300 },
    { 0, 500, -300, 0, 0, -300 },
};

// lander shadow
Line3D[4] shadow_data =
{
    { 300, 0, 0, 0, 0, 300 },
    { 0, 0, 300, -300, 0, 0 },
    { -300, 0, 0, 0, 0, -300 },
    { 0, 0, -300, 300, 0, 0 },
};

// thrust flames
Line3D[4] thrust_data =
{
    { 0, 200, 0, 100, -100, 30 },
    { 0, 200, 0, -50, -100, 100 },
    { 0, 200, 0, 10, -100, 40 },
    { 0, 200, 0, -100, -100, -40 },
};

Line3D[8] landingpad =
{
    { 0, 0, 0, 750, 0, 0 },
    { 0, 0, 0, 0, 0, 750, },
    { 750, 0, 0, 750, 0, 750 },
    { 0, 0, 750, 750, 0, 750 },
    { 0, 0, 0, 0, 750, 0 },
    { 0, 750, 0, 150, 750, 0 },
    { 150, 750, 0, 150, 550, 0 },
    { 150, 550, 0, 0, 550, 0 },
};

#define THRUSTSIZE (sizeof(thrust_data) / sizeof(Line3D))
#define SHADOWSIZE (sizeof(shadow_data) / sizeof(Line3D))
#define PADSIZE (sizeof(landingpad) / sizeof(Line3D))
#define LANDERSIZE (sizeof(lander_data) / sizeof(Line3D))

int eventHandler( PlaydateAPI* pd, PDSystemEvent event, int arg )
{
    if ( event == kEventInit )
    {
        Pd = pd;
        pd->display->setInverted(1);
        font = pd->graphics->loadFont(fontpath, NULL);
        pd->graphics->setFont(font);
        pd->graphics->setDrawMode(kDrawModeFillWhite);
        LoadWorld();
        DBInitFromData(&thrust, thrust_data, THRUSTSIZE);
        DBInitFromData(&shadow, shadow_data, SHADOWSIZE);
        DBInitFromData(&craft, lander_data, LANDERSIZE);
        InitializeLander();
        SetupSinCosTable();
        // NOT part of the original source: real Playdate's screen starts
        // blank/white before any draw call, an implicit guarantee this
        // shim's GPU doesn't make (confirmed empirically - the paused
        // "Press any button to begin" screen rendered on a solid BLACK
        // background otherwise, since `update()`'s own `clear(kColorWhite)`
        // only runs in the un-paused branch and this game's very first
        // real frame is the paused title screen). One explicit clear here
        // establishes the same known-white starting state real hardware
        // provides for free.
        pd->graphics->clear(kColorWhite);
        Pause("Press any button to begin");
        pd->system->setUpdateCallback(&update, pd);
    }
    return 0;
}

int update(void* userdata)
{
    if (paused)
    {
        PDButtons current, pushed, released;
        Pd->system->getButtonState(&current, &pushed, &released);
        if (pushed)
        {
            paused = false;
            InitializeLander();
        }
    }
    else
    {
        Pd->graphics->clear(kColorWhite);
        Pd->graphics->setScreenClipRect(0, 0, 400, 240);
        UpdateDisplay();
    }
    Pd->graphics->markUpdatedRows(0, LCD_ROWS);
    return 1;
}

/*
 * Transform x,y coordinate pairs from world space to position on
 * "radar" screen
 */
#define WorldToRadarX(x) (180 + (((int) (x) + (WORLD_WIDTH >> 1)) / 384))
#define WorldToRadarY(y) (viewHeight + 56 - (((int) (y) + (WORLD_LENGTH >> 1)) / 384))

void CrunchLander(void)
{
    int[96] s;
    int[16] tmp;
    strcpy(s, "CRASH!!     Final Score: ");
    itoa(score, tmp, 10);
    strcat(s, tmp);
    Pause(s);
    score = 0;
    acceleration = ACCELERATION;
    retro_thrust = RETRO;
}

/******************************************************************************
** RateLanding
**
** Award points based on how well the player landed
******************************************************************************/

void RateLanding(void)
{
    int x_distance = abs((int)(craft.off_x - (landingpad[0].x1 + (PAD_WIDTH >> 1))));
    int z_distance = abs((int)(craft.off_z - (landingpad[0].z1 + (PAD_HEIGHT >> 1))));
    int[96] s;
    int[16] tmp;

    if (x_distance > 250 || z_distance > 250)
    {
        strcpy(s, "Landed Off Pad!  Score: ");
        itoa(score, tmp, 10);
        strcat(s, tmp);
    }
    else
    {
        score += (int)(100.0 * (1 - ((lander.vert_speed + lander.lat_veloc) / 80.0)));
        strcpy(s, "Nice Landing!  Score: ");
        itoa(score, tmp, 10);
        strcat(s, tmp);
        /*
         * Make things a little tougher
         */
        acceleration *= PHI;
        retro_thrust *= PHI;
    }
    Pause(s);
}



void LoadPerspectiveMatrix(float* CTM, float z)
{
    float Tx, Ty, fd = 200.0, S;
    if ((z + fd) != 0.0) S = fd / (z + fd);
    else S = 0.0;
    Tx = (1.0 - S) * (viewWidth >> 1);
    Ty = (1.0 - S) * (viewWidth >> 2);
    CTM[0] = S;    // CTM[0][0]
    CTM[12] = Tx;  // CTM[3][0]
    CTM[5] = S;    // CTM[1][1]
    CTM[13] = Ty;  // CTM[3][1]
}

void MultPerspective(float* CM, float* CTM, float* RM)
{
    RM[0] = CTM[0]*CM[0] + CTM[4]*CM[1] + CTM[8]*CM[2]  + CTM[12]*CM[3];
    RM[1] = CTM[1]*CM[0] + CTM[5]*CM[1] + CTM[9]*CM[2]  + CTM[13]*CM[3];
    RM[2] = CTM[2]*CM[0] + CTM[6]*CM[1] + CTM[10]*CM[2] + CTM[14]*CM[3];
    RM[3] = CTM[3]*CM[0] + CTM[7]*CM[1] + CTM[11]*CM[2] + CTM[15]*CM[3];
}

int Clip(float* CM1, float* CM2, float* RM1, float* RM2)
{
    int crash = 2; // was `const int` - this dialect rejects `return`ing a
                   // const value from a non-const-returning function
                   // ("discards const qualifier"), unlike real C where
                   // that's always fine for a plain scalar value copy
    if ((CM1[2] < 0) && (CM2[2] < 0)) return 0;   /***  line is completely behind plane        ***/
    if ((CM1[2] >= 0) && (CM2[2] >= 0)) return 1; /***  line is in front of plane,no clipping  ***/
    if (CM1[2] == CM2[2]) return 1;

    float* rm;
    if (CM1[2] < 0) rm = RM1;
    else rm = RM2;

    rm[0] = CM2[0] - ((CM1[0]-CM2[0])/(CM1[2]-CM2[2]))*CM2[2];
    rm[1] = CM2[1] - ((CM1[1]-CM2[1])/(CM1[2]-CM2[2]))*CM2[2];
    rm[2] = 0;
    /***  calculate intersection point (x,y,0)   ***/
    if (((rm[0] < viewWidth) && (rm[0] > 0)) && ((rm[1] < viewHeight) && (rm[1] > 0)))
      return crash;
    return 1;
}

int WorldToDisplay(Line3D* line, LineSegment* segment)
{
    float[4] VP1, VP2;             /* viewing coordinates                  */
    float[4] NP1, NP2;             /* normalized coordinates               */
    float tx1, tx2;                   /* temporary storage for view transform */
    float ty1, ty2;
    float tz1, tz2;
    float[16] PTM =
    {
        0.0, 0.0, 0.0, 0.0,     /* matrix for perspective and norm. coord. */
        0.0, 0.0, 0.0, 0.0,
        0.0, 0.0, 1.0, 0.0,
        0.0, 0.0, 0.0, 1.0,
    };
    int px = lander.px;
    int py = lander.py;
    int pz = lander.pz;
    // pitch/roll/yaw dropped here - see the rotation-simplification
    // comment below for why they're provably always 0 and no longer read

    /*
     * Wrap the stuff that the user can't see.  This gives the illusion
     * of an "infinite" world.  (Well, almost...)
     */
    if (line->z1 < lander.pz)
    {
        line->z1 += WORLD_LENGTH;
        line->z2 += WORLD_LENGTH;
    }
    else if (line->z1 > lander.pz + WORLD_LENGTH)
    {
        line->z1 -= WORLD_LENGTH;
        line->z2 -= WORLD_LENGTH;
    }

    if (line->x1 < lander.px - (WORLD_WIDTH >> 1))
    {
        line->x1 += WORLD_WIDTH;
        line->x2 += WORLD_WIDTH;
    }
    else if (line->x1 > lander.px + (WORLD_WIDTH >> 1))
    {
        line->x1 -= WORLD_WIDTH;
        line->x2 -= WORLD_WIDTH;
    }

    /*
     * Translate viewpoint to world origin
     */
    VP1[0] = line->x1 - px;
    VP1[1] = line->y1 - py;
    VP1[2] = line->z1 - pz;
    VP1[3] = 1;
    VP2[0] = line->x2 - px;
    VP2[1] = line->y2 - py;
    VP2[2] = line->z2 - pz;
    VP2[3] = 1;

    /*
     * orient the view axes with world axes
     */
    // PERFORMANCE (not part of the original source): pitch/roll/yaw are
    // always 0 in this game (confirmed by grep - never assigned anywhere,
    // this camera only ever translates, see InitializeLander's own
    // comment on this). With SIN[0]=0/COS[0]=1, the full rotation-matrix
    // multiply below algebraically collapses to a pure identity transform
    // (tx=VP[0], ty=VP[1], tz=VP[2]) - every term multiplied by SIN[0]
    // drops out, every term multiplied by COS[0] is unchanged. This is an
    // EXACT simplification for this specific game, not an approximation -
    // worked out by hand and left as a comment for anyone re-adding
    // camera rotation later (at which point this whole block needs to
    // revert to the real matrix multiply, restoring the SIN[]/COS[]
    // lookups this replaces). Found worth doing after the user flagged
    // the emulator sitting at 100% of its per-frame CPU budget - this
    // removes 2 (endpoints) x 3 (axes) x ~3 multiplies/lookups from EVERY
    // one of the ~500+ world lines processed per frame, for zero visual
    // difference (confirmed via before/after screenshot, see
    // games/pdxlander/README.md).
    tx1 = VP1[0];
    tx2 = VP2[0];
    ty1 = VP1[1];
    ty2 = VP2[1];
    tz1 = VP1[2];
    tz2 = VP2[2];


    VP1[0] = tx1 + (viewWidth >> 1);
    VP2[0] = tx2 + (viewWidth >> 1);
    VP1[1] = ty1;
    VP2[1] = ty2;
    VP1[2] = tz1;
    VP2[2] = tz2;

    /*
     * Clip the line segment at z = 0
     */
    if (Clip(VP1, VP2, VP1, VP2) == 0) return 0;

    /*
     * Do perspective projection
     */
    LoadPerspectiveMatrix(PTM, VP1[2]);
    MultPerspective(VP1, PTM, NP1);
    LoadPerspectiveMatrix(PTM, VP2[2]);
    MultPerspective(VP2, PTM, NP2);

    NP1[1] = (float) viewHeight - NP1[1];
    NP2[1] = (float) viewHeight - NP2[1];

    /*
     * clip all lines completely out of window
     */
    if ((NP1[0] < 0.0 && NP2[0] < 0.0) ||
        (NP1[1] < 0.0 && NP2[1] < 0.0) ||
        (NP1[0] > (float) viewWidth && NP2[0] > (float) viewWidth) ||
        (NP1[1] > (float) viewHeight && NP2[1] > (float) viewHeight))
      return 0;

    // NOT part of the original source: a real bug found by the user -
    // long scribble/fan artifacts drawn WAY outside the play area. Root
    // cause: the "clip all lines completely out of window" check above
    // only rejects a line when BOTH endpoints are on the same side of the
    // same boundary (upstream's own logic, not something this port
    // changed) - it does NOT catch a line with one endpoint normally
    // on-screen and the other thrown out to an extreme coordinate by a
    // near-zero perspective divide (`LoadPerspectiveMatrix`'s `S =
    // fd/(z+fd)` - guarded against EXACTLY zero, per
    // VIRCON32_C_DIALECT.md's own hard-trap rule, but not against a
    // merely very SMALL `z+fd`, which blows S up to a huge value instead
    // of trapping). A wide reject-margin (tried first, 5000 units) did
    // NOT fix it - confirmed by the user still seeing the artifact -
    // because `drawLine` on this shim only does a cheap bounding-box
    // REJECT against the active clip rect (skip the draw entirely if it
    // can't possibly touch the clip rect), not real pixel-exact clipping
    // (see shim/pd_impl_context.h's own documented scope) - a line with
    // even ONE endpoint just a few hundred pixels past the 400x180
    // viewport still gets drawn in full, unclipped, past that boundary.
    // Fixed by CLAMPING each device coordinate directly to a small margin
    // around the viewport instead of just rejecting extreme cases - not a
    // true geometric line-clip (a clamped endpoint changes that segment's
    // apparent slope slightly for the portion beyond the boundary,
    // instead of being cut at the exact correct intersection point), but
    // it guarantees nothing ever draws far outside the play area, which
    // is what actually matters for a wireframe game where the "flattened"
    // clamped stub of a boundary-crossing line is not visually
    // distinguishable from a properly clipped one at this line width.
    // a NaN never equals itself (the one universal IEEE-754-safe NaN test,
    // no <math.h> isnan() needed/available) - a comparison-based clamp
    // alone would silently let a NaN value straight through unclamped
    // (every `<`/`>` comparison against NaN is false), so reject outright
    // if either endpoint went NaN before even attempting to clamp
    if (NP1[0] != NP1[0] || NP1[1] != NP1[1] || NP2[0] != NP2[0] || NP2[1] != NP2[1])
      return 0;

    if (NP1[0] < -50.0) NP1[0] = -50.0;
    else if (NP1[0] > (float) viewWidth + 50.0) NP1[0] = (float) viewWidth + 50.0;
    if (NP2[0] < -50.0) NP2[0] = -50.0;
    else if (NP2[0] > (float) viewWidth + 50.0) NP2[0] = (float) viewWidth + 50.0;
    if (NP1[1] < -50.0) NP1[1] = -50.0;
    else if (NP1[1] > (float) viewHeight + 50.0) NP1[1] = (float) viewHeight + 50.0;
    if (NP2[1] < -50.0) NP2[1] = -50.0;
    else if (NP2[1] > (float) viewHeight + 50.0) NP2[1] = (float) viewHeight + 50.0;

    /*
     * convert to device coordinates
     */
    segment->x1 = (int) NP1[0];
    segment->y1 = (int) NP1[1];
    segment->x2 = (int) NP2[0];
    segment->y2 = (int) NP2[1];
    return 1;
}

/******************************************************************************
** StoreLine
**
** Inserts the given line segment into the segment array for later plotting.
******************************************************************************/

void StoreLine(database* database, LineSegment* segment)
{
    int idx = database->segcount;
    database->segcount = database->segcount + 1;
    memcpy(&database->segments[idx], segment, sizeof(LineSegment));
}


/******************************************************************************
** DBPlot
**
** This plots the entire line database in the background buffer.  Then zeros
** out the segment index so we can store more lines for the next view.
******************************************************************************/

void DBPlot(database* db)
{
    dbentry* entry;
    LineSegment segment;
    Line3D line;

    for (entry = db->lines; entry; entry = entry->next)
    {
        line.x1 = entry->x1 + db->off_x;
        line.x2 = entry->x2 + db->off_x;
        line.y1 = entry->y1 + db->off_y;
        line.y2 = entry->y2 + db->off_y;
        line.z1 = entry->z1 + db->off_z;
        line.z2 = entry->z2 + db->off_z;
        if (WorldToDisplay(&line, &segment)) StoreLine(db, &segment);
    }
    if (!(db->segcount)) return;
    for (int i = db->segcount; i--;)
    {
        LineSegment seg = db->segments[i];
        // width=1, matching the original source exactly - a width=2
        // variant was tried as a performance workaround (this shim's
        // width<=1 diagonal-line path costs one GPU call PER PIXEL of
        // length, see pd_impl.h's own pd_impl_drawThinLine comment) but
        // is no longer needed now that the real bottleneck (fillRect's
        // O(height) GPU-call bug, see this file's own README) is fixed at
        // the shim level - and width=1 already had correct real segment
        // clipping from the start, where width>1 initially did not (a
        // second real shim bug found and fixed in the same investigation,
        // see the README's own write-up).
        Pd->graphics->drawLine(seg.x1, seg.y1, seg.x2, seg.y2, 1, kColorBlack);
    }
    db->segcount = 0;
}




/******************************************************************************
** DBInitFromData
**
** Create a pre-loaded database from a list of line segments
******************************************************************************/

void DBInitFromData(database* db, Line3D* lines, int nlines)
{
    // NOT part of the original source: real C guarantees global structs
    // (craft/thrust/shadow, all passed in here) start zero-initialized -
    // `db->lines`/`linecount`/`segcount` were never explicitly set before
    // the first DBInsert() call, relying entirely on that guarantee. This
    // dialect's own equivalent guarantee is unconfirmed, and the evidence
    // points at it not holding: DBInsert only ever INCREMENTS `linecount`
    // and PREPENDS onto `lines` (`entry->next = db->lines`) - if `lines`
    // started as garbage (non-NULL) instead of NULL, the very first
    // inserted entry's `next` would point at that garbage, and walking
    // the list later (DBPlot) would run past the real entries into
    // unrelated memory - reading it as further `dbentry` nodes forever
    // (or until it happens to fault), matching this port's real "CPU
    // HALTED" bug exactly: confirmed by a temporary hard iteration cap on
    // DBPlot's walk loop, which fixed the hang immediately.
    db->lines = NULL;
    db->linecount = 0;
    db->segcount = 0;

    for (int count = 0; count < nlines; count++)
      DBInsert(db, &lines[count]);
    DBFinish(db);
}

/******************************************************************************
** DBFinish
**
** This routine should be called when all entries have been inserted into
** the database.  It allocates space for the 2-d segment array used internally
** by the plotting routines.
******************************************************************************/

void DBFinish(database* database)
{
    database->segments = (LineSegment*) Malloc(database->linecount * sizeof(LineSegment));
    if (!database->segments)
      Error("Insufficient memory");
}

/******************************************************************************
** DBFree
**
** This frees up the entire database
******************************************************************************/

void DBFree(database* database)
{
    dbentry* entry = database->lines;
    dbentry* temp;
    while (entry)
    {
        temp = entry;
        entry = entry->next;
        Free(temp);
    }
    Free(database->segments);
}

/******************************************************************************
** DBInsert
**
** DBInsert takes a pointer to a LINE, creates a new database entry, and
** adds it to the supplied database.
******************************************************************************/

void DBInsert(database* database, Line3D* line)
{
    dbentry* entry = Malloc(sizeof(dbentry));
    if (!entry) Error("Insufficient memory");
    database->linecount++;
    // field-by-field, not memcpy - dbentry no longer has a nested Line3D
    // to copy into as one block, see the struct's own comment
    entry->x1 = line->x1;
    entry->y1 = line->y1;
    entry->z1 = line->z1;
    entry->x2 = line->x2;
    entry->y2 = line->y2;
    entry->z2 = line->z2;
    entry->next = database->lines;
    database->lines = entry;
}


#define EDGE_LENGTH 2000

/******************************************************************************
** InitializeLander
**
** Set up initial values for the lander when beginning a new game or
** a new landing.
******************************************************************************/

void InitializeLander(void)
{
    // NOT part of the original source: pitch/roll/yaw are never assigned
    // ANYWHERE in the whole game (confirmed by grep - this is a real,
    // deliberate upstream design: the camera only ever translates, never
    // rotates, so these three fields are meant to implicitly stay 0
    // forever, relying on real C's guaranteed zero-initialization of
    // global structs). This dialect's own zero-initialization guarantee
    // for globals is unconfirmed/unproven - explicit is safer than
    // relying on it, especially since WorldToDisplay uses these as direct
    // indices into SIN[TWOPI100]/COS[TWOPI100] (628-entry tables) - a
    // genuinely garbage (rather than merely wrong) value here would be an
    // out-of-bounds array read, not just a visual glitch, and a real
    // candidate for the "CPU halted" hang found while first playtesting
    // this port.
    lander.pitch = lander.roll = lander.yaw = 0;

    lander.px = craft.off_x = 0;
    lander.py = craft.off_y = 8000;
    craft.off_z = -HALF_WORLD_LENGTH;
    lander.pz = craft.off_z - 2000;
    lander.front_thruster = lander.rear_thruster = 0;
    lander.left_thruster = lander.right_thruster = 0;
    lander.retro_thruster = 0;
    lander.vert_speed = 0.0;
    lander.heading = 1.36;
    lander.lat_veloc = 100.0;
    lander.fuel = 320.0;
    lander.alt = craft.off_y / PIXELS_PER_FOOT;
}

/******************************************************************************
** SetupSinCosTable
**
** This loads a table with sine and cosine values.  The table is later
** accessed to speed up computations when plotting.
******************************************************************************/

void SetupSinCosTable(void)
{
    float t = 0.0;
    for (int i = 0; i < TWOPI100; i++)
    {
        SIN[i] = sin(t);
        COS[i] = cos(t);
        t += TWOPI / TWOPI100;
    }
}

void DisplayWorld(void)
{
    Pd->graphics->setScreenClipRect(0, 0, 400, 180);
    DBPlot(&world);
    DBPlot(&craft);

    /*
     * Display thrust flames if we are thrusting
     */
    if (lander.retro_thruster != 0)
    {
        thrust.off_x = craft.off_x;
        thrust.off_y = craft.off_y;
        thrust.off_z = craft.off_z;
        DBPlot(&thrust);
    }
    shadow.off_x = craft.off_x;
    shadow.off_z = craft.off_z;
    DBPlot(&shadow);
}

void LoadWorld(void)
{
    int count = 0;
    int x, y;
    int r = 0;
    int height;
    int goal_x, goal_y;
    float x_offset = (float) EDGE_LENGTH * cos(60.0 * PI / 180.0);
    float y_offset = (float) EDGE_LENGTH * sin(60.0 * PI / 180.0);
    Line3D line;

    // NOT part of the original source - same fix, same reasoning as
    // DBInitFromData's own comment above: `world` is built by direct
    // DBInsert calls here (not through DBInitFromData), so it needs the
    // same explicit reset independently.
    world.lines = NULL;
    world.linecount = 0;
    world.segcount = 0;

    world.min_x = world.min_y = -HALF_WORLD_LENGTH;
    world.max_x = world.max_y = HALF_WORLD_WIDTH;
    seed_rng();
    for (x = -HALF_WORLD_WIDTH; x < HALF_WORLD_WIDTH; x += EDGE_LENGTH + (int) x_offset)
    {
        for (y = r * (int) y_offset - HALF_WORLD_LENGTH; y < HALF_WORLD_LENGTH; y += (int) (2.0 * y_offset))
        {
            if (rand() % 3) height = 0;
            else height = rand() % 2500;

            line.x1 = x;
            line.y1 = height;
            line.z1 = y;
            line.x2 = x + EDGE_LENGTH;
            line.y2 = 0;
            line.z2 = y;
            DBInsert(&world, &line);

            line.x1 = x;
            line.y1 = height;
            line.z1 = y;
            line.x2 = x - (int) x_offset;
            line.y2 = 0;
            line.z2 = y - (int) y_offset;
            DBInsert(&world, &line);

            line.x1 = x;
            line.y1 = height;
            line.z1 = y;
            line.x2 = x - (int) x_offset;
            line.y2 = 0;
            line.z2 = y + (int) y_offset;
            DBInsert(&world, &line);
        }
        r = r ^ 1;
    }

    /*
     * Drop the landing pad "somewhere on the ground"
     */
    goal_x = (rand() % WORLD_WIDTH) - HALF_WORLD_WIDTH;
    goal_y = (rand() % WORLD_LENGTH) - HALF_WORLD_LENGTH;
    for (count = 0; count < PADSIZE; count++)
    {
        landingpad[count].x1 += goal_x;
        landingpad[count].x2 += goal_x;
        landingpad[count].z1 += goal_y;
        landingpad[count].z2 += goal_y;
        DBInsert(&world, &landingpad[count]);
    }
    DBFinish(&world);
}


// checkerboard control-panel backdrop - was `0b10101010`-style binary
// literals + real LCDPattern's own bitmap/mask split; converted to hex,
// see this file's own port-notes comment
int[16] panel_bg =
{
    // Bitmap
    0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55,
    // Mask
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
};

void UpdateDisplay(void)
{
    Pd->graphics->fillRect(0, viewHeight, viewWidth, panelHeight, (LCDColor) &panel_bg[0]);

    /* Heading indicator */
    Pd->graphics->fillEllipse(4, 184, 52, 52, 0.0, 359.0, kColorWhite);

    /* "Radar" display */
    Pd->graphics->fillRect(180, 184, 52, 52, kColorWhite);
    draw_label(60, viewHeight + 22, 2, "Heading");

    int[96] s;
    int[16] tmp;

    strcpy(s, "Gravity: ");
    format_float(acceleration, 1, tmp);
    strcat(s, tmp);
    strcat(s, " ft*s^-2");
    draw_label(240, 201, 2, s);

    strcpy(s, "Score: ");
    itoa(score, tmp, 10);
    strcat(s, tmp);
    draw_label(240, 183, 2, s);

    strcpy(s, "Velocity: ");
    format_float(lander.vert_speed, 3, tmp);
    strcat(s, tmp);
    strcat(s, " ft/s");
    draw_label(240, 219, 2, s);

    float lat_accel_x, lat_accel_y;
    float lat_veloc_x, lat_veloc_y;
    nav_buttons();

    if (lander.retro_thruster > 0) lander.fuel -= RETRO_BURN;
    if (lander.front_thruster > 0) lander.fuel -= LATERAL_BURN;
    if (lander.rear_thruster > 0)  lander.fuel -= LATERAL_BURN;
    if (lander.left_thruster > 0)  lander.fuel -= LATERAL_BURN;
    if (lander.right_thruster > 0) lander.fuel -= LATERAL_BURN;

    lander.vert_speed += (lander.retro_thruster + acceleration) / TICKS_PER_SECOND;
    lander.alt += lander.vert_speed / TICKS_PER_SECOND;
    lat_accel_x = lander.right_thruster - lander.left_thruster;
    lat_accel_y = lander.rear_thruster - lander.front_thruster;
    lat_veloc_x = lander.lat_veloc * cos(lander.heading) + lat_accel_x;
    lat_veloc_y = lander.lat_veloc * sin(lander.heading) + lat_accel_y;
    craft.off_x += (lat_veloc_x / TICKS_PER_SECOND) * PIXELS_PER_FOOT;
    craft.off_z += (lat_veloc_y / TICKS_PER_SECOND) * PIXELS_PER_FOOT;
    lander.lat_veloc = sqrt(lat_veloc_x * lat_veloc_x + lat_veloc_y * lat_veloc_y);

    if (lander.lat_veloc > MAX_VELOC) lander.lat_veloc = MAX_VELOC;
    if (lander.vert_speed > MAX_VELOC) lander.vert_speed = MAX_VELOC;

    if (lat_veloc_x != 0.0) lander.heading = atan2(lat_veloc_y, lat_veloc_x);
    else lander.heading = 0.0;

    /*
     * Wrap the coordinates around as the craft hits the boundaries
     * of the "world".  Also update the view so that it follows the craft
     * around with a little bit of lag.  This gives a pretty neat effect.
     */

    lander.px += (craft.off_x - lander.px) / 5;
    lander.py += (craft.off_y - lander.py) / 5;
    lander.pz += (craft.off_z - 2000 - lander.pz) / 5;

    if (craft.off_x < world.min_x)
    {
        craft.off_x = world.max_x;
        lander.px += WORLD_WIDTH;
    }
    else if (craft.off_x > world.max_x)
    {
        craft.off_x = world.min_x;
        lander.px -= WORLD_WIDTH;
    }

    if (craft.off_z < world.min_y)
    {
        craft.off_z = world.max_y;
        lander.pz += WORLD_LENGTH;
    }
    else if (craft.off_z > world.max_y)
    {
        craft.off_z = world.min_y;
        lander.pz -= WORLD_LENGTH;
    }

    if (lander.heading < 0.0) lander.heading += TWOPI;
    else if (lander.heading > TWOPI) lander.heading -= TWOPI;

    craft.off_y = (int) lander.alt * PIXELS_PER_FOOT;
    UpdateInstruments(lander.heading, lander.vert_speed, lander.fuel, craft.off_x, craft.off_z);
    DisplayWorld();
    if (lander.alt < 0.0)
    {
        if (-lander.vert_speed > VERT_SPEED || lander.lat_veloc > LAT_SPEED)
          CrunchLander();
        else
          RateLanding();
    }
}

void UpdateInstruments(float heading, float roc, float fuel, int x, int y)
{
    float heading_x = 50, heading_y = 15;
    int new_fuel_level = (int) fuel / 6;

    /*
     * Update heading indicator
     */
    heading_x = 30 + 24 * cos(heading);
    heading_y = 30 - 24 * sin(heading);
    Pd->graphics->drawLine(30, 210, (int) heading_x, viewHeight + (int) heading_y, 2, kColorXOR);

    /*
     * Update fuel gauge
     */
    Pd->graphics->fillRect(140, viewHeight + 4, 20, 53, kColorWhite);
    Pd->graphics->fillRect(140, viewHeight + 4 + 53 - fuel_level, 20, fuel_level, kColorXOR);
    fuel_level = new_fuel_level;
    draw_label(160, 184, 2, "F");
    draw_label(160, 219, 2, "E");

    /*
     * Display vertical speed
     */

    /*
     * Update "radar"
     */
    Pd->graphics->setScreenClipRect(180, 184, 52, 52);
    Pd->graphics->fillEllipse(
      WorldToRadarX(landingpad[0].x1),
      WorldToRadarY(landingpad[0].z1), 5, 5, 0.0, 360.0, kColorXOR);
    Pd->graphics->fillEllipse(
        WorldToRadarX(x),
        WorldToRadarY(y), 3, 3, 0.0, 360.0, kColorXOR);
}

int text_width(int* s)
{
    return Pd->graphics->getTextWidth(font, s, strlen(s), kASCIIEncoding, 0);
}
int text_height(int* s)
{
    return Pd->graphics->getTextHeightForMaxWidth(font, s, strlen(s), 1000, kASCIIEncoding, kWrapClip, 0, 0);
}

// Real Playdate draws this label's background BLACK, relying on
// `kDrawModeFillWhite` (set once, globally, in eventHandler) to force the
// TEXT white - real Playdate's fill modes work as a true per-pixel alpha
// mask (paint "ink" pixels the fill color, leave "background" pixels
// untouched/transparent so the black rect shows through), which is not
// something a GPU multiply-color tint on an already-flattened black-ink-
// on-white-background PNG texture region can reproduce: a uniform tint
// recolors the WHOLE glyph cell including its background, it can't
// selectively recolor just the ink while leaving the rest transparent
// (the same "no per-pixel invert on a ROM texture" wall already
// documented for `setInverted` - see this file's own port-notes comment).
// Confirmed empirically: with the rect left BLACK, `drawText` genuinely
// draws (glyph atlas untinted, i.e. its real black ink) - the label just
// disappears because it's black ink on a black rect, not because nothing
// is being drawn at all. Fixed by drawing the label's background WHITE
// instead of black, matching the rest of this port's already-accepted
// "normal, not inverted, polarity" - text reads black-on-white, fully
// legible, just not the highlighted black box real hardware shows.
void draw_label(int x, int y, int pad, int* text)
{
    int width = text_width(text) + 2 * pad;
    int height = text_height(text) + 2 * pad;
    Pd->graphics->fillRect(x, y, width, height, kColorWhite);
    Pd->graphics->drawText(text, strlen(text), kASCIIEncoding, x + pad, y + pad);
}

void seed_rng(void) { srand(Pd->system->getCurrentTimeMilliseconds()); }
void* Malloc(int n) { return Pd->system->realloc(NULL, n); }
void Free(void* x) { Pd->system->realloc(x, 0); }

void Error(int* s)
{
    int[128] msg;
    strcpy(msg, "Error:  ");
    strcat(msg, s);
    Pd->system->error(msg);
}

void Pause(int* msg)
{
    paused = true;
    int y = 116 - text_height(msg) / 2;
    int x = 196 - text_width(msg) / 2;
    draw_label(x, y, 2, msg);
}

// NOT part of the original source - replaces real Playdate's "%.2f"/
// "%06.2f" formatString substitutions (this shim's ABI dropped
// formatString outright, see this file's own port-notes comment). Rounds
// to the nearest hundredth via fixed-point scaling (matches "%.2f"'s own
// rounding behavior, not truncation), then left-zero-pads the integer
// part out to at least `minIntDigits` digits (minIntDigits=1 reproduces
// plain "%.2f"'s natural width; minIntDigits=3 reproduces "%06.2f"'s
// 6-character total width: 3 digits + '.' + 2 decimals).
void format_float(float value, int minIntDigits, int* out)
{
    bool neg = false;
    if (value < 0.0)
    {
        neg = true;
        value = -value;
    }
    int scaled = (int)(value * 100.0 + 0.5);
    int intpart = scaled / 100;
    int fracpart = scaled % 100;
    int[16] tmp;

    strcpy(out, "");
    if (neg) strcat(out, "-");

    itoa(intpart, tmp, 10);
    int len = strlen(tmp);
    for (int i = len; i < minIntDigits; i++)
      strcat(out, "0");
    strcat(out, tmp);

    strcat(out, ".");
    if (fracpart < 10) strcat(out, "0");
    itoa(fracpart, tmp, 10);
    strcat(out, tmp);
}

void nav_buttons(void)
{
    PDButtons current, pushed, released;
    Pd->system->getButtonState(&current, &pushed, &released);
    float angle = Pd->system->getCrankChange();
    if (lander.fuel <= 0.0)
    {
        lander.rear_thruster = lander.front_thruster = lander.left_thruster = lander.right_thruster = lander.retro_thruster = 0;
    }
    else
    {
        if (current & kButtonUp) lander.rear_thruster = LATERAL_THRUST;
        else lander.rear_thruster = 0;

        if (current & kButtonDown) lander.front_thruster = LATERAL_THRUST;
        else lander.front_thruster = 0;

        if (current & kButtonLeft) lander.left_thruster = LATERAL_THRUST;
        else lander.left_thruster = 0;

        if (current & kButtonRight) lander.right_thruster = LATERAL_THRUST;
        else lander.right_thruster = 0;

        if ((current & (kButtonA | kButtonB)) || (angle > 0.0)) lander.retro_thruster = retro_thrust;
        else lander.retro_thruster = 0;
    }
}
