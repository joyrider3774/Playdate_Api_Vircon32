/* *****************************************************************************
*  games/worm/src/Worm.c                                                      *
*  --------------------------------------------------------------------------- *
*  Port of the original Worm.c. Dialect changes from upstream (all classes    *
*  already established across this project's prior ports, see                *
*  games/worm/README.md for the full rundown):                               *
*   - `#include <pd_api.h>` (angle brackets) -> `#include "pd_api.h"` (no     *
*     angle-bracket includes on this platform at all). Dropped               *
*     `<string.h>`/`<stdbool.h>` (unused beyond what's already pulled in).    *
*   - `0b10101010`-style binary literals (the 3 LCDPattern globals) -> hex -  *
*     this dialect has no binary literal syntax at all (confirmed during the  *
*     pdxlander port).                                                       *
*   - `typedef struct {...} SDL_FRect;` / `typedef struct {...} SDL_Point;`   *
*     (anonymous structs, no tag at all) -> bare, non-typedef'd TAGGED        *
*     structs (`struct SDL_FRect {...};`) - this dialect rejects a fully      *
*     anonymous struct outright, and the bare tag is directly usable as a     *
*     type once defined anyway, so no typedef was needed either.             *
*   - Global arrays (`tunnelParts`/`playerTrail`/`obstacles`/`collectibles`)  *
*     use this project's own `Type[N] name` declaration order.                *
*   - `const char*` -> `int*`, `size_t` -> `int` throughout.                  *
*   - `(LCDColor)kColorGreyN` -> `(LCDColor)&kColorGreyN[0]` (matches         *
*     games/pdxlander's own established LCDPattern-to-LCDColor cast idiom -   *
*     an implicit array-decay-then-cast-to-int doesn't compile in one step    *
*     here).                                                                  *
*   - `pd->system->addMenuItem(..., menuItemCallback, ...)` -> `&menuItemCallback` *
*     (mandatory `&function` for every callback registration).               *
*   - `pd->system->formatString(...)` (doesn't exist on this platform at all  *
*     - see pd_api_sys.h's own header comment) -> Vircon32's real `itoa()`    *
*     plus manual `strcpy`/`strcat` into small fixed stack buffers. Every     *
*     `pd->system->realloc(Text, 0)` cleanup call that went with the old      *
*     heap-allocated `formatString` result is gone too - a stack buffer      *
*     needs no free.                                                         *
*   - **`drawTextColor()` was substantially rewritten, not just syntax-       *
*     converted** - see this file's own comment on that function, and        *
*     src/vircon_assets.c's header comment, for the full reasoning: this     *
*     shim's pushContext target doesn't support drawText at all (a           *
*     documented, deliberate no-op), so upstream's mask-compositing trick    *
*     for colored text can't work here. Since every call site in this game   *
*     only ever asks for plain white text on this game's black background,   *
*     the font's own baked ink color was recolored to white at bake time     *
*     instead (see vircon_assets.c) and `drawTextColor()` now just calls     *
*     `drawText()` directly - the `color`/`inverted` parameters are kept in   *
*     the signature (so no call site needed editing) but are no longer used. *
*   - `checkCollision()`'s 4 ternary expressions (a plain max/min AABB        *
*     intersection test) -> if/else - no ternary operator on this platform    *
*     at all (established since the KaesuGaesu port).                        *
***************************************************************************** */

LCDPattern kColorGrey = {
    // Bitmap
    0xAA,
    0x55,
    0xAA,
    0x55,
    0xAA,
    0x55,
    0xAA,
    0x55,

    // Mask
    0xFF,
    0xFF,
    0xFF,
    0xFF,
    0xFF,
    0xFF,
    0xFF,
    0xFF,
};

LCDPattern kColorGrey2 = {
    // Bitmap
    0x88,
    0x44,
    0x22,
    0x11,
    0x88,
    0x44,
    0x22,
    0x11,

    // Mask
    0xFF,
    0xFF,
    0xFF,
    0xFF,
    0xFF,
    0xFF,
    0xFF,
    0xFF,
};

LCDPattern kColorGrey3 = {
    // Bitmap
    0xEE,
    0x77,
    0xBB,
    0xDD,
    0xEE,
    0x77,
    0xBB,
    0xDD,

    // Mask
    0xFF,
    0xFF,
    0xFF,
    0xFF,
    0xFF,
    0xFF,
    0xFF,
    0xFF,
};

