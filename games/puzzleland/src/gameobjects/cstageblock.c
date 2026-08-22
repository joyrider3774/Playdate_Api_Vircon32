/* *****************************************************************************
*  games/puzzleland/src/gameobjects/cstageblock.c                             *
*  --------------------------------------------------------------------------- *
*  Port of the original cstageblock.c - `pd->system->formatString(&ChrFileName,*
*  "./graphics/stageblock%d",BlockNr)` (variadic, doesn't exist on this       *
*  platform) -> manual itoa+strcat, matching every other port in this         *
*  project. Dropped the leading `./` upstream had in its path string - purely *
*  a formatting artifact, the registered asset path (src/vircon_assets.c)     *
*  doesn't use it either.                                                     *
***************************************************************************** */

CStageBlock* CStageBlock_Create(void)
{
    CStageBlock* Result = pd->system->realloc(NULL, sizeof(CStageBlock));
    Result->Image = NULL;
    return Result;
}

void CStageBlock_Load(CStageBlock* stageBlock, int BlockNr)
{
    int[32] num;
    int[64] ChrFileName;
    itoa(BlockNr, num, 10);
    strcpy(ChrFileName, "graphics/stageblock");
    strcat(ChrFileName, num);
    stageBlock->Image = loadImageAtPath(ChrFileName);
    int w, h;
    pd->graphics->getBitmapData(stageBlock->Image, &w, &h, NULL, NULL, NULL);
    stageBlock->Hidden = false;
    stageBlock->Yi = 3;
    stageBlock->X = 160 - w / 2;
    stageBlock->Y = -h;
    stageBlock->Width = w;
    stageBlock->Height = h;
}

void CStageBlock_Draw(CStageBlock* stageBlock)
{
    if (!stageBlock->Hidden)
    {
        pd->graphics->drawBitmap(stageBlock->Image, stageBlock->X, stageBlock->Y, kBitmapUnflipped);
    }
}

void CStageBlock_Move(CStageBlock* stageBlock)
{
    if (!stageBlock->Hidden)
        stageBlock->Y = stageBlock->Y + stageBlock->Yi;
}

int CStageBlock_GetY(CStageBlock* stageBlock)
{
    return stageBlock->Y;
}

int CStageBlock_GetHeight(CStageBlock* stageBlock)
{
    return stageBlock->Height;
}

void CStageBlock_destroy(CStageBlock* stageBlock)
{
    if (!stageBlock)
        return;
    if (stageBlock->Image != NULL)
    {
        pd->graphics->freeBitmap(stageBlock->Image);
    }
    pd->system->realloc(stageBlock, 0);
}
