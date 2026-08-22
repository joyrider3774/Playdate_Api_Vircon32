/* *****************************************************************************
*  games/blips/src/CWorldParts.c                                              *
*  --------------------------------------------------------------------------- *
*  Port of the original CWorldParts.c, minus `CWorldParts_Save`/`_Save_vircon`/*
*  `_Load`/`_DrawFloor`/`FloodFill`/`ItemExists` (see CWorldParts.h's own       *
*  header comment for why).                                                   *
*                                                                              *
*  **`CWorldParts_LoadFromLevels()` replaces `CWorldParts_LoadFromLevelPackFile`,*
*  NOT part of upstream**: the original loaded from an in-memory              *
*  `CLevelPackFile` that had just parsed a real `.bip` TEXT pack at runtime    *
*  (`pd->file->open`+a hand-rolled parser). This platform has no filesystem    *
*  to read a `.bip` pack from at runtime AT ALL (see Common.h's own header     *
*  comment), so every level pack is baked into the ROM instead                *
*  (`Levels.h`) - as pre-converted fixed-size BINARY level data (a flat        *
*  `(type,x,y)` triple array, `.lev` files copied directly from               *
*  `blips_vircon32`, a real sibling native port that already solved this      *
*  exact problem - see Levels.h's own header comment), not `.bip` text to      *
*  parse. `CWorldParts_LoadFromLevels()` is the loader for THAT format -       *
*  adapted directly from `blips_vircon32/src/CWorldParts.h`'s own              *
*  `CWorldParts_Load()` (the proven, already-working reference for reading     *
*  this exact binary layout), reading triples until the first (0,0,0)          *
*  sentinel. Deliberately does NOT apply upstream's own Xi/Yi "center the      *
*  level pattern within the 50x50 grid" offset (upstream's                     *
*  `CWorldParts_LoadFromLevelPackFile`, using `LevelPackFile->LevelsMeta`'s     *
*  min/max bounds) - `blips_vircon32`'s own loader doesn't apply it either,     *
*  and its real, already-shipped, screenshot-verified ROM confirms the raw     *
*  baked coordinates alone render correctly; `CWorldParts_LimitVPLevel`        *
*  below still does its own scan-and-clamp of the viewport bounds exactly as   *
*  upstream's did, so scrolling/camera behavior is unaffected either way.      *
***************************************************************************** */

CWorldParts* CWorldParts_Create( void )
{
    CWorldParts* Result = (CWorldParts*) pd->system->realloc( NULL, sizeof(CWorldParts) );
    if (Result)
    {
        Result->ItemCount = 0;
        Result->MoveAbleItemCount = 0;
        Result->DisableSorting = false;
        Result->Player = NULL;
        Result->Player1 = NULL;
        Result->Player2 = NULL;
        Result->ActivePlayer = IDPlayer;
        Result->ActivePlayerFlicker = 0;
        Result->ViewPort = CViewPort_Create( 0, 0, 25, 15, 0, 0, NrOfCols - 1, NrOfRows - 1 );
    }
    return Result;
}

void CWorldParts_SwitchPlayers( CWorldParts* WorldParts )
{
    if (!WorldParts->Player2)
        return;

    if (!WorldParts->Player1 && WorldParts->Player2)
        return;

    if (WorldParts->ActivePlayer == IDPlayer)
    {
        WorldParts->ActivePlayer = IDPlayer2;
        WorldParts->Player = WorldParts->Player2;
    }
    else
    {
        WorldParts->ActivePlayer = IDPlayer;
        WorldParts->Player = WorldParts->Player1;
    }
    WorldParts->ActivePlayerFlicker = 15;
    CWorldParts_CenterVPOnPlayer( WorldParts );
}

void CWorldParts_CenterVPOnPlayer( CWorldParts* WorldParts )
{
    int PlayerX = WorldParts->Player->PlayFieldX;
    int PlayerY = WorldParts->Player->PlayFieldY;
    CViewPort_SetViewPort( WorldParts->ViewPort, PlayerX-12, PlayerY-7, PlayerX+12, PlayerY+7 );
}

