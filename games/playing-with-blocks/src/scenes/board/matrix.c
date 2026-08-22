/* *****************************************************************************
*  games/playing-with-blocks/src/scenes/board/matrix.c                        *
*  --------------------------------------------------------------------------- *
*  Port of the original src/scenes/board/matrix.c - see matrix.h's header      *
*  comment for the Piece/MatrixGrid/MatrixPiecePoints dialect changes. The     *
*  seven `bool[4][N][M]` per-piece orientation tables keep their original      *
*  values and shape exactly - only the declaration order flips to             *
*  `Type[dims] name` (this project's own established array-declaration        *
*  convention) and `static` is dropped.                                       *
***************************************************************************** */

// Each piece has 4 orientations which we designate as oritentation 0, 1, 2, and 3
// Most pieces live within a 3x3 grid they can rotate in
// However the I piece is a 4x4 grid and the O a 4x3 grid

bool[4][4][4] I_ORIENTATIONS = {
    { { 0, 0, 0, 0 },
      { 1, 1, 1, 1 },
      { 0, 0, 0, 0 },
      { 0, 0, 0, 0 } },

    { { 0, 0, 1, 0 },
      { 0, 0, 1, 0 },
      { 0, 0, 1, 0 },
      { 0, 0, 1, 0 } },

    { { 0, 0, 0, 0 },
      { 0, 0, 0, 0 },
      { 1, 1, 1, 1 },
      { 0, 0, 0, 0 } },

    { { 0, 1, 0, 0 },
      { 0, 1, 0, 0 },
      { 0, 1, 0, 0 },
      { 0, 1, 0, 0 } }
};

bool[4][3][3] J_ORIENTATIONS = {
    { { 1, 0, 0 },
      { 1, 1, 1 },
      { 0, 0, 0 } },

    { { 0, 1, 1 },
      { 0, 1, 0 },
      { 0, 1, 0 } },

    { { 0, 0, 0 },
      { 1, 1, 1 },
      { 0, 0, 1 } },

    { { 0, 1, 0 },
      { 0, 1, 0 },
      { 1, 1, 0 } }
};

bool[4][3][3] L_ORIENTATIONS = {
    { { 0, 0, 1 },
      { 1, 1, 1 },
      { 0, 0, 0 } },

    { { 0, 1, 0 },
      { 0, 1, 0 },
      { 0, 1, 1 } },

    { { 0, 0, 0 },
      { 1, 1, 1 },
      { 1, 0, 0 } },

    { { 1, 1, 0 },
      { 0, 1, 0 },
      { 0, 1, 0 } }
};

bool[4][3][4] O_ORIENTATIONS = {
    { { 0, 1, 1, 0 },
      { 0, 1, 1, 0 },
      { 0, 0, 0, 0 } },

    { { 0, 1, 1, 0 },
      { 0, 1, 1, 0 },
      { 0, 0, 0, 0 } },

    { { 0, 1, 1, 0 },
      { 0, 1, 1, 0 },
      { 0, 0, 0, 0 } },

    { { 0, 1, 1, 0 },
      { 0, 1, 1, 0 },
      { 0, 0, 0, 0 } }
};

bool[4][3][3] S_ORIENTATIONS = {
    { { 0, 1, 1 },
      { 1, 1, 0 },
      { 0, 0, 0 } },

    { { 0, 1, 0 },
      { 0, 1, 1 },
      { 0, 0, 1 } },

    { { 0, 0, 0 },
      { 0, 1, 1 },
      { 1, 1, 0 } },

    { { 1, 0, 0 },
      { 1, 1, 0 },
      { 0, 1, 0 } }
};

bool[4][3][3] T_ORIENTATIONS = {
    { { 0, 1, 0 },
      { 1, 1, 1 },
      { 0, 0, 0 } },

    { { 0, 1, 0 },
      { 0, 1, 1 },
      { 0, 1, 0 } },

    { { 0, 0, 0 },
      { 1, 1, 1 },
      { 0, 1, 0 } },

    { { 0, 1, 0 },
      { 1, 1, 0 },
      { 0, 1, 0 } }
};

bool[4][3][3] Z_ORIENTATIONS = {
    { { 1, 1, 0 },
      { 0, 1, 1 },
      { 0, 0, 0 } },

    { { 0, 0, 1 },
      { 0, 1, 1 },
      { 0, 1, 0 } },

    { { 0, 0, 0 },
      { 1, 1, 0 },
      { 0, 1, 1 } },

    { { 0, 1, 0 },
      { 1, 1, 0 },
      { 1, 0, 0 } }
};

