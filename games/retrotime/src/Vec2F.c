/* *****************************************************************************
*  games/retrotime/src/Vec2F.c                                                *
*  --------------------------------------------------------------------------- *
*  Port of the original Vec2F.c - see Vec2F.h's own header comment for the     *
*  by-value -> out-pointer conversion.                                        *
***************************************************************************** */

float clampFloat( float value, float min, float max )
{
	float tmpmin = max;
	if (max > value)
		tmpmin = value;
	if (min > tmpmin)
		return min;
	return tmpmin;
}

void clampVec2F( Vec2F* value, Vec2F* min, Vec2F* max, Vec2F* out )
{
	out->x = clampFloat( value->x, min->x, max->x );
	out->y = clampFloat( value->y, min->y, max->y );
}

float length( Vec2F* value )
{
	return sqrt( value->x * value->x + value->y * value->y );
}
