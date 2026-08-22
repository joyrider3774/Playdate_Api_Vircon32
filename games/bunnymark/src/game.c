/* *****************************************************************************
*  games/bunnymark/src/game.c                                                 *
*  --------------------------------------------------------------------------- *
*  Port of the original game.c. Dialect changes from upstream (all classes    *
*  already established across this project's prior ports - see               *
*  games/bunnymark/README.md for the full rundown):                          *
*   - Dropped `<stdlib.h>`/`<stdio.h>`/`<stdbool.h>` (unused - `bool` comes   *
*     from this platform's own stdbool.h equivalent already pulled in        *
*     transitively, `rand`/`srand` come from Vircon32's own math.h/misc.h -   *
*     see below).                                                            *
*   - `static` dropped from every global/helper - unsupported on this        *
*     platform (VIRCON32_C_DIALECT.md SS11). None of this file's helper       *
*     names collide with anything elsewhere in this small, single-file       *
*     game, so no renaming was needed.                                       *
*   - `typedef struct Vector2 {...} Vector2;` / `typedef struct Bunny {...}   *
*     Bunny;` (anonymous structs) -> bare, non-typedef'd tags - the bare tag  *
*     is directly usable as a type once defined (VIRCON32_C_DIALECT.md's     *
*     "struct is a definition-only keyword" rule). Neither struct is ever    *
*     passed by value across a function boundary (only accessed through      *
*     `bunnies[i].field` or a whole-array pointer), so no out-pointer        *
*     conversion was needed anywhere in this file - the simplest of every    *
*     port done in this project so far on that front.                       *
*   - `const char *path`/`const char *outErr` -> `int*` (strings are plain   *
*     int-arrays on this platform, `const` dropped project-wide).            *
*   - `pd->system->logToConsole("...%s...", path, ...)` (variadic, doesn't   *
*     exist here at all - see pd_api_sys.h's own header comment) -> manual   *
*     strcpy/strcat concatenation.                                           *
*   - `pd->system->formatString(&countText, "bunnies: %d", bunniesCount)`    *
*     (same reason) -> Vircon32's real `itoa()` into a small fixed stack     *
*     buffer - the upstream global `char *countText` (heap-allocated fresh   *
*     every frame by formatString, then freed) is gone entirely; a local     *
*     `int[32]` buffer in `drawBunnies()` replaces it, needing no alloc/free  *
*     at all any more.                                                       *
*   - `rand()`/`srand()` needed NO change at all - confirmed working         *
*     out-of-the-box on this platform (Vircon32's own math.h/misc.h), same   *
*     as games/kaesugaesu's own `App.c` already relies on.                   *
*                                                                              *
*  Not part of upstream, added for this port: `setupGame()` gains one        *
*  `pd->graphics->setFont(...)` call selecting a real registered             *
*  Asheville-Sans-14-Light (see src/vircon_assets.c's header comment for     *
*  why) - upstream never explicitly calls setFont anywhere, relying on real  *
*  Playdate hardware's own documented default system font for its           *
*  undecorated drawText()/drawFPS() calls. This shim's own default (no font  *
*  ever set) falls back to the Vircon32 BIOS font instead, which is a real,  *
*  working default but doesn't visually match what a real Playdate shows -   *
*  this one extra call makes the text look like the real device without     *
*  touching any of this game's own actual logic.                            *
***************************************************************************** */

#define MAX_BUNNIES 50000

PlaydateAPI* pd = NULL;

struct Vector2
{
    float x;
    float y;
};

struct Bunny
{
    Vector2 position;
    Vector2 speed;
};

Bunny* bunnies = NULL;
int bunniesCount = 0;
int pressed = 0;

// cached images
LCDBitmap* texBunny = NULL;


void setPDPtr( PlaydateAPI* p ) { pd = p; }

int isButtonDown( PDButtons button )
{
    PDButtons down;
    pd->system->getButtonState( NULL, &down, NULL );
    return down & button;
}

int isButtonPressed( PDButtons button )
{
    PDButtons pressed;
    pd->system->getButtonState( &pressed, NULL, NULL );
    return pressed & button;
}

int isButtonUp( PDButtons button )
{
    PDButtons up;
    pd->system->getButtonState( NULL, NULL, &up );
    return up & button;
}


