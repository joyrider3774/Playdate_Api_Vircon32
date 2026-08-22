//
// explosion.c
//
#include "explosion.h"
#include "../utils/pd_pointer.h"
#include "../utils/rensutils.h" // For PI

#define EXPLOSION_SHARD_COUNT 20
Player[EXPLOSION_SHARD_COUNT] explosionShards;

void newExplosion(Vec2F* pos)
{
	for (int i = 0; i < EXPLOSION_SHARD_COUNT; i++) {
		explosionShards[i].pos = *pos;

		float angle = 2.0 * PI / EXPLOSION_SHARD_COUNT * i;

		explosionShards[i].vel.x = 1.0 * cos(angle);
		explosionShards[i].vel.y = 1.0 * sin(angle);
	}
}

void processExplosionPhysics(Planet* planets, int planetsLen)
{
	for (int i = 0; i < EXPLOSION_SHARD_COUNT; i++) {
		gravitatePlayer(&explosionShards[i], planets, planetsLen);
	}
}

void drawExplosion(void)
{
	for (int i = 0; i < EXPLOSION_SHARD_COUNT; i++) {
		Vec2F shardPos = explosionShards[i].pos;

		if (isPosOnScreen(shardPos.x, shardPos.y)) { // Fix for `inverted rect in LCD_addUpdateRect()!`
			gfx->fillTriangle(shardPos.x, shardPos.y, shardPos.x + 5, shardPos.y + 2, shardPos.x + 2, shardPos.y + 8,
							   1);
		}
	}
}
