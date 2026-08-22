/* *****************************************************************************
*  games/retrotime/src/CInput.c                                               *
*  --------------------------------------------------------------------------- *
*  Port of the original CInput.c - unchanged in structure. `getButtonState`    *
*  is safe to call once per real frame here (this shim latches button state    *
*  once per frame internally - see CLAUDE.md's playing-with-blocks entry for   *
*  the bug that fix closed) and CInput_Update() is only ever called once per   *
*  frame from CGame_MainLoop, matching that contract.                         *
***************************************************************************** */

PDButtons ButtonsPressed, ButtonsReleased;
SButtons CInput_Buttons, CInput_PrevButtons;

void CInput_Init()
{
	CInput_ResetButtons();
}

void CInput_DeInit()
{
}

void CInput_Update()
{
	CInput_PrevButtons = CInput_Buttons;
	pd->system->getButtonState( NULL, &ButtonsPressed, &ButtonsReleased );
	if (ButtonsPressed & kButtonA)
		CInput_Buttons.ButA = true;
	if (ButtonsPressed & kButtonB)
	{
		CInput_Buttons.ButBack = true;
		// upstream's own CInput.c never sets ButB (only ButBack) from
		// kButtonB, even though CGameBlockStacker.c reads ButB directly for
		// its hard-drop control and its own in-game help text documents
		// "(B) for quick drop" - on real hardware this silently means B
		// only ever triggers the pause menu (ButBack) and hard-drop never
		// fires. Fixed here (also setting ButB) so hard-drop actually
		// works, matching the game's own documented control scheme; this
		// doesn't create any new pause-menu conflict since CGameBase only
		// ever reads ButBack for that, never ButB.
		CInput_Buttons.ButB = true;
	}
	if (ButtonsPressed & kButtonDown)
		CInput_Buttons.ButDown = true;
	if (ButtonsPressed & kButtonLeft)
		CInput_Buttons.ButLeft = true;
	if (ButtonsPressed & kButtonUp)
		CInput_Buttons.ButUp = true;
	if (ButtonsPressed & kButtonRight)
		CInput_Buttons.ButRight = true;

	if (ButtonsReleased & kButtonA)
		CInput_Buttons.ButA = false;
	if (ButtonsReleased & kButtonB)
	{
		CInput_Buttons.ButBack = false;
		CInput_Buttons.ButB = false;
	}
	if (ButtonsReleased & kButtonDown)
		CInput_Buttons.ButDown = false;
	if (ButtonsReleased & kButtonLeft)
		CInput_Buttons.ButLeft = false;
	if (ButtonsReleased & kButtonUp)
		CInput_Buttons.ButUp = false;
	if (ButtonsReleased & kButtonRight)
		CInput_Buttons.ButRight = false;
}

void CInput_ResetButtons()
{
	CInput_Buttons.ButLeft = false;
	CInput_Buttons.ButRight = false;
	CInput_Buttons.ButUp = false;
	CInput_Buttons.ButDown = false;
	CInput_Buttons.ButLB = false;
	CInput_Buttons.ButRB = false;
	CInput_Buttons.ButLT = false;
	CInput_Buttons.ButRT = false;
	CInput_Buttons.ButBack = false;
	CInput_Buttons.ButA = false;
	CInput_Buttons.ButB = false;
	CInput_Buttons.ButX = false;
	CInput_Buttons.ButY = false;
	CInput_Buttons.ButStart = false;
	CInput_Buttons.ButDpadLeft = false;
	CInput_Buttons.ButDpadRight = false;
	CInput_Buttons.ButDpadUp = false;
	CInput_Buttons.ButDpadDown = false;
	CInput_PrevButtons = CInput_Buttons;
}
