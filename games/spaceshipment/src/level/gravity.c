//
//  gravity.c
//
#include "gravity.h"
#include "../utils/rensutils.h" // for linesIntersect()

#define G 0.55

// Public functions

/// Returns true if the player crashes into a planet
bool gravitatePlayer(Player* player, Planet* planets, int len)
{
	bool hasCrashed = false;

	for (int i = 0; i < len; i++) {
		float vecdistanceX = planets[i].pos.x - player->pos.x;
		float vecdistanceY = planets[i].pos.y - player->pos.y;

		float distance = vecdistanceX * vecdistanceX + vecdistanceY * vecdistanceY; // d^2

		// F = G * m1 * m2 / d^2, a = F / m1, a = G * m2 / d^2
		float acceleration = G * planets[i].mass / distance;

		float angle = atan2(vecdistanceY, vecdistanceX);

		player->vel.x += acceleration * cos(angle);
		player->vel.y += acceleration * sin(angle);

		if (distance * 144 < (planets[i].mass * planets[i].mass)) {
			hasCrashed = true;
			break;
		}
	}

	player->pos.x += player->vel.x;
	player->pos.y += player->vel.y;

	return hasCrashed;
}

// upstream built a throwaway `Wall playerLine` via a designated initializer
// (`{.x1 = ..., ...}`) just to pass its 4 fields to linesIntersect() -
// designated initializers are rejected on this dialect
// (VIRCON32_C_DIALECT.md section 17.1), so the fields are passed as plain
// scalars directly instead, skipping the temp struct entirely.
bool isPlayerCollidingWithWalls(Player* player, Wall* walls, int len)
{
	for (int i = 0; i < len; i++) {
		Wall wall = walls[i];

		if (linesIntersect(wall.x1, wall.y1, wall.x2, wall.y2, player->pos.x, player->pos.y,
							player->pos.x - player->vel.x, player->pos.y - player->vel.y)) {
			return true;
		}
	}

	return false;
}

bool isTouchingTarget(Player* player, Target* target)
{
	Vec2F vecdistance = {target->pos.y - player->pos.y, target->pos.x - player->pos.x};
	float distance = vecdistance.x * vecdistance.x + vecdistance.y * vecdistance.y;

	return distance < target->size * target->size;
}
