// games/spaceshipment/src/pd_api.h
// Local redirect so every upstream file's bare `#include "pd_api.h"` resolves -
// nested quoted #includes are relative to the INCLUDING file's own directory
// on this platform, so a bare filename with no local copy fails once
// #included from elsewhere (this amalgamation's own main.c). Same one-line
// pattern as every other game in this catalog (see games/formula1/README.md
// for the fullest writeup of why this is needed).
#include "../../../include/pd_api.h"
