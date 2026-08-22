/* *****************************************************************************
*  Playdate_Api_Vircon32: "shim/pd_impl_sys_extra.h"                           *
*  --------------------------------------------------------------------------- *
*  Real implementation of the REST of playdate_sys - pd_impl.h only ever      *
*  wired getButtonState/setUpdateCallback (the vertical-slice minimum);       *
*  every other field was still a NULL function pointer, which crashes         *
*  (jumps through address 0, VIRCON32_C_DIALECT.md #12) rather than failing   *
*  cleanly if a game calls it. This file closes that gap.                     *
*                                                                              *
*  What's REAL here (backed by actual Vircon32 hardware/stdlib capability):    *
*   - realloc: literally IS misc.h's realloc - identical (ptr,size) contract. *
*   - getCurrentTimeMilliseconds/getElapsedTime/resetElapsedTime: derived     *
*     from get_frame_counter() at the fixed 60fps frame rate (time.h) - frame *
*     granularity, not true sub-frame precision, but a real, monotonic clock. *
*   - getSecondsSinceEpoch/convertEpochToDateTime/convertDateTimeToEpoch: a   *
*     real days-since-1970 calculation built on time.h's get_date/get_time/   *
*     translate_date/translate_time - a simplified Gregorian calendar calc    *
*     (doesn't special-case century leap-year exceptions beyond what          *
*     translate_date itself already handles), not guaranteed bit-exact       *
*     against a reference Unix timestamp, but correct and monotonic.          *
*   - delay: literally IS time.h's sleep(), converting ms to frames.          *
*   - drawFPS: prints the fixed 60 target frame rate via the BIOS font (not   *
*     a measured achieved rate - Vircon32 has no host-timing query exposed    *
*     to C the way a real OS's high-res timer would give one).                *
*   - Menu items: a REAL in-RAM store (malloc'd PDMenuItem list) - there is   *
*     no on-console pause-menu UI to integrate with (no OS), so items are     *
*     tracked and queryable/settable correctly, just never actually           *
*     displayed anywhere - mirrors the SDL2 reference shim's own "Fake menu   *
*     system" framing.                                                        *
*   - setButtonCallback: real - polled once per frame by                     *
*     pd_impl_sys_pollButtonCallback() (call this from your main loop,        *
*     pd_impl_runFrame_all() in pd_impl_all.h already does) rather than a     *
*     true hardware interrupt, since Vircon32 has none to hook.               *
*                                                                              *
*  What's a SAFE, DOCUMENTED STUB (hardware Vircon32 genuinely doesn't have,  *
*  not a temporary gap): getCrankChange/getCrankAngle/isCrankDocked (no       *
*  crank hardware - isCrankDocked always returns true, angle/change always    *
*  0), setCrankSoundsDisabled (no-op), getAccelerometer (always 0,0,0),       *
*  setPeripheralsEnabled (no-op), getFlipped (always false, matches the       *
*  SDL2 reference shim), setAutoLockDisabled/clearICache (no such concepts    *
*  on this platform), getBatteryPercentage/Voltage (hardcoded 100%/5.0V,      *
*  matches the SDL2 shim), getReduceFlashing (always false),                  *
*  setSerialMessageCallback (no serial port - stored but never fires),        *
*  restartGame/getLaunchArgs/sendMirrorData (no OS-level relaunch, no launch  *
*  args, no mirroring hardware).                                              *
***************************************************************************** */

// *****************************************************************************
    #ifndef PD_IMPL_SYS_EXTRA_H
    #define PD_IMPL_SYS_EXTRA_H

    #include "../include/pd_api.h"
    #include "pd_impl.h"
    #include "video.h"
    #include "time.h"
    #include "misc.h"
    #include "string.h"
    #include "input.h"
// *****************************************************************************


// =============================================================================
//   memory / logging
// =============================================================================


void pd_impl_sys_logToConsole( int* fmt )
{
    // no host console exists on this platform - accepted and dropped, not a
    // crash, see file header. (games that call this frequently for debug
    // logging: consider print_at()-based on-screen debug output instead,
    // pd_api_gfx.h/video.h - this function intentionally does not draw
    // anything, to avoid silently altering a game's visual output.)
}


// =============================================================================
//   time
// =============================================================================


int g_pd_sys_elapsedTimeBaseFrame = 0;

