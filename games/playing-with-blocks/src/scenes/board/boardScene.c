/* *****************************************************************************
*  games/playing-with-blocks/src/scenes/board/boardScene.c                    *
*  --------------------------------------------------------------------------- *
*  Port of the original src/scenes/board/boardScene.c - the largest file in   *
*  this port. Every dialect change here is one of the classes already        *
*  established across this whole port (see games/playing-with-blocks/        *
*  README.md for the full rundown, matrix.h/form.h/game.c's own header       *
*  comments for the specific reasoning behind each one):                     *
*   - `typedef enum Status {...} Status;` -> #define int constants.           *
*   - `typedef struct CompletedRows {...} CompletedRows;` / `typedef struct   *
*     DasState {...} DasState;` / `typedef struct SceneState {...}           *
*     SceneState;` (anonymous structs) -> bare, non-typedef'd tags.          *
*   - `unsigned int seed`/`statusFrames`/`gravityFrames` -> plain `int`.     *
*   - `static` dropped from every global/helper (one flat namespace, no      *
*     collisions here since this file's helper names are all unique across   *
*     the whole amalgamation).                                               *
*   - `CompletedRows getCompletedRows(const MatrixGrid matrix)` (a 5-word    *
*     by-value return) -> out-pointer: `void getCompletedRows(CompletedRows* *
*     out, MatrixGrid* matrix)`.                                             *
*   - `Position determineDroppedPosition(const MatrixGrid matrix, Piece      *
*     piece, Position pos)` (3-word by-value param AND return) -> mutates a  *
*     `Position*` in place instead of returning a new one - the caller       *
*     already passes the correct STARTING position, matching upstream's own  *
*     "pos.row = row; ... return pos;" loop shape exactly, just without the  *
*     copy-in/copy-out.                                                      *
*   - `bool canSettlePiece(const MatrixGrid matrix, Piece piece, Position    *
*     pos)` -> `Position pos` becomes `Position* pos` (3-word by-value       *
*     param).                                                                *
*   - Every `MatrixGrid matrix`-by-value parameter/local (relying on real    *
*     C's automatic array-parameter decay, which this dialect does NOT do -  *
*     confirmed by probe, see matrix.h's header comment) -> `MatrixGrid*`,   *
*     and every call site passes `&state->matrix` (matrix.h/matrix.c already *
*     converted the same way, `state->matrix` itself stays a genuine,        *
*     directly-embedded array member - only function PARAMETERS are capped   *
*     at 1 word, not struct members, VIRCON32_C_DIALECT.md SS15.1).          *
*   - `SYS->formatString(&scoreTxt, "%d", ...)` and friends (doesn't exist   *
*     on this platform) -> Vircon32's real `itoa()` into fixed stack         *
*     buffers for the 3 decimal HUD fields (score/level/lines), and a new    *
*     small helper, `formatHex8()`, for the zero-padded 8-digit hex seed     *
*     display - it extracts each nibble via `(value >> shift) & 0xF` rather  *
*     than decimal division, so it renders the correct digits even for a     *
*     seed value with the sign bit set (a plain `%08X`-style decimal-based   *
*     formatter would not, since this dialect's only integer type is signed  *
*     and arithmetic right-shift/division of a negative bit pattern is NOT   *
*     the same operation as unsigned nibble extraction - see                 *
*     src/scenes/options/optionsScene.c's `parseHexSeed()` for the same      *
*     reasoning applied to parsing instead of formatting).                   *
*   - Ternary operators (`state->music ? 1 : 0`, `state->sounds ? 1 : 0`)    *
*     -> if/else.                                                            *
*   - `double endPct = ...` -> `float` (this dialect's math.h has exactly    *
*     one floating type, confirmed since the earlier pdxlander/kaesugaesu    *
*     ports - `sinf`/`cosf`-style suffixed names don't exist either, only    *
*     the plain `sin`/`cos` already used here needed no change).             *
*   - `static inline int gravityFramesForDifficulty(...)` -> `inline`        *
*     dropped along with `static` (this project has no precedent anywhere    *
*     of `inline` being used, and this compiler's own docs say -O1/2/3 are   *
*     accepted-but-ignored - "expect to hand-optimize hot paths" - so an     *
*     inlining hint has no established meaning here; dropping it is the      *
*     same "if in doubt, drop the qualifier" treatment already applied to    *
*     `static`/`const` throughout this project).                            *
***************************************************************************** */

#define PIECE_HEIGHT 30
#define PIECE_WIDTH 20

#define MAX_DIFFICULTY 20

#define DAS_CHARGE_DELAY 19
#define DAS_REPEAT_DELAY 7

#define SOFTDROP_GRAVITY 2

#define NEXT_BOX_X 38
#define NEXT_BOX_Y 25
#define NEXT_BOX_WIDTH 69
#define NEXT_BOX_HEIGHT 32

#define LEVEL_BOX_X 38
#define LEVEL_BOX_Y 93
#define LEVEL_BOX_WIDTH 69
#define LEVEL_BOX_HEIGHT 15

#define LINES_BOX_X 293
#define LINES_BOX_Y 93
#define LINES_BOX_WIDTH 69
#define LINES_BOX_HEIGHT 15

#define SCORE_BOX_X 293
#define SCORE_BOX_Y 25
#define SCORE_BOX_WIDTH 69
#define SCORE_BOX_HEIGHT 15

#define SEED_BOX_X 293
#define SEED_BOX_Y 161
#define SEED_BOX_WIDTH 69
#define SEED_BOX_HEIGHT 15

#define GAMEOVER_FONT_SIZE 18

