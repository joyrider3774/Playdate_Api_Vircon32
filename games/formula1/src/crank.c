/* *****************************************************************************
*  games/formula1/src/crank.c                                                 *
*  --------------------------------------------------------------------------- *
*  Port of the original crank.c - just the `unsigned int` -> `int` return-    *
*  type fix from crank.h, nothing else needed changing.                       *
***************************************************************************** */
#include "crank.h"

float moveThreshold = 0;
float currentThreshold = 0;

int crankUpdate(void)
{
	if (pd->system->isCrankDocked())
	{
		return CRANKDOCKED;
	}
	else
	{
		currentThreshold += pd->system->getCrankChange();
		if (currentThreshold >= moveThreshold)
		{
			currentThreshold = 0;
			return CRANKMOVERIGHT;
		}
		else
		{
			if (currentThreshold <= -moveThreshold)
			{
				currentThreshold = 0;
				return CRANKMOVELEFT;
			}
			else
			{
				return CRANKMOVENONE;
			}
		}
	}
}

void setCrankMoveThreshold(float degrees)
{
	moveThreshold = degrees;
}
