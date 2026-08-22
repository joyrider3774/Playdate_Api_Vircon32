//
//  level_loader.h
//  --------------------------------------------------------------------------
//  Rewritten for this platform: upstream reads each level's real `.obl` TEXT
//  file at runtime via pd->file->open()/read() (real Playdate hardware
//  bundles read-only game assets into a readable filesystem) - this shim has
//  no filesystem for bundled read-only assets at all (CLAUDE.md point 3), so
//  every level is baked into the ROM at build time instead
//  (tools/gen_levels.py -> src/level_data.h's `embedded int[] kLevelData`)
//  and addressed by INDEX rather than by path. See level_loader.c's own
//  comment for the exact record layout this reads.
//
#ifndef level_loader_h
#define level_loader_h

#include "gravity.h"
#include "pd_api.h"

struct LevelData {
	Player initialPlayer;
	Target target;
	Planet* planets;
	int planetsLen;
	Wall* walls;
	int wallsLen;
};

void loadLevelData(int levelIndex, LevelData* data);
void getLevelSelectPos(int levelIndex, int* outX, int* outY);

#endif /* level_loader_h */
