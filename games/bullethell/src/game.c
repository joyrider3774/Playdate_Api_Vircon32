#include "game.h"

#include "entities.h"
#include "powerups.h"
#include "spawn.h"

#include "math.h"
#include "misc.h"
#include "string.h"

// Ported for the Vircon32 dialect - see games/bullethell/README.md.
// Real changes from upstream:
//  - `static` dropped throughout (unsupported keyword here - see
//    games/cranktheworld's README for the general finding; file-scope
//    statics become plain globals, static functions just lose the keyword).
//  - `typedef struct {...} Player;`/`GameState` -> plain `struct Player`/
//    `struct GameState`, no typedef.
//  - `enum { SCREEN_W = 400, ... };` -> `#define`s (this project's
//    established convention for avoiding this dialect's int->enum
//    implicit-conversion restriction, even though these specific values
//    are never bitwise-OR'd - consistency over case-by-case judgment).
//  - no stdint.h: uint32_t -> int.
//  - `(void)expr;` (a cast-to-void to silence "unused result" warnings) ->
//    dropped, kept as a plain expression-statement - purely cosmetic
//    upstream, and this dialect's warnings are harmless (not errors)
//    anyway, so there's nothing to silence.
//  - **no printf family exists on this compiler at all** (no stdio.h) -
//    `snprintf`-built HUD strings rewritten using this platform's
//    `itoa` (string.h) plus `strcpy`/`strcat` instead (see
//    `appendInt`/`draw_hud` below).
//  - `pd->graphics->setFont(...)` call added to `game_init` (new, not
//    upstream) - real Playdate has its own system font already active;
//    this shim needs an explicit registered font (see vircon_assets.c)
//    or falls back to the BIOS font.
#define SCREEN_W 400
#define SCREEN_H 240
#define ARENA_SIZE 2000
#define GRID_STEP 80

struct Player
{
    float x;
    float y;
    float radius;
    int hp;
};

struct GameState
{
    Player player;
    PlayerStats stats;
    Bullet[MAX_BULLETS] bullets;
    Enemy[MAX_ENEMIES] enemies;
    Pickup[MAX_PICKUPS] pickups;
    float camX;
    float camY;
    float fireTimer;
    float enemySpawnTimer;
    float powerupSpawnTimer;
    float waveTimer;
    int wave;
    int score;
    int gameOver;
    int lastTickMs;
};

PlaydateAPI* pd = NULL;
GameState g;

float clampf( float value, float minv, float maxv )
{
    if( value < minv )
      return minv;
    if( value > maxv )
      return maxv;
    return value;
}

float deg_to_rad( float deg )
{
    return deg * 3.14159265 / 180.0;
}

// no printf family exists on this platform (see file header) - builds a
// decimal string for `value` via string.h's itoa and appends it to `buf`
void appendInt( int* buf, int value )
{
    int[16] tmp;
    itoa( value, tmp, 10 );
    strcat( buf, tmp );
}

void reset_round()
{
    powerup_init_stats( &g.stats );
    bullets_clear( g.bullets );
    enemies_clear( g.enemies );
    pickups_clear( g.pickups );
    g.player.x = ARENA_SIZE * 0.5;
    g.player.y = ARENA_SIZE * 0.5;
    g.player.radius = 7.0;
    g.player.hp = 8;
    g.wave = 1;
    g.score = 0;
    g.fireTimer = 0.0;
    g.enemySpawnTimer = 0.3;
    g.powerupSpawnTimer = 6.0;
    g.waveTimer = 18.0;
    g.camX = 0.0;
    g.camY = 0.0;
    g.gameOver = 0;
}

void spawn_enemy()
{
    float x = 0.0;
    float y = 0.0;
    spawn_point_in_arena( ARENA_SIZE, 170.0, g.player.x, g.player.y, &x, &y );

    float hp = 1.0 + (float)(g.wave - 1) * 0.25;
    float speed = 42.0 + (float)(g.wave - 1) * 2.5;
    enemy_spawn( g.enemies, x, y, 8.0, hp, speed );
}