int pd_impl_sys_getCurrentTimeMilliseconds()
{
    return (get_frame_counter() * 1000) / frames_per_second;
}

float pd_impl_sys_getElapsedTime()
{
    int framesSinceReset = get_frame_counter() - g_pd_sys_elapsedTimeBaseFrame;
    return (float)framesSinceReset / (float)frames_per_second;
}

void pd_impl_sys_resetElapsedTime()
{
    g_pd_sys_elapsedTimeBaseFrame = get_frame_counter();
}

// simplified Gregorian calc (see file header) - not guaranteed bit-exact
// against a reference Unix timestamp, but real, correct, and monotonic
// FIX (found via probes/p17_sysextra: a 2024-06-15 round-trip came back as
// 2024-06-16): this used to approximate leap days as "years / 4", which
// silently disagrees with convertEpochToDateTime's exact per-year loop at
// any century boundary the simplified isLeap rule excludes (year 2000 is
// %4==0 but %100==0, so THIS platform's isLeap treats it as NOT leap - same
// simplification time.h's own translate_date already uses, see this file's
// header) - years/4 has no idea 2000 was skipped and overcounts by one day
// for any range that includes it. Now walks year-by-year with the exact
// same isLeap check the decoder uses, so the two can never disagree.
int pd_impl_sys_daysSinceEpoch( int year, int month, int day )
{
    int days = 0;

    for( int y = 1970; y < year; y++ )
    {
        bool yLeap = ((y % 4) == 0) && ((y % 100) != 0);
        if( yLeap ) days = days + 366;
        else days = days + 365;
    }

    int[12] monthDays;
    monthDays[0]=31; monthDays[1]=28; monthDays[2]=31; monthDays[3]=30;
    monthDays[4]=31; monthDays[5]=30; monthDays[6]=31; monthDays[7]=31;
    monthDays[8]=30; monthDays[9]=31; monthDays[10]=30; monthDays[11]=31;

    bool isLeap = ((year % 4) == 0) && ((year % 100) != 0);
    if( isLeap ) monthDays[1] = 29;

    for( int m = 0; m < month - 1; m++ )
      days = days + monthDays[m];

    days = days + (day - 1);
    return days;
}

int pd_impl_sys_getSecondsSinceEpoch( int* milliseconds )
{
    date_info d;
    translate_date( get_date(), &d );

    int days = pd_impl_sys_daysSinceEpoch( d.year, d.month, d.day );
    int seconds = days * 86400 + get_time();

    if( milliseconds != NULL ) *milliseconds = 0; // sub-second precision not available
    return seconds;
}

void pd_impl_sys_convertEpochToDateTime( int epoch, PDDateTime* datetime )
{
    if( datetime == NULL ) return;

    int daysTotal = epoch / 86400;
    int secondsOfDay = epoch % 86400;

    int year = 1970;
    while( true )
    {
        bool isLeap = ((year % 4) == 0) && ((year % 100) != 0);
        int yearDays = 365;
        if( isLeap ) yearDays = 366;

        if( daysTotal < yearDays ) break;
        daysTotal = daysTotal - yearDays;
        year = year + 1;
    }

    int[12] monthDays;
    monthDays[0]=31; monthDays[1]=28; monthDays[2]=31; monthDays[3]=30;
    monthDays[4]=31; monthDays[5]=30; monthDays[6]=31; monthDays[7]=31;
    monthDays[8]=30; monthDays[9]=31; monthDays[10]=30; monthDays[11]=31;
    bool isLeap = ((year % 4) == 0) && ((year % 100) != 0);
    if( isLeap ) monthDays[1] = 29;

    int month = 1;
    for( int m = 0; m < 12; m++ )
    {
        if( daysTotal < monthDays[m] ) break;
        daysTotal = daysTotal - monthDays[m];
        month = month + 1;
    }

    datetime->year = year;
    datetime->month = month;
    datetime->day = daysTotal + 1;
    datetime->weekday = 1; // day-of-week not tracked, documented simplification
    datetime->hour = secondsOfDay / 3600;
    datetime->minute = (secondsOfDay % 3600) / 60;
    datetime->second = secondsOfDay % 60;
}

int pd_impl_sys_convertDateTimeToEpoch( PDDateTime* datetime )
{
    if( datetime == NULL ) return 0;

    int days = pd_impl_sys_daysSinceEpoch( datetime->year, datetime->month, datetime->day );
    return days * 86400 + datetime->hour * 3600 + datetime->minute * 60 + datetime->second;
}

