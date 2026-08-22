/* *****************************************************************************
*  Playdate_Api_Vircon32: "pd_api_display.h"                                   *
*  --------------------------------------------------------------------------- *
*  Stub of the real playdate_display subsystem. All scalar signatures in the   *
*  real API - no by-value struct issues here. BREADTH-FIRST STUB PASS.         *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef PD_API_DISPLAY_H
    #define PD_API_DISPLAY_H
// *****************************************************************************


typedef int(void) Disp_GetWidthFunc;
typedef int(void) Disp_GetHeightFunc;

typedef void(float) Disp_SetRefreshRateFunc;

typedef void(int) Disp_SetInvertedFunc;
typedef void(int) Disp_SetScaleFunc;
typedef void(int, int) Disp_SetMosaicFunc;
typedef void(int, int) Disp_SetFlippedFunc;
typedef void(int, int) Disp_SetOffsetFunc;

typedef float(void) Disp_GetRefreshRateFunc;
typedef float(void) Disp_GetFPSFunc;

struct playdate_display
{
    Disp_GetWidthFunc* getWidth;
    Disp_GetHeightFunc* getHeight;

    Disp_SetRefreshRateFunc* setRefreshRate;

    Disp_SetInvertedFunc* setInverted;
    Disp_SetScaleFunc* setScale;
    Disp_SetMosaicFunc* setMosaic;
    Disp_SetFlippedFunc* setFlipped;
    Disp_SetOffsetFunc* setOffset;

    Disp_GetRefreshRateFunc* getRefreshRate;
    Disp_GetFPSFunc* getFPS;
};


// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
