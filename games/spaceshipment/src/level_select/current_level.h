//
// current_level.h
//
#ifndef current_level_h
#define current_level_h

/// @brief The current chosen level in the level selector
extern int selectedLevel;

void attemptLevel(void);
void markLevelComplete(void);

/// @brief Called by level.c via a transition to load the next level (or go to the level select menu if it's the last
/// level)
void goToNextLevel(void);
void goToSelectedLevel(void);

bool isLastLevel(void);

#endif /* current_level_h */
