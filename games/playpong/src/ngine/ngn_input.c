/* *****************************************************************************
*  games/playpong/src/ngine/ngn_input.c                                       *
*  --------------------------------------------------------------------------- *
*  Port of the original ngn_input.c. Dialect changes:                         *
*   - `static` dropped from `KeyUpdate` (unsupported, and unique enough not   *
*     to collide with anything else in this port).                          *
*   - `PDButtons state; playdate->system->getButtonState(&state, NULL, NULL);`*
*     needed no change - matches this shim's own                             *
*     `getButtonState(current, pushed, released)` signature exactly.         *
*   - `KeyUpdate`'s callers now pass an explicit `!= 0` comparison            *
*     (`(state & kButtonUp) != 0`) instead of the raw bitmask - `state`'s     *
*     PARAMETER type is `bool`, and passing a raw nonzero-but-not-1 bitmask   *
*     value into a `bool`-typed parameter was not worth risking on a         *
*     platform where `bool` is a distinct primitive type (not just an `int`  *
*     alias) - an explicit normalization is free and removes any doubt.      *
*   - The crank/accelerometer field accesses (`ngn_input.crank.angle`, etc.)  *
*     needed no change beyond the header's own struct-flattening - same      *
*     field names, same access pattern.                                     *
*   - `KeyUpdate`'s own ternary (`(_state != 0) ? true:false;`) -> if/else -  *
*     this dialect has no ternary operator at all                           *
*     (VIRCON32_C_DIALECT.md SS6/SS14). Its bitwise `press`/`release` formula  *
*     (`held & ~last`, `~held & last`) needed NO change - it's correct on    *
*     any two's-complement representation where true=1/false=0 (both        *
*     guaranteed by this platform's own `bool`), not a C-specific trick.     *
***************************************************************************** */

// Ngine
#include "ngn_input.h"

// Core execution variables
InputVars ngn_input;

// Internal functions
void KeyUpdate(InputKeyStates* key, bool state);

// Resets the input data
void NGN_Input_Reset(void)
{
    // D-PAD
    ngn_input.dpad.up.held = false;    ngn_input.dpad.up.press = false;    ngn_input.dpad.up.release = false;    ngn_input.dpad.up.last = false;
    ngn_input.dpad.down.held = false;  ngn_input.dpad.down.press = false;  ngn_input.dpad.down.release = false;  ngn_input.dpad.down.last = false;
    ngn_input.dpad.left.held = false;  ngn_input.dpad.left.press = false;  ngn_input.dpad.left.release = false;  ngn_input.dpad.left.last = false;
    ngn_input.dpad.right.held = false; ngn_input.dpad.right.press = false; ngn_input.dpad.right.release = false; ngn_input.dpad.right.last = false;
    // A & B
    ngn_input.button.a.held = false; ngn_input.button.a.press = false; ngn_input.button.a.release = false; ngn_input.button.a.last = false;
    ngn_input.button.b.held = false; ngn_input.button.b.press = false; ngn_input.button.b.release = false; ngn_input.button.b.last = false;

    // Crank
    ngn_input.crank.angle = 0.0;
    ngn_input.crank.delta = 0.0;
    ngn_input.crank.docked.held = false; ngn_input.crank.docked.press = false; ngn_input.crank.docked.release = false; ngn_input.crank.docked.last = false;

    // Accelerometer
    ngn_input.accelerometer.x = 0.0;
    ngn_input.accelerometer.y = 0.0;
    ngn_input.accelerometer.z = 0.0;
}

// Updates the input state
void NGN_Input_Update(void)
{
    PDButtons state;
    playdate->system->getButtonState(&state, NULL, NULL);

    // Directional pad
    KeyUpdate(&ngn_input.dpad.up, ((state & kButtonUp) != 0));
    KeyUpdate(&ngn_input.dpad.down, ((state & kButtonDown) != 0));
    KeyUpdate(&ngn_input.dpad.left, ((state & kButtonLeft) != 0));
    KeyUpdate(&ngn_input.dpad.right, ((state & kButtonRight) != 0));

    // A & B buttons
    KeyUpdate(&ngn_input.button.a, ((state & kButtonA) != 0));
    KeyUpdate(&ngn_input.button.b, ((state & kButtonB) != 0));

    // Crank
    ngn_input.crank.angle = playdate->system->getCrankAngle();
    ngn_input.crank.delta = playdate->system->getCrankChange();
    KeyUpdate(&ngn_input.crank.docked, (playdate->system->isCrankDocked() != 0));

    // Accelerometer
    playdate->system->getAccelerometer(&ngn_input.accelerometer.x, &ngn_input.accelerometer.y, &ngn_input.accelerometer.z);

    // Any key
    bool all_helds =
        ngn_input.dpad.up.held | ngn_input.dpad.down.held | ngn_input.dpad.left.held | ngn_input.dpad.right.held |
        ngn_input.button.a.held | ngn_input.button.b.held
    ;
    KeyUpdate(&ngn_input.any_key, all_helds);
}

// Updates the state of a single key
void KeyUpdate(InputKeyStates* key, bool state)
{
    if (state != 0) {
        key->held = true;
    } else {
        key->held = false;
    }
    key->press = (key->held & ~key->last);
    key->release = (~key->held & key->last);
    key->last = key->held;
}