struct SDL_FRect
{
    int x;
    int y;
    int w;
    int h;
};

struct SDL_Point
{
    int x;
    int y;
};


PlaydateAPI* pd;
PDButtons currButtons, prevButtons;

int score = 0, numTunnelSections = 0, numVisibleTunnelSections = 0, selSeed = 0, seed = 1, tunnelPlayableGap = StartTunnelPlayableGap, obstacleCount = 0, collectibleCount = 0, tunnelSpeed = StartTunnelSpeed;
int gameMode = 0, speedTarget = StartSpeedTarget, startDelay=0, MaxObstacles = 4, MaxCollectibles = 3;
float player_y = 250, playerSpeed = 0;
SDL_FRect[ScreenWidth*2 + OffScreenTunnelSections * 2] tunnelParts; // in case spacing is 1
SDL_Point[ScreenWidth] playerTrail;
SDL_FRect[10] obstacles;
SDL_FRect[10] collectibles;
bool playing = false;


LCDFont* MonoFont;
bool showfps = false;

void setPDPtr( PlaydateAPI* p ) {
    pd = p;
}

int randint( int min, int max )
{
    return (rand() % (max - min)) + min;
}

//intersection check instead of fully inside
// (rewritten off ternary - no ternary operator on this platform at all,
// established since the KaesuGaesu port)
int checkCollision( SDL_FRect* r1, SDL_FRect* r2 )
{
    int x_left = r1->x;
    if( r2->x > x_left ) x_left = r2->x;

    int x_right = r1->x + r1->w;
    int r2_right = r2->x + r2->w;
    if( r2_right < x_right ) x_right = r2_right;

    int y_top = r1->y;
    if( r2->y > y_top ) y_top = r2->y;

    int y_bottom = r1->y + r1->h;
    int r2_bottom = r2->y + r2->h;
    if( r2_bottom < y_bottom ) y_bottom = r2_bottom;

    return ((x_right >= x_left) && (y_bottom >= y_top));
}

// see this file's own header comment for why this no longer builds a
// pushContext'd mask bitmap - `color`/`inverted` are kept as parameters
// (every call site already passes them) but are no longer used
void drawTextColor( LCDFont* font, int* text, int len, PDStringEncoding encoding, int x, int y, LCDColor color, bool inverted )
{
    pd->graphics->setFont( font );
    pd->graphics->drawText( text, len, encoding, x, y );
}

void drawObstacles()
{
    //set cyan color
    for(int i = 0; i < obstacleCount; i++)
        //don't draw not used obstacles
        if((obstacles[i].x > -ObstacleWidth) && (obstacles[i].y > 0))
            pd->graphics->fillRect(obstacles[i].x, obstacles[i].y, obstacles[i].w, obstacles[i].h, (LCDColor)&kColorGrey3[0]);
}

void moveObstacles()
{
    //for each obstacle
    for (int i = 0; i < obstacleCount; i++)
        //move it at tunnelSpeed
        obstacles[i].x -= tunnelSpeed;

    //when have all obstacles on screen
    if (obstacleCount == MaxObstacles)
    {
        //for each obstacle
        for (int i = 0; i < obstacleCount; i++)
        {
            //if obstacle goes of screen to the left
            if(obstacles[i].x + obstacles[i].w < 0 )
            {
                //erase it from the array by moving all other obstalces one position down
                for (int j = 0; j < obstacleCount; j++)
                {
                    obstacles[j].x = obstacles[j+1].x;
                    obstacles[j].y = obstacles[j+1].y;
                }

                //and create a new obstacle at the right side of the screen
                obstacles[obstacleCount-1].x =  ScreenWidth;
                obstacles[obstacleCount-1].y =  tunnelParts[numVisibleTunnelSections*2].h + randint(ObstacleSpaceFromTunnel, tunnelPlayableGap - ObstacleHeight - 2*ObstacleSpaceFromTunnel);
                obstacles[obstacleCount-1].w = ObstacleWidth;
                obstacles[obstacleCount-1].h = ObstacleHeight;
            }
        }
    }

    //when we have no obstacles or the last added obstacle is smaller than the spacing between obstacles from right side of screen
    if ((obstacleCount == 0) || ((obstacleCount > 0) && (obstacleCount < MaxObstacles) && (obstacles[obstacleCount-1].x < ScreenWidth - (ScreenWidth / MaxObstacles))))
    {
        //add a new obstacles
        obstacles[obstacleCount].x =  ScreenWidth;
        obstacles[obstacleCount].y =  tunnelParts[numVisibleTunnelSections*2].h + randint(ObstacleSpaceFromTunnel, tunnelPlayableGap - ObstacleHeight - 2* ObstacleSpaceFromTunnel);
        obstacles[obstacleCount].w = ObstacleWidth;
        obstacles[obstacleCount].h = ObstacleHeight;
        obstacleCount++;
    }
}

