/* *****************************************************************************
*  games/playpong/src/ngine/ngn_input.h                                       *
*  --------------------------------------------------------------------------- *
*  Port of the original ngn_input.h. Dialect changes:                         *
*   - `typedef struct InputKeyStates{...} InputKeyStates;` and                *
*     `typedef struct InputVars {...} InputVars;` (named struct + typedef of  *
*     the SAME name) -> bare, non-typedef'd struct definitions - matches      *
*     ngn_defines.h's own Vector2/Size2 convention.                          *
*   - `InputVars` originally nests FOUR named-inline struct BODIES as fields  *
*     (`struct dpad {...} dpad;`, `struct button {...} button;`, etc. - a     *
*     struct tag declared and used as a field in the very same statement,    *
*     inside another struct's body). Not a pattern proven to work anywhere    *
*     else in this project (only the ANONYMOUS-inline-union case is          *
*     documented as rejected, and this is a different, named-struct-body      *
*     case) - flattened to four separate, top-level, non-nested struct        *
*     definitions (`DPadState`/`ButtonState`/`CrankState`/`AccelState`,       *
*     distinct names so they can't collide with the field names `dpad`/      *
*     `button`/`crank`/`accelerometer` they're used for) to avoid the risk   *
*     entirely rather than test it. Every `ngn_input.dpad.up.held`-style      *
*     access elsewhere in this port is unchanged - only the TYPE declarations *
*     moved, not the field layout or access pattern.                        *
***************************************************************************** */

#ifndef NGN_INPUT_H_INCLUDED
#define NGN_INPUT_H_INCLUDED

// SDK
#include "pd_api.h"
// Ngine
#include "ngn_defines.h"
#include "ngn_settings.h"

// Input key state (button-shaped state tracking)
struct InputKeyStates {
    bool held;
    bool press;
    bool release;
    bool last;
};

// D-PAD
struct DPadState {
    InputKeyStates up;
    InputKeyStates down;
    InputKeyStates left;
    InputKeyStates right;
};

// Buttons
struct ButtonState {
    InputKeyStates a;
    InputKeyStates b;
};

// Crank
struct CrankState {
    float angle;
    float delta;
    InputKeyStates docked;
};

// Accelerometer
struct AccelState {
    float x;
    float y;
    float z;
};

// Input method variables
struct InputVars {
    DPadState dpad;
    ButtonState button;
    CrankState crank;
    AccelState accelerometer;
    InputKeyStates any_key;
};

// External access to the input methods
extern InputVars ngn_input;

// Resets the input data
void NGN_Input_Reset(void);

// Updates the input state
void NGN_Input_Update(void);

#endif // NGN_INPUT_H_INCLUDED
