/* *****************************************************************************
*  games/blips/src/CWorldPart.c                                               *
*  --------------------------------------------------------------------------- *
*  Port of the original CWorldPart.c. `Result->ParentList = 0;` -> `= NULL;`   *
*  (a bare integer `0` can't be assigned to a pointer on this dialect -        *
*  "cannot assign int to const-qualified struct X*", confirmed since the       *
*  sokoban port - `NULL` is required instead).                                *
*                                                                              *
*  **Real shim-limitation fix**: `CWorldPart_Draw()` originally called          *
*  `DrawBitmapSrcRec()` (Pd_helperfuncs.c) to crop one `TileWidth`-wide frame   *
*  out of a wider sprite-strip image (`AnimPhase * TileWidth` as the crop       *
*  x-offset) via a runtime `pushContext`+`setClipRect`+`setDrawOffset` trick.   *
*  This shim's `drawBitmap`, for a ROM-texture bitmap, only uses the clip      *
*  rect as a bounding-box accept/reject test before issuing ONE UNCLIPPED GPU   *
*  blit of the bitmap's full extent - so every animated part would draw its     *
*  ENTIRE sprite strip, not just the one selected frame (the same class of      *
*  bug already found and fixed in games/rubido's `peg.png` and                  *
*  games/sokoban's `player.png`/`box.png`). Fixed the same way: `player.png`/   *
*  `player2.png`/`box.png`/`wall.png`/`explosion.png` are registered as real    *
*  `LCDBitmapTable`s (see vircon_assets.c) instead of plain bitmaps -           *
*  `CWorldPart` now carries a second `ImageTable` field, used only for those    *
*  five animated types (`getTableBitmap`+`drawBitmap`); every other type        *
*  (Floor/Bomb/Diamond/Empty, all genuinely single-frame) keeps the plain       *
*  `Image`+`drawBitmap` path unchanged, since a single-frame image never        *
*  needed cropping in the first place.                                        *
***************************************************************************** */

CWorldPart* CWorldPart_Create( int PlayFieldXin, int PlayFieldYin, int TypeId )
{
    CWorldPart* Result = (CWorldPart*) pd->system->realloc( NULL, sizeof(CWorldPart) );
    if (Result)
    {
        Result->PlayFieldX = PlayFieldXin;
        Result->PlayFieldY = PlayFieldYin;
        Result->Xi = 0;
        Result->Yi = 0;
        Result->X = PlayFieldXin * TileWidth;
        Result->Y = PlayFieldYin * TileHeight;
        Result->Type = TypeId;
        Result->MoveDelay = 0;
        Result->MoveDelayCounter = 0;
        Result->IsMoving = false;
        Result->MoveSpeed = 0;
        Result->Image = NULL;
        Result->ImageTable = NULL;
        Result->ParentList = NULL;
        Result->AnimPhase = 0;
        Result->Selected = false;
        Result->FirstArriveEventFired = false;
        Result->Z = 0;
        Result->Group = 0;
        Result->PNeedToKill = false;
        Result->BHide = false;
        Result->AnimBase = 0;
        Result->IsDeath = false;
        switch (TypeId)
        {
            case IDPlayer:
                Result->ImageTable = IMGPlayerTable;
                Result->AnimBase = 4;
                Result->AnimPhase = 4;
                Result->AnimPhases = 4;
                Result->AnimCounter = 0;
                Result->AnimDelay = 3;
                Result->MoveDelay = 0;
                Result->MoveSpeed = 4;
                Result->AnimDelayCounter = 0;
                Result->Z = ZPlayer;
                break;
            case IDPlayer2:
                Result->ImageTable = IMGPlayer2Table;
                Result->AnimBase = 4;
                Result->AnimPhase = 4;
                Result->AnimPhases = 4;
                Result->AnimCounter = 0;
                Result->AnimDelay = 3;
                Result->MoveDelay = 0;
                Result->MoveSpeed = 4;
                Result->AnimDelayCounter = 0;
                Result->Z = ZPlayer;
                break;
            case IDBox:
                Result->ImageTable = IMGBoxTable;
                Result->AnimPhase = 0;
                Result->MoveDelay = 0;
                Result->MoveSpeed = 4;
                Result->AnimPhases = 1;
                Result->Z = ZBox;
                break;
            case IDBox1:
                Result->ImageTable = IMGBoxTable;
                Result->AnimPhase = 2;
                Result->MoveDelay = 0;
                Result->MoveSpeed = 4;
                Result->AnimPhases = 1;
                Result->Z = ZBox;
                break;
            case IDBox2:
                Result->ImageTable = IMGBoxTable;
                Result->AnimPhase = 3;
                Result->AnimPhases = 1;
                Result->MoveDelay = 0;
                Result->MoveSpeed = 4;
                Result->Z = ZBox;
                break;
            case IDBoxWall:
                Result->ImageTable = IMGBoxTable;
                Result->AnimPhase = 1;
                Result->AnimPhases = 1;
                Result->MoveDelay = 0;
                Result->MoveSpeed = 4;
                Result->Z = ZBox;
                break;
            case IDBoxBomb:
                Result->ImageTable = IMGBoxTable;
                Result->AnimPhase = 4;
                Result->AnimPhases = 1;
                Result->MoveDelay = 0;
                Result->MoveSpeed = 4;
                Result->Z = ZBox;
                break;
            case IDDiamond:
                Result->Image = IMGDiamond;
                Result->Z = ZDiamond;
                break;
            case IDBomb:
                Result->Image = IMGBomb;
                Result->Z = ZBomb;
                break;
            case IDFloor:
                Result->Image = IMGFloor;
                Result->Z = ZFloor;
                break;
            case IDWall:
                Result->ImageTable = IMGWallTable;
                Result->Z = ZWall;
                Result->AnimPhase = 0;
                break;
            case IDWallBreakable:
                Result->ImageTable = IMGWallTable;
                Result->Z = ZWall;
                Result->AnimPhase = 1;
                break;
            case IDEmpty:
                Result->Image = IMGEmpty;
                break;
            case IDExplosion:
                playGameExplodeSound();

                Result->ImageTable = IMGExplosionTable;
                Result->Z = ZExplosion;
                Result->AnimPhase = 0;
                Result->AnimPhases = 8;
                Result->AnimCounter = 1;
                Result->AnimDelay = 1;
                Result->MoveDelay = 0;
                Result->MoveSpeed = 4;
                Result->AnimDelayCounter = 0;
                break;
        }
    }
    return Result;
}


