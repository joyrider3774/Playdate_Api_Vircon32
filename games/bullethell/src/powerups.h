#ifndef POWERUPS_H
#define POWERUPS_H

// Ported for the Vircon32 dialect: `typedef enum {...} PowerupType;` ->
// plain `int` + `#define` constants - not because real enum doesn't work
// here (it does), but to sidestep this dialect's documented int->enum
// implicit-conversion restriction entirely (this project's own
// established convention throughout, e.g. pd_api_core.h's PDButtons) -
// PowerupType values get stored into/loaded from plain `int` fields
// (Pickup.powerupType) constantly. `const char*` -> `int*`.

#define POWERUP_PASSIVE_MOVE_SPEED 0
#define POWERUP_PASSIVE_FIRE_RATE 1
#define POWERUP_PASSIVE_MULTI_SHOT 2
#define POWERUP_ACTIVE_HOMING_MISSILE 100
typedef int PowerupType;

struct PlayerStats
{
    float moveSpeed;
    float fireInterval;
    int multiShot;
    int hasActive;
    PowerupType activeType;
};

void powerup_init_stats( PlayerStats* stats );
void powerup_apply_passive( PlayerStats* stats, PowerupType type );
int* powerup_name( PowerupType type );
int powerup_is_active( PowerupType type );

#endif
