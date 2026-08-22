/* *****************************************************************************
*  games/puzzleland/src/gamestates/nextstage.c                                *
*  --------------------------------------------------------------------------- *
*  Port of the original nextstage.c. Dialect changes from upstream:           *
*   - `pd->system->formatString(&ChrLevel, "%02d", Level)`/`Level+1` ->        *
*     `appendZeroPadded2()` (gamecommon.c), matching every other port's       *
*     variadic-elimination pattern.                                          *
*   - The bridge reveal (`DrawBitmapSrcRec(Bridge, dstx,dsty,0,0,srcw,        *
*     srch,...)`, growing `srcw` from 0 to the bridge's full width) was       *
*     REWRITTEN, not just converted - same real shim limitation as            *
*     cplayer.c/cfairy.c (`DrawBitmapSrcRec` doesn't actually crop a ROM-      *
*     texture bitmap on this shim). Unlike the player/fairy sprite-strip      *
*     cases (pre-existing discrete frames), this is a CONTINUOUS partial      *
*     reveal of one static image with no frame data of its own - solved by    *
*     SYNTHESIZING 24 fixed reveal-width frames at build time                 *
*     (tools/gen_bridge_frames.py, see its own header comment) and indexing   *
*     into that table instead of cropping at runtime. One small, deliberate   *
*     simplification from upstream's exact frame timing: upstream's own loop  *
*     has an incidental one-frame lag (it draws the PREVIOUS width before     *
*     advancing, except on the very last step where it snaps straight to the  *
*     full width) - this port just advances-then-draws every step, a          *
*     cosmetic-only difference in a 24-step reveal that completes in well     *
*     under a second either way.                                             *
***************************************************************************** */

CStageBlock* StageBlock;
CPlayer* Player;
CCloud* Cloud1;
CCloud* Cloud2;
CCloud* Cloud3;
CCloud* Cloud4;
CSpaceShip* SpaceShip;

bool BridgeShown;
bool BridgeDrawing;
int BridgeDrawnWidth;

void NextStageLevel1to35Init(void)
{
    CreateOtherMenuItems();
    BridgeShown = false;
    BridgeDrawing = false;
    BridgeDrawnWidth = 0;

    StageBlock = CStageBlock_Create();
    Player = CPlayer_Create(30, 167, 30, 268);
    Cloud1 = CCloud_Create(259, 15, -0.40, Big);
    Cloud2 = CCloud_Create(185, 45, -0.25, Small);
    Cloud3 = CCloud_Create(134, 7, -0.40, Big);
    Cloud4 = CCloud_Create(50, 50, -0.25, Small);
    SpaceShip = CSpaceShip_Create();
    Fairy = CFairy_Create(172, 150, 6);
    Background = loadImageAtPath("graphics/betweenstage");
    SelectMusic(musStage);
    switch (Level)
    {
        case 1:
            CStageBlock_Load(StageBlock, 1);
            break;
        case 2:
            CStageBlock_Load(StageBlock, 2);
            break;
        case 3:
            CStageBlock_Load(StageBlock, 3);
            break;
        case 4:
            CStageBlock_Load(StageBlock, 4);
            break;
        case 5:
            CStageBlock_Load(StageBlock, 5);
            break;
        case 6:
            CStageBlock_Load(StageBlock, 6);
            break;
        case 8:
            CStageBlock_Load(StageBlock, 7);
            break;
        case 9:
            CStageBlock_Load(StageBlock, 8);
            break;
        case 11:
            CStageBlock_Load(StageBlock, 9);
            break;
        case 35:
            CStageBlock_Load(StageBlock, 10);
            break;
        default: Fairy->Hidden = true;
    }
}

void NextStageLevel1to35DeInit(void)
{
    pd->graphics->freeBitmap(PrevLevel);
    pd->graphics->freeBitmap(NextLevel);
    pd->graphics->freeBitmap(Text);
    pd->graphics->freeBitmap(Background);
    CStageBlock_destroy(StageBlock);
    CSpaceShip_destroy(SpaceShip);
    CFairy_Destroy(Fairy);
    CCloud_Destroy(Cloud1);
    CCloud_Destroy(Cloud2);
    CCloud_Destroy(Cloud3);
    CCloud_Destroy(Cloud4);
    CPlayer_Destroy(Player);
}