void spawn_powerup()
{
    float x = 0.0;
    float y = 0.0;
    spawn_point_in_arena( ARENA_SIZE, 190.0, g.player.x, g.player.y, &x, &y );

    int activeRoll = rand() % 5 == 0;
    PowerupType type = POWERUP_PASSIVE_MOVE_SPEED;
    int isActive = 0;

    if( activeRoll )
    {
        type = POWERUP_ACTIVE_HOMING_MISSILE;
        isActive = 1;
    }
    else
    {
        int roll = rand() % 3;
        if( roll == 0 )
          type = POWERUP_PASSIVE_MOVE_SPEED;
        else if( roll == 1 )
          type = POWERUP_PASSIVE_FIRE_RATE;
        else
          type = POWERUP_PASSIVE_MULTI_SHOT;
    }

    pickup_spawn( g.pickups, x, y, 6.0, type, isActive );
}

void fire_player_gun( float crankDeg )
{
    g.fireTimer -= g.stats.fireInterval;

    int shots = g.stats.multiShot;
    float spreadStep = 7.0;
    float start = -(float)(shots - 1) * 0.5 * spreadStep;

    for( int i = 0; i < shots; i++ )
    {
        float deg = crankDeg + start + (float)i * spreadStep;
        float rad = deg_to_rad( deg );
        float vx = sin( rad );
        float vy = -cos( rad );
        bullet_spawn( g.bullets, g.player.x, g.player.y, vx, vy, 290.0, 2.0, 1.8, 1, 0 );
    }
}

void trigger_active_power()
{
    if( !g.stats.hasActive || g.stats.activeType != POWERUP_ACTIVE_HOMING_MISSILE )
      return;

    for( int i = 0; i < 6; i++ )
    {
        float angle = (float)(i * 60);
        float rad = deg_to_rad( angle );
        bullet_spawn( g.bullets, g.player.x, g.player.y, sin( rad ), -cos( rad ),
                       210.0, 3.0, 2.5, 3, 1 );
    }

    g.stats.hasActive = 0;
}

void update_camera()
{
    g.camX = g.player.x - ((float)SCREEN_W * 0.5);
    g.camY = g.player.y - ((float)SCREEN_H * 0.5);
    g.camX = clampf( g.camX, 0.0, (float)(ARENA_SIZE - SCREEN_W) );
    g.camY = clampf( g.camY, 0.0, (float)(ARENA_SIZE - SCREEN_H) );
}

void update_player( float dt, PDButtons current, PDButtons pushed )
{
    float moveX = 0.0;
    float moveY = 0.0;

    if( current & kButtonLeft )
      moveX -= 1.0;
    if( current & kButtonRight )
      moveX += 1.0;
    if( current & kButtonUp )
      moveY -= 1.0;
    if( current & kButtonDown )
      moveY += 1.0;

    if( moveX != 0.0 && moveY != 0.0 )
    {
        moveX *= 0.70710677;
        moveY *= 0.70710677;
    }

    g.player.x += moveX * g.stats.moveSpeed * dt;
    g.player.y += moveY * g.stats.moveSpeed * dt;
    g.player.x = clampf( g.player.x, g.player.radius, (float)ARENA_SIZE - g.player.radius );
    g.player.y = clampf( g.player.y, g.player.radius, (float)ARENA_SIZE - g.player.radius );

    if( pushed & kButtonA )
      trigger_active_power();
}

void update_enemies( float dt )
{
    for( int i = 0; i < MAX_ENEMIES; i++ )
    {
        Enemy* e = &g.enemies[i];
        if( !e->alive )
          continue;

        float dx = g.player.x - e->x;
        float dy = g.player.y - e->y;
        float lenSq = dx * dx + dy * dy;
        if( lenSq > 0.0001 )
        {
            float invLen = 1.0 / sqrt( lenSq );
            e->x += dx * invLen * e->speed * dt;
            e->y += dy * invLen * e->speed * dt;
        }
    }
}

