/* *****************************************************************************
*  games/puzzleland/src/gameobjects/cfairy.c                                  *
*  --------------------------------------------------------------------------- *
*  Port of the original cfairy.c - `CFairy_Draw` was substantially rewritten, *
*  not just syntax-converted.                                                 *
*                                                                              *
*  **Real shim limitation, not a bug in this port**: upstream's `CFairy_Draw` *
*  calls `DrawBitmapSrcRec()` to crop ONE 27x33 animation frame out of        *
*  `ryf-fairy.png`'s 54x33 2-frame horizontal strip via a `pushContext`+      *
*  `setClipRect`+`setDrawOffset` trick. That trick relies on the destination  *
*  clip rect actually CROPPING the drawn pixels - but this shim's             *
*  `drawBitmap`, for a ROM-texture-backed bitmap, only uses the clip rect as  *
*  a coarse bounding-box accept/reject test before issuing one unclipped GPU  *
*  region-blit for the bitmap's FULL extent (first documented porting         *
*  games/rubido's peg sprites, same class of asset here).                    *
*                                                                              *
*  Fixed the same way every other sprite-strip case in this project has been *
*  fixed since (rubido's pegs, sokoban's Player/Box, znax already used real   *
*  tables upstream): `ryf-fairy` is registered as a real `LCDBitmapTable`     *
*  (2 already-cropped frames, see src/vircon_assets.c) and `CFairy_Draw` now  *
*  calls `getTableBitmap`+`drawBitmap` per frame.                            *
***************************************************************************** */

CFairy* CFairy_Create(int XIn, int YIn, int AnimDelayIn)
{
    CFairy* Result = pd->system->realloc(NULL, sizeof(CFairy));
    Result->Image = loadBitmapTableAtPath("graphics/ryf-fairy");
    Result->X = XIn;
    Result->Y = YIn;
    Result->Width = 27;
    Result->Height = 33;
    Result->AnimPhase = 0;
    Result->Delay = 0;
    Result->Hidden = false;
    Result->AnimDelay = AnimDelayIn;
    return Result;
}

void CFairy_Draw(CFairy* Fairy)
{
    if (!Fairy->Hidden)
    {
        LCDBitmap* frame = pd->graphics->getTableBitmap(Fairy->Image, Fairy->AnimPhase);
        if (frame)
            pd->graphics->drawBitmap(frame, Fairy->X, Fairy->Y, kBitmapUnflipped);
        Fairy->Delay++;
        if (Fairy->Delay >= Fairy->AnimDelay)
        {
            Fairy->AnimPhase++;
            Fairy->Delay = 0;
            if (Fairy->AnimPhase == 2)
                Fairy->AnimPhase = 0;
        }
    }
}

int CFairy_GetX(CFairy* Fairy)
{
    return Fairy->X;
}

void CFairy_Destroy(CFairy* Fairy)
{
    pd->graphics->freeBitmapTable(Fairy->Image);
    pd->system->realloc(Fairy, 0);
}
