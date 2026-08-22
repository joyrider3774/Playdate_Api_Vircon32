/* *****************************************************************************
*  games/blips/src/CViewPort.c                                                *
*  --------------------------------------------------------------------------- *
*  Port of the original CViewPort.c. `pd->system->realloc` in place of        *
*  `malloc`/`free` (this shim's realloc contract, matching every other port).  *
*  No other logic changes - this is pure arithmetic, no by-value struct/       *
*  varargs/enum/ternary issues anywhere in the original.                      *
***************************************************************************** */

CViewPort* CViewPort_Create( int MinX, int MinY, int MaxX, int MaxY, int MinX2, int MinY2, int MaxX2, int MaxY2 )
{
    CViewPort* Result = (CViewPort*) pd->system->realloc( NULL, sizeof(CViewPort) );
    if (Result)
    {
        if ((MinX < NrOfCols) && (MinX >= 0) && (MaxX < NrOfCols) && (MaxX >= 0) &&
            (MinY < NrOfRows) && (MinY >= 0) && (MaxY < NrOfRows) && (MaxY >= 0))
        {
            Result->VPMinX = MinX;
            Result->VPMinY = MinY;
            Result->VPMaxX = MaxX;
            Result->VPMaxY = MaxY;
            Result->MinScreenX = Result->VPMinX * TileWidth;
            Result->MinScreenY = Result->VPMinY * TileHeight;
            Result->MaxScreenX = Result->VPMaxX * TileHeight;
            Result->MaxScreenY = Result->VPMaxY * TileWidth;
        }
        else
        {
            Result->VPMinX = 0;
            Result->VPMinY = 0;
            Result->VPMaxX = NrOfColsVisible-1;
            Result->VPMaxY = NrOfRowsVisible-1;
            Result->MinScreenX = 0;
            Result->MinScreenY = 0;
            Result->MaxScreenX = ORIG_WINDOW_WIDTH;
            Result->MaxScreenY = ORIG_WINDOW_HEIGHT;
        }
        if ((MinX2 < NrOfCols) && (MinX2 >= 0) && (MaxX2 + 1 < NrOfCols) && (MaxX2 >= 0) &&
            (MinY2 < NrOfRows) && (MinY2 >= 0) && (MaxY2 + 1 < NrOfRows) && (MaxY2 >= 0))
        {
            Result->VPLimitMinX = MinX2;
            Result->VPLimitMinY = MinY2;
            Result->VPLimitMaxX = MaxX2 + 1;
            Result->VPLimitMaxY = MaxY2 + 1;
        }
        else
        {
            Result->VPLimitMinX = 0;
            Result->VPLimitMinY = 0;
            Result->VPLimitMaxX = NrOfCols;
            Result->VPLimitMaxY = NrOfRows;
        }
        Result->Width = Result->VPMaxX - Result->VPMinX;
        Result->Height = Result->VPMaxY - Result->VPMinY;
    }
    return Result;
}

void CViewPort_SetVPLimit( CViewPort* ViewPort, int MinX, int MinY, int MaxX, int MaxY )
{
    if ((MinX < NrOfCols) && (MinX >= 0) && (MaxX + 1 < NrOfCols) && (MaxX + 1 >= 0) &&
        (MinY < NrOfRows) && (MinY >= 0) && (MaxY + 1 < NrOfRows) && (MaxY + 1 >= 0))
    {
        ViewPort->VPLimitMinX = MinX;
        ViewPort->VPLimitMinY = MinY;
        ViewPort->VPLimitMaxX = MaxX + 1;
        ViewPort->VPLimitMaxY = MaxY + 1;
    }
    else
    {
        ViewPort->VPLimitMinX = 0;
        ViewPort->VPLimitMinY = 0;
        ViewPort->VPLimitMaxX = NrOfCols;
        ViewPort->VPLimitMaxY = NrOfRows;
    }
    if (ViewPort->VPLimitMaxX - ViewPort->VPLimitMinX < ViewPort->Width)
    {
        if (ViewPort->VPLimitMaxX - ViewPort->Width >= 0)
            ViewPort->VPLimitMinX = ViewPort->VPLimitMaxX - ViewPort->Width;
        else
        {
            ViewPort->VPLimitMinX = 0;
            ViewPort->VPLimitMaxX = ViewPort->VPLimitMinX + ViewPort->Width;
        }
    }
    if (ViewPort->VPLimitMaxY - ViewPort->VPLimitMinY < ViewPort->Height)
    {
        if (ViewPort->VPLimitMaxY - ViewPort->Height >= 0)
            ViewPort->VPLimitMinY = ViewPort->VPLimitMaxY - ViewPort->Height;
        else
        {
            ViewPort->VPLimitMinY = 0;
            ViewPort->VPLimitMaxY = ViewPort->VPLimitMinY + ViewPort->Height;
        }
    }
}

