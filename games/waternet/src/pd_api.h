// Forwarding stub: the real game source (unmodified from upstream
// waternet_playdate) does `#include "pd_api.h"` from every .c/.h file.
// Nested quoted includes resolve relative to the INCLUDING file's own
// directory on this platform (confirmed, see CLAUDE.md), so this stub -
// living in the same directory as those files - redirects to this
// project's actual shim API header.
#include "../../../include/pd_api.h"