// Fills out a list of all visible X,Y matrix coordinates that a peice fills based on its orientation
void matrixGetPointsForPiece( MatrixPiecePoints* out, Piece piece, int col, int row, int orientation )
{
    out->numPoints = 0;

    int pieceCols = 3;
    int pieceRows = 3;

    if( piece == kPieceI )
    {
        pieceCols = 4;
        pieceRows = 4;
    }
    else if( piece == kPieceO )
    {
        pieceCols = 4;
    }

    for( int pieceRow = 0; pieceRow < pieceRows; pieceRow++ )
    {
        for( int pieceCol = 0; pieceCol < pieceCols; pieceCol++ )
        {
            bool enableCell = false;

            switch( piece )
            {
                case kPieceNone:
                    break;
                case kPieceO:
                    enableCell = O_ORIENTATIONS[orientation][pieceRow][pieceCol];
                    break;
                case kPieceI:
                    enableCell = I_ORIENTATIONS[orientation][pieceRow][pieceCol];
                    break;
                case kPieceS:
                    enableCell = S_ORIENTATIONS[orientation][pieceRow][pieceCol];
                    break;
                case kPieceZ:
                    enableCell = Z_ORIENTATIONS[orientation][pieceRow][pieceCol];
                    break;
                case kPieceT:
                    enableCell = T_ORIENTATIONS[orientation][pieceRow][pieceCol];
                    break;
                case kPieceL:
                    enableCell = L_ORIENTATIONS[orientation][pieceRow][pieceCol];
                    break;
                case kPieceJ:
                    enableCell = J_ORIENTATIONS[orientation][pieceRow][pieceCol];
                    break;
            }

            if( enableCell )
            {
                int plotRow = row + pieceRow;
                int plotCol = col + pieceCol;

                // Ensure cell is within bounds
                if( ( plotRow >= 0 ) && ( plotRow < MATRIX_GRID_ROWS ) && ( plotCol >= 0 ) && ( plotCol < MATRIX_GRID_COLS ) )
                {
                    out->points[out->numPoints][0] = plotCol;
                    out->points[out->numPoints][1] = plotRow;
                    out->numPoints++;
                }
            }
        }
    }
}

// Fills matrix cells with visible points of a piece
void matrixAddPiecePoints( MatrixGrid* matrix, Piece piece, bool playerPiece, MatrixPiecePoints* points )
{
    for( int i = 0; i < points->numPoints; i++ )
    {
        int* point = points->points[i];

        (*matrix)[point[1]][point[0]].filled = true;
        (*matrix)[point[1]][point[0]].player = playerPiece;
        (*matrix)[point[1]][point[0]].piece = piece;
        (*matrix)[point[1]][point[0]].dirty = true;
    }
}

// Clears matrix cells with visible points of a piece
void matrixRemovePiecePoints( MatrixGrid* matrix, MatrixPiecePoints* points )
{
    for( int i = 0; i < points->numPoints; i++ )
    {
        int* point = points->points[i];

        (*matrix)[point[1]][point[0]].filled = false;
        (*matrix)[point[1]][point[0]].player = false;
        (*matrix)[point[1]][point[0]].piece = kPieceNone;
        (*matrix)[point[1]][point[0]].dirty = true;
    }
}

// Returns whether or not the given X/Y points are are not already filled in the matrix
// Current player piece points are ignored
bool matrixPointsAvailable( MatrixGrid* matrix, MatrixPiecePoints* points )
{
    for( int i = 0; i < points->numPoints; i++ )
    {
        int* point = points->points[i];
        int pointCol = point[0];
        int pointRow = point[1];

        if( (*matrix)[pointRow][pointCol].filled && !(*matrix)[pointRow][pointCol].player )
        {
            return false;
        }
    }

    return true;
}

// Remove specified rows from the matrix
void matrixRemoveRows( MatrixGrid* matrix, int* rows, int totalRows )
{
    for( int i = 0; i < totalRows; i++ )
    {
        int row = rows[i];

        for( int targetRow = row; targetRow > 0; targetRow-- )
        {
            int sourceRow = targetRow - 1;

            for( int col = 0; col < MATRIX_GRID_COLS; col++ )
            {
                (*matrix)[targetRow][col].filled = (*matrix)[sourceRow][col].filled;
                (*matrix)[targetRow][col].piece = (*matrix)[sourceRow][col].piece;
                (*matrix)[targetRow][col].dirty = true;
            }
        }

        // Clear top row
        for( int col = 0; col < MATRIX_GRID_COLS; col++ )
        {
            (*matrix)[0][col].filled = false;
            (*matrix)[0][col].piece = kPieceNone;
            (*matrix)[0][col].dirty = true;
        }
    }
}

// Unsets the player attribute on all cells
void matrixClearPlayerIndicator( MatrixGrid* matrix )
{
    for( int row = 0; row < MATRIX_GRID_ROWS; row++ )
    {
        for( int col = 0; col < MATRIX_GRID_COLS; col++ )
        {
            (*matrix)[row][col].player = false;
        }
    }
}

// Clear all cells in the playfield matrix
void matrixClear( MatrixGrid* matrix )
{
    for( int row = 0; row < MATRIX_GRID_ROWS; row++ )
    {
        for( int col = 0; col < MATRIX_GRID_COLS; col++ )
        {
            (*matrix)[row][col].filled = false;
            (*matrix)[row][col].player = false;
            (*matrix)[row][col].piece = kPieceNone;
            (*matrix)[row][col].dirty = true;
        }
    }
}
