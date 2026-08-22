//
//  levels.h
//  --------------------------------------------------------------------------
//  Rewritten for this platform: upstream builds this list at runtime by
//  scanning `levels/` via pd->file->listfiles() (no filesystem here at all -
//  CLAUDE.md point 3) - the level-select node positions are precomputed at
//  BUILD time instead (tools/gen_levels.py, replicating this file's own
//  original cumulative-offset algorithm exactly - see that script's header
//  comment) and just read back here.
//
#ifndef levels_h
#define levels_h

struct Level {
	int x, y;
};

void loadLevels(void);
Level* getLevel(int idx);
int getLevelsLen(void);
int* getLevelName(int idx);

#endif /* levels_h */
