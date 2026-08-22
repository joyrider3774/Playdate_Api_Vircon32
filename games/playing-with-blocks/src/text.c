/* *****************************************************************************
*  games/playing-with-blocks/src/text.c                                       *
*  --------------------------------------------------------------------------- *
*  Port of the original src/text.c. Dialect changes from upstream:            *
*   - `SYS->formatString(&path, FONT_PATH, size)` (variadic, doesn't exist on *
*     this platform at all - see pd_api_sys.h's own header comment) replaced  *
*     with manual string building via Vircon32's real `itoa()` (string.h),   *
*     concatenating "fonts/public-pixel/PublicPixel-" + the point size +     *
*     "pt" - the exact same path string src/vircon_assets.c registers each   *
*     of the 8 real fonts under, so getFontForSize()'s lookup still resolves *
*     to a real registered font for every size this game actually uses (8,   *
*     9, 10, 11, 12, 14, 16, 18).                                             *
*   - `typedef struct LoadedFont {...} LoadedFont;` (self-referential,       *
*     `struct LoadedFont* next;`) becomes a bare, non-typedef'd struct        *
*     definition - the self-reference (`LoadedFont* next;`, no `struct`      *
*     keyword) works directly inside the struct's own body, confirmed        *
*     against a standalone probe before writing this file (see              *
*     games/playing-with-blocks/README.md).                                  *
*   - `static` dropped (globals and the getFontForSize() helper) - see       *
*     src/game.c's header comment for why.                                   *
*   - `const char*` -> `int*`, `size_t` -> `int`.                            *
*   - Local variables that shadowed this file's own `textWidth`/`textHeight` *
*     GLOBAL FUNCTIONS (upstream's `int textWidth = ...` inside              *
*     textDrawCentered) were renamed (`measuredWidth`/`measuredHeight`) -    *
*     this dialect's flat, static-less namespace makes shadowing a global    *
*     function name with a same-named local variable a real risk, not just   *
*     a style nit, so it was avoided rather than tested.                     *
*   - Ternary operators (`textColor == kTextColorBlack ? kDrawModeFillBlack  *
*     : kDrawModeFillWhite`, both draw functions) -> if/else - this dialect  *
*     has no ternary operator at all (confirmed during the KaesuGaesu port). *
***************************************************************************** */

#define FONT_PATH_PREFIX "fonts/public-pixel/PublicPixel-"
#define FONT_PATH_SUFFIX "pt"

struct LoadedFont
{
    int points;
    LCDFont* font;
    LoadedFont* next;
};

LoadedFont* loadedHead = NULL;
LoadedFont* loadedTail = NULL;

// Return a reference to a font based on the size
LCDFont* getFontForSize( int size )
{
    // Return font if it's already loaded
    if( loadedHead != NULL )
    {
        for( LoadedFont* current = loadedHead; current != NULL; current = current->next )
        {
            if( current->points == size )
            {
                return current->font;
            }
        }
    }

    // If we're here then the font hasn't been loaded yet
    int[64] sizeStr;
    int[128] path;

    itoa( size, sizeStr, 10 );

    strcpy( path, FONT_PATH_PREFIX );
    strcat( path, sizeStr );
    strcat( path, FONT_PATH_SUFFIX );

    LCDFont* font = assetLoadFont( path );

    // Add the newly loaded font to the list
    if( font != NULL )
    {
        LoadedFont* loadedFont = SYS->realloc( NULL, sizeof( LoadedFont ) );
        loadedFont->font = font;
        loadedFont->points = size;
        loadedFont->next = NULL;

        if( loadedTail == NULL )
        {
            loadedHead = loadedFont;
            loadedTail = loadedFont;
        }
        else
        {
            loadedTail->next = loadedFont;
            loadedTail = loadedFont;
        }
    }

    return font;
}

// Draw text on the screen at the given position
void textDraw( int* str, int x, int y, int fontSize, int textColor )
{
    LCDFont* font = getFontForSize( fontSize );

    if( font != NULL )
    {
        int drawMode = kDrawModeFillWhite;
        if( textColor == kTextColorBlack )
        {
            drawMode = kDrawModeFillBlack;
        }

        GFX->setFont( font );
        GFX->setDrawMode( drawMode );
        GFX->drawText( str, strlen( str ), kASCIIEncoding, x, y );
        GFX->setDrawMode( kDrawModeCopy );
    }
}

// Draw text on the screen in the given position centered within the bounds given
void textDrawCentered( int* str, int x, int y, int width, int height, int fontSize, int textColor )
{
    LCDFont* font = getFontForSize( fontSize );

    if( font != NULL )
    {
        // Determine the height and width of the rendered text so we can center it within the box
        int measuredWidth = GFX->getTextWidth( font, str, strlen( str ), kASCIIEncoding, 0 );
        int measuredHeight = GFX->getFontHeight( font );

        int centeredX = x + ( width / 2 ) - ( measuredWidth / 2 );
        int centeredY = y + ( height / 2 ) - ( measuredHeight / 2 );

        // Write the text
        int drawMode = kDrawModeFillWhite;
        if( textColor == kTextColorBlack )
        {
            drawMode = kDrawModeFillBlack;
        }

        GFX->setFont( font );
        GFX->setDrawMode( drawMode );
        GFX->drawText( str, strlen( str ), kASCIIEncoding, centeredX, centeredY );
        GFX->setDrawMode( kDrawModeCopy );
    }
}

// Get draw height of text in font used by the given font size
int textHeight( int fontSize )
{
    LCDFont* font = getFontForSize( fontSize );

    return GFX->getFontHeight( font );
}

// Get draw width of text in font used by the given font size
int textWidth( int* str, int len, int fontSize )
{
    LCDFont* font = getFontForSize( fontSize );

    return GFX->getTextWidth( font, str, len, kASCIIEncoding, 0 );
}
