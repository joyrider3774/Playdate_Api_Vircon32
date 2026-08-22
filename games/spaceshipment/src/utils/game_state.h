//
//  game_state.h
//
#ifndef game_state_h
#define game_state_h

// upstream: `typedef enum {...} GameState;` - this dialect has no `enum`
// keyword at all (VIRCON32_C_DIALECT.md/CLAUDE.md, confirmed across many
// prior ports) - plain #define int constants instead, matching every other
// converted enum in this port.
#define kStateLevelSelect 0
#define kStateAiming 1
#define kStateFlying 2
#define kStateCrashed 3
#define kStateReachedTarget 4
#define kStateEndCredits 5
typedef int GameState;

extern GameState gameState;

#endif /* game_state_h */
