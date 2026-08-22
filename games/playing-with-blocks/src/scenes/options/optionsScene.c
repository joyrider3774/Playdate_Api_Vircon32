/* *****************************************************************************
*  games/playing-with-blocks/src/scenes/options/optionsScene.c                *
*  --------------------------------------------------------------------------- *
*  Port of the original src/scenes/options/optionsScene.c. Dialect changes    *
*  from upstream (see games/playing-with-blocks/README.md for the full       *
*  rundown):                                                                  *
*   - `typedef struct FormValues {...} FormValues;` / `typedef struct         *
*     OptionsState {...} OptionsState;` (anonymous structs) -> bare,          *
*     non-typedef'd tags. `char seed[N]` -> `int[N] seed`.                    *
*   - `initScene`/`updateScene`/`destroyScene` renamed `optionsScene_*` - see *
*     scenes/title/titleScene.c's header comment for why (no `static`, one    *
*     flat namespace across the whole amalgamation).                         *
*   - `(unsigned int)strtoul(state->formValues->seed, NULL, 16)` (parses an   *
*     8-hex-digit string to an integer) doesn't exist on this platform at    *
*     all (no `unsigned`, no strtoul in Vircon32's string.h) - replaced with  *
*     a small hand-written hex parser, `parseHexSeed()`. It builds the       *
*     result via repeated `value = (value << 4) | digit` - pure bitwise      *
*     ops, so it faithfully reconstructs the full 32-bit pattern (including  *
*     the sign/top bit) exactly like the real `strtoul` would, even though   *
*     this dialect's only integer type is a signed 32-bit int.               *
*   - `SYS->formatString(&src, "%02X%02X%02X%02X", ...)` (builds the         *
*     initial random 8-hex-digit seed string) doesn't exist either -         *
*     replaced with `writeHexByte()`, which writes 2 uppercase hex digits    *
*     for one 0-255 byte value directly into the destination buffer.         *
*   - Compound literals (`(Dimensions){ .x = 75, .y = 54, ... }`, 5 call     *
*     sites) aren't legal syntax here (no C99 compound literals/designated   *
*     initializers at all) - and `Dimensions` is now a pointer parameter     *
*     anyway (see matrix.h and form.h's header comments for the general      *
*     "Dimensions by value -> Dimensions*" rule) - each call site now        *
*     declares a local `Dimensions` variable, sets its 4 fields, and passes  *
*     `&dim`.                                                                 *
***************************************************************************** */

struct FormValues
{
    int[FORM_SEED_FIELD_LENGTH + 1] seed;
    int difficulty;
    bool music;
    bool sounds;
};

struct OptionsState
{
    Form* form;
    FormValues* formValues;

    int frameCount;
    int frameCountPerSecond;

    bool transitionToGame;
};

// Parse an 8-character hex string into a 32-bit value (bit pattern preserved,
// including the sign bit - see this file's header comment)
int parseHexSeed( int* str )
{
    int value = 0;

    for( int i = 0; i < FORM_SEED_FIELD_LENGTH; i++ )
    {
        int c = str[i];
        int digit = 0;

        if( c >= '0' && c <= '9' )
        {
            digit = c - '0';
        }
        else if( c >= 'A' && c <= 'F' )
        {
            digit = c - 'A' + 10;
        }
        else if( c >= 'a' && c <= 'f' )
        {
            digit = c - 'a' + 10;
        }

        value = ( value << 4 ) | digit;
    }

    return value;
}