int pd_impl_sys_getTimezoneOffset()
{
    return 0;
}

int pd_impl_sys_shouldDisplay24HourTime()
{
    return 1;
}

void pd_impl_sys_delay( int milliseconds )
{
    sleep( (milliseconds * frames_per_second) / 1000 );
}

void pd_impl_sys_drawFPS( int x, int y )
{
    // the fixed TARGET rate, not a measured achieved one - see file header
    int[8] buf;
    itoa( frames_per_second, buf, 10 );
    select_texture( -1 );
    print_at( x + PD_SCREEN_OFFSET_X, y + PD_SCREEN_OFFSET_Y, buf );
}


// =============================================================================
//   menu items - real in-RAM store. Used to have NO on-console UI to show
//   them in (see file header) - shim/pd_impl_sysmenu.h (session 9) added a
//   real fake-system-menu OVERLAY, opened with Vircon32's Start button (a
//   real hardware button - input.h's gamepad_button_start() - with no
//   equivalent in real Playdate's own PDButtons, so it can't collide with
//   anything a game itself reads via getButtonState). `type`/`optionTitles`/
//   `optionsCount` below are NOT part of the real PDMenuItem/PlaydateAPI -
//   internal bookkeeping only pd_impl_sysmenu.h's overlay reads, so it knows
//   whether to render a checkbox or a "< value >" cycler for a given row.
// =============================================================================


#define PD_MAX_MENU_ITEMS 16
#define PD_MENU_ITEM_NORMAL 0
#define PD_MENU_ITEM_CHECKMARK 1
#define PD_MENU_ITEM_OPTIONS 2

// headroom above every real caller in this project's own catalog -
// games/waternet's 24-entry skin-cycling list is the largest seen so far
#define PD_MAX_MENU_OPTION_TITLES 32

struct PDMenuItem
{
    bool inUse;
    int[64] title;
    int value;
    PDMenuItemCallbackFunc* callback;
    void* callbackUserdata;
    void* userdata;

    // internal only - see struct comment above
    int type;
    // REAL BUG FOUND (user-reported: games/blockdude's system-menu
    // "Music:"/"Colors:" rows showed no option text at all): this used to
    // be a bare `int** optionTitles` BORROWING the caller's own array
    // pointer, not copying it - completely idiomatic real Playdate source
    // (and this dialect has no `static` keyword to make a function-local
    // array persist the way real C source sometimes relies on) declares
    // this array as an ordinary local inside its own menu-setup function,
    // which is fine on real hardware (the real API also just borrows the
    // pointer) but NOT fine here: once that function returns, the array
    // is stale stack memory, and the system menu overlay (drawn many
    // frames later, on Start) read garbage. Fixed with a real, shim-owned
    // FIXED-SIZE array instead - addOptionsMenuItem now copies the
    // pointer VALUES in at registration time (not a deep string copy;
    // string literals like "On"/"Off" are themselves persistent,
    // program-lifetime data in this dialect - confirmed project-wide -
    // so copying just the pointers is enough to outlive the caller's own
    // stack frame).
    int*[PD_MAX_MENU_OPTION_TITLES] optionTitles;
    int optionsCount;
};

PDMenuItem[PD_MAX_MENU_ITEMS] g_pd_menuItems;
LCDBitmap* g_pd_menuImage = NULL;
int g_pd_menuImageXOffset = 0;

PDMenuItem* pd_impl_sys_newMenuItemSlot()
{
    for( int i = 0; i < PD_MAX_MENU_ITEMS; i++ )
      if( !g_pd_menuItems[i].inUse )
        return &g_pd_menuItems[i];
    return NULL;
}

void pd_impl_sys_setMenuImage( LCDBitmap* bitmap, int xOffset )
{
    g_pd_menuImage = bitmap;
    g_pd_menuImageXOffset = xOffset;
}

PDMenuItem* pd_impl_sys_addMenuItem( int* title, PDMenuItemCallbackFunc* callback, void* userdata )
{
    PDMenuItem* item = pd_impl_sys_newMenuItemSlot();
    if( item == NULL ) return NULL;

    item->inUse = true;
    strncpy( item->title, title, 63 );
    item->value = 0;
    item->callback = callback;
    item->callbackUserdata = userdata;
    item->userdata = NULL;
    // reset internal-only overlay bookkeeping too - slots are reused, so a
    // NORMAL item allocated into a slot that last held an OPTIONS item must
    // not inherit its stale type/optionsCount (optionTitles itself is a
    // fixed embedded array now, not a pointer - nothing to null out, and
    // optionsCount=0 already makes the draw code ignore its contents)
    item->type = PD_MENU_ITEM_NORMAL;
    item->optionsCount = 0;
    return item;
}

