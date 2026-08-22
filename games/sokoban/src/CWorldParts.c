/* *****************************************************************************
*  games/sokoban/src/CWorldParts.c                                            *
*  --------------------------------------------------------------------------- *
*  Port of the original CWorldParts.c - `CWorldParts_Save`/`_Load`/            *
*  `_DrawFloor`/`FloodFill` dropped (see CWorldParts.h's own header comment).  *
*  Everything else is a direct, unmodified port.                             *
***************************************************************************** */

CWorldParts* CWorldParts_Create()
{
    CWorldParts* Result = (CWorldParts*) malloc(sizeof(CWorldParts));
    Result->ItemCount = 0;
    Result->DisableSorting = false;
    Result->Player = NULL;
    return Result;
}

void CWorldParts_RemoveAll(CWorldParts* WorldParts)
{
    int Teller;
    for (Teller=0;Teller<WorldParts->ItemCount;Teller++)
    {
        CWorldPart_Destroy(WorldParts->Items[Teller]);
        WorldParts->Items[Teller] = NULL;
    }
    WorldParts->ItemCount=0;
}
void CWorldParts_Remove(CWorldParts* WorldParts, int PlayFieldXin,int PlayFieldYin)
{
    int Teller1,Teller2;
    for (Teller1=0;Teller1<WorldParts->ItemCount;Teller1++)
    {
        if ((WorldParts->Items[Teller1]->PlayFieldX == PlayFieldXin) && (WorldParts->Items[Teller1]->PlayFieldY == PlayFieldYin))
        {
            CWorldPart_Destroy(WorldParts->Items[Teller1]);
            for (Teller2=Teller1;Teller2<WorldParts->ItemCount-1;Teller2++)
                WorldParts->Items[Teller2] = WorldParts->Items[Teller2+1];
            WorldParts->ItemCount--;
            Teller1--;
        }
    }
}

void CWorldParts_RemoveType(CWorldParts* WorldParts, int PlayFieldXin,int PlayFieldYin,int Type)
{
    int Teller1,Teller2;
    for (Teller1=0;Teller1<WorldParts->ItemCount;Teller1++)
    {
        if ((WorldParts->Items[Teller1]->PlayFieldX == PlayFieldXin) && (WorldParts->Items[Teller1]->PlayFieldY == PlayFieldYin) && (WorldParts->Items[Teller1]->Type == Type))
        {
            CWorldPart_Destroy(WorldParts->Items[Teller1]);
            for (Teller2=Teller1;Teller2<WorldParts->ItemCount-1;Teller2++)
                WorldParts->Items[Teller2] = WorldParts->Items[Teller2+1];
            WorldParts->ItemCount--;
            Teller1--;
        }
    }
}

bool CWorldParts_ItemExists(CWorldParts* WorldParts, int PlayFieldXin,int PlayFieldYin, int Type)
{
    for (int Teller1=0;Teller1<WorldParts->ItemCount;Teller1++)
    {
        if ((WorldParts->Items[Teller1]->PlayFieldX == PlayFieldXin) && (WorldParts->Items[Teller1]->PlayFieldY == PlayFieldYin) && (WorldParts->Items[Teller1]->Type == Type))
            return true;
    }
    return false;
}

void CWorldParts_HistoryAdd(CWorldParts* WorldParts)
{
    int Teller;
    for (Teller=0;Teller<WorldParts->ItemCount;Teller++)
        CWorldPart_HistoryAdd(WorldParts->Items[Teller]);
}

void CWorldParts_HistoryGoBack(CWorldParts* WorldParts)
{
    int Teller;
    for (Teller=0;Teller<WorldParts->ItemCount;Teller++)
        CWorldPart_HistoryGoBack(WorldParts->Items[Teller]);
}

void CWorldParts_Add(CWorldParts* WorldParts, CWorldPart *WorldPart)
{
    if( WorldParts->ItemCount < NrOfRows*NrOfCols*3 )
    {
        WorldPart->ParentList = WorldParts;
        WorldParts->Items[WorldParts->ItemCount] = WorldPart;
        WorldParts->ItemCount++;
        CWorldParts_Sort(WorldParts);
    }
}