void CWorldPart_Hide( CWorldPart* WorldPart )
{
    WorldPart->BHide = true;
}


void CWorldPart_Kill( CWorldPart* WorldPart )
{
    WorldPart->PNeedToKill = true;
}

bool CWorldPart_NeedToKill( CWorldPart* WorldPart )
{
    return WorldPart->PNeedToKill;
}


int CWorldPart_GetGroup( CWorldPart* WorldPart )
{
    return WorldPart->Group;
}

int CWorldPart_GetType( CWorldPart* WorldPart )
{
    return WorldPart->Type;
}

int CWorldPart_GetX( CWorldPart* WorldPart )
{
    return WorldPart->X;
}

int CWorldPart_GetY( CWorldPart* WorldPart )
{
    return WorldPart->Y;
}

int CWorldPart_GetPlayFieldX( CWorldPart* WorldPart )
{
    return WorldPart->PlayFieldX;
}

int CWorldPart_GetPlayFieldY( CWorldPart* WorldPart )
{
    return WorldPart->PlayFieldY;
}

int CWorldPart_GetZ( CWorldPart* WorldPart )
{
    return WorldPart->Z;
}

int CWorldPart_GetAnimPhase( CWorldPart* WorldPart )
{
    return WorldPart->AnimPhase;
}

void CWorldPart_SetAnimPhase( CWorldPart* WorldPart, int AnimPhaseIn )
{
    WorldPart->AnimPhase = AnimPhaseIn;
}

void CWorldPart_Event_ArrivedOnNewSpot( CWorldPart* WorldPart )
{
    int Teller = 0;
    if (WorldPart->Type == IDPlayer || WorldPart->Type == IDPlayer2)
    {
        if (WorldPart->ParentList)
        {
            for (Teller = 0; Teller < WorldPart->ParentList->ItemCount; Teller++)
            {
                if (WorldPart->ParentList->Items[Teller]->PNeedToKill || WorldPart->ParentList->Items[Teller]->BHide)
                    continue;

                if ((WorldPart->ParentList->Items[Teller]->PlayFieldX == WorldPart->PlayFieldX) && (WorldPart->ParentList->Items[Teller]->PlayFieldY == WorldPart->PlayFieldY))
                {
                    if (WorldPart->ParentList->Items[Teller]->Type == IDBomb)
                    {
                        CWorldPart_Kill( WorldPart->ParentList->Items[Teller] );
                        WorldPart->IsDeath = true;
                        CWorldPart_Hide( WorldPart );
                        CWorldParts_Add( WorldPart->ParentList, CWorldPart_Create( WorldPart->PlayFieldX, WorldPart->PlayFieldY, IDExplosion ) );
                        break;
                    }

                    if (WorldPart->ParentList->Items[Teller]->Type == IDDiamond)
                    {
                        CWorldPart_Kill( WorldPart->ParentList->Items[Teller] );
                        playGameCollectSound();
                    }
                }
            }
        }
    }

    if (WorldPart->Type == IDBox || WorldPart->Type == IDBox1 || WorldPart->Type == IDBox2 || WorldPart->Type == IDBoxBomb || WorldPart->Type == IDBoxWall)
    {
        if (WorldPart->Type == IDBox)
            WorldPart->AnimPhase = 0;
        else if (WorldPart->Type == IDBox1)
            WorldPart->AnimPhase = 2;
        else if (WorldPart->Type == IDBox2)
            WorldPart->AnimPhase = 3;
        else if (WorldPart->Type == IDBoxWall)
            WorldPart->AnimPhase = 1;
        else if (WorldPart->Type == IDBoxBomb)
            WorldPart->AnimPhase = 4;

        if (WorldPart->ParentList)
        {
            for (Teller = 0; Teller < WorldPart->ParentList->ItemCount; Teller++)
            {
                if (WorldPart->ParentList->Items[Teller]->PNeedToKill || WorldPart->ParentList->Items[Teller]->BHide)
                    continue;

                if ((WorldPart->ParentList->Items[Teller]->PlayFieldX == WorldPart->PlayFieldX) && (WorldPart->ParentList->Items[Teller]->PlayFieldY == WorldPart->PlayFieldY) &&
                    (WorldPart->ParentList->Items[Teller]->Type == IDBomb))
                {
                    CWorldPart_Kill( WorldPart->ParentList->Items[Teller] );
                    CWorldPart_Kill( WorldPart );
                    CWorldParts_Add( WorldPart->ParentList, CWorldPart_Create( WorldPart->PlayFieldX, WorldPart->PlayFieldY, IDExplosion ) );
                    break;
                }

                if ((WorldPart->ParentList->Items[Teller]->PlayFieldX == WorldPart->PlayFieldX) && (WorldPart->ParentList->Items[Teller]->PlayFieldY == WorldPart->PlayFieldY) &&
                    (WorldPart->ParentList->Items[Teller]->Type == IDBoxWall) && (WorldPart->Type == IDBoxWall) &&
                    (WorldPart->ParentList->Items[Teller] != WorldPart))
                {
                    CWorldPart_Kill( WorldPart->ParentList->Items[Teller] );
                    CWorldPart_Kill( WorldPart );
                    CWorldParts_Add( WorldPart->ParentList, CWorldPart_Create( WorldPart->PlayFieldX, WorldPart->PlayFieldY, IDExplosion ) );
                    CWorldParts_Add( WorldPart->ParentList, CWorldPart_Create( WorldPart->PlayFieldX, WorldPart->PlayFieldY, IDWall ) );
                    break;
                }

                if ((WorldPart->ParentList->Items[Teller]->PlayFieldX == WorldPart->PlayFieldX) && (WorldPart->ParentList->Items[Teller]->PlayFieldY == WorldPart->PlayFieldY) &&
                    (WorldPart->ParentList->Items[Teller]->Type != IDWall) && (WorldPart->ParentList->Items[Teller]->Type != IDDiamond) &&
                    (WorldPart->ParentList->Items[Teller]->Type != IDFloor) &&
                    (WorldPart->Type == IDBoxBomb) && (WorldPart != WorldPart->ParentList->Items[Teller]))
                {
                    if ((WorldPart->ParentList->Items[Teller]->Type == IDPlayer) || (WorldPart->ParentList->Items[Teller]->Type == IDPlayer2))
                    {
                        WorldPart->ParentList->Items[Teller]->IsDeath = true;
                        CWorldPart_Hide( WorldPart->ParentList->Items[Teller] );
                    }
                    else
                        CWorldPart_Kill( WorldPart->ParentList->Items[Teller] );
                    CWorldPart_Kill( WorldPart );
                    CWorldParts_Add( WorldPart->ParentList, CWorldPart_Create( WorldPart->PlayFieldX, WorldPart->PlayFieldY, IDExplosion ) );
                    break;
                }

                if ((WorldPart->ParentList->Items[Teller]->PlayFieldX == WorldPart->PlayFieldX) && (WorldPart->ParentList->Items[Teller]->PlayFieldY == WorldPart->PlayFieldY) &&
                    (WorldPart->ParentList->Items[Teller]->Type == IDBoxBomb) && (WorldPart != WorldPart->ParentList->Items[Teller]))
                {
                    CWorldPart_Kill( WorldPart->ParentList->Items[Teller] );
                    CWorldPart_Kill( WorldPart );
                    CWorldParts_Add( WorldPart->ParentList, CWorldPart_Create( WorldPart->PlayFieldX, WorldPart->PlayFieldY, IDExplosion ) );
                    break;
                }
            }
        }
    }
}