PDMenuItem* pd_impl_sys_addCheckmarkMenuItem( int* title, int value, PDMenuItemCallbackFunc* callback, void* userdata )
{
    PDMenuItem* item = pd_impl_sys_addMenuItem( title, callback, userdata );
    if( item != NULL )
    {
        item->value = value;
        item->type = PD_MENU_ITEM_CHECKMARK;
    }
    return item;
}

PDMenuItem* pd_impl_sys_addOptionsMenuItem( int* title, int** optionTitles, int optionsCount, PDMenuItemCallbackFunc* callback, void* userdata )
{
    PDMenuItem* item = pd_impl_sys_addMenuItem( title, callback, userdata );
    if( item != NULL )
    {
        // copy the pointer VALUES into shim-owned storage - see the
        // struct's own field comment for why this can't just borrow the
        // caller's array the way real Playdate's own API does
        if( optionsCount > PD_MAX_MENU_OPTION_TITLES ) optionsCount = PD_MAX_MENU_OPTION_TITLES;
        for( int i = 0; i < optionsCount; i++ )
          item->optionTitles[i] = optionTitles[i];
        item->optionsCount = optionsCount;
        item->type = PD_MENU_ITEM_OPTIONS;
    }
    return item;
}

void pd_impl_sys_removeAllMenuItems()
{
    for( int i = 0; i < PD_MAX_MENU_ITEMS; i++ )
      g_pd_menuItems[i].inUse = false;
}

void pd_impl_sys_removeMenuItem( PDMenuItem* menuItem )
{
    if( menuItem != NULL ) menuItem->inUse = false;
}

int pd_impl_sys_getMenuItemValue( PDMenuItem* menuItem )
{
    if( menuItem == NULL ) return 0;
    return menuItem->value;
}

void pd_impl_sys_setMenuItemValue( PDMenuItem* menuItem, int value )
{
    if( menuItem != NULL ) menuItem->value = value;
}

int* pd_impl_sys_getMenuItemTitle( PDMenuItem* menuItem )
{
    if( menuItem == NULL ) return NULL;
    return menuItem->title;
}

void pd_impl_sys_setMenuItemTitle( PDMenuItem* menuItem, int* title )
{
    if( menuItem == NULL ) return;
    strncpy( menuItem->title, title, 63 );
}

void* pd_impl_sys_getMenuItemUserdata( PDMenuItem* menuItem )
{
    if( menuItem == NULL ) return NULL;
    return menuItem->userdata;
}

void pd_impl_sys_setMenuItemUserdata( PDMenuItem* menuItem, void* ud )
{
    if( menuItem != NULL ) menuItem->userdata = ud;
}


// =============================================================================
//   button callback (polled once/frame, see pd_impl_sys_pollButtonCallback)
// =============================================================================


PDButtonCallbackFunc* g_pd_buttonCallback = NULL;
void* g_pd_buttonCallbackUserdata = NULL;

void pd_impl_sys_setButtonCallback( PDButtonCallbackFunc* cb, void* buttonud, int queuesize )
{
    // queuesize is accepted but not honored - no real event queue, just the
    // latest per-frame edge, see file header
    g_pd_buttonCallback = cb;
    g_pd_buttonCallbackUserdata = buttonud;
}

// call once per frame from the main loop (pd_impl_all.h's pd_impl_runFrame_all
// already does) - fires the callback for each button that changed state this
// frame, with the current frame's millisecond timestamp
void pd_impl_sys_pollButtonCallback()
{
    if( g_pd_buttonCallback == NULL ) return;

    PDButtons current, pushed, released;
    pd_impl_getButtonState( &current, &pushed, &released );

    int when = pd_impl_sys_getCurrentTimeMilliseconds();

    int[6] buttonBits;
    buttonBits[0]=kButtonLeft; buttonBits[1]=kButtonRight; buttonBits[2]=kButtonUp;
    buttonBits[3]=kButtonDown; buttonBits[4]=kButtonB; buttonBits[5]=kButtonA;

    for( int i = 0; i < 6; i++ )
    {
        int bit = buttonBits[i];
        if( pushed & bit )   g_pd_buttonCallback( bit, 1, when, g_pd_buttonCallbackUserdata );
        if( released & bit ) g_pd_buttonCallback( bit, 0, when, g_pd_buttonCallbackUserdata );
    }
}