void CWorldParts_Sort(CWorldParts* WorldParts)
{
    int Teller1,Teller2,Index;
    CWorldPart *Part;
    if (!WorldParts->DisableSorting)
    {
        for (Teller1 = 1; Teller1 <WorldParts->ItemCount;Teller1++)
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

bool CWorldParts_LoadFromLevelPackFile(CWorldParts* WorldParts, CLevelPackFile* LPFile, int level, bool doCenterLevel)
{
    WorldParts->isLevelPackFileLevel = false;
    CWorldParts_RemoveAll(WorldParts);
    if(level <= LPFile->LevelCount)
    {
        WorldParts->isLevelPackFileLevel = true;
        WorldParts->DisableSorting=true;
        WorldParts->Pushes = 0;
        WorldParts->Moves = 0;

        int Xi = ((NrOfCols-1) / 2) - ( LPFile->LevelsMeta[level-1].maxx +  LPFile->LevelsMeta[level-1].minx) / 2;
        int Yi = ((NrOfRows-1) / 2) - ( LPFile->LevelsMeta[level-1].maxy +  LPFile->LevelsMeta[level-1].miny) / 2;
        if(!doCenterLevel)
        {
            Xi = 0;
            Yi = 0;
        }

        for (int i=0; i< LPFile->LevelsMeta[level-1].parts; i++ )
        {
            int Type = LPFile->Levels[level-1][i].id;
            int X = LPFile->Levels[level-1][i].x + Xi;
            int Y = LPFile->Levels[level-1][i].y + Yi;
            switch(Type)
            {
                case IDPlayer:
                    WorldParts->Player = CWorldPart_Create(X,Y,true,Type);
                    CWorldParts_Add(WorldParts, WorldParts->Player);
                    break;
                case IDBox:
                    CWorldParts_Add(WorldParts, CWorldPart_Create(X,Y,true,Type));
                    break;
                case IDSpot:
                    CWorldParts_Add(WorldParts, CWorldPart_Create(X,Y,false,Type));
                    break;
                case IDWall:
                    CWorldParts_Add(WorldParts, CWorldPart_Create(X,Y,false,Type));
                    break;
            }
        }
        WorldParts->DisableSorting=false;
        CWorldParts_Sort(WorldParts);
        return true;
    }
    return false;
}

bool CWorldParts_CenterLevel(CWorldParts* WorldParts)
{
    int MinX = NrOfCols-1;
    int MinY = NrOfRows-1;
    int MaxX = 0;
    int MaxY = 0;
    for (int Teller = 0;Teller<WorldParts->ItemCount;Teller++)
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
    int Xi = ((NrOfCols-1) / 2) - (MaxX + MinX) / 2;
    int Yi = ((NrOfRows-1) / 2) - (MaxY + MinY) / 2;
    for (int Teller = 0;Teller<WorldParts->ItemCount;Teller++)
    {
        CWorldPart_SetPosition(WorldParts->Items[Teller], WorldParts->Items[Teller]->PlayFieldX + Xi, WorldParts->Items[Teller]->PlayFieldY + Yi);
    }
    if (Xi != 0 || Yi!=0)
        return true;
    return false;
}

void CWorldParts_Move(CWorldParts* WorldParts)
{
    int Teller;
    for (Teller=0;Teller<WorldParts->ItemCount;Teller++)
        CWorldPart_Move(WorldParts->Items[Teller]);
}

void CWorldParts_Draw(CWorldParts* WorldParts)
{
    int Teller;
    for (Teller=0;Teller<WorldParts->ItemCount;Teller++)
        CWorldPart_Draw(WorldParts->Items[Teller]);
}

void CWorldParts_Destroy(CWorldParts* WorldParts)
{
    if(WorldParts)
    {
        int Teller;
        for (Teller=0;Teller<WorldParts->ItemCount;Teller++)
        {
            CWorldPart_Destroy(WorldParts->Items[Teller]);
            WorldParts->Items[Teller] = NULL;
        }
        free(WorldParts);
        WorldParts = NULL;
    }
}
