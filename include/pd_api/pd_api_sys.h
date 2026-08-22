/* *****************************************************************************
*  Playdate_Api_Vircon32: "pd_api_sys.h"                                       *
*  --------------------------------------------------------------------------- *
*  Stub of the real playdate_sys subsystem (system/input/menu/time). BREADTH-  *
*  FIRST STUB PASS: struct shape + function pointer types are final (this is   *
*  the ABI games link against), bodies are placeholders. See CLAUDE.md.        *
*                                                                              *
*  Every struct field is a POINTER to a separately typedef'd function          *
*  signature (VIRCON32_C_DIALECT.md #2: raw inline "RetType(Args) name;" is    *
*  NOT valid as a struct field in this dialect - only "SigName* name;" is,     *
*  where SigName was typedef'd first - verified in probes/p1_*.c). Hence one   *
*  typedef per field below, even though it reads more verbose than the real    *
*  pd_api.h.                                                                   *
*                                                                              *
*  KNOWN, PERMANENT GAP: logToConsole/error/formatString/vaFormatString/       *
*  parseString are variadic (printf/scanf-style) in the real API. Vircon32 C   *
*  has NO variadics at all (VIRCON32_C_DIALECT.md #4) - there is no fixed-     *
*  arity trick that recovers "..." semantics. These are stubbed as single-     *
*  string, no-formatting calls. Any ported game that calls                    *
*  playdate->system->logToConsole("score: %d", score) must be edited to       *
*  pre-format the string itself (itoa/ftoa + strcat from string.h) before     *
*  the call - this is not a temporary limitation to "fill in later".          *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef PD_API_SYS_H
    #define PD_API_SYS_H

    #include "pd_api_core.h"
// *****************************************************************************


// forward declarations (bodies given by other subsystem headers / later passes)
struct LCDBitmap;
struct PDMenuItem;

// callback signatures (must be typedef'd before use - no inline function-pointer
// parameter types in this dialect, VIRCON32_C_DIALECT.md #2)
typedef int(void*) PDCallbackFunc;                                  // return 0 when done
typedef void(void*) PDMenuItemCallbackFunc;
typedef int(PDButtons, int, int, void*) PDButtonCallbackFunc;       // (button, down, when, userdata)
typedef void(int*) SerialMessageFunc;                                // (data) - string = int*

// --- one typedef per struct field's signature ---
typedef void*(void*, int) Sys_ReallocFunc;                          // ptr=NULL -> malloc, size<=0 -> free
typedef void(int*) Sys_LogFunc;                                      // single pre-formatted string only, see file header
typedef PDLanguage(void) Sys_GetLanguageFunc;
typedef int(void) Sys_GetTimeMsFunc;
typedef int(int*) Sys_GetSecondsEpochFunc;                          // (out milliseconds) -> seconds
typedef void(int, int) Sys_DrawFPSFunc;

typedef void(PDCallbackFunc*, void*) Sys_SetUpdateCallbackFunc;
typedef void(PDButtons*, PDButtons*, PDButtons*) Sys_GetButtonStateFunc; // (current, pushed, released)
typedef void(PDPeripherals) Sys_SetPeripheralsEnabledFunc;
typedef void(float*, float*, float*) Sys_GetAccelerometerFunc;      // (outx, outy, outz)

typedef float(void) Sys_GetCrankChangeFunc;
typedef float(void) Sys_GetCrankAngleFunc;
typedef int(void) Sys_IsCrankDockedFunc;
typedef int(int) Sys_SetCrankSoundsDisabledFunc;                    // returns previous setting

typedef int(void) Sys_GetFlippedFunc;
typedef void(int) Sys_SetAutoLockDisabledFunc;

typedef void(LCDBitmap*, int) Sys_SetMenuImageFunc;
typedef PDMenuItem*(int*, PDMenuItemCallbackFunc*, void*) Sys_AddMenuItemFunc;
typedef PDMenuItem*(int*, int, PDMenuItemCallbackFunc*, void*) Sys_AddCheckmarkMenuItemFunc;
typedef PDMenuItem*(int*, int**, int, PDMenuItemCallbackFunc*, void*) Sys_AddOptionsMenuItemFunc; // optionTitles = int** (array of strings)
typedef void(void) Sys_RemoveAllMenuItemsFunc;
typedef void(PDMenuItem*) Sys_RemoveMenuItemFunc;
typedef int(PDMenuItem*) Sys_GetMenuItemValueFunc;
typedef void(PDMenuItem*, int) Sys_SetMenuItemValueFunc;
typedef int*(PDMenuItem*) Sys_GetMenuItemTitleFunc;
typedef void(PDMenuItem*, int*) Sys_SetMenuItemTitleFunc;
typedef void*(PDMenuItem*) Sys_GetMenuItemUserdataFunc;
typedef void(PDMenuItem*, void*) Sys_SetMenuItemUserdataFunc;

typedef int(void) Sys_GetReduceFlashingFunc;

typedef float(void) Sys_GetElapsedTimeFunc;
typedef void(void) Sys_ResetElapsedTimeFunc;

typedef float(void) Sys_GetBatteryPercentageFunc;
typedef float(void) Sys_GetBatteryVoltageFunc;

typedef int(void) Sys_GetTimezoneOffsetFunc;
typedef int(void) Sys_ShouldDisplay24HourTimeFunc;
typedef void(int, PDDateTime*) Sys_ConvertEpochToDateTimeFunc;
typedef int(PDDateTime*) Sys_ConvertDateTimeToEpochFunc;

typedef void(void) Sys_ClearICacheFunc;

typedef void(PDButtonCallbackFunc*, void*, int) Sys_SetButtonCallbackFunc;
typedef void(SerialMessageFunc*) Sys_SetSerialMessageCallbackFunc;
// vaFormatString / parseString: no variadics on this platform at all - omitted
// rather than given a signature nothing could ever legally call.

typedef void(int) Sys_DelayFunc;

typedef void(int*) Sys_RestartGameFunc;                              // (launchargs)
typedef int*(int**) Sys_GetLaunchArgsFunc;                           // (outpath) -> args

typedef const PDInfo*(void) Sys_GetSystemInfoFunc;

// -----------------------------------------------------------------------------

struct playdate_sys
{
    Sys_ReallocFunc* realloc;
    Sys_LogFunc* logToConsole;
    Sys_LogFunc* error;

    Sys_GetLanguageFunc* getLanguage;
    Sys_GetTimeMsFunc* getCurrentTimeMilliseconds;
    Sys_GetSecondsEpochFunc* getSecondsSinceEpoch;
    Sys_DrawFPSFunc* drawFPS;

    Sys_SetUpdateCallbackFunc* setUpdateCallback;
    Sys_GetButtonStateFunc* getButtonState;
    Sys_SetPeripheralsEnabledFunc* setPeripheralsEnabled;
    Sys_GetAccelerometerFunc* getAccelerometer;

    Sys_GetCrankChangeFunc* getCrankChange;
    Sys_GetCrankAngleFunc* getCrankAngle;
    Sys_IsCrankDockedFunc* isCrankDocked;
    Sys_SetCrankSoundsDisabledFunc* setCrankSoundsDisabled;

    Sys_GetFlippedFunc* getFlipped;
    Sys_SetAutoLockDisabledFunc* setAutoLockDisabled;

    Sys_SetMenuImageFunc* setMenuImage;
    Sys_AddMenuItemFunc* addMenuItem;
    Sys_AddCheckmarkMenuItemFunc* addCheckmarkMenuItem;
    Sys_AddOptionsMenuItemFunc* addOptionsMenuItem;
    Sys_RemoveAllMenuItemsFunc* removeAllMenuItems;
    Sys_RemoveMenuItemFunc* removeMenuItem;
    Sys_GetMenuItemValueFunc* getMenuItemValue;
    Sys_SetMenuItemValueFunc* setMenuItemValue;
    Sys_GetMenuItemTitleFunc* getMenuItemTitle;
    Sys_SetMenuItemTitleFunc* setMenuItemTitle;
    Sys_GetMenuItemUserdataFunc* getMenuItemUserdata;
    Sys_SetMenuItemUserdataFunc* setMenuItemUserdata;

    Sys_GetReduceFlashingFunc* getReduceFlashing;

    Sys_GetElapsedTimeFunc* getElapsedTime;
    Sys_ResetElapsedTimeFunc* resetElapsedTime;

    Sys_GetBatteryPercentageFunc* getBatteryPercentage;
    Sys_GetBatteryVoltageFunc* getBatteryVoltage;

    Sys_GetTimezoneOffsetFunc* getTimezoneOffset;
    Sys_ShouldDisplay24HourTimeFunc* shouldDisplay24HourTime;
    Sys_ConvertEpochToDateTimeFunc* convertEpochToDateTime;
    Sys_ConvertDateTimeToEpochFunc* convertDateTimeToEpoch;

    Sys_ClearICacheFunc* clearICache;

    Sys_SetButtonCallbackFunc* setButtonCallback;
    Sys_SetSerialMessageCallbackFunc* setSerialMessageCallback;

    Sys_DelayFunc* delay;

    Sys_RestartGameFunc* restartGame;
    Sys_GetLaunchArgsFunc* getLaunchArgs;

    Sys_GetSystemInfoFunc* getSystemInfo;
};


// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