void drawCollectibles()
{
    //set yellow color
    for(int i = 0; i < collectibleCount; i++)
        //don't draw not used collectible
        if((collectibles[i].x > 0) && (collectibles[i].y > 0))
            pd->graphics->fillRect(collectibles[i].x, collectibles[i].y, collectibles[i].w, collectibles[i].h, kColorWhite);
}

void moveCollectibles()
{
    //for each collectible
    for (int i = 0; i < collectibleCount; i++)
        //move it at tunnelSpeed
        collectibles[i].x -= tunnelSpeed;

    //when we have no collectible or the last added collectible is smaller than the spacing between collectible from right side of screen
    if ((collectibleCount == 0) || ((collectibleCount > 0) && (collectibleCount < MaxCollectibles) && (collectibles[collectibleCount-1].x < ScreenWidth - ((ScreenWidth - player_x) / MaxCollectibles))))
    {
        //add a new collectible
        collectibles[collectibleCount].x =  ScreenWidth;
        collectibles[collectibleCount].y =  tunnelParts[numVisibleTunnelSections*2].h + randint(CollectibleSpaceFromTunnel, tunnelPlayableGap - CollectibleHeight - 2 * CollectibleSpaceFromTunnel);
        collectibles[collectibleCount].w = CollectibleWidth;
        collectibles[collectibleCount].h = CollectibleHeight;
        collectibleCount++;
    }
}


void drawPlayer()
{
    //set yellow color
    pd->graphics->fillRect(player_x - 1, (int)(player_y) - 1, 3, 3, kColorWhite);
    for (int x = 0; x <=  player_x; x++)
    {
        //don't draw not used array pieces
        if ((playerTrail[x].y > 0) && (playerTrail[x].x > 0))
        {
            pd->graphics->fillRect(playerTrail[x].x - 1, playerTrail[x].y - 1, 3, 3, kColorWhite);
            if (x > 0)
                if ((playerTrail[x-1].y > 0) && (playerTrail[x-1].x > 0))
                    for (int y = 0; y < PlayerWidthHeight+1; y++)
                        pd->graphics->drawLine(playerTrail[x].x, playerTrail[x].y - 2 + y, (int)playerTrail[x - 1].x, (int)playerTrail[x - 1].y - 2 + y, 1, kColorWhite);
        }
    }
}

void movePlayer()
{
    if((currButtons & kButtonA) || (currButtons & kButtonB))
        playerSpeed += Gravity;
    else
        playerSpeed -= Gravity;

    player_y -= playerSpeed;

    //add position to player trail
    for (int x = 0; x <=  player_x; x++)
    {
        playerTrail[x].x = playerTrail[x+1].x-tunnelSpeed;
        playerTrail[x].y = playerTrail[x+1].y;
    }
    playerTrail[player_x].x = player_x;
    playerTrail[player_x].y = (int)player_y;

    SDL_FRect playerRect;
    playerRect.x = player_x -2;
    playerRect.y = (int)player_y -2;
    playerRect.w = PlayerWidthHeight;
    playerRect.h = PlayerWidthHeight;


    int playerTunnelSection = player_x / tunnelSectionWidth*2;
    //player is inside tunnel section
    for (int i = playerTunnelSection -4; i <= playerTunnelSection + 4; i++)
    {
        if (checkCollision(&playerRect, &tunnelParts[i]))
            playing = false;
    }

    //player is inside obstacle
    for (int i = 0; i < MaxObstacles; i++)
    {
        if (checkCollision(&playerRect, &obstacles[i]))
            playing = false;
    }


    for (int i = 0; i < MaxCollectibles; i++)
    {
        //player is inside collectible (added )
        if (checkCollision(&playerRect, &collectibles[i]))
        //debug
        //if (player_x > collectibles[i].x + collectibles[i].w)
        {
            //erase it from the array by moving all other obstalces one position down
            for (int j = 0; j < collectibleCount; j++)
            {
                collectibles[j].x = collectibles[j+1].x;
                collectibles[j].y = collectibles[j+1].y;
            }

            //and create a new obstacle at the right side of the screen
            if (collectibleCount > 0)
            {
                collectibles[collectibleCount - 1].x = ScreenWidth;
                collectibles[collectibleCount - 1].y = tunnelParts[numVisibleTunnelSections * 2].h + randint(CollectibleSpaceFromTunnel, tunnelPlayableGap - CollectibleHeight - 2 * CollectibleSpaceFromTunnel);
                collectibles[collectibleCount - 1].w = CollectibleWidth;
                collectibles[collectibleCount - 1].h = CollectibleHeight;
            }
        }

        //collectible is futher away than playerx (player missed to pick it up)
        if (player_x - (10/ScaleFactor) > collectibles[i].x + collectibles[i].w)
            playing = false;
    }

    //player is out of bounds
    if ((player_y < 0) || (player_y > ScreenHeight))
        playing = false;

    //debug
    //playing = true;
}