#define BUTTON_Y SEED_BOX_Y
#define BUTTON_X ( MATRIX_GRID_LEFT_X(0) - ( MATRIX_GRID_CELL_SIZE / 2 ) )
#define BUTTON_HEIGHT ( (int)( MATRIX_GRID_CELL_SIZE * 2.5 ) )
#define BUTTON_WIDTH ( MATRIX_WIDTH + MATRIX_GRID_CELL_SIZE )

// Limit score to 999,999
#define MAX_SCORE 999999

// Score is calculated based on the number of lines completed in one drop & the current difficulty
int[4] SCORING = {
    40,
    100,
    300,
    1200
};

#define ARE_FRAMES 2
#define LINECLEAR_FRAMES 77
#define TOPOUT_FRAMES 45

// Lasts 1 frame, piece(s) are selected and the active piece is placed at the top of the screen
#define kStatusStart 0
// Lasts 2 frames where the active piece is idle at the top of the screen
#define kStatusARE 1
// Piece is dropping and the player has control
#define kStatusDropping 2
// Piece has settled into a spot
#define kStatusSettled 3
// Player has completed at least one line that needs cleared out
#define kStatusLineClear 4
// Player has reached the top and the game must end. Fills play area with blocks
// Lasts 45 frames then switches to GameOver state
#define kStatusTopOut 5
// Display game over text and buttons for restarting game
#define kStatusGameOver 6

// Houses a list of completed rows during a round
struct CompletedRows
{
    int[4] rows;
    int numRows;
};

// Houses the state of keys held for DAS
struct DasState
{
    // Current key being held (kButtonLeft, kButtonRight, zero)
    int key;
    // Whether the key has been pressed long enough to start repeating
    bool charged;
    // Current DAS frame count.
    int frames;
};

// Contains all the current state for the scene
struct SceneState
{
    // The random seed used by piece picker
    int seed;
    int initialDifficulty;
    bool music;
    bool sounds;

    PDMenuItem* musicMenuItem;
    PDMenuItem* soundsMenuItem;

    int status;

    // Counts the number of frames for the current status
    int statusFrames;

    int difficulty;
    int completedLines;

    int score;

    int gravityFrames;

    // Holds the state of each cell in the matrix
    MatrixGrid matrix;

    // Current player piece being controlled
    Piece playerPiece;

    // Current position of the player piece. X/Y coords are the top-left block of a piece and can be negative
    Position playerPosition;

    Piece standbyPiece;

    DasState das;

    // Toggled when DOWN is pressed for a piece
    // Used to prevent soft-drop from continuing to the next piece
    bool softDropInitiated;
    // Keeps track of the row the soft drop started being held
    // Used for scoring
    int softDropStartingRow;

    // Toggle when UP is pressed
    bool hardDropInitiated;
    // Keeps track of the row where the hard drop begins
    // Used for scoring
    int hardDropStartingRow;

    // Tracks which rows were completed during LineClear state
    CompletedRows roundCompletedRows;

    // Form that is displayed on game over screen
    Form* gameOverForm;
};

// How many frames per row a piece drops from gravity
int[21] DIFFICULTY_LEVELS = {
    44, 41, 37, 34, 31, 27, 23, 18, 14, 9, 8,
    7, 7, 6, 5, 5, 4, 4, 3, 3, 2
};

// Assets
BoardSceneBitmapAssets* bitmapAssets = NULL;
BoardSceneSampleAssets* sampleAssets = NULL;

// Music player
FilePlayer* musicPlayer = NULL;

// Sound effects
SamplePlayer* samplePlayer = NULL;

// Function prototpes

void initAudioPlayers( void );
void loadAssets( void );

// Frame update handlers
bool updateSceneStart( SceneState* state );
bool updateSceneAre( SceneState* state );
bool updateSceneDropping( SceneState* state );
bool updateSceneSettled( SceneState* state );
bool updateSceneLineClear( SceneState* state );
bool updateSceneTopOut( SceneState* state );
bool updateSceneGameOver( SceneState* state );

void changeStatus( SceneState* state, int status );

void updateDasCounts( DasState* state, PDButtons buttons );
int dasRepeatCheck( DasState* state );

void drawMatrix( MatrixGrid* matrix, bool forceFull );

LCDBitmap* blockBitmapForPiece( Piece piece );

void determineDroppedPosition( Position* pos, MatrixGrid* matrix, Piece piece );

int difficultyForLines( int initialDifficulty, int completedLines );
int gravityFramesForDifficulty( int difficulty );

void drawAllBoxes( SceneState* state );
void drawBoxText( int* text, int x, int y, int width, int height );
void drawBoxPiece( Piece piece, int x, int y, int width, int height );

void getCompletedRows( CompletedRows* out, MatrixGrid* matrix );
bool canSettlePiece( MatrixGrid* matrix, Piece piece, Position* pos );

void playMusic( SceneState* state );
void stopMusic( void );
bool isMusicPlaying( void );

void playSample( SceneState* state, AudioSample* sample );

int incrementScore( int current, int add );

void handleMusicMenu( void* userdata );
void handleSoundMenu( void* userdata );
void handleEndGameMenu( void* userdata );

