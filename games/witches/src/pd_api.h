// Forwarding stub: the real game source (unmodified from upstream
// witches-playdate, where every .c/.h file did `#include "pd_api.h"`) is
// amalgamated by main.c, which already brings in the real shim headers
// first - so no game .c/.h file in this port actually needs its own
// `#include "pd_api.h"` line any more (matches games/puzzleland's own
// convention). Kept only so this directory has a same-named file if
// anything is ever compiled/checked in isolation expecting one - nested
// quoted includes resolve relative to the INCLUDING file's own directory
// on this platform (confirmed, see CLAUDE.md), so this stub redirects to
// this project's actual shim API header exactly like every other port's
// own src/pd_api.h.
#include "../../../include/pd_api.h"