void createTunnel()
{
    //grab a height
    int top_height =  randint(0, tunnelPlayableGap);

    for(int i = 0; i <= numTunnelSections; i++)
    {
        //grab a height based on previous height with tunnelSpacer deviation of height
        top_height = randint(top_height - tunnelSpacer, top_height + tunnelSpacer);

        //make sure it does not exceed our playable gap
        if (top_height < 0)
            top_height = 0;
        else
        {
            if (top_height > tunnelPlayableGap)
                top_height = tunnelPlayableGap;
        }

        //set player y position based on tunnel section where player is
        if((i * tunnelSectionWidth <= player_x) && ((i+1) * tunnelSectionWidth >= player_x))
            player_y = (float)(top_height + tunnelPlayableGap / 2);

        //top of tunnel
        tunnelParts[i*2].x = i * tunnelSectionWidth;
        tunnelParts[i*2].y = 0;
        tunnelParts[i*2].w = tunnelSectionWidth;
        tunnelParts[i*2].h = top_height;

        //bottom of tunnel
        tunnelParts[i*2+1].x = i * tunnelSectionWidth;
        tunnelParts[i*2+1].y = top_height + tunnelPlayableGap;
        tunnelParts[i*2+1].w = tunnelSectionWidth;
        tunnelParts[i*2+1].h = ScreenHeight - top_height - tunnelPlayableGap;
    }
}

void drawTunnel()
{
    //set green color
    for(int i = 0; i <= numTunnelSections * 2; i += 2)
    {
        pd->graphics->fillRect(tunnelParts[i].x, tunnelParts[i].y, tunnelParts[i].w, tunnelParts[i].h, kColorWhite);
        pd->graphics->fillRect(tunnelParts[i+1].x, tunnelParts[i+1].y, tunnelParts[i+1].w, tunnelParts[i+1].h, kColorWhite);
    }
}

