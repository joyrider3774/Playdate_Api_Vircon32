// Forwarding stub: the real game source (unmodified include lines from
// upstream) does `#include "pd_api.h"` from every .c/.h file. Nested
// quoted includes resolve relative to the INCLUDING file's own directory
// on this platform (confirmed, see CLAUDE.md), so this stub - living in
// the same directory as those files - redirects to this project's actual
// shim API header. Mirrors games/waternet/src/pd_api.h,
// games/bullethell/src/pd_api.h, games/stellarator/src/pd_api.h exactly.
#include "../../../include/pd_api.h"