void CWorldPart_Event_BeforeDraw( CWorldPart* WorldPart )
{
    switch (WorldPart->Type)
    {
        case IDPlayer2:
        case IDPlayer:
        {
            if (WorldPart->IsMoving)
            {
                WorldPart->AnimPhase = WorldPart->AnimBase + WorldPart->AnimCounter;
                WorldPart->AnimDelayCounter++;
                if (WorldPart->AnimDelayCounter == WorldPart->AnimDelay)
                {
                    WorldPart->AnimDelayCounter = 0;
                    WorldPart->AnimCounter++;
                    if (WorldPart->AnimCounter == WorldPart->AnimPhases)
                        WorldPart->AnimCounter = 0;
                }
            }
            break;
        }

        case IDExplosion:
        {
            WorldPart->AnimDelayCounter++;
            if (WorldPart->AnimDelayCounter == WorldPart->AnimDelay)
            {
                WorldPart->AnimDelayCounter = 0;
                WorldPart->AnimPhase++;
                if (WorldPart->AnimPhase == WorldPart->AnimPhases)
                    CWorldPart_Kill( WorldPart );
            }
            break;
        }

        default:
            break;
    }
}

void CWorldPart_Event_LeaveCurrentSpot( CWorldPart* WorldPart )
{

}

void CWorldPart_Event_Moving( CWorldPart* WorldPart, int ScreenPosX, int ScreenPosY, int ScreenXi, int ScreenYi )
{
    if (WorldPart->Type == IDPlayer || WorldPart->Type == IDPlayer2)
    {
        if ((ScreenPosX > (WorldPart->ParentList->ViewPort->MaxScreenX) - ORIG_WINDOW_WIDTH/2) && (WorldPart->Xi > 0))
            CViewPort_Move( WorldPart->ParentList->ViewPort, WorldPart->Xi, WorldPart->Yi );
        if ((ScreenPosX < (WorldPart->ParentList->ViewPort->MaxScreenX) - ORIG_WINDOW_WIDTH/2) && (WorldPart->Xi < 0))
            CViewPort_Move( WorldPart->ParentList->ViewPort, WorldPart->Xi, WorldPart->Yi );
        if ((ScreenPosY > (WorldPart->ParentList->ViewPort->MaxScreenY) - ORIG_WINDOW_HEIGHT/2) && (WorldPart->Yi > 0))
            CViewPort_Move( WorldPart->ParentList->ViewPort, WorldPart->Xi, WorldPart->Yi );
        if ((ScreenPosY < (WorldPart->ParentList->ViewPort->MaxScreenY) - ORIG_WINDOW_HEIGHT/2) && (WorldPart->Yi < 0))
            CViewPort_Move( WorldPart->ParentList->ViewPort, WorldPart->Xi, WorldPart->Yi );
    }
}

void CWorldPart_SetPosition( CWorldPart* WorldPart, int PlayFieldXin, int PlayFieldYin )
{
    if ((PlayFieldXin >= 0) && (PlayFieldXin < NrOfCols) && (PlayFieldYin >= 0) && (PlayFieldYin < NrOfRows))
    {
        WorldPart->PlayFieldX = PlayFieldXin;
        WorldPart->PlayFieldY = PlayFieldYin;
        WorldPart->X = PlayFieldXin * TileWidth;
        WorldPart->Y = PlayFieldYin * TileHeight;
    }
}