void update_bullets( float dt )
{
    for( int i = 0; i < MAX_BULLETS; i++ )
    {
        Bullet* b = &g.bullets[i];
        if( !b->alive )
          continue;

        if( b->homing )
        {
            int idx = find_nearest_enemy( g.enemies, b->x, b->y, NULL );
            if( idx >= 0 )
            {
                Enemy* e = &g.enemies[idx];
                float dx = e->x - b->x;
                float dy = e->y - b->y;
                float lenSq = dx * dx + dy * dy;
                if( lenSq > 0.0001 )
                {
                    float invLen = 1.0 / sqrt( lenSq );
                    float desiredX = dx * invLen;
                    float desiredY = dy * invLen;
                    b->vx = b->vx * 0.86 + desiredX * 0.14;
                    b->vy = b->vy * 0.86 + desiredY * 0.14;
                    float dlenSq = b->vx * b->vx + b->vy * b->vy;
                    if( dlenSq > 0.0001 )
                    {
                        float dinv = 1.0 / sqrt( dlenSq );
                        b->vx *= dinv;
                        b->vy *= dinv;
                    }
                }
            }
        }

        b->x += b->vx * b->speed * dt;
        b->y += b->vy * b->speed * dt;
        b->life -= dt;

        if( b->life <= 0.0 || b->x < 0.0 || b->y < 0.0 || b->x > (float)ARENA_SIZE ||
            b->y > (float)ARENA_SIZE )
          b->alive = 0;
    }
}

void handle_collisions()
{
    for( int i = 0; i < MAX_BULLETS; i++ )
    {
        Bullet* b = &g.bullets[i];
        if( !b->alive )
          continue;

        for( int j = 0; j < MAX_ENEMIES; j++ )
        {
            Enemy* e = &g.enemies[j];
            if( !e->alive )
              continue;

            float rr = b->radius + e->radius;
            if( dist_sq( b->x, b->y, e->x, e->y ) <= rr * rr )
            {
                e->hp -= (float)b->damage;
                b->alive = 0;
                if( e->hp <= 0.0 )
                {
                    e->alive = 0;
                    g.score += 10;
                }
                break;
            }
        }
    }

    for( int i = 0; i < MAX_ENEMIES; i++ )
    {
        Enemy* e = &g.enemies[i];
        if( !e->alive )
          continue;

        float rr = g.player.radius + e->radius;
        if( dist_sq( g.player.x, g.player.y, e->x, e->y ) <= rr * rr )
        {
            e->alive = 0;
            g.player.hp -= 1;
            if( g.player.hp <= 0 )
              g.gameOver = 1;
        }
    }

    for( int i = 0; i < MAX_PICKUPS; i++ )
    {
        Pickup* p = &g.pickups[i];
        if( !p->alive )
          continue;

        float rr = g.player.radius + p->radius;
        if( dist_sq( g.player.x, g.player.y, p->x, p->y ) > rr * rr )
          continue;

        PowerupType type = p->powerupType;
        if( p->isActive )
        {
            if( !g.stats.hasActive )
            {
                g.stats.hasActive = 1;
                g.stats.activeType = type;
                p->alive = 0;
            }
        }
        else
        {
            powerup_apply_passive( &g.stats, type );
            p->alive = 0;
        }
    }
}

