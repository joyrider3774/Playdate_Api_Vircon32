/* *****************************************************************************
*  games/retrotime/src/CTween.c                                               *
*  --------------------------------------------------------------------------- *
*  Port of the original CTween.c - see CTween.h's own header comment for the   *
*  by-value -> out-pointer conversion of updatetween/createtween.             *
***************************************************************************** */

void initialize_CTweenInfo( CTweenInfo* TweenInfo )
{
	TweenInfo->val = 0.0;
	TweenInfo->ticks = 0.0;
	TweenInfo->maxticks = 0.0;
	TweenInfo->inc = 0.0;
	TweenInfo->active = false;
	TweenInfo->func = funcsmoothstart;
	TweenInfo->id = -1;
	TweenInfo->funcval = 0.0;
	TweenInfo->multiplier = 0.0;
}

float smoothstart2( float val )
{
	return val * val;
}

float smoothstop2( float val )
{
	return 1 - ( (1 - val) * (1 - val) );
}

float smoothstartflip2( float val )
{
	return 1 - smoothstart2( val );
}

float smoothstopflip2( float val )
{
	return 1 - smoothstop2( val );
}

float mix( float val1, float val2, float blendval )
{
	return (1 - blendval) * val1 + blendval * val2;
}

float smoothstep3( float val )
{
	return mix( smoothstart2( val ), smoothstop2( val ), val );
}

float arch( float val )
{
	return 4 * val * (1 - val);
}

float tweencalcstepinc( float seconds, float FPS )
{
	return 1 / ( FPS * seconds );
}

float tweencalcmaxticks( float seconds, float FPS )
{
	return seconds * FPS;
}

void createtween( CTweenInfo* out, int id, float duration, int tweenfunc, float multiplier, bool active, float FPS )
{
	out->maxticks = tweencalcmaxticks( duration, FPS );
	out->ticks = 0;
	out->inc = tweencalcstepinc( duration, FPS );
	out->multiplier = multiplier;
	out->val = 0;
	out->func = tweenfunc;
	out->funcval = 0;
	out->active = active;
	out->id = id;
}

void updatetween( CTweenInfo* tween )
{
	if (tween->active)
	{
		if (tween->ticks < tween->maxticks)
		{
			tween->ticks += 1;
			tween->val += tween->inc;
			if (tween->func == funcsmoothstart)
				tween->funcval = smoothstart2( tween->val ) * tween->multiplier;
			else if (tween->func == funcsmoothstop)
				tween->funcval = smoothstop2( tween->val ) * tween->multiplier;
			else if (tween->func == funcsmoothstartflip)
				tween->funcval = smoothstartflip2( tween->val ) * tween->multiplier;
			else if (tween->func == funcsmoothstopflip)
				tween->funcval = smoothstopflip2( tween->val ) * tween->multiplier;
			else if (tween->func == funcsmoothstep)
				tween->funcval = smoothstep3( tween->val ) * tween->multiplier;
			else if (tween->func == funcarchstep)
				tween->funcval = arch( smoothstep3( tween->val ) ) * tween->multiplier;
		}
		else
			tween->active = false;
	}
}