void CWorldPart_MoveTo( CWorldPart* WorldPart, int PlayFieldXin, int PlayFieldYin, bool BackWards )
{
    int Teller;
    if (WorldPart->Type == IDPlayer)
    {
        if (!WorldPart->IsMoving && !WorldPart->BHide && !WorldPart->PNeedToKill)
        {
            if (CWorldPart_CanMoveTo( WorldPart, PlayFieldXin, PlayFieldYin ) || BackWards)
            {
                WorldPart->PlayFieldX = PlayFieldXin;
                WorldPart->PlayFieldY = PlayFieldYin;
                if (WorldPart->X < WorldPart->PlayFieldX*TileWidth)
                {
                    WorldPart->Xi = WorldPart->MoveSpeed;
                    if (WorldPart->ParentList)
                    {
                        for (Teller = 0; Teller < WorldPart->ParentList->ItemCount; Teller++)
                        {
                            if (WorldPart->ParentList->Items[Teller]->PNeedToKill || WorldPart->ParentList->Items[Teller]->BHide)
                                continue;

                            if ((WorldPart->ParentList->Items[Teller]->Type == IDBox || WorldPart->ParentList->Items[Teller]->Type == IDBox1 ||
                                WorldPart->ParentList->Items[Teller]->Type == IDBoxWall || WorldPart->ParentList->Items[Teller]->Type == IDBoxBomb) &&
                                ((WorldPart->ParentList->Items[Teller]->PlayFieldX == WorldPart->PlayFieldX) && (WorldPart->ParentList->Items[Teller]->PlayFieldY == WorldPart->PlayFieldY)))
                            {
                                CWorldPart_MoveTo( WorldPart->ParentList->Items[Teller], WorldPart->PlayFieldX+1, WorldPart->PlayFieldY, false );
                                break;
                            }
                        }
                    }
                    WorldPart->AnimBase = 4;
                }
                if (WorldPart->X > WorldPart->PlayFieldX*TileWidth)
                {
                    WorldPart->Xi = -WorldPart->MoveSpeed;
                    if (WorldPart->ParentList)
                    {
                        for (Teller = 0; Teller < WorldPart->ParentList->ItemCount; Teller++)
                        {
                            if (WorldPart->ParentList->Items[Teller]->PNeedToKill || WorldPart->ParentList->Items[Teller]->BHide)
                                continue;

                            if ((WorldPart->ParentList->Items[Teller]->Type == IDBox || WorldPart->ParentList->Items[Teller]->Type == IDBox1 ||
                                WorldPart->ParentList->Items[Teller]->Type == IDBoxWall || WorldPart->ParentList->Items[Teller]->Type == IDBoxBomb) &&
                               ((WorldPart->PlayFieldX == WorldPart->ParentList->Items[Teller]->PlayFieldX)  &&
                                (WorldPart->ParentList->Items[Teller]->PlayFieldY == WorldPart->PlayFieldY)))
                            {
                                CWorldPart_MoveTo( WorldPart->ParentList->Items[Teller], WorldPart->PlayFieldX-1, WorldPart->PlayFieldY, false );
                                break;
                            }
                        }
                    }
                    WorldPart->AnimBase = 0;
                }
                if (WorldPart->Y > WorldPart->PlayFieldY*TileHeight)
                {
                    WorldPart->Yi = -WorldPart->MoveSpeed;
                    if (WorldPart->ParentList)
                    {
                        for (Teller = 0; Teller < WorldPart->ParentList->ItemCount; Teller++)
                        {
                            if (WorldPart->ParentList->Items[Teller]->PNeedToKill || WorldPart->ParentList->Items[Teller]->BHide)
                                continue;

                            if ((WorldPart->ParentList->Items[Teller]->Type == IDBox || WorldPart->ParentList->Items[Teller]->Type == IDBox1 ||
                                WorldPart->ParentList->Items[Teller]->Type == IDBoxWall || WorldPart->ParentList->Items[Teller]->Type == IDBoxBomb) &&
                               ((WorldPart->PlayFieldY == WorldPart->ParentList->Items[Teller]->PlayFieldY)  &&
                                (WorldPart->ParentList->Items[Teller]->PlayFieldX == WorldPart->PlayFieldX)))
                            {
                                CWorldPart_MoveTo( WorldPart->ParentList->Items[Teller], WorldPart->PlayFieldX, WorldPart->PlayFieldY-1, false );
                                break;
                            }
                        }
                    }
                    WorldPart->AnimBase = 8;
                }
                if (WorldPart->Y < WorldPart->PlayFieldY*TileHeight)
                {
                    WorldPart->Yi = WorldPart->MoveSpeed;
                    if (WorldPart->ParentList)
                    {
                        for (Teller = 0; Teller < WorldPart->ParentList->ItemCount; Teller++)
                        {
                            if (WorldPart->ParentList->Items[Teller]->PNeedToKill || WorldPart->ParentList->Items[Teller]->BHide)
                                continue;

                            if ((WorldPart->ParentList->Items[Teller]->Type == IDBox || WorldPart->ParentList->Items[Teller]->Type == IDBox1 ||
                                WorldPart->ParentList->Items[Teller]->Type == IDBoxWall || WorldPart->ParentList->Items[Teller]->Type == IDBoxBomb) &&
                               ((WorldPart->ParentList->Items[Teller]->PlayFieldY == WorldPart->PlayFieldY)  &&
                                (WorldPart->ParentList->Items[Teller]->PlayFieldX == WorldPart->PlayFieldX )))
                            {
                                CWorldPart_MoveTo( WorldPart->ParentList->Items[Teller], WorldPart->PlayFieldX, WorldPart->PlayFieldY+1, false );
                                break;
                            }
                        }
                    }
                    WorldPart->AnimBase = 12;
                }
                playGameMoveSound();
                WorldPart->IsMoving = true;
            }
            else
            {
                if (PlayFieldXin > WorldPart->PlayFieldX)
                    WorldPart->AnimBase = 4;
                if (PlayFieldXin < WorldPart->PlayFieldX)
                    WorldPart->AnimBase = 0;
                if (PlayFieldYin > WorldPart->PlayFieldY)
                    WorldPart->AnimBase = 12;
                if (PlayFieldYin < WorldPart->PlayFieldY)
                    WorldPart->AnimBase = 8;
                WorldPart->AnimPhase = WorldPart->AnimBase + WorldPart->AnimCounter;
                WorldPart->AnimDelayCounter++;
                if (WorldPart->AnimDelayCounter == WorldPart->AnimDelay)
                {
                    WorldPart->AnimDelayCounter = 0;
                    WorldPart->AnimCounter++;
                    if (WorldPart->AnimCounter == WorldPart->AnimPhases)
                        WorldPart->AnimCounter = 0;
                }
            }
        }
    }
    else if (WorldPart->Type == IDPlayer2)
    {
        if (!WorldPart->IsMoving && !WorldPart->PNeedToKill && !WorldPart->BHide)
        {
            if (CWorldPart_CanMoveTo( WorldPart, PlayFieldXin, PlayFieldYin ) || BackWards)
            {
                WorldPart->PlayFieldX = PlayFieldXin;
                WorldPart->PlayFieldY = PlayFieldYin;
                if (WorldPart->X < WorldPart->PlayFieldX * TileWidth)
                {
                    WorldPart->Xi = WorldPart->MoveSpeed;
                    if (WorldPart->ParentList)
                    {
                        for (Teller = 0; Teller < WorldPart->ParentList->ItemCount; Teller++)
                        {
                            if (WorldPart->ParentList->Items[Teller]->PNeedToKill || WorldPart->ParentList->Items[Teller]->BHide)
                                continue;

                            if ((WorldPart->ParentList->Items[Teller]->Type == IDBox || WorldPart->ParentList->Items[Teller]->Type == IDBox2 ||
                                WorldPart->ParentList->Items[Teller]->Type == IDBoxWall || WorldPart->ParentList->Items[Teller]->Type == IDBoxBomb) &&
                                ((WorldPart->ParentList->Items[Teller]->PlayFieldX == WorldPart->PlayFieldX) && (WorldPart->ParentList->Items[Teller]->PlayFieldY == WorldPart->PlayFieldY)))
                            {
                                CWorldPart_MoveTo( WorldPart->ParentList->Items[Teller], WorldPart->PlayFieldX + 1, WorldPart->PlayFieldY, false );
                                break;
                            }
                        }
                    }
                    WorldPart->AnimBase = 4;
                }
                if (WorldPart->X > WorldPart->PlayFieldX * TileWidth)
                {
                    WorldPart->Xi = -WorldPart->MoveSpeed;
                    if (WorldPart->ParentList)
                    {
                        for (Teller = 0; Teller < WorldPart->ParentList->ItemCount; Teller++)
                        {
                            if (WorldPart->ParentList->Items[Teller]->PNeedToKill || WorldPart->ParentList->Items[Teller]->BHide)
                                continue;

                            if ((WorldPart->ParentList->Items[Teller]->Type == IDBox || WorldPart->ParentList->Items[Teller]->Type == IDBox2 ||
                                WorldPart->ParentList->Items[Teller]->Type == IDBoxWall || WorldPart->ParentList->Items[Teller]->Type == IDBoxBomb) &&
                                ((WorldPart->PlayFieldX == WorldPart->ParentList->Items[Teller]->PlayFieldX) &&
                                    (WorldPart->ParentList->Items[Teller]->PlayFieldY == WorldPart->PlayFieldY)))
                            {
                                CWorldPart_MoveTo( WorldPart->ParentList->Items[Teller], WorldPart->PlayFieldX - 1, WorldPart->PlayFieldY, false );
                                break;
                            }
                        }
                    }
                    WorldPart->AnimBase = 0;
                }
                if (WorldPart->Y > WorldPart->PlayFieldY * TileHeight)
                {
                    WorldPart->Yi = -WorldPart->MoveSpeed;
                    if (WorldPart->ParentList)
                    {
                        for (Teller = 0; Teller < WorldPart->ParentList->ItemCount; Teller++)
                        {
                            if (WorldPart->ParentList->Items[Teller]->PNeedToKill || WorldPart->ParentList->Items[Teller]->BHide)
                                continue;

                            if ((WorldPart->ParentList->Items[Teller]->Type == IDBox || WorldPart->ParentList->Items[Teller]->Type == IDBox2 ||
                                WorldPart->ParentList->Items[Teller]->Type == IDBoxWall || WorldPart->ParentList->Items[Teller]->Type == IDBoxBomb) &&
                                ((WorldPart->PlayFieldY == WorldPart->ParentList->Items[Teller]->PlayFieldY) &&
                                    (WorldPart->ParentList->Items[Teller]->PlayFieldX == WorldPart->PlayFieldX)))
                            {
                                CWorldPart_MoveTo( WorldPart->ParentList->Items[Teller], WorldPart->PlayFieldX, WorldPart->PlayFieldY - 1, false );
                                break;
                            }
                        }
                    }
                    WorldPart->AnimBase = 8;
                }
                if (WorldPart->Y < WorldPart->PlayFieldY * TileHeight)
                {
                    WorldPart->Yi = WorldPart->MoveSpeed;
                    if (WorldPart->ParentList)
                    {
                        for (Teller = 0; Teller < WorldPart->ParentList->ItemCount; Teller++)
                        {
                            if (WorldPart->ParentList->Items[Teller]->PNeedToKill || WorldPart->ParentList->Items[Teller]->BHide)
                                continue;

                            if ((WorldPart->ParentList->Items[Teller]->Type == IDBox || WorldPart->ParentList->Items[Teller]->Type == IDBox2 ||
                                WorldPart->ParentList->Items[Teller]->Type == IDBoxWall || WorldPart->ParentList->Items[Teller]->Type == IDBoxBomb) &&
                                ((WorldPart->ParentList->Items[Teller]->PlayFieldY == WorldPart->PlayFieldY) &&
                                    (WorldPart->ParentList->Items[Teller]->PlayFieldX == WorldPart->PlayFieldX)))
                            {
                                CWorldPart_MoveTo( WorldPart->ParentList->Items[Teller], WorldPart->PlayFieldX, WorldPart->PlayFieldY + 1, false );
                                break;
                            }
                        }
                    }
                    WorldPart->AnimBase = 12;
                }
                playGameMoveSound();
                WorldPart->IsMoving = true;
            }
            else
            {
                if (PlayFieldXin > WorldPart->PlayFieldX)
                    WorldPart->AnimBase = 4;
                if (PlayFieldXin < WorldPart->PlayFieldX)
                    WorldPart->AnimBase = 0;
                if (PlayFieldYin > WorldPart->PlayFieldY)
                    WorldPart->AnimBase = 12;
                if (PlayFieldYin < WorldPart->PlayFieldY)
                    WorldPart->AnimBase = 8;
                WorldPart->AnimPhase = WorldPart->AnimBase + WorldPart->AnimCounter;
                WorldPart->AnimDelayCounter++;
                if (WorldPart->AnimDelayCounter == WorldPart->AnimDelay)
                {
                    WorldPart->AnimDelayCounter = 0;
                    WorldPart->AnimCounter++;
                    if (WorldPart->AnimCounter == WorldPart->AnimPhases)
                        WorldPart->AnimCounter = 0;
                }
            }
        }
    }
    else
    {
        if (!WorldPart->IsMoving)
        {
            if ((PlayFieldXin != WorldPart->PlayFieldX) || (PlayFieldYin != WorldPart->PlayFieldY))
                if (CWorldPart_CanMoveTo( WorldPart, PlayFieldXin, PlayFieldYin ) || BackWards)
                {
                    WorldPart->PlayFieldX = PlayFieldXin;
                    WorldPart->PlayFieldY = PlayFieldYin;
                    if (WorldPart->X < WorldPart->PlayFieldX*TileWidth)
                        WorldPart->Xi = WorldPart->MoveSpeed;
                    if (WorldPart->X > WorldPart->PlayFieldX*TileWidth)
                        WorldPart->Xi = -WorldPart->MoveSpeed;
                    if (WorldPart->Y > WorldPart->PlayFieldY*TileHeight)
                        WorldPart->Yi = -WorldPart->MoveSpeed;
                    if (WorldPart->Y < WorldPart->PlayFieldY*TileHeight)
                        WorldPart->Yi = WorldPart->MoveSpeed;
                    WorldPart->IsMoving = true;
                    CWorldPart_Event_LeaveCurrentSpot( WorldPart );
                }
        }
    }
}