void update_spawns( float dt )
{
    g.waveTimer -= dt;
    if( g.waveTimer <= 0.0 )
    {
        g.wave += 1;
        g.waveTimer += 18.0;

        int burstCount = 2 + g.wave;
        for( int i = 0; i < burstCount; i++ )
          spawn_enemy();
    }

    g.enemySpawnTimer -= dt;
    if( g.enemySpawnTimer <= 0.0 )
    {
        spawn_enemy();
        float base = 1.0 - (float)(g.wave - 1) * 0.055;
        g.enemySpawnTimer += clampf( base, 0.22, 1.0 );
    }

    g.powerupSpawnTimer -= dt;
    if( g.powerupSpawnTimer <= 0.0 )
    {
        spawn_powerup();
        g.powerupSpawnTimer += 7.5;
    }
}

void draw_world()
{
    // The CORRECTNESS half of the earlier per-game workaround (see
    // games/bullethell/README.md) is gone for good - shim/pd_impl_context.h
    // now clips every draw call for real (screen/viewport bounds, camera-
    // offset-aware), so a line/rect/entity landing outside the visible
    // area is simply invisible, matching real Playdate hardware, with no
    // game-side effort. What's restored here is narrower and purely a
    // CALL-COUNT optimization: even a correctly-clipped-to-nothing
    // drawLine call still costs a real function call + Liang-Barsky clip
    // test, so only iterating the ~5-6 grid lines actually near the
    // camera (instead of all 25) is still worth doing - the shim makes
    // this SAFE to skip (nothing relies on the full sweep for
    // correctness anymore), not WRONG not to. Each line drawn here is
    // still the FULL arena-spanning one; the shim clips its actual drawn
    // length down to the visible portion on its own.
    int visMinX = (int)g.camX - GRID_STEP;
    int visMaxX = (int)g.camX + SCREEN_W + GRID_STEP;
    int visMinY = (int)g.camY - GRID_STEP;
    int visMaxY = (int)g.camY + SCREEN_H + GRID_STEP;

    int firstX = (visMinX / GRID_STEP) * GRID_STEP;
    if( firstX < GRID_STEP ) firstX = GRID_STEP;
    for( int x = firstX; x < ARENA_SIZE && x <= visMaxX; x += GRID_STEP )
      pd->graphics->drawLine( x, 0, x, ARENA_SIZE, 1, kColorBlack );

    int firstY = (visMinY / GRID_STEP) * GRID_STEP;
    if( firstY < GRID_STEP ) firstY = GRID_STEP;
    for( int y = firstY; y < ARENA_SIZE && y <= visMaxY; y += GRID_STEP )
      pd->graphics->drawLine( 0, y, ARENA_SIZE, y, 1, kColorBlack );

    pd->graphics->drawRect( 0, 0, ARENA_SIZE, ARENA_SIZE, kColorBlack );

    pd->graphics->fillRect( (int)(g.player.x - 4.0), (int)(g.player.y - 4.0), 8, 8, kColorBlack );

    for( int i = 0; i < MAX_BULLETS; i++ )
    {
        Bullet* b = &g.bullets[i];
        if( !b->alive )
          continue;
        int r = (int)b->radius;
        pd->graphics->fillRect( (int)b->x - r, (int)b->y - r, r * 2, r * 2, kColorBlack );
    }

    for( int i = 0; i < MAX_ENEMIES; i++ )
    {
        Enemy* e = &g.enemies[i];
        if( !e->alive )
          continue;
        float dx = g.player.x - e->x;
        float dy = g.player.y - e->y;
        float fx = 0.0;
        float fy = -1.0;
        float lenSq = dx * dx + dy * dy;
        if( lenSq > 0.0001 )
        {
            float invLen = 1.0 / sqrt( lenSq );
            fx = dx * invLen;
            fy = dy * invLen;
        }

        float px = -fy;
        float py = fx;
        float tipX = e->x + fx * e->radius * 1.45;
        float tipY = e->y + fy * e->radius * 1.45;
        float baseX = e->x - fx * e->radius * 0.9;
        float baseY = e->y - fy * e->radius * 0.9;
        float leftX = baseX + px * e->radius * 0.95;
        float leftY = baseY + py * e->radius * 0.95;
        float rightX = baseX - px * e->radius * 0.95;
        float rightY = baseY - py * e->radius * 0.95;

        pd->graphics->drawLine( (int)tipX, (int)tipY, (int)leftX, (int)leftY, 1, kColorBlack );
        pd->graphics->drawLine( (int)leftX, (int)leftY, (int)rightX, (int)rightY, 1, kColorBlack );
        pd->graphics->drawLine( (int)rightX, (int)rightY, (int)tipX, (int)tipY, 1, kColorBlack );
    }

    for( int i = 0; i < MAX_PICKUPS; i++ )
    {
        Pickup* p = &g.pickups[i];
        if( !p->alive )
          continue;
        int r = (int)p->radius;
        if( p->isActive )
        {
            pd->graphics->drawRect( (int)p->x - r, (int)p->y - r, r * 2, r * 2, kColorBlack );
            pd->graphics->drawLine( (int)p->x - r, (int)p->y + r, (int)p->x + r, (int)p->y - r, 1, kColorBlack );
        }
        else
        {
            pd->graphics->fillRect( (int)p->x - r, (int)p->y - r, r * 2, r * 2, kColorBlack );
        }
    }
}

