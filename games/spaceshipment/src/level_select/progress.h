//
//  progress.h
//
#ifndef progress_h
#define progress_h

/// @brief Load the player's save data - the highest completed level and level attempts.
///
/// Returns the highest completed level
void loadHighestCompletedSave(void);
/// @brief Find the player's last played level
int getLastPlayedLevel(void);

bool isLevelUnlocked(int selected);
int getLevelAttempts(int selected);

/// @brief This function is called when a level is completed, and increases the size of tryCounter to make room for
/// attempts on the next level
void markLevelCompleted(int unlocked);
void increaseLevelAttemptCount(int level);

#endif /* progress_h */
