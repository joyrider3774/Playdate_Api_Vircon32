/* *****************************************************************************
*  games/rubido/src/cboardparts.c                                             *
*  --------------------------------------------------------------------------- *
*  Port of the original cboardparts.c - `const int` -> `int` only.            *
***************************************************************************** */

//constructor of boardparts, we start with 0 items
CBoardParts* CBoardParts_Create( void )
{
    CBoardParts* Result = pd->system->realloc(NULL, sizeof(CBoardParts));
    Result->ItemCount = 0;
    return Result;
}

void CBoardParts_Destroy( CBoardParts* BoardParts )
{
    CBoardParts_RemoveAll(BoardParts);
    pd->system->realloc(BoardParts, 0);
    BoardParts = NULL;
}

// returns a boardpart if it's found with the same coordinate otherwise return null
CPeg* CBoardParts_GetPart( CBoardParts* BoardParts, int PlayFieldXin, int PlayFieldYin )
{
    int Teller;
    for (Teller=0;Teller < BoardParts->ItemCount;Teller++)
        if((CPeg_GetPlayFieldX(BoardParts->Items[Teller]) == PlayFieldXin) && (CPeg_GetPlayFieldY(BoardParts->Items[Teller]) == PlayFieldYin))
            return BoardParts->Items[Teller];
    return NULL;
}

// Remove all board parts
void CBoardParts_RemoveAll( CBoardParts* BoardParts )
{
    int Teller;
    for (Teller=0;Teller<BoardParts->ItemCount;Teller++)
    {
        pd->system->realloc(BoardParts->Items[Teller], 0);
        BoardParts->Items[Teller] = NULL;
    }
    BoardParts->ItemCount=0;
}

// Add a partboart, and set the boardparts parentlist to this (class/instance)
void CBoardParts_Add( CBoardParts* BoardParts, CPeg* BoardPart )
{
    if( BoardParts->ItemCount < NrOfCols * NrOfRows * 3)
    {
        BoardPart->ParentList = BoardParts;
        BoardParts->Items[BoardParts->ItemCount] = BoardPart;
        BoardParts->ItemCount++;
    }
}

// draw all boarparts
void CBoardParts_Draw( CBoardParts* BoardParts )
{
    int Teller;
    for (Teller=0;Teller<BoardParts->ItemCount;Teller++)
        CPeg_Draw(BoardParts->Items[Teller]);
}
