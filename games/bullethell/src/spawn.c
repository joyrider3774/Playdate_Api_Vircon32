#include "spawn.h"
#include "entities.h"
#include "misc.h" // rand()

int spawn_point_in_arena( int arenaSize, float minDistanceFromPlayer, float playerX, float playerY,
                         float* outX, float* outY )
{
    float minDistSq = minDistanceFromPlayer * minDistanceFromPlayer;

    for( int i = 0; i < 64; i++ )
    {
        float x = (float)(rand() % arenaSize);
        float y = (float)(rand() % arenaSize);
        if( dist_sq( x, y, playerX, playerY ) >= minDistSq )
        {
            *outX = x;
            *outY = y;
            return 1;
        }
    }

    *outX = (playerX + minDistanceFromPlayer + 32.0);
    *outY = playerY;
    if( *outX >= (float)arenaSize )
      *outX = (float)arenaSize - 1.0;
    if( *outY >= (float)arenaSize )
      *outY = (float)arenaSize - 1.0;
    if( *outX < 0.0 )
      *outX = 0.0;
    if( *outY < 0.0 )
      *outY = 0.0;
    return 0;
}
