// Redirect shim, mirrors src/pd_api.h and games/playpong/src/game/pd_api.h's
// identical precedent. Nested quoted #includes resolve relative to the
// INCLUDING file's own directory on this platform, and every file under
// this subdirectory does `#include "pd_api.h"` itself - one extra "../"
// versus src/pd_api.h since this file lives one directory deeper.
#include "../../../../include/pd_api.h"
