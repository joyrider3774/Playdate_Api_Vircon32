// Redirect shim, mirrors games/waternet/src/pd_api.h, games/bullethell/src/
// pd_api.h, games/playing-with-blocks/src/pd_api.h, etc. The original
// bunnymark source does `#include "pd_api.h"` from every .c/.h file.
// Nested quoted #includes resolve relative to the including file's own
// directory on this platform, so a local "pd_api.h" sitting right here in
// src/ that just forwards to the real one lets every original include line
// keep working unmodified.
#include "../../../include/pd_api.h"
