//
//  alerts.h
//
#ifndef alerts_h
#define alerts_h

// upstream: `typedef enum {...} AlertType;` - no enum keyword on this
// dialect, see game_state.h's identical note.
#define kAlertNone 0
#define kAlertWon 1
#define kAlertDied 2
typedef int AlertType;

void spawnAlert(AlertType alertType);
void removeAlert(void);
void drawCurrentAlert(void);

#endif /* alerts_h */
