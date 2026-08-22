//
// animation.c
//
#include "animation.h"
#include "deltatime.h"

float maxf(float value, float other)
{
	if (value >= other) return value;
	return other;
}

// Public functions

void startAnimation(Animation* animation) { animation->t = 0.0; }

float tickAnimation(Animation* animation)
{
	float animationChange = 0.0;

	if (animation->t < 1.0) {
		animationChange = maxf((1 - animation->t) / animation->speed, animation->min_change) * deltaTime;

		animation->t += animationChange;
		if (animation->t > 1.0) animation->t = 1.0;
	}

	return animationChange;
}