// Write 2 uppercase hex digits for a 0-255 byte value into dest, starting at offset
void writeHexByte( int* dest, int offset, int value )
{
    int[16] hexDigits = { '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'A', 'B', 'C', 'D', 'E', 'F' };

    dest[offset] = hexDigits[( value / 16 ) % 16];
    dest[offset + 1] = hexDigits[value % 16];
}

// Handle start button press
void submitHandler( void* data )
{
    // We've attached the current scene state to the button
    OptionsState* state = (OptionsState*)data;

    state->transitionToGame = true;
}

// Called on first frame when scene switches
void optionsScene_init( Scene* scene )
{
    // Screen uses an black background
    GFX->fillRect( 0, 0, LCD_COLUMNS, LCD_ROWS, kColorBlack );
}

// Called on every frame
bool optionsScene_update( Scene* scene )
{
    OptionsState* state = (OptionsState*)scene->data;

    // Once Start is pressed, transition to board scene
    if( state->transitionToGame )
    {
        state->transitionToGame = false;

        // Convert seed hex value to int
        int seed = parseHexSeed( state->formValues->seed );

        Scene* boardScene = boardSceneCreate(
            seed,
            state->formValues->difficulty,
            state->formValues->music,
            state->formValues->sounds
        );

        gameChangeScene( boardScene );
    }
    else
    {
        // Draw form
        if( state->form != NULL )
        {
            formUpdate( state->form );
        }
    }

    return true;
}

void optionsScene_destroy( Scene* scene )
{
    OptionsState* state = (OptionsState*)scene->data;

    // Free form values
    if( state->formValues != NULL )
    {
        SYS->realloc( state->formValues, 0 );
    }

    // Free form
    formDestroy( state->form );

    // Dispose of scene
    SYS->realloc( scene->data, 0 );
    SYS->realloc( scene, 0 );

    GFX->fillRect( 0, 0, LCD_COLUMNS, LCD_ROWS, kColorWhite );
}

void generateSeed( int* dest )
{
    // Generate a random seed.. randomly
    rand_seed( SYS->getSecondsSinceEpoch( NULL ) );

    writeHexByte( dest, 0, rand_next() % 256 );
    writeHexByte( dest, 2, rand_next() % 256 );
    writeHexByte( dest, 4, rand_next() % 256 );
    writeHexByte( dest, 6, rand_next() % 256 );

    dest[FORM_SEED_FIELD_LENGTH] = 0;
}

// Create scene for Options screen
Scene* optionsSceneCreate( bool music, bool sounds )
{
    Scene* scene = SYS->realloc( NULL, sizeof( Scene ) );

    scene->name = "Options Screen";
    scene->init = &optionsScene_init;
    scene->update = &optionsScene_update;
    scene->destroy = &optionsScene_destroy;

    OptionsState* state = SYS->realloc( NULL, sizeof( OptionsState ) );
    scene->data = (void*)state;

    // Create form

    FormValues* values = SYS->realloc( NULL, sizeof( FormValues ) );
    values->difficulty = 0;
    values->music = music;
    values->sounds = sounds;

    generateSeed( values->seed );

    state->form = formCreate();
    state->formValues = values;

    Dimensions seedDim;
    seedDim.x = 75;
    seedDim.y = 54;
    seedDim.width = 140;
    seedDim.height = 30;
    formAddField( state->form, formCreateSeedField( &seedDim, "Seed", values->seed, 14, 14 ) );

    Dimensions levelDim;
    levelDim.x = 245;
    levelDim.y = 54;
    levelDim.width = 80;
    levelDim.height = 30;
    formAddField( state->form, formCreateNumericalField( &levelDim, "Level", &values->difficulty, 0, 20, 14, 14 ) );

    Dimensions musicDim;
    musicDim.x = 75;
    musicDim.y = 114;
    musicDim.width = 80;
    musicDim.height = 30;
    formAddField( state->form, formCreateBooleanField( &musicDim, "Music", &values->music, 14, 14 ) );

    Dimensions sfxDim;
    sfxDim.x = 245;
    sfxDim.y = 114;
    sfxDim.width = 80;
    sfxDim.height = 30;
    formAddField( state->form, formCreateBooleanField( &sfxDim, "SFX", &values->sounds, 14, 14 ) );

    Dimensions submitDim;
    submitDim.x = ( LCD_COLUMNS - 140 ) / 2;
    submitDim.y = 174;
    submitDim.width = 140;
    submitDim.height = 30;
    FormField* submitBtn = formCreateButtonField( &submitDim, "Play!", 14, 14, state, &submitHandler );

    formAddField( state->form, submitBtn );

    formFocus( state->form, submitBtn );

    state->transitionToGame = false;

    return scene;
}
