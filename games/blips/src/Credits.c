/* *****************************************************************************
*  games/blips/src/Credits.c                                                  *
*  --------------------------------------------------------------------------- *
*  Port of the original Credits.c. `pd->system->formatString(...)` -> manual    *
*  `strcpy`/`strcat` (no varargs at all on this platform). The third line       *
*  originally showed the CURRENT pack's own real, per-pack author (parsed at    *
*  runtime from the `.bip` text pack's own `author:` header) - that metadata    *
*  doesn't exist for the baked binary levels this port uses instead (see        *
*  GameFuncs.c's own header comment for the full reasoning), so it's replaced   *
*  with the selected pack's display name plus the real overall level authors    *
*  (from the real upstream README: Bryant Brownell, Landon Brownell, Caryn      *
*  Brownell, The PocoMan Team) instead of a per-pack lookup.                    *
***************************************************************************** */

int[100] CreditsTekst;
int[100] CreditsTekst2;
int[150] CreditsTekst3;

void CreditsInit( void )
{
    SelectMusic( musTitle );
    strcpy( CreditsTekst, "Blips was created by Willems Davy (2006-2025)\nHttps://joyrider3774.itch.io" );
    strcpy( CreditsTekst2, "Original games by Bryant Brownell\nLandon Brownell, Caryn Brownell,\nThe PocoMan Team" );
    strcpy( CreditsTekst3, "Levelpack: " );
    strcat( CreditsTekst3, PackDisplayNames[SelectedLevelPack] );
}

void Credits( void )
{
    if (GameState == GSCreditsInit)
    {
        CreditsInit();
        GameState = GSCredits;
    }

    if (((currButtons & kButtonA) && !(prevButtons & kButtonA)) ||
        ((currButtons & kButtonB) && !(prevButtons & kButtonB)))
    {
        playMenuBackSound();
        GameState = GSTitleScreenInit;
    }
    pd->graphics->drawBitmap( IMGTitleScreen, 0, 0, kBitmapUnflipped );
    pd->graphics->fillRect( 40 * UI_WIDTH_SCALE, 70 * UI_HEIGHT_SCALE, 240 * UI_WIDTH_SCALE, 100 * UI_HEIGHT_SCALE, kColorWhite );
    pd->graphics->drawRect( 40 * UI_WIDTH_SCALE, 70 * UI_HEIGHT_SCALE, 240 * UI_WIDTH_SCALE, 100 * UI_HEIGHT_SCALE, kColorBlack );
    pd->graphics->drawRect( 42 * UI_WIDTH_SCALE, 72 * UI_HEIGHT_SCALE, 237 * UI_WIDTH_SCALE, 97 * UI_HEIGHT_SCALE, kColorBlack );

    drawText( font, CreditsTekst, strlen(CreditsTekst), kASCIIEncoding, 45*UI_WIDTH_SCALE, 75*UI_HEIGHT_SCALE );
    drawText( font, CreditsTekst2, strlen(CreditsTekst2), kASCIIEncoding, 45 * UI_WIDTH_SCALE, 107 * UI_HEIGHT_SCALE );
    drawText( font, CreditsTekst3, strlen(CreditsTekst3), kASCIIEncoding, 45 * UI_WIDTH_SCALE, 148 * UI_HEIGHT_SCALE );

    printTitleInfo();
}
