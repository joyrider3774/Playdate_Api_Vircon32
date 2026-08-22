/* *****************************************************************************
*  games/retrotime/src/CTween.h                                               *
*  --------------------------------------------------------------------------- *
*  Port of the original CTween.h/.c - a small easing/tweening helper (used by  *
*  BreakOut's block-death fade and Invaders' explosion animation). Dropped     *
*  the unused `typedef enum TweenFunc TweenFunc;` line (no `enum` keyword at   *
*  all on this dialect - VIRCON32_C_DIALECT.md; the `func` field was already   *
*  plain `int` upstream, this typedef was never actually used as a type       *
*  anywhere, confirmed by grep). `updatetween`/`createtween` returning         *
*  `CTweenInfo` BY VALUE (9 words) is a hard compile error here - converted    *
*  to the out-pointer idiom (this struct is only ever updated/created into an  *
*  existing array slot at every real call site, so the out-pointer form is a   *
*  clean 1:1 fit, not just a mechanical workaround).                          *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef CTWEEN_H
    #define CTWEEN_H

#define funcsmoothstart 0
#define funcsmoothstop 1
#define funcsmoothstartflip 3
#define funcsmoothstopflip 4
#define funcsmoothstep 5
#define funcarchstep 6

struct CTweenInfo
{
	float val;
	float ticks;
	float maxticks;
	float inc;
	bool active;
	int func;
	int id;
	float funcval;
	float multiplier;
};

void initialize_CTweenInfo( CTweenInfo* TweenInfo );
float tweencalcmaxticks( float seconds, float FPS );
float tweencalcstepinc( float seconds, float FPS );
float arch( float val );
float smoothstep3( float val );
float mix( float val1, float val2, float blendval );
float smoothstopflip2( float val );
float smoothstartflip2( float val );
float smoothstop2( float val );
float smoothstart2( float val );
void updatetween( CTweenInfo* tween );
void createtween( CTweenInfo* out, int id, float duration, int tweenfunc, float multiplier, bool active, float FPS );

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