void moveTunnel()
{
    //for every tunnel section
    for(int j = 0; j <= numTunnelSections; j++)
    {
        //move top & bottom tunnel part
        tunnelParts[j*2].x = tunnelParts[j*2].x - tunnelSpeed;
        tunnelParts[j*2+1].x = tunnelParts[j*2+1].x - tunnelSpeed;
    }

    bool increaseTunnelSpeed = false;

    for (int j = 0; j < numTunnelSections * 2; j++)
    {

        //if tunnel section are back on screen, break out of loop
        //tunnel sections are kept from left to right (lowest x)
        if (tunnelParts[j].x + tunnelSectionWidth >= 0)
            break;
        else
        //if left most tunnel sections is offscreen on the left
        {
            //erase that section from the arrray by moving all other section down in the array
            for (int i = 0; i <= numTunnelSections;i++)
            {
                tunnelParts[i*2].x = tunnelParts[i*2+2].x;
                tunnelParts[i*2].y = tunnelParts[i*2+2].y;
                tunnelParts[i*2].w = tunnelParts[i*2+2].w;
                tunnelParts[i*2].h = tunnelParts[i*2+2].h;
                tunnelParts[i*2+1].x = tunnelParts[i*2+3].x;
                tunnelParts[i*2+1].y = tunnelParts[i*2+3].y;
                tunnelParts[i*2+1].w = tunnelParts[i*2+3].w;
                tunnelParts[i*2+1].h = tunnelParts[i*2+3].h;
            }

            // create new piece at the end of the array
            int lastElement = numTunnelSections * 2;

            // place the new section exactly after the current rightmost
            int newX = tunnelParts[lastElement - 2].x + tunnelSectionWidth;

            // --- randomize top height (clamped as before) ---
            int top_height = randint(
                tunnelParts[lastElement - 2].h - tunnelSpacer,
                tunnelParts[lastElement - 2].h + tunnelSpacer
            );

            if (top_height < 0)
                top_height = 0;
            else
            {
                if (top_height > tunnelPlayableGap)
                    top_height = tunnelPlayableGap;
            }

            // --- assign new top & bottom tunnel parts ---
            tunnelParts[lastElement].x = newX;
            tunnelParts[lastElement].y = 0;
            tunnelParts[lastElement].w = tunnelSectionWidth;
            tunnelParts[lastElement].h = top_height;

            //bottom of tunnel
            tunnelParts[lastElement + 1].x = newX;
            tunnelParts[lastElement + 1].y = top_height + tunnelPlayableGap;
            tunnelParts[lastElement + 1].w = tunnelSectionWidth;
            tunnelParts[lastElement + 1].h = ScreenHeight - top_height - tunnelPlayableGap;

            //score increases with every section passed
            score += 1;
            if (seed < maxSeed)
            {
                if (score > save.highScores[gameMode * maxSeed + seed])
                    save.highScores[gameMode * maxSeed + seed] = score;
            }
            else if (score > save.highScores[gameMode * maxSeed])
                save.highScores[gameMode * maxSeed] = score;

            //make tunnel smaller
            if((gameMode == 0) || (gameMode == 3))
                if(tunnelPlayableGap > TunnelMinimumPlayableGap)
                    if(score % 4 == 0)
                        tunnelPlayableGap -= 1;

            //need to increase speed ?
            if((gameMode == 1) || (gameMode == 2) || (gameMode == 3))
                //if(tunnelSpeed < MaxTunnelSpeed)
                    if(score % (speedTarget) == 0)
                        increaseTunnelSpeed = true;
        }
    }

    if(increaseTunnelSpeed)
    {
        tunnelSpeed += 1;
        speedTarget *=2;
    }
}

void startGame(int mode)
{
    if (selSeed == 0)
    {
        srand(pd->system->getCurrentTimeMilliseconds());
        seed = randint(2, maxSeed);
    }
    else
    {
        if (selSeed == 1)
        {
            srand(pd->system->getCurrentTimeMilliseconds());
            seed = randint(2, pd->system->getCurrentTimeMilliseconds());
        }
        else
            seed = selSeed;
    }
    srand(seed);
    playerSpeed = 0;
    tunnelPlayableGap = StartTunnelPlayableGap;
    score = 0;
    obstacleCount = 0;
    collectibleCount = 0;
    playing = true;
    //otherwise too difficult
    if (gameMode == 4)
        tunnelSpeed = 1;
    else
        tunnelSpeed = StartTunnelSpeed;
    speedTarget = StartSpeedTarget;
    gameMode = mode;
    startDelay = (int)(60/FPSScaleFactor);
    if (gameMode == 0)
        MaxObstacles = 4;
    if (gameMode == 2)
        MaxObstacles = 2;
    if (gameMode == 4)
        MaxCollectibles = 3;
    //set some defaults in the arrays
    for(int i = 0; i < ScreenWidth + OffScreenTunnelSections; i++)
    {
        if(i < ScreenWidth)
        {
            playerTrail[i].x = 0;
            playerTrail[i].y = 0;
        }
        tunnelParts[i*2].x = 0;
        tunnelParts[i*2+1].x = 0;
        tunnelParts[i*2].w = 0;
        tunnelParts[i*2+1].w = 0;
        tunnelParts[i*2].h = 0;
        tunnelParts[i*2+1].h = 0;
        tunnelParts[i*2].y = 0;
        tunnelParts[i*2+1].y = 0;
    }
    for(int i = 0 ; i < MaxObstacles; i++)
    {
        obstacles[i].x = ScreenWidth;
        obstacles[i].y = 0;
        obstacles[i].w = 0;
        obstacles[i].h = 0;
    }

    for(int i = 0 ; i < MaxCollectibles; i++)
    {
        collectibles[i].x = ScreenWidth;
        collectibles[i].y = 0;
        collectibles[i].w = 0;
        collectibles[i].h = 0;
    }
    createTunnel();
}