bool CWorldPart_CanMoveTo( CWorldPart* WorldPart, int PlayFieldXin, int PlayFieldYin )
{
    int Teller;
    bool Result = true;
    switch (WorldPart->Type)
    {
        case IDPlayer:
        {
            if ((PlayFieldXin >= 0) && (PlayFieldXin < NrOfCols) && (PlayFieldYin >= 0) && (PlayFieldYin < NrOfRows))
            {
                if (WorldPart->ParentList)
                {
                    for (Teller = 0; Teller < WorldPart->ParentList->ItemCount; Teller++)
                    {
                        if (WorldPart->ParentList->Items[Teller]->PNeedToKill || WorldPart->ParentList->Items[Teller]->BHide)
                            continue;

                        if ((WorldPart->ParentList->Items[Teller]->PlayFieldX == PlayFieldXin) && (WorldPart->ParentList->Items[Teller]->PlayFieldY == PlayFieldYin))
                        {
                            if (WorldPart->ParentList->Items[Teller]->Type == IDWall || WorldPart->ParentList->Items[Teller]->Type == IDWallBreakable ||
                                WorldPart->ParentList->Items[Teller]->Type == IDPlayer || WorldPart->ParentList->Items[Teller]->Type == IDPlayer2 ||
                                WorldPart->ParentList->Items[Teller]->Type == IDBox2)
                            {
                                Result = false;
                                break;
                            }
                            if (WorldPart->ParentList->Items[Teller]->Type == IDBox || WorldPart->ParentList->Items[Teller]->Type == IDBox1 ||
                                WorldPart->ParentList->Items[Teller]->Type == IDBoxWall || WorldPart->ParentList->Items[Teller]->Type == IDBoxBomb)
                            {
                                if (WorldPart->PlayFieldX > PlayFieldXin)
                                    Result = CWorldPart_CanMoveTo( WorldPart->ParentList->Items[Teller], PlayFieldXin - 1, PlayFieldYin );
                                if (WorldPart->PlayFieldX < PlayFieldXin)
                                    Result = CWorldPart_CanMoveTo( WorldPart->ParentList->Items[Teller], PlayFieldXin + 1, PlayFieldYin );
                                if (WorldPart->PlayFieldY > PlayFieldYin)
                                    Result = CWorldPart_CanMoveTo( WorldPart->ParentList->Items[Teller], PlayFieldXin, PlayFieldYin - 1 );
                                if (WorldPart->PlayFieldY < PlayFieldYin)
                                    Result = CWorldPart_CanMoveTo( WorldPart->ParentList->Items[Teller], PlayFieldXin, PlayFieldYin + 1 );
                                break;
                            }
                        }
                    }
                }
                else
                    Result = false;
            }
            break;
        }
        case IDPlayer2:
        {
            if ((PlayFieldXin >= 0) && (PlayFieldXin < NrOfCols) && (PlayFieldYin >= 0) && (PlayFieldYin < NrOfRows))
            {
                if (WorldPart->ParentList)
                {
                    for (Teller = 0; Teller < WorldPart->ParentList->ItemCount; Teller++)
                    {
                        if (WorldPart->ParentList->Items[Teller]->PNeedToKill || WorldPart->ParentList->Items[Teller]->BHide)
                            continue;

                        if ((WorldPart->ParentList->Items[Teller]->PlayFieldX == PlayFieldXin) && (WorldPart->ParentList->Items[Teller]->PlayFieldY == PlayFieldYin))
                        {
                            if (WorldPart->ParentList->Items[Teller]->Type == IDWall || WorldPart->ParentList->Items[Teller]->Type == IDWallBreakable ||
                                WorldPart->ParentList->Items[Teller]->Type == IDPlayer || WorldPart->ParentList->Items[Teller]->Type == IDPlayer2 ||
                                WorldPart->ParentList->Items[Teller]->Type == IDBox1)
                            {
                                Result = false;
                                break;
                            }
                            if (WorldPart->ParentList->Items[Teller]->Type == IDBox || WorldPart->ParentList->Items[Teller]->Type == IDBox2 ||
                                WorldPart->ParentList->Items[Teller]->Type == IDBoxWall || WorldPart->ParentList->Items[Teller]->Type == IDBoxBomb)
                            {
                                if (WorldPart->PlayFieldX > PlayFieldXin)
                                    Result = CWorldPart_CanMoveTo( WorldPart->ParentList->Items[Teller], PlayFieldXin-1, PlayFieldYin );
                                if (WorldPart->PlayFieldX < PlayFieldXin)
                                    Result = CWorldPart_CanMoveTo( WorldPart->ParentList->Items[Teller], PlayFieldXin+1, PlayFieldYin );
                                if (WorldPart->PlayFieldY > PlayFieldYin)
                                    Result = CWorldPart_CanMoveTo( WorldPart->ParentList->Items[Teller], PlayFieldXin, PlayFieldYin-1 );
                                if (WorldPart->PlayFieldY < PlayFieldYin)
                                    Result = CWorldPart_CanMoveTo( WorldPart->ParentList->Items[Teller], PlayFieldXin, PlayFieldYin+1 );
                                break;
                            }
                        }
                    }
                }
                else
                    Result = false;
            }
            break;
        }

        case IDBox:
        {
            if ((PlayFieldXin >= 0) && (PlayFieldXin < NrOfCols) && (PlayFieldYin >= 0) && (PlayFieldYin < NrOfRows))
            {
                if (WorldPart->ParentList)
                {
                    for (Teller = 0; Teller < WorldPart->ParentList->ItemCount; Teller++)
                    {
                        if (WorldPart->ParentList->Items[Teller]->PNeedToKill || WorldPart->ParentList->Items[Teller]->BHide)
                            continue;

                        if ((WorldPart->ParentList->Items[Teller]->Type == IDWall) || (WorldPart->ParentList->Items[Teller]->Type == IDWallBreakable) ||
                            (WorldPart->ParentList->Items[Teller]->Type == IDBox) || (WorldPart->ParentList->Items[Teller]->Type == IDDiamond) ||
                            (WorldPart->ParentList->Items[Teller]->Type == IDPlayer) || (WorldPart->ParentList->Items[Teller]->Type == IDPlayer2) ||
                            (WorldPart->ParentList->Items[Teller]->Type == IDBox1) || (WorldPart->ParentList->Items[Teller]->Type == IDBox2) ||
                            (WorldPart->ParentList->Items[Teller]->Type == IDBoxWall))
                            if ((WorldPart->ParentList->Items[Teller]->PlayFieldX == PlayFieldXin) && (WorldPart->ParentList->Items[Teller]->PlayFieldY == PlayFieldYin))
                            {
                                Result = false;
                                break;
                            }
                    }
                }
            }
            else
                Result = false;
            break;
        }

        case IDBoxBomb:
        {
            if ((PlayFieldXin >= 0) && (PlayFieldXin < NrOfCols) && (PlayFieldYin >= 0) && (PlayFieldYin < NrOfRows))
            {
                if (WorldPart->ParentList)
                {
                    for (Teller = 0; Teller < WorldPart->ParentList->ItemCount; Teller++)
                    {
                        if (WorldPart->ParentList->Items[Teller]->PNeedToKill || WorldPart->ParentList->Items[Teller]->BHide)
                            continue;

                        if ((WorldPart->ParentList->Items[Teller]->Type == IDWall) ||
                            (WorldPart->ParentList->Items[Teller]->Type == IDDiamond))
                            if ((WorldPart->ParentList->Items[Teller]->PlayFieldX == PlayFieldXin) && (WorldPart->ParentList->Items[Teller]->PlayFieldY == PlayFieldYin))
                            {
                                Result = false;
                                break;
                            }
                    }
                }
            }
            else
                Result = false;
            break;
        }

        case IDBoxWall:
        {
            if ((PlayFieldXin >= 0) && (PlayFieldXin < NrOfCols) && (PlayFieldYin >= 0) && (PlayFieldYin < NrOfRows))
            {
                if (WorldPart->ParentList)
                {
                    for (Teller = 0; Teller < WorldPart->ParentList->ItemCount; Teller++)
                    {
                        if (WorldPart->ParentList->Items[Teller]->PNeedToKill || WorldPart->ParentList->Items[Teller]->BHide)
                            continue;

                        if ((WorldPart->ParentList->Items[Teller]->Type == IDWall) || (WorldPart->ParentList->Items[Teller]->Type == IDWallBreakable) ||
                            (WorldPart->ParentList->Items[Teller]->Type == IDBox) || (WorldPart->ParentList->Items[Teller]->Type == IDDiamond) ||
                            (WorldPart->ParentList->Items[Teller]->Type == IDPlayer) || (WorldPart->ParentList->Items[Teller]->Type == IDPlayer2) ||
                            (WorldPart->ParentList->Items[Teller]->Type == IDBox1) || (WorldPart->ParentList->Items[Teller]->Type == IDBox2))
                            if ((WorldPart->ParentList->Items[Teller]->PlayFieldX == PlayFieldXin) && (WorldPart->ParentList->Items[Teller]->PlayFieldY == PlayFieldYin))
                            {
                                Result = false;
                                break;
                            }
                    }
                }
            }
            else
                Result = false;
            break;
        }

        case IDBox1:
        {
            if (WorldPart->ParentList->ActivePlayer != IDPlayer)
                return false;
            if ((PlayFieldXin >= 0) && (PlayFieldXin < NrOfCols) && (PlayFieldYin >= 0) && (PlayFieldYin < NrOfRows))
            {
                if (WorldPart->ParentList)
                {
                    for (Teller = 0; Teller < WorldPart->ParentList->ItemCount; Teller++)
                    {
                        if (WorldPart->ParentList->Items[Teller]->PNeedToKill || WorldPart->ParentList->Items[Teller]->BHide)
                            continue;

                        if ((WorldPart->ParentList->Items[Teller]->Type == IDWall) || (WorldPart->ParentList->Items[Teller]->Type == IDWallBreakable) ||
                            (WorldPart->ParentList->Items[Teller]->Type == IDBox) || (WorldPart->ParentList->Items[Teller]->Type == IDDiamond) ||
                            (WorldPart->ParentList->Items[Teller]->Type == IDPlayer) || (WorldPart->ParentList->Items[Teller]->Type == IDPlayer2) ||
                            (WorldPart->ParentList->Items[Teller]->Type == IDBox1) || (WorldPart->ParentList->Items[Teller]->Type == IDBox2) ||
                            (WorldPart->ParentList->Items[Teller]->Type == IDBoxWall))
                            if ((WorldPart->ParentList->Items[Teller]->PlayFieldX == PlayFieldXin) && (WorldPart->ParentList->Items[Teller]->PlayFieldY == PlayFieldYin))
                            {
                                Result = false;
                                break;
                            }
                    }
                }
            }
            else
                Result = false;
            break;
        }

        case IDBox2:
        {
            if (WorldPart->ParentList->ActivePlayer != IDPlayer2)
                return false;
            if ((PlayFieldXin >= 0) && (PlayFieldXin < NrOfCols) && (PlayFieldYin >= 0) && (PlayFieldYin < NrOfRows))
            {
                if (WorldPart->ParentList)
                {
                    for (Teller = 0; Teller < WorldPart->ParentList->ItemCount; Teller++)
                    {
                        if (WorldPart->ParentList->Items[Teller]->PNeedToKill || WorldPart->ParentList->Items[Teller]->BHide)
                            continue;

                        if ((WorldPart->ParentList->Items[Teller]->Type == IDWall) || (WorldPart->ParentList->Items[Teller]->Type == IDWallBreakable) ||
                            (WorldPart->ParentList->Items[Teller]->Type == IDBox) || (WorldPart->ParentList->Items[Teller]->Type == IDDiamond) ||
                            (WorldPart->ParentList->Items[Teller]->Type == IDPlayer) || (WorldPart->ParentList->Items[Teller]->Type == IDPlayer2) ||
                            (WorldPart->ParentList->Items[Teller]->Type == IDBox1) || (WorldPart->ParentList->Items[Teller]->Type == IDBox2) ||
                            (WorldPart->ParentList->Items[Teller]->Type == IDBoxWall))
                            if ((WorldPart->ParentList->Items[Teller]->PlayFieldX == PlayFieldXin) && (WorldPart->ParentList->Items[Teller]->PlayFieldY == PlayFieldYin))
                            {
                                Result = false;
                                break;
                            }
                    }
                }
            }
            else
                Result = false;
            break;
        }
        default:
            Result = false;
            break;
    }

    return Result;
}

