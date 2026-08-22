/* *****************************************************************************
*  games/deathstarshooter/src/input.c                                         *
*  --------------------------------------------------------------------------- *
*  Port of the original input.c - VERBATIM, no changes needed at all beyond    *
*  the include redirect. anyButtonPressed()/isCrankDocked()/readDirection()    *
*  already only used plain scalar types and real, already-real API calls on   *
*  this shim (getButtonState/isCrankDocked/getCrankAngle - see                *
*  shim/pd_impl_sys_extra.h, and this port's own README for the               *
*  isCrankDocked() scope decision).                                           *
***************************************************************************** */

#include "input.h"

// Button states
PDButtons pushedBtn;
PDButtons releasedBtn;
PDButtons currentBtn;

int anyButtonPressed(PlaydateAPI* pd) {

    // Read all input for player update
    pd->system->getButtonState(&currentBtn, &pushedBtn, &releasedBtn);

    // Any button pressed -> Return 1
    if (pushedBtn) {
        return 1;
    }

    // Else, return 0;
    return 0;


}

int isCrankDocked(PlaydateAPI* pd) {
    return pd->system->isCrankDocked();
}

float readDirection(PlaydateAPI* pd) {

    // Read Crank direction - which is death star angle
    return pd->system->getCrankAngle();
}