void drawBackGround()
{
    pd->graphics->clear(kColorBlack);
}

void drawScreenBorder()
{
    // upstream leaves this entirely commented out (dead SDL code from
    // before the Playdate port) - left as-is
}

void menuItemCallback(void* userdata)
{

    for (int i = 0; i < MaxGameModes * maxSeed; i++)
        save.highScores[i] = 0;
    SaveSavedData();
}

void setupGame()
{
    srand(pd->system->getCurrentTimeMilliseconds());
    int* outErr = NULL;
    MonoFont = pd->graphics->loadFont("fonts/SpaceMono-Bold", &outErr);
    pd->graphics->setFont(MonoFont);
    pd->system->addMenuItem("Reset Scores", &menuItemCallback, NULL);
    LoadSavedData();
    srand(pd->system->getCurrentTimeMilliseconds());
    //these never change and are used a lot in above functions
    numVisibleTunnelSections = ScreenWidth / tunnelSectionWidth;
    numTunnelSections = numVisibleTunnelSections + OffScreenTunnelSections;
    createTunnel();
}

void terminateGame(void)
{

}

int mainLoop(void* ud)
{
    int result = 1;

    prevButtons = currButtons;
    pd->system->getButtonState(&currButtons, NULL, NULL);

    int[64] Text;
    int[64] Text2;
    int[16] numBuf;
    int[16] numBuf2;
    drawBackGround();
    drawTunnel();
    if((gameMode == 0) || (gameMode == 2))
        drawObstacles();
    if(gameMode == 4)
        drawCollectibles();
    drawPlayer();
    drawScreenBorder();
    if(playing)
    {
        if(startDelay == 0)
        {
            moveTunnel();
            if((gameMode == 0) || (gameMode == 2))
                moveObstacles();
            if(gameMode == 4)
                moveCollectibles();
            movePlayer();
            if (!playing)
            {
                SaveSavedData();
                pd->system->addMenuItem("Reset Scores", &menuItemCallback, NULL);
            }
        }
        else
        {
            int fh = pd->graphics->getFontHeight(MonoFont);
            startDelay--;
            if(startDelay > (20/FPSScaleFactor))
            {
                strcpy(Text2, "Playing GAME A");
                Text2[13] = 'A' + gameMode;
                int fw = pd->graphics->getTextWidth(MonoFont, Text2, strlen(Text2), kASCIIEncoding, 0);
                drawTextColor(MonoFont,Text2, strlen(Text2), kASCIIEncoding, (ScreenWidth - fw) >> 1, (ScreenHeight >> 1) - fh, kColorWhite, false);

                fw = pd->graphics->getTextWidth(MonoFont, "READY", strlen("READY"), kASCIIEncoding, 0);
                drawTextColor(MonoFont, "READY", strlen("READY"), kASCIIEncoding, (ScreenWidth - fw) >> 1, (ScreenHeight >> 1), kColorWhite, false);

            }
            else
            {
                if (startDelay > 1)
                {
                    int fw = pd->graphics->getTextWidth(MonoFont, "GO!", strlen("GO!"), kASCIIEncoding, 0);
                    drawTextColor(MonoFont, "GO!", strlen("GO!"), kASCIIEncoding, (ScreenWidth - fw) >> 1, (ScreenHeight - fh) >> 1, kColorWhite, false);
                }
            }

        }
    }
    else
    {
        int fw = pd->graphics->getTextWidth(MonoFont, "WORM", strlen("WORM"), kASCIIEncoding, 0);
        int fh = pd->graphics->getFontHeight(MonoFont);
        drawTextColor(MonoFont, "WORM", strlen("WORM"), kASCIIEncoding, (ScreenWidth - fw) >> 1, ScreenBorderWidth, kColorWhite, false);

        strcpy(Text, "Press A or B To Play GAME A");
        Text[26] = 'A' + gameMode;
        fw = pd->graphics->getTextWidth(MonoFont, Text, strlen(Text), kASCIIEncoding, 0);
        drawTextColor(MonoFont, Text, strlen(Text), kASCIIEncoding, (ScreenWidth - fw) >> 1, ScreenBorderWidth + 1 * fh + 10, kColorWhite, false);

        fw = pd->graphics->getTextWidth(MonoFont, "Press Direction To Change Mode", strlen("Press Direction To Change Mode"), kASCIIEncoding, 0);
        drawTextColor(MonoFont, "Press Direction To Change Mode", strlen("Press Direction To Change Mode"), kASCIIEncoding, (ScreenWidth - fw) >> 1, ScreenBorderWidth + 2 * fh + 10, kColorWhite, false);

        fw = pd->graphics->getTextWidth(MonoFont, "Pressing A or B Repeadetly", strlen("Pressing A or B Repeadetly"), kASCIIEncoding, 0);
        drawTextColor(MonoFont, "Pressing A or B Repeadetly", strlen("Pressing A or B Repeadetly"), kASCIIEncoding, (ScreenWidth - fw) >> 1, ScreenBorderWidth + 3 * fh + 20, kColorWhite, false);

        fw = pd->graphics->getTextWidth(MonoFont, "will keep the worm alive", strlen("will keep the worm alive"), kASCIIEncoding, 0);
        drawTextColor(MonoFont, "will keep the worm alive", strlen("will keep the worm alive"), kASCIIEncoding, (ScreenWidth - fw) >> 1, ScreenBorderWidth + 4 * fh + 20, kColorWhite, false);

        if((!(prevButtons & kButtonA) && (currButtons & kButtonA)) ||
            (!(prevButtons & kButtonB) && (currButtons & kButtonB)))
        {
            pd->system->removeAllMenuItems();
            startGame(gameMode);
        }

        if ((!(prevButtons & kButtonLeft) && (currButtons & kButtonLeft)))
        {
            gameMode--;
            if (gameMode < 0)
                gameMode = MaxGameModes -1;
        }

        if ((!(prevButtons & kButtonRight) && (currButtons & kButtonRight)))
        {
            gameMode++;
            if (gameMode > MaxGameModes -1)
                gameMode = 0;
        }

        if ((!(prevButtons & kButtonDown) && (currButtons & kButtonDown)))
        {
            selSeed -= 1;
            if(selSeed < 0)
                selSeed = maxSeed-1;
        }

        if ((!(prevButtons & kButtonUp) && (currButtons & kButtonUp)))
        {
            selSeed += 1;
            if(selSeed > maxSeed-1)
                selSeed = 0;
        }
    }
    if (selSeed == 0)
    {
        itoa(seed-1, numBuf, 10);
        strcpy(Text, "LVL:");
        strcat(Text, numBuf);
        strcat(Text, " Rnd1");
    }
    else
    {
        if (selSeed == 1)
        {
            itoa(seed-1, numBuf, 10);
            strcpy(Text, "LVL:");
            strcat(Text, numBuf);
            strcat(Text, " Rnd2");
        }
        else
        {
            itoa(selSeed-1, numBuf, 10);
            strcpy(Text, "LVL:");
            strcat(Text, numBuf);
        }
    }

    int w, h;
    h = pd->graphics->getFontHeight(MonoFont);
    w = pd->graphics->getTextWidth(MonoFont, Text, strlen(Text), kASCIIEncoding, 0);
    drawTextColor(MonoFont,Text, strlen(Text), kASCIIEncoding, ScreenBorderWidth + 1, ScreenHeight - h, kColorWhite, false);

    if (selSeed <= 1)
    {
        if (seed >= maxSeed)
        {
            itoa(score, numBuf, 10);
            itoa(save.highScores[gameMode * maxSeed], numBuf2, 10);
        }
        else
        {
            itoa(score, numBuf, 10);
            itoa(save.highScores[gameMode * maxSeed + seed], numBuf2, 10);
        }
    }
    else if (selSeed > 1)
    {
        itoa(score, numBuf, 10);
        itoa(save.highScores[gameMode * maxSeed + selSeed], numBuf2, 10);
    }
    strcpy(Text2, "S:");
    strcat(Text2, numBuf);
    strcat(Text2, " h:");
    strcat(Text2, numBuf2);

    w = pd->graphics->getTextWidth(MonoFont, Text2, strlen(Text2), kASCIIEncoding, 0);
    drawTextColor(MonoFont,Text2, strlen(Text2), kASCIIEncoding, ScreenWidth - 2 - ScreenBorderWidth - w, ScreenHeight - h, kColorWhite, false);

    if (showfps)
        pd->system->drawFPS(0, 0);
    return result;
}
