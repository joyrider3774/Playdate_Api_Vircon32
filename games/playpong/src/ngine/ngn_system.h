/* *****************************************************************************
*  games/playpong/src/ngine/ngn_system.h                                      *
*  --------------------------------------------------------------------------- *
*  Port of the original ngn_system.h. Dialect changes:                        *
*   - `typedef void (*NGN_System_UpdFnc)(void);` (raw inline function-pointer *
*     syntax) -> `typedef void(void) NGN_System_UpdFnc;` then declared as     *
*     `NGN_System_UpdFnc* var;` wherever used - this dialect requires a       *
*     function SIGNATURE to be typedef'd first, the raw inline form is a      *
*     hard compile error (VIRCON32_C_DIALECT.md SS2 "Function pointers").      *
*   - `PDSystemEvent`/`uint32_t arg` -> matches this shim's own eventHandler   *
*     prototype (`int arg`, not `uint32_t` - no unsigned types at all here).  *
***************************************************************************** */

#ifndef NGN_SYSTEM_H_INCLUDED
#define NGN_SYSTEM_H_INCLUDED

// SDK
#include "pd_api.h"
// Ngine
#include "ngn_defines.h"
#include "ngn_settings.h"

// Update-function signature, typedef'd first (see header comment above)
typedef void(void) NGN_System_UpdFnc;

// Program core
void NGN_System_CallbackFunction(PlaydateAPI* pd_api, PDSystemEvent event, int arg);

// Sets the project's update function
void NGN_System_SetUpdateFunction(NGN_System_UpdFnc* f);

// Callback management
void NGN_System_EnableCallback(void);
void NGN_System_DisableCallback(void);
bool NGN_System_GetCallbackState(void);

// Event management
void NGN_System_EnableEvents(void);
void NGN_System_DisableEvents(void);
bool NGN_System_GetEventsState(void);

// Computes the frame's delta time; if lower than desired, waits
void NGN_System_FrameSync(void);

#endif // NGN_SYSTEM_H_INCLUDED
