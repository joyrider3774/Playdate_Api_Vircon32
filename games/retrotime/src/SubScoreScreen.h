/* *****************************************************************************
*  games/retrotime/src/SubScoreScreen.h                                       *
*  --------------------------------------------------------------------------- *
*  Port of the original SubScoreScreen.h/.c - with the QR-code high-score      *
*  submission feature (`scoresubmit/`, `codekey.h`, `QRCode`/`view`/           *
*  `submithighscore`) removed entirely, per explicit task scope. Followed the  *
*  real, already-shipped native Vircon32 sibling's OWN precedent for this      *
*  exact cut (`retrotime_vircon32/src/SubScoreScreen.h` already has no QR      *
*  code, no `scoresubmit` include, no `view`-1 branch at all) rather than      *
*  inventing a new shape for the cut - this port's own results screen is a    *
*  close adaptation of that file, converted to this shim's                    *
*  `playdate->graphics`/`CFont`/`CImage` layer instead of raw `video.h`.       *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef SUBSCORESCREEN_H
    #define SUBSCORESCREEN_H

void DeInitSubScoreScreen();
void InitSubScoreScreen();
// returns true once the player has left this screen (matches the real
// upstream `bool SubScoreScreen()` contract, driving CGame_MainLoop's own
// "destroy the active game once we've left the results screen" step)
bool SubScoreScreen();

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
