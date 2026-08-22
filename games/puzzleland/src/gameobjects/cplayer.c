/* *****************************************************************************
*  games/puzzleland/src/gameobjects/cplayer.c                                 *
*  --------------------------------------------------------------------------- *
*  Port of the original cplayer.c - `CPlayer_Draw` was substantially          *
*  rewritten (same real shim limitation as cfairy.c - `DrawBitmapSrcRec`      *
*  cropping a frame out of `ryf-player.png`'s 437x28 19-frame strip doesn't   *
*  actually clip on this shim's `drawBitmap` for a ROM-texture bitmap - see   *
*  cfairy.c's own header comment for the full explanation). `ryf-player` is   *
*  registered as a real 19-frame `LCDBitmapTable`; `CPlayer_Draw` now calls   *
*  `getTableBitmap`+`drawBitmap` per frame, same fix, same asset shape (a     *
*  single-row horizontal strip) as the fairy.                                *
*                                                                              *
*  Other dialect changes: `const int[6] AnimLeft = {...}` -> `int[6]          *
*  AnimLeft` (dropped `const` - nothing here needs it, and this dialect       *
*  rejects assigning a const-qualified value into a non-const target          *
*  elsewhere in this codebase, so plain non-const globals are simplest).     *
***************************************************************************** */

//Player anims
int[6] AnimLeft = {12,11,10,9,8,7};
int[6] AnimRight = {1,2,3,4,5,6};
int[4] AnimEnterBuilding = {15,16,17,18};

CPlayer* CPlayer_Create(int Xin, int Yin, int MinXin, int MaxXin)
{
    CPlayer* Result = pd->system->realloc(NULL, sizeof(CPlayer));
    Result->Image = loadBitmapTableAtPath("graphics/ryf-player");
    Result->Shadow = loadImageAtPath("graphics/ryf-shadow");
    Result->Y = Yin;
    Result->X = Xin;
    Result->Width = 23;
    Result->Height = 28;
    Result->AnimCounter = 0;
    Result->Delay = 0;
    Result->AnimPhase = 0;
    Result->MaxX = MaxXin;
    Result->MinX = MinXin;
    Result->State = Waiting;
    return Result;
}

void CPlayer_Draw(CPlayer* Player)
{
    pd->graphics->drawBitmap(Player->Shadow, Player->X + 1, Player->Y + 26, kBitmapUnflipped);
    LCDBitmap* frame = pd->graphics->getTableBitmap(Player->Image, Player->AnimPhase);
    if (frame)
        pd->graphics->drawBitmap(frame, Player->X, Player->Y, kBitmapUnflipped);
}

int CPlayer_GetX(CPlayer* Player)
{
    return Player->X;
}

int CPlayer_GetY(CPlayer* Player)
{
    return Player->Y;
}

int CPlayer_GetWidth(CPlayer* Player)
{
    return Player->Width;
}

void CPlayer_Destroy(CPlayer* Player)
{
    pd->graphics->freeBitmap(Player->Shadow);
    pd->graphics->freeBitmapTable(Player->Image);
    pd->system->realloc(Player, 0);
}

void CPlayer_Move(CPlayer* Player)
{
    if ((Player->State == Walking) || (Player->State == Waiting))
    {
        if (currButtons & kButtonLeft)
        {
            if (Player->X - 2 >= Player->MinX)
            {
                Player->X = Player->X - 2;
                Player->AnimPhase = AnimLeft[Player->AnimCounter];
                Player->State = Walking;
            }
            else
                Player->State = Waiting;
        }
        else
            if (currButtons & kButtonRight)
            {
                if (Player->X + 2 <= Player->MaxX)
                {
                    Player->X = Player->X + 2;
                    Player->AnimPhase = AnimRight[Player->AnimCounter];
                    Player->State = Walking;
                }
                else
                    Player->State = Waiting;
            }
            else
                Player->State = Waiting;
    }
    if (Player->State == Walking)
    {
        if (Player->Delay > 0)
            Player->Delay--;
        if (Player->Delay <= 0)
        {
            Player->AnimCounter++;
            Player->Delay = 3;
        }
        if (Player->AnimCounter > 5)
            Player->AnimCounter = 0;
    }
    if (Player->State == EnterBuilding)
    {
        Player->Delay--;
        if (Player->Delay <= 0)
        {
            Player->AnimCounter++;
            Player->Y = Player->Y - 1;
            Player->Delay = 3;
        }
        if (Player->AnimCounter > 3)
        {
            Player->AnimCounter = 0;
            if (Player->Y <= 160)
                Player->State = EnteredBuilding;
        }
        Player->AnimPhase = AnimEnterBuilding[Player->AnimCounter];
    }
    if (Player->State == Waiting)
    {
        if ((Player->AnimPhase != 0) && (Player->AnimPhase != 13))
        {
            if (Player->AnimPhase == 14)
            {
                Player->AnimPhase = 0;
            }
            else
            {
                if (Player->AnimPhase < 7)
                    Player->AnimPhase = 0;
                else
                    Player->AnimPhase = 13;
            }
        }
    }
    if (Player->State == LookingUp)
        Player->AnimPhase = 14;
}
