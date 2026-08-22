//
//  transitions.h
//
#ifndef transitions_h
#define transitions_h

// upstream: `typedef void (*TransitionCallback)(void);` - the raw inline
// function-pointer-typedef syntax is rejected on this dialect; needs the
// typedef'd-signature idiom (VIRCON32_C_DIALECT.md section 2/function
// pointers): typedef the SIGNATURE, then declare pointers of that type.
typedef void(void) TransitionCallback;

void transitionTo(TransitionCallback* c);
void drawCurrentTransition(void);
/// Returns true if the transition is in the first half and the transition callback
/// has not yet been called
bool isTransitioning(void);

#endif /* transitions_h */
