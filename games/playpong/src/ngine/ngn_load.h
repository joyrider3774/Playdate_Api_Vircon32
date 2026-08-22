/* *****************************************************************************
*  games/playpong/src/ngine/ngn_load.h                                        *
*  --------------------------------------------------------------------------- *
*  Port of the original ngn_load.h. `const char*` -> `int*` (strings are      *
*  plain int-arrays on this platform, `const` dropped project-wide).         *
***************************************************************************** */

#ifndef NGN_LOAD_H_INCLUDED
#define NGN_LOAD_H_INCLUDED

// SDK
#include "pd_api.h"
// Ngine
#include "ngn_defines.h"
#include "ngn_settings.h"

// Loads a bitmap from the filesystem (see games/playpong/README.md for what
// "filesystem" means on this platform - a build-time asset registry, not a
// real dynamic load)
LCDBitmap* NGN_Load_Bitmap(int* path);

// Frees a previously loaded bitmap
void NGN_Unload_Bitmap(LCDBitmap* bitmap);

#endif // NGN_LOAD_H_INCLUDED