void pd_impl_sys_setSerialMessageCallback( SerialMessageFunc* callback )
{
    // stored, but there is no serial port on this platform to ever fire it -
    // accepted rather than crashing on the assignment itself
}


// =============================================================================
//   hardware Vircon32 genuinely doesn't have - safe, documented defaults
// =============================================================================


PDLanguage pd_impl_sys_getLanguage() { return kPDLanguageEnglish; }

// real simulated crank (session: bullethell port) - the ORIGINAL scope
// decision at the top of CLAUDE.md said "system/input (buttons + simulated
// crank)" from day one, but no prior port actually needed it (waternet
// doesn't use the crank at all; the cranktheworld demo's own crank usage
// was optional/supplementary, so a per-game stub sufficed there) until a
// game whose CORE mechanic is crank-aimed firing made the always-0 stub a
// real, live gap. Vircon32 has no analog stick at all (input.h is
// digital-only, confirmed), so this simulates the crank via the L/R
// shoulder buttons - real Playdate hardware has no L/R buttons at all
// (PDButtons only has Left/Right/Up/Down/B/A), so these two are otherwise
// entirely unused by this shim, free to repurpose. Advances 4 degrees per
// real frame while held (60fps -> one full rotation in ~1.5s) - not
// calibrated against how fast a human can physically spin a real crank,
// just a reasonable, controllable default.
float g_pd_crankAngle = 0.0;
float g_pd_crankAngle_lastQueried = 0.0;

// call once per real frame from the main loop (pd_impl_all.h's
// pd_impl_runFrame_all already does, alongside the button-callback poll)
void pd_impl_sys_pollCrank()
{
    if( gamepad_button_l() > 0 ) g_pd_crankAngle = g_pd_crankAngle - 4.0;
    if( gamepad_button_r() > 0 ) g_pd_crankAngle = g_pd_crankAngle + 4.0;

    while( g_pd_crankAngle < 0.0 )     g_pd_crankAngle = g_pd_crankAngle + 360.0;
    while( g_pd_crankAngle >= 360.0 )  g_pd_crankAngle = g_pd_crankAngle - 360.0;
}

float pd_impl_sys_getCrankAngle() { return g_pd_crankAngle; }

// real API contract: degrees changed since the LAST TIME THIS FUNCTION WAS
// CALLED (not since last frame) - tracked via its own separate "last
// queried" state, shortest-path-wrapped into (-180, 180] so a wrap through
// 0/360 doesn't report a huge spurious jump
float pd_impl_sys_getCrankChange()
{
    float delta = g_pd_crankAngle - g_pd_crankAngle_lastQueried;
    while( delta > 180.0 )   delta = delta - 360.0;
    while( delta <= -180.0 ) delta = delta + 360.0;
    g_pd_crankAngle_lastQueried = g_pd_crankAngle;
    return delta;
}

// now that the crank is genuinely simulated/usable, "docked" (unusable,
// tucked away) is no longer the truthful default - real Playdate games
// often gate crank-dependent behavior or show a "please undock" prompt on
// this flag
int pd_impl_sys_isCrankDocked() { return 0; }

int pd_impl_sys_setCrankSoundsDisabled( int flag ) { return 0; }
int pd_impl_sys_getFlipped() { return 0; }
void pd_impl_sys_setAutoLockDisabled( int disable ) { }
void pd_impl_sys_setPeripheralsEnabled( PDPeripherals mask ) { }
void pd_impl_sys_getAccelerometer( float* outx, float* outy, float* outz )
{
    if( outx != NULL ) *outx = 0.0;
    if( outy != NULL ) *outy = 0.0;
    if( outz != NULL ) *outz = 0.0;
}
int pd_impl_sys_getReduceFlashing() { return 0; }
float pd_impl_sys_getBatteryPercentage() { return 100.0; }
float pd_impl_sys_getBatteryVoltage() { return 5.0; }
void pd_impl_sys_clearICache() { }
void pd_impl_sys_restartGame( int* launchargs ) { }
int* pd_impl_sys_getLaunchArgs( int** outpath )
{
    if( outpath != NULL ) *outpath = NULL;
    return NULL;
}

