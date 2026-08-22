/* *****************************************************************************
*  games/sokoban/src/Crank.c                                                  *
*  --------------------------------------------------------------------------- *
*  Direct port of the original Crank.c - `unsigned int` -> `int`. Vircon32's   *
*  shim provides a REAL simulated crank (`isCrankDocked`/`getCrankChange`),   *
*  so this works for real, not just as a stub.                               *
***************************************************************************** */

float moveThreshold = 0;
float currentThreshold = 0;

int crankUpdate()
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