void NextStageLevel1to35(void)
{
    if (GameState == GSNextStageInit)
    {
        NextStageLevel1to35Init();
        GameState -= GSInitDiff;
    }

    if (GameState == GSNextStage)
    {
        if (((currButtons & kButtonA) && !(prevButtons & kButtonA)) ||
            ((currButtons & kButtonB) && !(prevButtons & kButtonB)) ||
            ((currButtons & kButtonUp) && !(prevButtons & kButtonUp)))
        {
            if (CPlayer_GetX(Player) > 265)
                Player->State = EnterBuilding;
            if (CPlayer_GetX(Player) < 32)
                Player->State = EnterBuilding;
        }

        pd->graphics->clear(kColorBlack);
        pd->graphics->setBackgroundColor(kColorBlack);
        pd->graphics->setClipRect(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT);

        pd->graphics->drawBitmap(Background, 0, 0, kBitmapUnflipped);
        CCloud_Move(Cloud1);
        CCloud_Draw(Cloud1);
        CCloud_Move(Cloud2);
        CCloud_Draw(Cloud2);
        CCloud_Move(Cloud3);
        CCloud_Draw(Cloud3);
        CCloud_Move(Cloud4);
        CCloud_Draw(Cloud4);

        if (!BridgeShown)
        {
            if (!BridgeDrawing)
            {
                if (CPlayer_GetX(Player) > 92)
                {
                    BridgeDrawing = true;
                    playBridgeSound();
                }
            }
            else
            {
                BridgeDrawnWidth = BridgeDrawnWidth + 5;
                int frameIdx = BridgeDrawnWidth / 5;
                if (frameIdx >= 23)
                {
                    frameIdx = 23;
                    BridgeDrawing = false;
                    BridgeShown = true;
                }
                LCDBitmap* frame = pd->graphics->getTableBitmap(BridgeFrames, frameIdx);
                if (frame)
                    pd->graphics->drawBitmap(frame, 111, 188, kBitmapUnflipped);
            }
        }
        else
        {
            pd->graphics->drawBitmap(Bridge, 111, 188, kBitmapUnflipped);
        }
        CPlayer_Move(Player);
        CPlayer_Draw(Player);
        switch (Level)
        {
            case 1:
            case 2:
            case 3:
            case 4:
            case 5:
            case 6:
            case 8:
            case 9:
            case 11:
            case 35:
                CFairy_Draw(Fairy);

                if ((Player->State != LookingUp) && (!Fairy->Hidden) && (CPlayer_GetX(Player) + CPlayer_GetWidth(Player) >= CFairy_GetX(Fairy)))
                {
                    playElfSound();
                    Fairy->Hidden = true;
                    Player->State = LookingUp;
                }
                if (Player->State == LookingUp)
                {
                    CStageBlock_Draw(StageBlock);
                    CStageBlock_Move(StageBlock);
                    if (CStageBlock_GetY(StageBlock) + CStageBlock_GetHeight(StageBlock) >= CPlayer_GetY(Player))
                    {
                        Player->State = Waiting;
                        StageBlock->Hidden = true;
                    }
                }
                break;
        }

        CSpaceShip_Move(SpaceShip);
        int textw = pd->graphics->getTextWidth(Mini2X, LevelPasswords[Level], strlen(LevelPasswords[Level]), kASCIIEncoding, 0);
        if (CSpaceShip_GetX(SpaceShip) > (WINDOW_WIDTH >> 1) - (textw >> 1))
        {
            pd->graphics->fillRect((WINDOW_WIDTH >> 1) - (textw >> 1) - 2, 32, textw + 4, 20, kColorWhite);
            pd->graphics->pushContext(NULL);
            pd->graphics->setFont(Mini2X);
            pd->graphics->drawText(LevelPasswords[Level], strlen(LevelPasswords[Level]), kASCIIEncoding, (WINDOW_WIDTH >> 1) - (textw >> 1), 34);
            pd->graphics->popContext();
        }
        CSpaceShip_Draw(SpaceShip);

        pd->graphics->pushContext(NULL);
        pd->graphics->setFont(Ash);
        int[16] ChrLevel;
        strcpy(ChrLevel, "");
        appendZeroPadded2(ChrLevel, Level + 1);
        pd->graphics->drawText(ChrLevel, strlen(ChrLevel), kASCIIEncoding, 270, 110);

        strcpy(ChrLevel, "");
        appendZeroPadded2(ChrLevel, Level);
        pd->graphics->drawText(ChrLevel, strlen(ChrLevel), kASCIIEncoding, 31, 110);
        pd->graphics->popContext();

        if (Player->State == EnteredBuilding)
        {
            if (CPlayer_GetX(Player) > 265)
                Level++;
            GameState = GSGameInit;
        }
    }

    if (GameState != GSNextStage)
        NextStageLevel1to35DeInit();
}