void CWorldParts_LimitVPLevel( CWorldParts* WorldParts )
{
    int MinX = NrOfCols, MinY = NrOfRows, MaxX = -1, MaxY = -1, Teller = 0;
    for (Teller = 0; Teller < WorldParts->ItemCount; Teller++)
    {
        if (WorldParts->Items[Teller]->PlayFieldX < MinX)
            MinX = WorldParts->Items[Teller]->PlayFieldX;
        if (WorldParts->Items[Teller]->PlayFieldY < MinY)
            MinY = WorldParts->Items[Teller]->PlayFieldY;
        if (WorldParts->Items[Teller]->PlayFieldX > MaxX)
            MaxX = WorldParts->Items[Teller]->PlayFieldX;
        if (WorldParts->Items[Teller]->PlayFieldY > MaxY)
            MaxY = WorldParts->Items[Teller]->PlayFieldY;
    }

    // To center smaller levels
    if (MaxX - MinX < NrOfColsVisible)
    {
        int w = MaxX - MinX;
        MinX -= (NrOfColsVisible - w)/2;
        if (MinX < 0)
            MinX = 0;
        MaxX = MinX + NrOfColsVisible-1;
    }
    if (MaxY - MinY < NrOfRowsVisible)
    {
        int h = MaxY - MinY;
        MinY -= (NrOfRowsVisible - h) / 2;
        if (MinY < 0)
            MinY = 0;
        MaxY = MinY + NrOfRowsVisible-1;
    }

    CViewPort_SetVPLimit( WorldParts->ViewPort, MinX, MinY, MaxX, MaxY );
    CWorldParts_CenterVPOnPlayer( WorldParts );
}

void CWorldParts_RemoveAll( CWorldParts* WorldParts )
{
    int Teller;
    for (Teller = 0; Teller < WorldParts->ItemCount; Teller++)
    {
        CWorldPart_Destroy( WorldParts->Items[Teller] );
        WorldParts->Items[Teller] = NULL;
    }
    WorldParts->ItemCount = 0;
    WorldParts->MoveAbleItemCount = 0;
    WorldParts->ActivePlayer = -1;
    WorldParts->Player1 = NULL;
    WorldParts->Player2 = NULL;
    WorldParts->Player = NULL;
}

void CWorldParts_Remove( CWorldParts* WorldParts, int PlayFieldXin, int PlayFieldYin )
{
    int Teller1, Teller2;
    for (Teller1 = 0; Teller1 < WorldParts->ItemCount; Teller1++)
    {
        if ((WorldParts->Items[Teller1]->PlayFieldX == PlayFieldXin) && (WorldParts->Items[Teller1]->PlayFieldY == PlayFieldYin))
        {
            bool checkPlayer = false;
            if (WorldParts->Items[Teller1]->Type == IDPlayer)
            {
                checkPlayer = true;
                WorldParts->Player1 = NULL;
            }
            if (WorldParts->Items[Teller1]->Type == IDPlayer2)
            {
                checkPlayer = true;
                WorldParts->Player2 = NULL;
            }
            if (checkPlayer)
            {
                if ((WorldParts->Player1 && WorldParts->Player2) ||
                    (WorldParts->Player1 && !WorldParts->Player2))
                {
                    WorldParts->Player = WorldParts->Player1;
                    WorldParts->ActivePlayer = IDPlayer;
                }

                if (!WorldParts->Player1 && WorldParts->Player2)
                {
                    WorldParts->Player = WorldParts->Player2;
                    WorldParts->ActivePlayer = IDPlayer2;
                }

                if (!WorldParts->Player1 && !WorldParts->Player2)
                {
                    WorldParts->ActivePlayer = -1;
                    WorldParts->Player = NULL;
                }
            }
            CWorldPart_Destroy( WorldParts->Items[Teller1] );
            for (Teller2 = Teller1; Teller2 < WorldParts->ItemCount-1; Teller2++)
                WorldParts->Items[Teller2] = WorldParts->Items[Teller2+1];
            WorldParts->ItemCount--;
            if (Teller1 > 0)
                Teller1--;
        }
    }
}

