/* *****************************************************************************
*  games/blips/src/GameFuncs.c                                                *
*  --------------------------------------------------------------------------- *
*  Port of the original GameFuncs.c, trimmed to match the slimmed-down         *
*  GameFuncs.h (see that file's own header comment for the full reasoning).    *
*                                                                              *
*   - `pd->system->formatString(...)` (doesn't exist on this platform at all,  *
*     no varargs) -> manual `strcpy`/`strcat` plus `appendInt()` (Vircon32's    *
*     real `itoa()` under the hood) everywhere a real `%d` substitution is      *
*     needed.                                                                 *
*   - `printTitleInfo()` is now a genuine no-op - the original branched on      *
*     whether the current pack was a `LevelPackFile` (show its real `author`   *
*     field, parsed from the pack's own text header) or a legacy on-disk       *
*     single-level-per-file pack (show a separately-loaded `credits.dat`'s      *
*     contents). Neither source of per-pack author text exists any more (the    *
*     baked `.lev` binary levels - see Levels.h - carry only tile geometry,     *
*     not that metadata; this matches the scope `blips_vircon32`, the native    *
*     sibling port that originated these exact level files, itself already     *
*     chose). The real authors ARE still shown, just once, on the Credits       *
*     screen (Credits.c) rather than repeated on every menu screen.            *
*   - `SaveSettings`/`LoadSettings` now also persist `SelectedLevelPack`        *
*     (upstream persisted a dynamic pack NAME string; this is a fixed index     *
*     into `Levels.h`'s tables instead - simpler, and the pack itself still     *
*     round-trips across a restart).                                          *
***************************************************************************** */

struct SettingsData
{
    int MusicEnabled;
    int SoundEnabled;
    int SelectedLevelPackSetting;
};

void appendInt( int* dest, int value )
{
    int[16] tmp;
    itoa( value, tmp, 10 );
    strcat( dest, tmp );
}

void UnLoadGraphics( void )
{
    if (IMGWallTable)
        pd->graphics->freeBitmapTable( IMGWallTable );
    if (IMGBackground)
        pd->graphics->freeBitmap( IMGBackground );
    if (IMGFloor)
        pd->graphics->freeBitmap( IMGFloor );
    if (IMGPlayerTable)
        pd->graphics->freeBitmapTable( IMGPlayerTable );
    if (IMGPlayer2Table)
        pd->graphics->freeBitmapTable( IMGPlayer2Table );
    if (IMGBoxTable)
        pd->graphics->freeBitmapTable( IMGBoxTable );
    if (IMGEmpty)
        pd->graphics->freeBitmap( IMGEmpty );
    if (IMGDiamond)
        pd->graphics->freeBitmap( IMGDiamond );
    if (IMGBomb)
        pd->graphics->freeBitmap( IMGBomb );
    if (IMGTitleScreen)
        pd->graphics->freeBitmap( IMGTitleScreen );
    if (IMGInstructions)
        pd->graphics->freeBitmap( IMGInstructions );
    if (IMGIntro1)
        pd->graphics->freeBitmap( IMGIntro1 );
    if (IMGIntro2)
        pd->graphics->freeBitmap( IMGIntro2 );
    if (IMGIntro3)
        pd->graphics->freeBitmap( IMGIntro3 );
    if (IMGExplosionTable)
        pd->graphics->freeBitmapTable( IMGExplosionTable );
}

void SaveUnlockData( void )
{
    SDFile* Fp;
    Fp = pd->file->open( "unlockdata.dat", kFileWrite );
    if (Fp)
    {
        pd->file->write( Fp, &SelectedLevelPack, sizeof(SelectedLevelPack) );
        pd->file->write( Fp, UnlockedLevelsPerPack, sizeof(int)*NUMLEVELPACKS );
        pd->file->close( Fp );
    }
}

void LoadUnlockDataFromDisk( void )
{
    int i;
    for (i = 0; i < NUMLEVELPACKS; i++)
        UnlockedLevelsPerPack[i] = 1;
    SDFile* Fp = pd->file->open( "unlockdata.dat", kFileReadData );
    if (Fp)
    {
        int savedPack = 0;
        pd->file->read( Fp, &savedPack, sizeof(savedPack) );
        pd->file->read( Fp, UnlockedLevelsPerPack, sizeof(int)*NUMLEVELPACKS );
        pd->file->close( Fp );
    }
}

void SelectLevelPack( int index )
{
    if ((index < 0) || (index >= NUMLEVELPACKS))
        return;
    SelectedLevelPack = index;
    InstalledLevels = PackLevelCounts[SelectedLevelPack];
    UnlockedLevels = UnlockedLevelsPerPack[SelectedLevelPack];
    if ((UnlockedLevels > InstalledLevels) || (UnlockedLevels < 1))
        UnlockedLevels = 1;
}