void CWorldPart_Move( CWorldPart* WorldPart )
{
    if (WorldPart->IsMoving && !WorldPart->PNeedToKill && !WorldPart->BHide)
    {
        if (WorldPart->MoveDelayCounter == WorldPart->MoveDelay)
        {
            WorldPart->X += WorldPart->Xi;
            WorldPart->Y += WorldPart->Yi;
            CWorldPart_Event_Moving( WorldPart, WorldPart->X, WorldPart->Y, WorldPart->Xi, WorldPart->Yi );
            if ((WorldPart->X == WorldPart->PlayFieldX * TileWidth) && (WorldPart->Y == WorldPart->PlayFieldY * TileHeight))
            {
                WorldPart->IsMoving = false;
                WorldPart->Xi = 0;
                WorldPart->Yi = 0;
                CWorldPart_Event_ArrivedOnNewSpot( WorldPart );
            }
            WorldPart->MoveDelayCounter = -1;
        }
        WorldPart->MoveDelayCounter++;
    }
}

void CWorldPart_Draw( CWorldPart* WorldPart )
{
    int drawX, drawY;
    LCDBitmap* frameBitmap;

    if (!WorldPart->BHide)
    {
        if (WorldPart->ParentList)
        {
            drawX = WorldPart->X - WorldPart->ParentList->ViewPort->MinScreenX;
            drawY = WorldPart->Y - WorldPart->ParentList->ViewPort->MinScreenY;
        }
        else
        {
            drawX = WorldPart->X;
            drawY = WorldPart->Y;
        }

        if (WorldPart->ImageTable)
        {
            CWorldPart_Event_BeforeDraw( WorldPart );
            frameBitmap = pd->graphics->getTableBitmap( WorldPart->ImageTable, WorldPart->AnimPhase );
            if (frameBitmap)
                pd->graphics->drawBitmap( frameBitmap, drawX, drawY, kBitmapUnflipped );
        }
        else if (WorldPart->Image)
        {
            pd->graphics->drawBitmap( WorldPart->Image, drawX, drawY, kBitmapUnflipped );
        }

        if (WorldPart->Selected)
        {
            pd->graphics->drawRect( drawX - 1, drawY - 1, TileWidth + 1, TileHeight + 1, kColorWhite );
            pd->graphics->drawRect( drawX - 2, drawY - 2, TileWidth + 3, TileHeight + 3, kColorWhite );
        }
    }
}

void CWorldPart_Destroy( CWorldPart* WorldPart )
{
    pd->system->realloc( WorldPart, 0 );
    WorldPart = NULL;
}