void CWorldParts_Remove_Type( CWorldParts* WorldParts, int PlayFieldXin, int PlayFieldYin, int Type )
{
    int Teller1, Teller2;
    for (Teller1 = 0; Teller1 < WorldParts->ItemCount; Teller1++)
    {
        if ((WorldParts->Items[Teller1]->PlayFieldX == PlayFieldXin) && (WorldParts->Items[Teller1]->PlayFieldY == PlayFieldYin) && (WorldParts->Items[Teller1]->Type == Type))
        {
            bool checkPlayer = false;
            if (WorldParts->Items[Teller1]->Type == IDPlayer)
            {
                checkPlayer = true;
                WorldParts->Player1 = NULL;
            }
            if (WorldParts->Items[Teller1]->Type == IDPlayer2)
            {
                checkPlayer = true;
                WorldParts->Player2 = NULL;
            }
            if (checkPlayer)
            {
                if ((WorldParts->Player1 && WorldParts->Player2) ||
                    (WorldParts->Player1 && !WorldParts->Player2))
                {
                    WorldParts->Player = WorldParts->Player1;
                    WorldParts->ActivePlayer = IDPlayer;
                }

                if (!WorldParts->Player1 && WorldParts->Player2)
                {
                    WorldParts->Player = WorldParts->Player2;
                    WorldParts->ActivePlayer = IDPlayer2;
                }

                if (!WorldParts->Player1 && !WorldParts->Player2)
                {
                    WorldParts->ActivePlayer = -1;
                    WorldParts->Player = NULL;
                }
            }

            CWorldPart_Destroy( WorldParts->Items[Teller1] );
            for (Teller2 = Teller1; Teller2 < WorldParts->ItemCount-1; Teller2++)
                WorldParts->Items[Teller2] = WorldParts->Items[Teller2+1];
            WorldParts->ItemCount--;
            if (Teller1 > 0)
                Teller1--;
        }
    }
}

void CWorldParts_Add( CWorldParts* WorldParts, CWorldPart* WorldPart )
{
    if (WorldParts->ItemCount < NrOfRows*NrOfCols*2)
    {
        WorldPart->ParentList = WorldParts;
        WorldParts->Items[WorldParts->ItemCount] = WorldPart;
        WorldParts->ItemCount++;
        CWorldParts_Sort( WorldParts );
    }

    if (WorldPart->Type == IDPlayer)
    {
        WorldParts->Player1 = WorldPart;
        WorldParts->Player = WorldParts->Player1;
        WorldParts->ActivePlayer = IDPlayer;
    }

    if (WorldPart->Type == IDPlayer2)
    {
        WorldParts->Player2 = WorldPart;
        WorldParts->Player = WorldParts->Player2;
        WorldParts->ActivePlayer = IDPlayer2;
    }
}


void CWorldParts_Sort( CWorldParts* WorldParts )
{
    int Teller1, Teller2, Index;
    CWorldPart* Part;
    if (!WorldParts->DisableSorting)
    {
        for (Teller1 = 1; Teller1 < WorldParts->ItemCount; Teller1++)
        {
            Index = WorldParts->Items[Teller1]->Z;
            Part = WorldParts->Items[Teller1];
            Teller2 = Teller1;
            while ((Teller2 > 0) && (WorldParts->Items[Teller2-1]->Z > Index))
            {
                WorldParts->Items[Teller2] = WorldParts->Items[Teller2 - 1];
                Teller2--;
            }
            WorldParts->Items[Teller2] = Part;
        }
    }
}