// Write a zero-padded, uppercase 8-digit hex representation of value into dest
// (dest must have room for 9 ints, including the null terminator). Extracts
// nibbles via shift+mask rather than decimal division - see this file's own
// header comment for why that matters for a seed value with the sign bit set
void formatHex8( int value, int* dest )
{
    int[16] hexDigits = { '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'A', 'B', 'C', 'D', 'E', 'F' };

    for( int i = 0; i < 8; i++ )
    {
        int shiftAmount = ( 7 - i ) * 4;
        int nibble = ( value >> shiftAmount ) & 0xF;
        dest[i] = hexDigits[nibble];
    }

    dest[8] = 0;
}

// Handle when scene becomes active
void boardScene_init( Scene* scene )
{
    SceneState* state = (SceneState*)scene->data;

    // Seed the random number generator
    rand_seed( state->seed );

    initAudioPlayers();
    loadAssets();

    // Clear screen
    GFX->clear( kColorWhite );

    // Draw background
    if( bitmapAssets != NULL && bitmapAssets->background != NULL )
    {
        GFX->drawBitmap( bitmapAssets->background, 0, 0, kBitmapUnflipped );
    }

    matrixClear( &state->matrix );
    drawMatrix( &state->matrix, false );

    // Start playing music and loop forever
    playMusic( state );

    // Add menu items
    SYS->removeAllMenuItems();

    int musicChecked = 0;
    if( state->music )
    {
        musicChecked = 1;
    }

    int soundsChecked = 0;
    if( state->sounds )
    {
        soundsChecked = 1;
    }

    state->musicMenuItem = SYS->addCheckmarkMenuItem( "Music", musicChecked, &handleMusicMenu, state );
    state->soundsMenuItem = SYS->addCheckmarkMenuItem( "SFX", soundsChecked, &handleSoundMenu, state );
    SYS->addMenuItem( "End Game", &handleEndGameMenu, state );
}

// Called on every frame while scene is active
bool boardScene_update( Scene* scene )
{
    SceneState* state = (SceneState*)scene->data;
    PDButtons buttons;

    SYS->getButtonState( &buttons, NULL, NULL );

    updateDasCounts( &( state->das ), buttons );

    bool screenUpdated = false;

    switch( state->status )
    {
        case kStatusStart:
            screenUpdated = updateSceneStart( state );
            break;

        case kStatusARE:
            screenUpdated = updateSceneAre( state );
            break;

        case kStatusDropping:
            screenUpdated = updateSceneDropping( state );
            break;

        case kStatusSettled:
            screenUpdated = updateSceneSettled( state );
            break;

        case kStatusLineClear:
            screenUpdated = updateSceneLineClear( state );
            break;

        case kStatusTopOut:
            screenUpdated = updateSceneTopOut( state );
            break;

        case kStatusGameOver:
            screenUpdated = updateSceneGameOver( state );
            break;
    }

    return screenUpdated;
}

// Called on frame update when in the "Start" state status
// Only runs for 1 frame and sets the active player piece
bool updateSceneStart( SceneState* state )
{
    // On the first time this is called both player and standby pieces need to be picked
    if( state->standbyPiece != kPieceNone )
    {
        state->playerPiece = state->standbyPiece;
    }
    else
    {
        state->playerPiece = rand_next() % 7;
    }

    // Randomly select the next piece in line
    state->standbyPiece = rand_next() % 7;

    // Place the player piece up top the matrix in the default orientation
    state->playerPosition.col = 4;
    state->playerPosition.row = 0;
    state->playerPosition.orientation = 0;

    Position playerPos = state->playerPosition;

    MatrixPiecePoints playerPoints;
    matrixGetPointsForPiece( &playerPoints, state->playerPiece, playerPos.col, playerPos.row, playerPos.orientation );

    // A top out occurs when the player piece's starting position overlaps a piece on the board
    bool canPlotPoints = matrixPointsAvailable( &state->matrix, &playerPoints );

    // Draw the new player piece even if it overwrites an existing piece
    matrixAddPiecePoints( &state->matrix, state->playerPiece, true, &playerPoints );

    drawMatrix( &state->matrix, false );

    if( !canPlotPoints )
    {
        changeStatus( state, kStatusTopOut );
    }
    else
    {
        // Adjust difficulty based off how many lines have been completed
        state->difficulty = difficultyForLines( state->initialDifficulty, state->completedLines );

        // Update all boxes
        drawAllBoxes( state );

        // Set gravity based on current difficulty
        state->gravityFrames = gravityFramesForDifficulty( state->difficulty );

        // Reset soft drop
        state->softDropInitiated = false;
        state->softDropStartingRow = 0;

        // Reset hard drop
        state->hardDropInitiated = false;
        state->hardDropStartingRow = 0;

        // After a piece is selected, switch to ARE state
        changeStatus( state, kStatusARE );
    }

    return true;
}

// Called on frame update when in the "ARE" state status
// Only runs for 2 frames and is just to allow the piece to float before giving player control
bool updateSceneAre( SceneState* state )
{
    if( ++( state->statusFrames ) == ARE_FRAMES )
    {
        changeStatus( state, kStatusDropping );
    }

    return false;
}

// Called on frame update when in the "Dropping" state status
// In this state the piece drops from gravity and is controllable by the player
bool updateSceneDropping( SceneState* state )
{
    bool enforceGravity = false;
    bool screenUpdated = false;

    PDButtons currentKeys;
    PDButtons pressedKeys;

    SYS->getButtonState( &currentKeys, &pressedKeys, NULL );

    // If DOWN is newly pressed, force soft drop gravity
    // Ignore if any other direction button is pressed too
    if( ( pressedKeys & 0xF ) == kButtonDown )
    {
        state->gravityFrames = SOFTDROP_GRAVITY;

        if( !state->softDropInitiated )
        {
            state->softDropInitiated = true;
            state->softDropStartingRow = state->playerPosition.row;
        }
    }

    // Enforce gravity when counter expires and reset it
    if( --state->gravityFrames == 0 )
    {
        enforceGravity = true;

        // If DOWN is being held, override gravity for soft drop
        // Ignore if any other direction button is pressed too
        if( state->softDropInitiated && ( ( currentKeys & 0xF ) == kButtonDown ) )
        {
            state->gravityFrames = SOFTDROP_GRAVITY;
        }
        else
        {
            state->gravityFrames = gravityFramesForDifficulty( state->difficulty );
            state->softDropInitiated = false;
        }
    }

    // Allow DAS to move piece left or right
    int dasRepeatKey = dasRepeatCheck( &( state->das ) );

    if( enforceGravity || ( pressedKeys > 0 ) || ( dasRepeatKey > 0 ) )
    {
        // The current player piece position
        Position currentPos = state->playerPosition;

        // The position the player & gravity are trying to move the player piece to
        Position attemptedPos = currentPos;

        // The final position where the player piece will actually be moved to
        Position finalPos = attemptedPos;

        // A piece gets settled in place when it tries to fall into another piece or the floor
        bool shouldSettle = false;

        // If UP is pressed, immediately drop piece and settle it
        if( ( pressedKeys & kButtonUp ) == kButtonUp )
        {
            determineDroppedPosition( &finalPos, &state->matrix, state->playerPiece );
            shouldSettle = true;

            // Keep track of where the piece was when the soft drop was initiated so it can be scored after it settles
            state->hardDropInitiated = true;
            state->hardDropStartingRow = state->playerPosition.row;
        }
        else
        {
            // Adjust player movement attempt based on which button is pressed OR if DAS is in effect

            if( ( dasRepeatKey | ( pressedKeys & kButtonRight ) ) == kButtonRight )
            {
                attemptedPos.col++;
            }
            else if( ( dasRepeatKey | ( pressedKeys & kButtonLeft ) ) == kButtonLeft )
            {
                attemptedPos.col--;
            }

            // Pressing down with move the block down one row
            // The piece will also be pushed down if gravity is taking effect
            if( enforceGravity || ( ( pressedKeys & kButtonDown ) == kButtonDown ) )
            {
                attemptedPos.row++;
            }

            // Pressing A buttons adjusts orientation right
            if( ( pressedKeys & kButtonA ) == kButtonA )
            {
                if( ++attemptedPos.orientation > 3 )
                {
                    attemptedPos.orientation = 0;
                }
            }

            // Pressing B buttons adjusts orientation left
            if( ( pressedKeys & kButtonB ) == kButtonB )
            {
                if( --attemptedPos.orientation < 0 )
                {
                    attemptedPos.orientation = 3;
                }
            }

            // Intersecting another block (or the bottom of the playfield) while the piece is moving down will cause it to settle in its current place
            if( attemptedPos.row > currentPos.row && canSettlePiece( &state->matrix, state->playerPiece, &currentPos ) )
            {
                shouldSettle = true;
            }
            else
            {
                // The piece is still in play and we must determine if the piece can move to where it's being asked to go
                MatrixPiecePoints pointsForAttempt;
                matrixGetPointsForPiece( &pointsForAttempt, state->playerPiece, attemptedPos.col, attemptedPos.row, attemptedPos.orientation );

                // If any of the points for the attempted move are cells that are already filled, then the player can't move there.
                bool canPlotPoints = matrixPointsAvailable( &state->matrix, &pointsForAttempt );

                // For a legal move, all 4 visible points of the piece must be plottable on the matrix and not already filled
                if( pointsForAttempt.numPoints == 4 && canPlotPoints )
                {
                    finalPos = attemptedPos;
                }
                else if( enforceGravity )
                {
                    // If the player couldn't move to a legal place but the piece needs to be moved by gravity, then just move it down a row
                    finalPos.row++;
                }
            }
        }

        // Play roation sound if rotation changed
        if( currentPos.orientation != finalPos.orientation )
        {
            if( sampleAssets != NULL && sampleAssets->whoop )
            {
                playSample( state, sampleAssets->whoop );
            }
        }

        // Update current player piece position if it has changed
        if( currentPos.col != finalPos.col || currentPos.row != finalPos.row || currentPos.orientation != finalPos.orientation )
        {
            MatrixPiecePoints currentPiecePoints;
            matrixGetPointsForPiece( &currentPiecePoints, state->playerPiece, state->playerPosition.col, state->playerPosition.row, state->playerPosition.orientation );
            matrixRemovePiecePoints( &state->matrix, &currentPiecePoints );

            // Re-add piece to its new points and update state
            MatrixPiecePoints movedPiecePoints;
            matrixGetPointsForPiece( &movedPiecePoints, state->playerPiece, finalPos.col, finalPos.row, finalPos.orientation );
            matrixAddPiecePoints( &state->matrix, state->playerPiece, true, &movedPiecePoints );

            state->playerPosition = finalPos;

            screenUpdated = true;
            drawMatrix( &state->matrix, false );
        }

        if( shouldSettle )
        {
            changeStatus( state, kStatusSettled );
        }
    }

    return screenUpdated;
}

// Called on frame update when in the "Settled" state status
// This state only runs for one frame and checks for completed lines, scores, and removes completed lines
bool updateSceneSettled( SceneState* state )
{
    bool screenUpdated = false;

    // Play sound
    if( sampleAssets != NULL && sampleAssets->kick != NULL )
    {
        playSample( state, sampleAssets->kick );
    }

    // Clear out player indicator
    matrixClearPlayerIndicator( &state->matrix );

    // Get any completed rows
    // If there were any, then they will be cleared out in the LineClear state
    getCompletedRows( &state->roundCompletedRows, &state->matrix );

    // Score soft dropped pieces
    // Score is increased by the number of rows since soft drop was initiated
    if( state->softDropInitiated )
    {
        state->score = incrementScore( state->score, ( state->playerPosition.row - state->softDropStartingRow ) );
    }

    // Score hard dropped pieces
    // Score is increased by the number of rows dropped * 2
    if( state->hardDropInitiated )
    {
        state->score = incrementScore( state->score, ( ( state->playerPosition.row - state->hardDropStartingRow ) * 2 ) );
    }

    // If there were any completed lines, go into LineClear state. Else reset to Start state
    if( state->roundCompletedRows.numRows > 0 )
    {
        changeStatus( state, kStatusLineClear );
    }
    else
    {
        changeStatus( state, kStatusStart );
    }

    return screenUpdated;
}

// Called on frame update when in the "LineClear" state
// Lasts for 77 frames
bool updateSceneLineClear( SceneState* state )
{
    // On last frame of LineClear, clear the completed lines and score it
    if( state->statusFrames++ == LINECLEAR_FRAMES )
    {
        matrixRemoveRows( &state->matrix, state->roundCompletedRows.rows, state->roundCompletedRows.numRows );

        drawMatrix( &state->matrix, true );

        // Score completed rows
        state->score = incrementScore( state->score, SCORING[state->roundCompletedRows.numRows - 1] * ( state->difficulty + 1 ) );
        state->completedLines += state->roundCompletedRows.numRows;

        changeStatus( state, kStatusStart );
    }
    else
    {
        // Every 10 frames flash the completed rows
        if( state->statusFrames % 20 == 0 )
        {
            drawMatrix( &state->matrix, true );
        }
        else if( state->statusFrames % 10 == 0 )
        {
            for( int i = 0; i < state->roundCompletedRows.numRows; i++ )
            {
                int row = state->roundCompletedRows.rows[i];

                GFX->fillRect( MATRIX_START_X, MATRIX_GRID_TOP_Y(row), MATRIX_WIDTH, MATRIX_GRID_CELL_SIZE, kColorWhite );
            }

            if( sampleAssets != NULL && sampleAssets->perc != NULL )
            {
                playSample( state, sampleAssets->perc );
            }
        }
    }

    return true;
}

// Called on frame update when in the "TopOut" state
bool updateSceneTopOut( SceneState* state )
{
    bool screenUpdated = false;

    // Stop music if it's playing
    if( isMusicPlaying() )
    {
        stopMusic();
    }

    // Display 4 chunks of blocks that cover the playfield over 45 frames
    // On last frame switch to GameOver state
    if( state->statusFrames <= TOPOUT_FRAMES )
    {
        if( ( state->statusFrames % 15 ) == 0 )
        {
            int i = state->statusFrames / 15;
            int startRow = ( MATRIX_GRID_ROWS - 1 ) - ( i * ( MATRIX_GRID_ROWS / 4 ) );
            int endRow = startRow - ( MATRIX_GRID_ROWS / 4 );

            for( int row = startRow; row > endRow; row-- )
            {
                int y = MATRIX_GRID_TOP_Y(row);

                for( int col = 0; col < MATRIX_GRID_COLS; col++ )
                {
                    int x = MATRIX_GRID_LEFT_X(col);

                    GFX->drawBitmap( bitmapAssets->column, x, y, kBitmapUnflipped );
                    screenUpdated = true;
                }
            }

            playSample( state, sampleAssets->kick );
        }

        state->statusFrames++;
    }
    else
    {
        changeStatus( state, kStatusGameOver );
    }

    return screenUpdated;
}

// Called on frame update in the "GameOver" state
// Blacks out the playarea and displays buttons to try again or start new game
bool updateSceneGameOver( SceneState* state )
{
    // Stop music if it's playing
    if( isMusicPlaying() )
    {
        stopMusic();
    }

    float endPct = (float)state->statusFrames / (float)( LCD_ROWS / 10 );

    if( endPct <= 1 )
    {
        int endY = (int)( sin( ( endPct * 3.14159 ) / 2 ) * LCD_ROWS );

        GFX->fillRect( MATRIX_GRID_LEFT_X(0) - MATRIX_GRID_CELL_SIZE, 0, MATRIX_GRID_CELL_SIZE * 12, endY, kColorBlack );

        state->statusFrames++;
    }
    else
    {
        GFX->fillRect( MATRIX_GRID_LEFT_X(0) - MATRIX_GRID_CELL_SIZE, 0, MATRIX_GRID_CELL_SIZE * 12, LCD_ROWS, kColorBlack );

        int gameOverX = MATRIX_GRID_LEFT_X(0);
        int gameOverY = NEXT_BOX_Y + NEXT_BOX_HEIGHT;
        int gameOverWidth = MATRIX_GRID_CELL_SIZE * 10;
        int gameOverHeight = MATRIX_GRID_CELL_SIZE * 3;

        int txtHeight = textHeight( GAMEOVER_FONT_SIZE );
        int gaTxtWidth = textWidth( "Ga", strlen( "Ga" ), GAMEOVER_FONT_SIZE );

        int fullLengthWidth = textWidth( "Gameer", strlen( "Gameer" ), GAMEOVER_FONT_SIZE );

        int txtX = gameOverX + ( gameOverWidth / 2 ) - ( fullLengthWidth / 2 );
        int txtY = gameOverY + ( gameOverHeight / 2 ) - ( txtHeight * 2 ) / 2;

        // White background box behind the "Game"/"Over" text (matches
        // games/pdxlander's own established `draw_label` workaround for
        // the same shim limitation, see this game's own README.md "Real
        // shim bugs" section for the full writeup): a REGISTERED custom
        // font (this game's Public-Pixel atlas, unlike the BIOS fallback
        // font) always draws in its own baked ink color regardless of
        // setDrawMode/kTextColorWhite - requesting white text over this
        // black GameOver background silently rendered black-on-black,
        // i.e. invisible. Drawing black text over a small white box
        // behind it (instead of white text directly on the black
        // background) is fully legible and matches this shim's actual
        // capability.
        GFX->fillRect( txtX - 4, txtY - 4, fullLengthWidth + 8, txtHeight * 2 + 8, kColorWhite );

        textDraw( "Game", txtX, txtY, GAMEOVER_FONT_SIZE, kTextColorBlack );
        textDraw( "Over", txtX + gaTxtWidth, txtY + txtHeight, GAMEOVER_FONT_SIZE, kTextColorBlack );

        formUpdate( state->gameOverForm );
    }

    return true;
}

// Determine where a piece would sit if it dropped straight down
void determineDroppedPosition( Position* pos, MatrixGrid* matrix, Piece piece )
{
    for( int row = pos->row; row < MATRIX_GRID_ROWS; row++ )
    {
        pos->row = row;
        if( canSettlePiece( matrix, piece, pos ) )
        {
            break;
        }
    }
}

// Change current status and rest status frame counter
void changeStatus( SceneState* state, int status )
{
    state->status = status;
    state->statusFrames = 0;
}

// Called on each frame. Updates the DAS counters
void updateDasCounts( DasState* state, PDButtons buttons )
{
    // Track if/how long the right or left button is held for DAS
    if( ( buttons & ( kButtonLeft | kButtonRight ) ) > 0 )
    {
        int pressedKey = kButtonRight;
        if( ( buttons & kButtonLeft ) == kButtonLeft )
        {
            pressedKey = kButtonLeft;
        }

        // Reset DAS count if different key pressed
        // Else increment
        if( pressedKey != state->key )
        {
            state->key = pressedKey;
            state->frames = 1;
            state->charged = false;
        }
        else
        {
            state->frames++;

            if( !state->charged && state->frames == DAS_CHARGE_DELAY )
            {
                state->charged = true;
                state->frames = 0;
            }
        }
    }
    else
    {
        // Reset everything if left or right isn't currently pressed
        state->key = 0;
        state->frames = 0;
        state->charged = false;
    }
}

// Check the DAS state if a key can be repeated.
// Resets frame count if a repeat is available
int dasRepeatCheck( DasState* state )
{
    if( state->charged )
    {
        if( state->frames >= DAS_REPEAT_DELAY )
        {
            state->frames = 0;

            return state->key;
        }
    }

    return 0;
}

// Called before scene is transitioned away
void boardScene_destroy( Scene* scene )
{
    SceneState* state = (SceneState*)scene->data;

    // Stop music if it's playing
    if( isMusicPlaying() )
    {
        stopMusic();
    }

    // Dispose of form
    formDestroy( state->gameOverForm );

    // Dispose of scene
    SYS->realloc( scene->data, 0 );
    SYS->realloc( scene, 0 );

    // Remove the menu items
    SYS->removeAllMenuItems();
}

// Handle Replay button
// Starts a game with the same settings (incl. seed) as the previous game
void replayHandler( void* data )
{
    SceneState* state = (SceneState*)data;

    gameChangeScene( boardSceneCreate( state->seed, state->initialDifficulty, state->music, state->sounds ) );
}

// Handle New Game button
// Goes back to Options screen to start a new game
// Gets passed the current scene state
void newGameHandler( void* data )
{
    SceneState* state = (SceneState*)data;

    gameChangeScene( optionsSceneCreate( state->music, state->sounds ) );
}

// Create scene for Board scene
Scene* boardSceneCreate( int seed, int initialDifficulty, bool music, bool sounds )
{
    Scene* scene = SYS->realloc( NULL, sizeof( Scene ) );

    // Initialize scene state to default values
    SceneState* state = SYS->realloc( NULL, sizeof( SceneState ) );
    state->seed = seed;
    state->initialDifficulty = initialDifficulty;
    state->music = music;
    state->sounds = sounds;
    state->musicMenuItem = NULL;
    state->soundsMenuItem = NULL;
    state->difficulty = initialDifficulty;
    state->completedLines = 0;
    state->score = 0;
    state->gravityFrames = gravityFramesForDifficulty( initialDifficulty );
    state->status = kStatusStart;
    state->statusFrames = 0;
    state->playerPiece = kPieceNone;
    state->playerPosition.col = 0;
    state->playerPosition.row = 0;
    state->playerPosition.orientation = 0;
    state->standbyPiece = kPieceNone;
    state->das.charged = false;
    state->das.frames = 0;
    state->das.key = 0;
    state->softDropInitiated = false;
    state->softDropStartingRow = 0;
    state->hardDropInitiated = false;
    state->hardDropStartingRow = 0;

    // Create replay/new game forms
    Form* form = formCreate();
    state->gameOverForm = form;

    Dimensions replayDim;
    replayDim.x = BUTTON_X;
    replayDim.y = BUTTON_Y;
    replayDim.width = BUTTON_WIDTH;
    replayDim.height = BUTTON_HEIGHT;
    formAddField( form, formCreateButtonField( &replayDim, "Replay", 12, 12, state, &replayHandler ) );

    Dimensions newGameDim;
    newGameDim.x = BUTTON_X;
    newGameDim.y = BUTTON_Y + BUTTON_HEIGHT + 12;
    newGameDim.width = BUTTON_WIDTH;
    newGameDim.height = BUTTON_HEIGHT;
    formAddField( form, formCreateButtonField( &newGameDim, "New Game", 12, 12, state, &newGameHandler ) );

    matrixClear( &state->matrix );

    scene->name = "Board";
    scene->init = &boardScene_init;
    scene->update = &boardScene_update;
    scene->destroy = &boardScene_destroy;
    scene->data = (void*)state;

    return scene;
}

void initAudioPlayers( void )
{
    // FilePlayer for music
    if( musicPlayer == NULL )
    {
        musicPlayer = SND->fileplayer->newPlayer();
        if( !SND->fileplayer->loadIntoPlayer( musicPlayer, "sounds/its-raining-pixels" ) )
        {
            SYS->logToConsole( "Error loading music" );
        }
    }

    // Sample player for Audio Samples
    if( samplePlayer == NULL )
    {
        samplePlayer = SND->sampleplayer->newPlayer();
    }
}

// Preloads all assets
void loadAssets( void )
{
    if( bitmapAssets == NULL )
    {
        bitmapAssets = loadBitmapAssets();
    }

    if( sampleAssets == NULL )
    {
        sampleAssets = loadSampleAssets();
    }
}

// Draws all cells in the playfield matrix to the screen
// forceFull will force drawing the whole grid if true, else will only draw blocks marked as dirty
void drawMatrix( MatrixGrid* matrix, bool forceFull )
{
    for( int row = 0; row < MATRIX_GRID_ROWS; row++ )
    {
        for( int col = 0; col < MATRIX_GRID_COLS; col++ )
        {
            if( forceFull || (*matrix)[row][col].dirty )
            {
                int x = MATRIX_GRID_LEFT_X(col);
                int y = MATRIX_GRID_TOP_Y(row);

                if( (*matrix)[row][col].filled )
                {
                    LCDBitmap* block = blockBitmapForPiece( (*matrix)[row][col].piece );

                    if( block != NULL )
                    {
                        GFX->drawBitmap( block, x, y, kBitmapUnflipped );
                    }
                }
                else
                {
                    GFX->fillRect( x, y, MATRIX_GRID_CELL_SIZE, MATRIX_GRID_CELL_SIZE, kColorWhite );
                }

                (*matrix)[row][col].dirty = false;
            }
        }
    }
}

// Get reference to bitmap for a block used by a piece
LCDBitmap* blockBitmapForPiece( Piece piece )
{
    LCDBitmap* bitmap = NULL;

    if( bitmapAssets != NULL )
    {
        switch( piece )
        {
            case kPieceNone:
                break;
            case kPieceL:
                bitmap = bitmapAssets->blockTracks;
                break;
            case kPieceO:
                bitmap = bitmapAssets->blockBox;
                break;
            case kPieceS:
                bitmap = bitmapAssets->blockTargetOpen;
                break;
            case kPieceZ:
                bitmap = bitmapAssets->blockTargetClosed;
                break;
            case kPieceI:
                bitmap = bitmapAssets->blockChessboard;
                break;
            case kPieceT:
                bitmap = bitmapAssets->blockEye;
                break;
            case kPieceJ:
                bitmap = bitmapAssets->blockTracksReversed;
                break;
        }
    }

    return bitmap;
}

// Calculates what the difficulty should be for the given number of completed lines
int difficultyForLines( int initialDifficulty, int completedLines )
{
    // Round lines down to the nearest 10 completed, then to a difficulty level
    // (upstream ran this through floor()/double - both operands were already
    // plain int division, so floor() was a no-op there too; simplified here
    // to skip the pointless float round-trip)
    int difficulty = completedLines / 10;

    if( difficulty > initialDifficulty )
    {
        return difficulty;
    }

    return initialDifficulty;
}

// Get number of frames until gravity drops a piece one frame
int gravityFramesForDifficulty( int difficulty )
{
    if( difficulty < 0 || difficulty > MAX_DIFFICULTY )
    {
        difficulty = MAX_DIFFICULTY;
    }

    return DIFFICULTY_LEVELS[difficulty];
}

// Draws the level, score, lines, and next piece boxes from current state
void drawAllBoxes( SceneState* state )
{
    // Update text boxes
    int[16] scoreTxt;
    int[16] levelTxt;
    int[16] linesTxt;
    int[16] seedTxt;

    itoa( state->score, scoreTxt, 10 );
    itoa( state->difficulty, levelTxt, 10 );
    itoa( state->completedLines, linesTxt, 10 );
    formatHex8( state->seed, seedTxt );

    drawBoxText( scoreTxt, SCORE_BOX_X, SCORE_BOX_Y, SCORE_BOX_WIDTH, SCORE_BOX_HEIGHT );
    drawBoxText( levelTxt, LEVEL_BOX_X, LEVEL_BOX_Y, LEVEL_BOX_WIDTH, LEVEL_BOX_HEIGHT );
    drawBoxText( linesTxt, LINES_BOX_X, LINES_BOX_Y, LINES_BOX_WIDTH, LINES_BOX_HEIGHT );
    drawBoxText( seedTxt, SEED_BOX_X, SEED_BOX_Y, SEED_BOX_WIDTH, SEED_BOX_HEIGHT );

    // Update piece displays in Next box
    drawBoxPiece( state->standbyPiece, NEXT_BOX_X, NEXT_BOX_Y, NEXT_BOX_WIDTH, NEXT_BOX_HEIGHT );
}

// Draw a line of text within a bounded box.
// Centers the text within the box width and height
void drawBoxText( int* text, int x, int y, int width, int height )
{
    // Clear the box
    GFX->fillRect( x, y, width, height, kColorWhite );

    textDrawCentered( text, x, y, width, height, DEFAULT_FONT_SIZE, kTextColorBlack );
}

// Draw a piece within a bounded box
// Piece is centered within the box width and height
void drawBoxPiece( Piece piece, int x, int y, int width, int height )
{
    // Clear the box
    GFX->fillRect( x, y, width, height, kColorWhite );

    LCDBitmap* block = blockBitmapForPiece( piece );

    if( block != NULL )
    {
        MatrixPiecePoints piecePoints;
        matrixGetPointsForPiece( &piecePoints, piece, 0, 0, 0 );

        // Find the max X and Y points to deteremine the width and height of the piece
        int maxX = 0;
        int maxY = 0;

        for( int i = 0; i < piecePoints.numPoints; i++ )
        {
            int* point = piecePoints.points[i];

            if( point[0] > maxX )
            {
                maxX = point[0];
            }

            if( point[1] > maxY )
            {
                maxY = point[1];
            }
        }

        int pieceWidth = ( maxX + 1 ) * MATRIX_GRID_CELL_SIZE;
        int pieceHeight = ( maxY + 1 ) * MATRIX_GRID_CELL_SIZE;

        // Using the dimensions and the box and the piece, find the center point so we can offset the image to be in the center
        int offsetX = x + ( width / 2 ) - ( pieceWidth / 2 );
        int offsetY = y + ( height / 2 ) - ( pieceHeight / 2 );

        for( int i = 0; i < piecePoints.numPoints; i++ )
        {
            int* point = piecePoints.points[i];

            int blockX = offsetX + ( MATRIX_GRID_CELL_SIZE * point[0] );
            int blockY = offsetY + ( MATRIX_GRID_CELL_SIZE * point[1] );

            GFX->drawBitmap( block, blockX, blockY, kBitmapUnflipped );
        }
    }
}

// Returns if the given piece sits on top another piece or the floor
bool canSettlePiece( MatrixGrid* matrix, Piece piece, Position* pos )
{
    bool shouldSettle = false;
    MatrixPiecePoints points;
    matrixGetPointsForPiece( &points, piece, pos->col, pos->row, pos->orientation );

    for( int i = 0; i < points.numPoints; i++ )
    {
        int* point = points.points[i];
        int pointCol = point[0];
        int pointRow = point[1];

        int rowBelow = pointRow + 1;

        // Settle piece if point is at the bottom row of the playfield
        if( pointRow == ( MATRIX_GRID_ROWS - 1 ) )
        {
            shouldSettle = true;
        }
        else
        {
            // Settle piece if point is directly above another filled cell that isn't part of the player piece
            if( (*matrix)[rowBelow][pointCol].filled && !(*matrix)[rowBelow][pointCol].player )
            {
                shouldSettle = true;
            }
        }
    }

    return shouldSettle;
}

// Retrieves the rows that have been completed by the player.
void getCompletedRows( CompletedRows* out, MatrixGrid* matrix )
{
    out->numRows = 0;
    out->rows[0] = 0;
    out->rows[1] = 0;
    out->rows[2] = 0;
    out->rows[3] = 0;

    for( int row = 0; row < MATRIX_GRID_ROWS; row++ )
    {
        int completedCols = 0;

        for( int col = 0; col < MATRIX_GRID_COLS; col++ )
        {
            if( (*matrix)[row][col].filled )
            {
                completedCols++;
            }
        }

        if( completedCols == MATRIX_GRID_COLS )
        {
            out->rows[out->numRows] = row;
            out->numRows++;
        }
    }
}

// Start playing background music
void playMusic( SceneState* state )
{
    if( state->music && musicPlayer != NULL )
    {
        SND->fileplayer->play( musicPlayer, 0 );
    }
}

// Stops playing background music
void stopMusic( void )
{
    if( musicPlayer != NULL )
    {
        SND->fileplayer->stop( musicPlayer );
    }
}

// Returns if the background music is currently playing
bool isMusicPlaying( void )
{
    return SND->fileplayer->isPlaying( musicPlayer );
}

// Play an audio sample
// Any current playing sample will be muted
void playSample( SceneState* state, AudioSample* sample )
{
    if( state->sounds && ( samplePlayer != NULL ) && ( sample != NULL ) )
    {
        if( SND->sampleplayer->isPlaying( samplePlayer ) )
        {
            SND->sampleplayer->stop( samplePlayer );
        }

        SND->sampleplayer->setSample( samplePlayer, sample );
        SND->sampleplayer->play( samplePlayer, 1, 0 );
    }
}

// Increment score by an amount
// Enforces max score restriction
int incrementScore( int current, int add )
{
    int total = current + add;

    if( total > MAX_SCORE )
    {
        total = MAX_SCORE;
    }

    return total;
}

// Handle when the Music menu item toggles
void handleMusicMenu( void* userdata )
{
    SceneState* state = (SceneState*)userdata;

    if( state->musicMenuItem != NULL )
    {
        state->music = SYS->getMenuItemValue( state->musicMenuItem ) == 1;

        if( state->music )
        {
            playMusic( state );
        }
        else
        {
            stopMusic();
        }
    }
}

// Handle when the Sounds menu item toggles
void handleSoundMenu( void* userdata )
{
    SceneState* state = (SceneState*)userdata;

    if( state->soundsMenuItem != NULL )
    {
        state->sounds = SYS->getMenuItemValue( state->soundsMenuItem ) == 1;
    }
}

// Handle when the End Game menu item is activated
// Gets passed the current scene state
void handleEndGameMenu( void* userdata )
{
    SceneState* state = (SceneState*)userdata;

    changeStatus( state, kStatusGameOver );
}
