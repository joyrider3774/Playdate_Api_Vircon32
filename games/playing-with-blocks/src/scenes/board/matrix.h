/* *****************************************************************************
*  games/playing-with-blocks/src/scenes/board/matrix.h                        *
*  --------------------------------------------------------------------------- *
*  Port of the original src/scenes/board/matrix.h. Dialect changes from       *
*  upstream (see games/playing-with-blocks/README.md for the full rundown,    *
*  each confirmed against a standalone probe before writing this file):       *
*   - `typedef enum Piece {...} Piece;` (a real, tagged C enum) is rejected   *
*     by this compiler - see src/game.c's header comment. Replaced with       *
*     plain #define int constants, prefixed `kPiece*` (upstream's bare       *
*     single-letter names O/I/S/Z/T/L/J/None would become raw #define text   *
*     substitutions across the WHOLE single-translation-unit amalgamation on  *
*     this platform, not scoped enum members like in real C - grepped the    *
*     entire source tree first to confirm no other file uses a bare `O`,     *
*     `I`, `S`, `Z`, `T`, `L`, `J` identifier, then added the prefix anyway   *
*     for extra safety since nothing costs less than avoiding the risk       *
*     entirely).                                                              *
*   - `typedef MatrixCell MatrixGrid[MATRIX_GRID_ROWS][MATRIX_GRID_COLS];`    *
*     (typedef of an array type, real-C `Type name[N]` order) needed the     *
*     project's own `Type[N] name` order to even parse                       *
*     (`typedef MatrixCell[MATRIX_GRID_ROWS][MATRIX_GRID_COLS] MatrixGrid;`). *
*     Every function that took `MatrixGrid matrix` BY VALUE upstream (relying *
*     on real C's automatic array-to-pointer parameter decay) now takes      *
*     `MatrixGrid* matrix` instead - confirmed by probe that this dialect     *
*     does NOT decay array parameters at all (whole-array-by-value is        *
*     rejected as ">1 word", exactly like any other oversized by-value       *
*     argument) - every `matrix[row][col]` access inside those functions     *
*     becomes `(*matrix)[row][col]`.                                          *
*   - `MatrixPiecePoints matrixGetPointsForPiece(...)` returned a 9-word      *
*     struct (`int points[4][2]` + `int numPoints`) by value - converted to  *
*     the out-pointer idiom (VIRCON32_C_DIALECT.md SS15.2): the caller now    *
*     passes a `MatrixPiecePoints* out` as the first parameter instead.       *
*   - `const` dropped throughout (matches every other port in this project). *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef SCENES_BOARD_MATRIX_H
    #define SCENES_BOARD_MATRIX_H

    #define MATRIX_WIDTH 100
    #define MATRIX_HEIGHT LCD_ROWS
    #define MATRIX_START_X ( ( LCD_COLUMNS / 2 ) - ( MATRIX_WIDTH / 2 ) )

    #define MATRIX_GRID_COLS 10
    #define MATRIX_GRID_ROWS 24
    #define MATRIX_GRID_CELL_SIZE 10

    #define MATRIX_GRID_LEFT_X(col) ( MATRIX_START_X + ( (col) * MATRIX_GRID_CELL_SIZE ) )
    #define MATRIX_GRID_TOP_Y(row) ( (row) * MATRIX_GRID_CELL_SIZE )

    // All piece types
    #define kPieceNone -1
    #define kPieceO 0
    #define kPieceI 1
    #define kPieceS 2
    #define kPieceZ 3
    #define kPieceT 4
    #define kPieceL 5
    #define kPieceJ 6

typedef int Piece;

struct Position
{
    int row;
    int col;
    int orientation;
};

// Houses the 4 X/Y coordinates that make up a piece to be placed on the matrix
// Filled in by matrixGetPointsForPiece
struct MatrixPiecePoints
{
    int[4][2] points;
    int numPoints;
};

// Each cell on the playerfield matrix can be filled with a block from a piece
// These blocks can either be remains from previous pieces, or the active piece
// being controlled by the player
struct MatrixCell
{
    // Indicates that the cell has updated since the last draw
    bool dirty;

    // Indicates that this cell is occupied by the active player piece
    bool player;

    // Indicates that the cell is filled
    bool filled;

    Piece piece;
};

typedef MatrixCell[MATRIX_GRID_ROWS][MATRIX_GRID_COLS] MatrixGrid;

// Fills out a list of all visible X,Y matrix coordinates that a peice fills based on its orientation
void matrixGetPointsForPiece( MatrixPiecePoints* out, Piece piece, int col, int row, int orientation );

// Fills matrix cells with visible points of a piece
void matrixAddPiecePoints( MatrixGrid* matrix, Piece piece, bool playerPiece, MatrixPiecePoints* points );

// Clears matrix cells with visible points of a piece
void matrixRemovePiecePoints( MatrixGrid* matrix, MatrixPiecePoints* points );

// Remove specified rows from the matrix
void matrixRemoveRows( MatrixGrid* matrix, int* rows, int totalRows );

// Returns whether or not the given X/Y points are are not already filled in the matrix
// Current player piece points are ignored
bool matrixPointsAvailable( MatrixGrid* matrix, MatrixPiecePoints* points );

// Unsets the player attribute on all cells
void matrixClearPlayerIndicator( MatrixGrid* matrix );

// Clear all cells in the playfield matrix
void matrixClear( MatrixGrid* matrix );

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