void draw_hud()
{
    int[96] line1;
    int[128] line2;

    strcpy( line1, "HP:" );
    appendInt( line1, g.player.hp );
    strcat( line1, "  Wave:" );
    appendInt( line1, g.wave );
    strcat( line1, "  Score:" );
    appendInt( line1, g.score );
    pd->graphics->drawText( line1, strlen( line1 ), kASCIIEncoding, 6, 6 );

    if( g.stats.hasActive )
    {
        strcpy( line2, "Tool: " );
        strcat( line2, powerup_name( g.stats.activeType ) );
        strcat( line2, " (A to use)" );
    }
    else
    {
        strcpy( line2, "Tool: Empty" );
    }
    pd->graphics->drawText( line2, strlen( line2 ), kASCIIEncoding, 6, 22 );

    if( g.gameOver )
    {
        int* msg = "Game Over - Press B to restart";
        pd->graphics->drawText( msg, strlen( msg ), kASCIIEncoding, 90, 112 );
    }
}

void game_init( PlaydateAPI* playdate )
{
    pd = playdate;

    int seedMs = 0;
    int seedSeconds = pd->system->getSecondsSinceEpoch( &seedMs );
    srand( seedSeconds ^ (seedMs << 12) );

    int* ferr = NULL;
    LCDFont* font = pd->graphics->loadFont( "font", &ferr );
    if( font != NULL )
      pd->graphics->setFont( font );

    reset_round();
    g.lastTickMs = pd->system->getCurrentTimeMilliseconds();
}

int game_update( void* userdata )
{
    int nowMs = pd->system->getCurrentTimeMilliseconds();
    float dt = (float)(nowMs - g.lastTickMs) / 1000.0;
    if( dt <= 0.0 || dt > 0.1 )
      dt = 1.0 / 30.0;
    g.lastTickMs = nowMs;

    PDButtons current = 0;
    PDButtons pushed = 0;
    PDButtons released = 0;
    pd->system->getButtonState( &current, &pushed, &released );

    if( g.gameOver )
    {
        if( pushed & kButtonB )
          reset_round();
    }
    else
    {
        float crank = pd->system->getCrankAngle();

        update_player( dt, current, pushed );
        g.fireTimer += dt;
        while( g.fireTimer >= g.stats.fireInterval )
          fire_player_gun( crank );
        update_enemies( dt );
        update_bullets( dt );
        update_spawns( dt );
        handle_collisions();
        update_camera();
    }

    pd->graphics->clear( kColorWhite );
    pd->graphics->setDrawOffset( -(int)g.camX, -(int)g.camY );
    draw_world();
    pd->graphics->setDrawOffset( 0, 0 );
    draw_hud();

    return 1;
}