void NextStageLevel0Init(void)
{
    BridgeShown = false;
    BridgeDrawing = false;
    BridgeDrawnWidth = 0;
    CreateOtherMenuItems();
    Player = CPlayer_Create(225, 167, 225, 268);
    Cloud1 = CCloud_Create(259, 15, -0.40, Big);
    Cloud2 = CCloud_Create(185, 45, -0.25, Small);
    Cloud3 = CCloud_Create(134, 7, -0.40, Big);
    Cloud4 = CCloud_Create(50, 50, -0.25, Small);
    Background = loadImageAtPath("graphics/betweenstagelevel1");
    SelectMusic(musStage);
}

void NextStageLevel0DeInit(void)
{
    pd->graphics->freeBitmap(Text);
    pd->graphics->freeBitmap(Background);
    CPlayer_Destroy(Player);
    CCloud_Destroy(Cloud1);
    CCloud_Destroy(Cloud2);
    CCloud_Destroy(Cloud3);
    CCloud_Destroy(Cloud4);
}

void NextStageLevel0(void)
{
    if (GameState == GSNextStageInit)
    {
        NextStageLevel0Init();
        GameState -= GSInitDiff;
    }

    if (((currButtons & kButtonA) && !(prevButtons & kButtonA)) ||
        ((currButtons & kButtonB) && !(prevButtons & kButtonB)) ||
        ((currButtons & kButtonUp) && !(prevButtons & kButtonUp)))
    {
        if (CPlayer_GetX(Player) > 265)
            Player->State = EnterBuilding;
    }
    pd->graphics->clear(kColorBlack);
    pd->graphics->setBackgroundColor(kColorBlack);
    pd->graphics->setClipRect(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT);
    pd->graphics->drawBitmap(Background, 0, 0, kBitmapUnflipped);

    pd->graphics->pushContext(NULL);
    pd->graphics->setFont(Ash);
    int[16] ChrLevel;
    strcpy(ChrLevel, "");
    appendZeroPadded2(ChrLevel, Level + 1);
    pd->graphics->drawText(ChrLevel, strlen(ChrLevel), kASCIIEncoding, 270, 110);
    pd->graphics->popContext();

    CCloud_Move(Cloud1);
    CCloud_Draw(Cloud1);
    CCloud_Move(Cloud2);
    CCloud_Draw(Cloud2);
    CCloud_Move(Cloud3);
    CCloud_Draw(Cloud3);
    CCloud_Move(Cloud4);
    CCloud_Draw(Cloud4);
    CPlayer_Move(Player);
    CPlayer_Draw(Player);
    if (Player->State == EnteredBuilding)
    {
        if (CPlayer_GetX(Player) > 265)
            Level++;
        GameState = GSGameInit;
    }

    if (GameState != GSNextStage)
        NextStageLevel0DeInit();
}
