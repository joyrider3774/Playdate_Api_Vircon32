// Redirect shim, mirrors src/pd_api.h - see that file's own comment. This
// copy exists because nested quoted #includes resolve relative to the
// including file's OWN directory on this platform (confirmed since
// games/rubido), and every file under src/ngine/ does `#include "pd_api.h"`
// itself (matching upstream's original include lines unmodified).
#include "../../../../include/pd_api.h"
