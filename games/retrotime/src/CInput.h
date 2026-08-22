/* *****************************************************************************
*  games/retrotime/src/CInput.h                                               *
*  --------------------------------------------------------------------------- *
*  Port of the original CInput.h/.c - a level-state button latch built         *
*  directly on `playdate->system->getButtonState` (pushed/released edges      *
*  toggle the latch on). Needed almost no changes: this game's own upstream    *
*  source was already written against `pd_api` directly. `bool` fields stay    *
*  `bool` (a real primitive type on this dialect).                            *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef CINPUT_H
    #define CINPUT_H

struct SButtons {
	// ButDpad*/ButLB/ButRB/ButLT/ButRT/ButX/ButY are read in a handful of
	// call sites (as an "OR" alternative input source, left over from the
	// SDL2 lineage's second-controller support) but never actually assigned
	// true anywhere in CInput_Update() below - real Playdate hardware has
	// none of these, so they stay permanently false, same as upstream's own
	// Playdate build. Kept in the struct (rather than editing every read
	// site) purely so those call sites compile unchanged.
	bool ButLeft, ButRight, ButUp, ButDown,
		ButDpadLeft, ButDpadRight, ButDpadUp, ButDpadDown,
		ButBack, ButStart, ButA, ButB,
		ButX, ButY, ButLB, ButRB, ButRT, ButLT;
};

extern SButtons CInput_Buttons, CInput_PrevButtons;
void CInput_Init();
void CInput_DeInit();
void CInput_Update();
void CInput_ResetButtons();

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
