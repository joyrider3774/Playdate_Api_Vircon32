//
//  animation.h
//
#ifndef animation_h
#define animation_h

struct Animation {
	float t, speed, min_change;
};
// no `typedef struct {...} Name;` idiom on this dialect (rejected outright,
// has to be a named struct) - but declaring a struct already registers its
// tag as a directly-usable type name (VIRCON32_C_DIALECT.md section 2), so
// no typedef is needed at all: `Animation` already works as a type below.

// upstream: `#define newAnimation(speed, min_change) (Animation){1.0, speed, min_change}`
// - a C99 compound literal, rejected outright on this dialect
// (VIRCON32_C_DIALECT.md section 15.1: "invalid start of expression"). Every
// real call site only ever uses this as a plain DECLARATION initializer
// (`Animation x = newAnimation(...)`, never as a general expression), so a
// bare positional brace-list works instead - Vircon32 initializer lists
// nest/positional-init fine (VIRCON32_C_DIALECT.md section 3).
#define newAnimation(speed, min_change) \
	{ 1.0, speed, min_change }

void startAnimation(Animation* animation);
/// Returns the animation change this frame. If the animation is not playing (t is at 1.0), this will be 0.0
float tickAnimation(Animation* animation);

#endif /* animation_h */
