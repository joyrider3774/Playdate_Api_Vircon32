//
//  gravity.h
//
#ifndef gravity_h
#define gravity_h

struct Vec2F {
	float x, y;
};

struct Player {
	Vec2F pos;
	Vec2F vel;
};

struct Planet {
	int mass;
	Vec2F pos;
	int animationOffset;
};

struct Target {
	int size;
	Vec2F pos;
};

struct Wall {
	int x1, y1, x2, y2;
};

// Player/Target were passed BY VALUE upstream (4 words / 3 words - both
// exceed this dialect's one-word function-boundary limit,
// VIRCON32_C_DIALECT.md section 4/15.1) - converted to pointers everywhere,
// following the same out-pointer idiom as every other by-value struct fix
// in this project. `size_t` -> `int` throughout (no unsigned types here).
bool gravitatePlayer(Player* player, Planet* planets, int len);
bool isPlayerCollidingWithWalls(Player* player, Wall* walls, int len);
bool isTouchingTarget(Player* player, Target* target);

#endif /* gravity_h */