bool CWorldParts_LoadFromLevels( CWorldParts* WorldParts, int PackIdx, int Level )
{
    int Type, X, Y, z;
    int* LevelData;

    CWorldParts_RemoveAll( WorldParts );

    if ((PackIdx < 0) || (PackIdx >= NUMLEVELPACKS))
        return false;
    if ((Level < 1) || (Level > PackLevelCounts[PackIdx]))
        return false;

    WorldParts->DisableSorting = true;
    LevelData = Levels[PackIdx][Level - 1];
    for (z = 0; z < NrOfRows * NrOfCols * 2; z += 3)
    {
        Type = LevelData[z];
        X = LevelData[z + 1];
        Y = LevelData[z + 2];
        // always happens at the end of the real data in the level
        if ((Type == 0) && (X == 0) && (Y == 0))
            break;
        CWorldParts_Add( WorldParts, CWorldPart_Create( X, Y, Type ) );
    }
    WorldParts->DisableSorting = false;
    if (WorldParts->Player1 && WorldParts->Player2)
    {
        WorldParts->Player = WorldParts->Player1;
        WorldParts->ActivePlayer = IDPlayer;
    }
    CWorldParts_Sort( WorldParts );
    CWorldParts_LimitVPLevel( WorldParts );
    return true;
}

void CWorldParts_Move( CWorldParts* WorldParts )
{
    int Teller;
    WorldParts->MoveAbleItemCount = 0;
    for (Teller = 0; Teller < WorldParts->ItemCount; Teller++)
    {
        if (WorldParts->Items[Teller]->IsMoving)
        {
            if (!WorldParts->Items[Teller]->PNeedToKill && !WorldParts->Items[Teller]->BHide)
            {
                CWorldPart_Move( WorldParts->Items[Teller] );
                if (!WorldParts->Items[Teller]->PNeedToKill && !WorldParts->Items[Teller]->BHide)
                    WorldParts->MoveAbleItems[WorldParts->MoveAbleItemCount++] = WorldParts->Items[Teller];
            }
        }
    }
}

void CWorldParts_Draw( CWorldParts* WorldParts )
{
    int Teller;
    for (Teller = 0; Teller < WorldParts->ItemCount; Teller++)
    {
        if (WorldParts->Items[Teller]->PNeedToKill)
        {
            CWorldParts_Remove_Type( WorldParts, WorldParts->Items[Teller]->PlayFieldX, WorldParts->Items[Teller]->PlayFieldY, WorldParts->Items[Teller]->Type );
            // go back one item to prevent skips & segfaults
            Teller--;
        }
        else
        {
            if ((WorldParts->Items[Teller]->PlayFieldX >= WorldParts->ViewPort->VPMinX) && (WorldParts->Items[Teller]->PlayFieldX - 1 <= WorldParts->ViewPort->VPMaxX) &&
                (WorldParts->Items[Teller]->PlayFieldY >= WorldParts->ViewPort->VPMinY) && (WorldParts->Items[Teller]->PlayFieldY - 1 <= WorldParts->ViewPort->VPMaxY))
            {
                if (WorldParts->ActivePlayerFlicker > 0)
                {
                    if (WorldParts->Items[Teller]->Type == WorldParts->ActivePlayer)
                    {
                        if (WorldParts->ActivePlayerFlicker % 3 == 0)
                            CWorldPart_Draw( WorldParts->Items[Teller] );
                    }
                    else
                        CWorldPart_Draw( WorldParts->Items[Teller] );
                }
                else
                    CWorldPart_Draw( WorldParts->Items[Teller] );
            }
        }
    }

    // Redraw moving items so they are always drawn on top
    for (Teller = 0; Teller < WorldParts->MoveAbleItemCount; Teller++)
        CWorldPart_Draw( WorldParts->MoveAbleItems[Teller] );

    if (WorldParts->ActivePlayerFlicker > 0)
        WorldParts->ActivePlayerFlicker--;
}

void CWorldParts_Destroy( CWorldParts* WorldParts )
{
    int Teller;
    CViewPort_Destroy( WorldParts->ViewPort );
    for (Teller = 0; Teller < WorldParts->ItemCount; Teller++)
    {
        CWorldPart_Destroy( WorldParts->Items[Teller] );
        WorldParts->Items[Teller] = NULL;
    }
}