LCDBitmap* loadImageAtPath( int* path )
{
    int[128] msg;
    strcpy( msg, "Loading image '" );
    strcat( msg, path );
    strcat( msg, "'" );
    pd->system->logToConsole( msg );

    int* outErr = NULL;
    LCDBitmap* img = pd->graphics->loadBitmap( path, &outErr );

    if( outErr != NULL )
    {
        strcpy( msg, "Error loading image at path '" );
        strcat( msg, path );
        strcat( msg, "': " );
        strcat( msg, outErr );
        pd->system->logToConsole( msg );
    }
    else
    {
        strcpy( msg, "Loaded image '" );
        strcat( msg, path );
        strcat( msg, "'" );
        pd->system->logToConsole( msg );
    }

    return img;
}

// game initialization
void setupGame( void )
{
    pd->system->logToConsole( "Setup Start" );
    srand( pd->system->getSecondsSinceEpoch( NULL ) );

    bunnies = pd->system->realloc( NULL, sizeof( Bunny ) * MAX_BUNNIES );

    texBunny = loadImageAtPath( "images/wabbit_alpha" );

    // NOT part of upstream - see this file's own header comment
    int* fontErr = NULL;
    pd->graphics->setFont( pd->graphics->loadFont( "fonts/Asheville-Sans-14-Light", &fontErr ) );

    bunniesCount = 0;
    pd->system->logToConsole( "Setup Done" );
}


void instantiateBunnies( int count )
{
    for( int i = 0; i < count; i++ )
    {
        if( bunniesCount < MAX_BUNNIES )
        {
            bunnies[bunniesCount].position.x = 200.0;
            bunnies[bunniesCount].position.y = 120.0;
            bunnies[bunniesCount].speed.x = (float)( rand() % 500 - 250 ) / 50.0;
            bunnies[bunniesCount].speed.y = (float)( rand() % 500 - 250 ) / 50.0;
            bunniesCount++;
        }
    }
}


void checkButtons( void )
{
    PDButtons pushed;
    PDButtons start;
    pd->system->getButtonState( &pushed, &start, NULL );

    pressed = ( isButtonDown( kButtonA ) || isButtonDown( kButtonB ) );
    if( isButtonDown( kButtonA ) )
    {
        instantiateBunnies( 1 );
    }
    if( isButtonDown( kButtonB ) )
    {
        instantiateBunnies( 100 );
    }
}


void updateBunnies( void )
{
    for( int i = 0; i < bunniesCount; i++ )
    {
        bunnies[i].position.x += bunnies[i].speed.x;
        bunnies[i].position.y += bunnies[i].speed.y;

        if( ( ( bunnies[i].position.x + 8 ) > 378 ) ||
            ( ( bunnies[i].position.x + 8 ) < 8 ) ) bunnies[i].speed.x *= -1;
        if( ( ( bunnies[i].position.y + 8 ) > 211 ) ||
            ( ( bunnies[i].position.y + 8 - 40 ) < 8 ) ) bunnies[i].speed.y *= -1;
    }
}


void drawBunnies( void )
{
    pd->graphics->clear( kColorWhite );

    for( int i = 0; i < bunniesCount; i++ )
    {
        pd->graphics->drawBitmap( texBunny, (int)bunnies[i].position.x, (int)bunnies[i].position.y, kBitmapUnflipped );
    }

    int rX = 0;
    int rY = 0;

    if( pressed )
    {
        rX = rand() % 4 - 2;
        rY = rand() % 4 - 2;
    }

    pd->graphics->drawRect( 5 + rX, 40 + rY, 390 + rX, 195 + rY, kColorBlack );

    pd->system->drawFPS( 10 + rX, 10 + rY );

    int[16] countNum;
    int[32] countText;
    itoa( bunniesCount, countNum, 10 );
    strcpy( countText, "bunnies: " );
    strcat( countText, countNum );

    pd->graphics->drawText( countText, strlen( countText ), kASCIIEncoding, 120 + rX, 10 + rY );
}


// main update function
int update( void* ud )
{
    checkButtons();
    updateBunnies();
    drawBunnies();

    return 1;
}
