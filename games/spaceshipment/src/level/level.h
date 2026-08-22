//
//  level.h
//
#ifndef level_h
#define level_h

void setupLevelManager(void);
// upstream: `void loadLevel(char *levelPath)` - takes a level INDEX now
// (see level_loader.h's own header comment for why there's no more path
// string at all on this platform).
void loadLevel(int levelIndex);
void levelProcess(void);

#endif /* level_h */