void printTitleInfo( void )
{
    // no-op - see this file's own header comment.
}

int chr( int ascii )
{
    return ascii;
}

int ord( int character )
{
    return character;
}

bool AskQuestionUpdate( int* Id, bool* Answer, bool MustBeAButton )
{
    *Answer = false;
    *Id = AskingQuestionID;

    if (AskingQuestionID > -1)
    {
        if ((currButtons & kButtonA) && !(prevButtons & kButtonA))
        {
            *Answer = true;
            AskingQuestion = false;
            AskingQuestionID = -1;
            prevButtons = currButtons;
            playMenuSelectSound();
            return true;
        }

        if ((currButtons & kButtonB) && !(prevButtons & kButtonB))
        {
            *Answer = false;
            AskingQuestion = false;
            AskingQuestionID = -1;
            prevButtons = currButtons;
            playMenuBackSound();
            return true;
        }
    }
    return false;
}

void AskQuestion( int Id, int* Msg )
{
    int fh = pd->graphics->getFontHeight( font );
    int count = 0;
    int* s = Msg;
    while (*s)
    {
        if (*s == '\n')
            count++;
        s++;
    }
    int diffy = 0;
    if (GameState == GSTitleScreen)
        diffy = 12;
    int MsgHeight = (count + 1) * fh;
    int MsgWidth = pd->graphics->getTextWidth( font, Msg, strlen(Msg), kUTF8Encoding, 0 );
    int MsgX = (ORIG_WINDOW_WIDTH - MsgWidth) >> 1;
    int MsgY = (ORIG_WINDOW_HEIGHT - MsgHeight) >> 1;
    pd->graphics->fillRect( MsgX - 5, MsgY - 5 + diffy, MsgWidth + 10, MsgHeight + 10, kColorWhite );
    pd->graphics->drawRect( MsgX - 5, MsgY - 5 + diffy, MsgWidth + 10, MsgHeight + 10, kColorBlack );
    pd->graphics->drawRect( MsgX - 3, MsgY - 3 + diffy, MsgWidth + 6, MsgHeight + 6, kColorBlack );
    drawText( font, Msg, strlen(Msg), kUTF8Encoding, MsgX, MsgY + diffy );

    AskingQuestionID = Id;
    AskingQuestion = (Id > -1);
    prevButtons = currButtons;
}

void LoadSettings( void )
{
    SDFile* Fp;
    Fp = pd->file->open( "blips_settings.dat", kFileReadData );
    if (Fp)
    {
        SettingsData data;
        pd->file->read( Fp, &data, sizeof(data) );
        pd->file->close( Fp );
        setSoundOn( data.SoundEnabled );
        setMusicOn( data.MusicEnabled );
        SelectLevelPack( data.SelectedLevelPackSetting );
    }
    else
    {
        setSoundOn( true );
        setMusicOn( true );
        SelectLevelPack( 0 );
    }
}

void SaveSettings( void )
{
    SDFile* Fp;
    Fp = pd->file->open( "blips_settings.dat", kFileWrite );
    if (Fp)
    {
        SettingsData data;
        data.MusicEnabled = isMusicOn();
        data.SoundEnabled = isSoundOn();
        data.SelectedLevelPackSetting = SelectedLevelPack;
        pd->file->write( Fp, &data, sizeof(data) );
        pd->file->close( Fp );
    }
}

void LoadGraphics( void )
{
    UnLoadGraphics();

    IMGIntro1 = loadImageAtPath( "graphics/intro1" );
    IMGIntro2 = loadImageAtPath( "graphics/intro2" );
    IMGIntro3 = loadImageAtPath( "graphics/intro3" );
    IMGFloor = loadImageAtPath( "graphics/floor" );
    IMGExplosionTable = loadBitmapTableAtPath( "graphics/explosion" );
    IMGWallTable = loadBitmapTableAtPath( "graphics/wall" );
    IMGBomb = loadImageAtPath( "graphics/bomb" );
    IMGDiamond = loadImageAtPath( "graphics/diamond" );
    IMGBoxTable = loadBitmapTableAtPath( "graphics/box" );
    IMGPlayerTable = loadBitmapTableAtPath( "graphics/player" );
    IMGPlayer2Table = loadBitmapTableAtPath( "graphics/player2" );
    IMGEmpty = loadImageAtPath( "graphics/empty" );
    IMGTitleScreen = loadImageAtPath( "graphics/titlescreen" );
    IMGInstructions = loadImageAtPath( "graphics/instructions" );
    IMGBackground = loadImageAtPath( "graphics/background" );
}
