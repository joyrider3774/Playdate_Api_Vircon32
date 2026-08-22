#ifndef ENTITIES_H
#define ENTITIES_H

// Ported for the Vircon32 dialect - see games/bullethell/README.md.
// no stdint.h: uint8_t -> int. Array-parameter sugar (`Bullet
// bullets[MAX_BULLETS]`) -> plain `Bullet*` (arrays already decay to
// pointers as a function parameter in real C too - this is purely a
// syntax simplification, no behavior change, and sidesteps this dialect's
// own `type[n] name` declaration-order convention not obviously applying
// to array-parameter-with-bound-and-name syntax the same way it does to
// a plain array variable declaration).

#define MAX_BULLETS 512
#define MAX_ENEMIES 192
#define MAX_PICKUPS 64

struct Bullet
{
    float x;
    float y;
    float vx;
    float vy;
    float speed;
    float radius;
    float life;
    int damage;
    int alive;
    int homing;
};

struct Enemy
{
    float x;
    float y;
    float radius;
    float hp;
    float speed;
    int alive;
};

struct Pickup
{
    float x;
    float y;
    float radius;
    int alive;
    int powerupType;
    int isActive;
};

void bullets_clear( Bullet* bullets );
void enemies_clear( Enemy* enemies );
void pickups_clear( Pickup* pickups );

int bullet_spawn( Bullet* bullets, float x, float y, float vx, float vy,
                 float speed, float radius, float life, int damage, int homing );
int enemy_spawn( Enemy* enemies, float x, float y, float radius, float hp, float speed );
int pickup_spawn( Pickup* pickups, float x, float y, float radius,
                 int powerupType, int isActive );

int find_nearest_enemy( Enemy* enemies, float x, float y, float* outDistSq );
float dist_sq( float x1, float y1, float x2, float y2 );

#endif