void CViewPort_Move( CViewPort* ViewPort, int Xi, int Yi )
{
    if ((ViewPort->MinScreenX + Xi <= TileWidth*(ViewPort->VPLimitMaxX)) && (ViewPort->MinScreenX + Xi >= ViewPort->VPLimitMinX*TileWidth) &&
        (ViewPort->MaxScreenX + Xi <= TileWidth*(ViewPort->VPLimitMaxX)) && (ViewPort->MaxScreenX + Xi >= ViewPort->VPLimitMinX*TileWidth) &&
        (ViewPort->MinScreenY + Yi <= TileHeight*(ViewPort->VPLimitMaxY)) && (ViewPort->MinScreenY + Yi >= ViewPort->VPLimitMinY*TileHeight) &&
        (ViewPort->MaxScreenY + Yi <= TileHeight*(ViewPort->VPLimitMaxY)) && (ViewPort->MaxScreenY + Yi >= ViewPort->VPLimitMinY*TileHeight))
    {
        ViewPort->MinScreenX += Xi;
        ViewPort->MaxScreenX += Xi;
        ViewPort->MinScreenY += Yi;
        ViewPort->MaxScreenY += Yi;
        ViewPort->VPMinX = ViewPort->MinScreenX / TileWidth;
        ViewPort->VPMinY = ViewPort->MinScreenY / TileHeight;
        ViewPort->VPMaxX = ViewPort->MaxScreenX / TileHeight;
        ViewPort->VPMaxY = ViewPort->MaxScreenY / TileWidth;
    }
}

void CViewPort_SetViewPort( CViewPort* ViewPort, int MinX, int MinY, int MaxX, int MaxY )
{
    if ((MinX <= ViewPort->VPLimitMaxX) && (MinX >= ViewPort->VPLimitMinX) && (MaxX + 1 <= ViewPort->VPLimitMaxX) && (MaxX + 1 >= ViewPort->VPLimitMinX) &&
        (MinY <= ViewPort->VPLimitMaxY) && (MinY >= ViewPort->VPLimitMinY) && (MaxY + 1 <= ViewPort->VPLimitMaxY) && (MaxY + 1 >= ViewPort->VPLimitMinY))
    {
        ViewPort->VPMinX = MinX;
        ViewPort->VPMinY = MinY;
        ViewPort->VPMaxX = MaxX + 1;
        ViewPort->VPMaxY = MaxY + 1;
        ViewPort->MinScreenX = ViewPort->VPMinX * TileWidth;
        ViewPort->MinScreenY = ViewPort->VPMinY * TileHeight;
        ViewPort->MaxScreenX = ViewPort->VPMaxX * TileHeight;
        ViewPort->MaxScreenY = ViewPort->VPMaxY * TileWidth;
    }
    else
    {
        ViewPort->VPMinX = MinX;
        ViewPort->VPMinY = MinY;
        ViewPort->VPMaxX = MaxX + 1;
        ViewPort->VPMaxY = MaxY + 1;
        if (ViewPort->VPMinX < ViewPort->VPLimitMinX)
        {
            ViewPort->VPMinX = ViewPort->VPLimitMinX;
            ViewPort->VPMaxX = ViewPort->VPLimitMinX + NrOfColsVisible;
        }
        if (ViewPort->VPMaxX > ViewPort->VPLimitMaxX)
        {
            ViewPort->VPMinX = ViewPort->VPLimitMaxX - NrOfColsVisible;
            ViewPort->VPMaxX = ViewPort->VPLimitMaxX;
        }
        if (ViewPort->VPMinY < ViewPort->VPLimitMinY)
        {
            ViewPort->VPMaxY = ViewPort->VPLimitMinY + NrOfRowsVisible;
            ViewPort->VPMinY = ViewPort->VPLimitMinY;
        }
        if (ViewPort->VPMaxY > ViewPort->VPLimitMaxY)
        {
            ViewPort->VPMinY = ViewPort->VPLimitMaxY - NrOfRowsVisible;
            ViewPort->VPMaxY = ViewPort->VPLimitMaxY;
        }
        ViewPort->MinScreenX = ViewPort->VPMinX * TileWidth;
        ViewPort->MinScreenY = ViewPort->VPMinY * TileHeight;
        ViewPort->MaxScreenX = ViewPort->VPMaxX * TileHeight;
        ViewPort->MaxScreenY = ViewPort->VPMaxY * TileWidth;
    }
    ViewPort->Width = ViewPort->VPMaxX - ViewPort->VPMinX;
    ViewPort->Height = ViewPort->VPMaxY - ViewPort->VPMinY;
}

void CViewPort_Destroy( CViewPort* ViewPort )
{
    pd->system->realloc( ViewPort, 0 );
    ViewPort = NULL;
}
