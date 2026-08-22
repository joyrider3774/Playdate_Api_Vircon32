// Redirect shim, mirrors games/bunnymark/src/pd_api.h and every other port
// in this project. The original worm source does `#include "pd_api.h"` /
// `#include <pd_api.h>` from every .c/.h file. Nested quoted #includes
// resolve relative to the including file's own directory on this platform,
// so a local "pd_api.h" sitting right here in src/ that just forwards to
// the real one lets every original include line keep working unmodified.
#include "../../../include/pd_api.h"
