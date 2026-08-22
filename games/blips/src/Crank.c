/* *****************************************************************************
*  games/blips/src/Crank.c                                                    *
*  --------------------------------------------------------------------------- *
*  Port of the original Crank.c. `unsigned int` -> `int` (no `unsigned` on     *
*  this dialect). No other changes - this shim's simulated crank              *
*  (`getCrankChange`/`isCrankDocked`) behaves identically to the real API      *
*  from this game's point of view.                                            *
***************************************************************************** */

float moveThreshold = 0;
float currentThreshold = 0;

int crankUpdate( void )
{
    if (pd->system->isCrankDocked())
        return CRANKDOCKED;

    currentThreshold += pd->system->getCrankChange();
    if (currentThreshold >= moveThreshold)
    {
        currentThreshold = 0;
        return CRANKMOVERIGHT;
    }
    if (currentThreshold <= -moveThreshold)
    {
        currentThreshold = 0;
        return CRANKMOVELEFT;
    }
    return CRANKMOVENONE;
}

void setCrankMoveThreshold( float degrees )
{
    moveThreshold = degrees;
}