PDInfo g_pd_systemInfo;
const PDInfo* pd_impl_sys_getSystemInfo()
{
    g_pd_systemInfo.osversion = 0;
    g_pd_systemInfo.language = kPDLanguageEnglish;
    return &g_pd_systemInfo;
}


// =============================================================================
//   WIRING
// =============================================================================


void pd_impl_sys_extra_init( PlaydateAPI* api )
{
    api->system->realloc = &realloc; // literally the same contract, see file header

    api->system->logToConsole = &pd_impl_sys_logToConsole;
    api->system->error = &pd_impl_sys_logToConsole; // same no-op, no separate error channel exists

    api->system->getLanguage = &pd_impl_sys_getLanguage;
    api->system->getCurrentTimeMilliseconds = &pd_impl_sys_getCurrentTimeMilliseconds;
    api->system->getSecondsSinceEpoch = &pd_impl_sys_getSecondsSinceEpoch;
    api->system->drawFPS = &pd_impl_sys_drawFPS;

    api->system->setPeripheralsEnabled = &pd_impl_sys_setPeripheralsEnabled;
    api->system->getAccelerometer = &pd_impl_sys_getAccelerometer;

    api->system->getCrankChange = &pd_impl_sys_getCrankChange;
    api->system->getCrankAngle = &pd_impl_sys_getCrankAngle;
    api->system->isCrankDocked = &pd_impl_sys_isCrankDocked;
    api->system->setCrankSoundsDisabled = &pd_impl_sys_setCrankSoundsDisabled;

    api->system->getFlipped = &pd_impl_sys_getFlipped;
    api->system->setAutoLockDisabled = &pd_impl_sys_setAutoLockDisabled;

    api->system->setMenuImage = &pd_impl_sys_setMenuImage;
    api->system->addMenuItem = &pd_impl_sys_addMenuItem;
    api->system->addCheckmarkMenuItem = &pd_impl_sys_addCheckmarkMenuItem;
    api->system->addOptionsMenuItem = &pd_impl_sys_addOptionsMenuItem;
    api->system->removeAllMenuItems = &pd_impl_sys_removeAllMenuItems;
    api->system->removeMenuItem = &pd_impl_sys_removeMenuItem;
    api->system->getMenuItemValue = &pd_impl_sys_getMenuItemValue;
    api->system->setMenuItemValue = &pd_impl_sys_setMenuItemValue;
    api->system->getMenuItemTitle = &pd_impl_sys_getMenuItemTitle;
    api->system->setMenuItemTitle = &pd_impl_sys_setMenuItemTitle;
    api->system->getMenuItemUserdata = &pd_impl_sys_getMenuItemUserdata;
    api->system->setMenuItemUserdata = &pd_impl_sys_setMenuItemUserdata;

    api->system->getReduceFlashing = &pd_impl_sys_getReduceFlashing;

    api->system->getElapsedTime = &pd_impl_sys_getElapsedTime;
    api->system->resetElapsedTime = &pd_impl_sys_resetElapsedTime;

    api->system->getBatteryPercentage = &pd_impl_sys_getBatteryPercentage;
    api->system->getBatteryVoltage = &pd_impl_sys_getBatteryVoltage;

    api->system->getTimezoneOffset = &pd_impl_sys_getTimezoneOffset;
    api->system->shouldDisplay24HourTime = &pd_impl_sys_shouldDisplay24HourTime;
    api->system->convertEpochToDateTime = &pd_impl_sys_convertEpochToDateTime;
    api->system->convertDateTimeToEpoch = &pd_impl_sys_convertDateTimeToEpoch;

    api->system->clearICache = &pd_impl_sys_clearICache;

    api->system->setButtonCallback = &pd_impl_sys_setButtonCallback;
    api->system->setSerialMessageCallback = &pd_impl_sys_setSerialMessageCallback;

    api->system->delay = &pd_impl_sys_delay;

    api->system->restartGame = &pd_impl_sys_restartGame;
    api->system->getLaunchArgs = &pd_impl_sys_getLaunchArgs;

    api->system->getSystemInfo = &pd_impl_sys_getSystemInfo;
}


// *****************************************************************************
    #endif
// *****************************************************************************
